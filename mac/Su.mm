#import <AppKit/AppKit.h>
#import <WebKit/WebKit.h>
#ifdef SU_SPARKLE
#import <Sparkle/Sparkle.h>
#endif
#import <CoreAudio/CoreAudio.h>
#import <Carbon/Carbon.h>
#import <ServiceManagement/ServiceManagement.h>
@interface SuOverlayView : NSImageView
@end
@implementation SuOverlayView
-(NSView*)hitTest:(NSPoint)point{return nil;}
@end
#include <cstdio>
#include <cstring>
#include <ctime>
#include <poll.h>
#include <csignal>
#include <cstdlib>
#include <cmath>
#include "Player.hpp"
#include "Shelf.hpp"
#include "Version.hpp"
#include "Support.hpp"

namespace {
using namespace macfox;
using Clock=std::chrono::steady_clock;
Clock::time_point previous;
Player player;
Renderer* renderer;
Frame bitmap;
std::unique_ptr<Shelf> library;
NSPanel* panel;
NSImageView* canvas;
NSStatusItem* status;
NSMenu* menu;
unsigned generation=0;
int &size=player.side,&languageSetting=player.language;
int lang=1,previousSide=-1,selected=-1;
pid_t parentPID=0;
bool launchSettings=false;
bool selfTest=false,paused=false,force=true,inMenu=false,shown=false,checking=false,dialog=false;
double submit=-1,calendarCheck=-1,oldX=-99999,oldY=-99999;
NSString* string(const char* s){return [NSString stringWithUTF8String:s];}
NSString* label(const char* zh,const char* en,const char* ja,const char* fr,const char* es,const char* ko){
    const char* s[]={zh,en,ja,fr,es,ko};
    return string(s[lang]);
}
// Use the same labels as the Windows panel, including both actions per outfit.
constexpr const wchar_t* words[][6]={
#include "strings.hpp"
};
NSString* tr(const wchar_t* key){
    static_assert(sizeof(wchar_t)==4);
    for(auto& w:words)if(!std::wcscmp(key,w[0])){
        const auto* s=w[lang];
        return [[[NSString alloc] initWithBytes:s length:std::wcslen(s)*4
                                encoding:NSUTF32LittleEndianStringEncoding] autorelease];
    }
    return @"su-cursor";
}
constexpr const wchar_t* costumes[]={L"原皮",L"冬装",L"泳装",L"迷彩",L"救援",L"乐团",L"圣诞",L"旗袍"};
constexpr const wchar_t* signature[][2]={{L"把脉",L"安心礼"},{L"抖雪",L"暖爪"},{L"拨水",L"踏浪"},{L"潜伏",L"警戒"},
                                        {L"搜救",L"报平安"},{L"指挥",L"谢幕"},{L"听铃",L"平安巡诊"},{L"拜年",L"逗玉坠"}};
NSString* version(){return [[NSBundle mainBundle] objectForInfoDictionaryKey:@"CFBundleShortVersionString"];}
Journal recent;
bool reminders=false,backgroundCheck=false,requestHelp=false;
void record(Event event){
    if(selfTest)return;
    recent.add(std::time(nullptr),event);
    [[NSUserDefaults standardUserDefaults] setObject:string(recent.format(false).c_str()) forKey:@"RecentEventsV1"];
}
void restoreSupport(){
    NSUserDefaults* d=[NSUserDefaults standardUserDefaults];
    reminders=[d integerForKey:@"UpdateReminders"]==1;
    NSString* stored=[d stringForKey:@"RecentEventsV1"];
    if(stored&&[stored length]<=Journal::limit*20){
        if(const char* raw=[stored UTF8String])recent.restore(raw);
    }
    record(parentPID?Event::Linked:Event::Standalone);
}
void language(){
    if(languageSetting){lang=languageSetting-1;return;}
    NSArray* a=[NSLocale preferredLanguages];
    const char* codes[]={"zh","en","ja","fr","es","ko"};
    lang=1;
    for(NSUInteger n=0;n<[a count];++n){
        const char* s=[[a objectAtIndex:n] UTF8String];
        for(int i=0;i<6;i++)if(s&&!std::strncmp(s,codes[i],2)){lang=i;return;}
    }
}
void publishState();
void calendar(){
    int oldDate=player.wardrobe.date;
    auto now=std::time(nullptr);std::tm civil{};
    if(localtime_r(&now,&civil))player.wardrobe.day(1900+civil.tm_year,civil.tm_mon+1,civil.tm_mday);
    if(oldDate!=player.wardrobe.date)publishState();
}
bool validName(const std::string& raw){
    NSString* name=string(raw.c_str());
    if(!name||[name length]>48)return false;
    for(NSUInteger i=0;i<[name length];i++){
        auto c=[name characterAtIndex:i];
        if((c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069))return false;
    }
    return true;
}
void setPack(int i){
    selected=i>=0&&i<Shelf::count&&library->items[i]?i:-1;
    if(i>=0&&selected<0)record(Event::MissingModel);
    player.pack=selected<0?PackPtr{}:library->items[selected];
}
#include "Preferences.hpp"
NSString* packsTitle(){return label("狐狸与服装","Models & outfits","モデルと衣装","Modèles et tenues","Modelos y trajes","모델과 의상");}
NSString* importTitle(){return label("导入模型…","Import model…","モデルを読み込む…","Importer un modèle…","Importar modelo…","모델 가져오기…");}
NSString* releasesTitle(){return label("查看发布页","View releases","リリースを見る","Voir les versions","Ver versiones","출시 페이지");}
NSString* checkTitle(){return label("检查更新…","Check for updates…","更新を確認…","Rechercher des mises à jour…","Buscar actualizaciones…","업데이트 확인…");}
NSString* helpTitle(){return label("帮助与反馈","Help & feedback","ヘルプとご意見","Aide et avis","Ayuda y opinión","도움말 및 의견");}
NSString* nipTitle(){return label("误咬后舔舔","Nip and lick","甘噛みとぺろぺろ","Mordiller et lécher","Mordisquito y lametón","살짝 물고 핥기");}
bool alert(NSString* title,NSString* body,NSString* link=nil){
    dialog=true;
    [[NSApplication sharedApplication] activateIgnoringOtherApps:YES];
    NSAlert* a=[[[NSAlert alloc] init] autorelease];
    [a setMessageText:title];[a setInformativeText:body];
    if(link)[a addButtonWithTitle:link];
    [a addButtonWithTitle:link?label("关闭","Close","閉じる","Fermer","Cerrar","닫기"):@"OK"];
    NSInteger result=[a runModal];
    dialog=false;
    return link&&result==NSAlertFirstButtonReturn;
}
int importModel(bool activate=true){
    dialog=true;
    [[NSApplication sharedApplication] activateIgnoringOtherApps:YES];
    NSOpenPanel* chooser=[NSOpenPanel openPanel];
    [chooser setTitle:importTitle()];[chooser setCanChooseDirectories:NO];
    [chooser setAllowsMultipleSelection:NO];[chooser setCanChooseFiles:YES];
    [chooser setAllowedFileTypes:@[@"supack",@"foxpack"]];
    NSInteger result=[chooser runModal];
    dialog=false;
    if(result!=NSModalResponseOK)return -1;
    int i=library->importFile([[[chooser URL] path] fileSystemRepresentation]);
    if(i>=0){record(Event::ModelImported);if(activate)setPack(i);return i;}
    record(i==Shelf::Full?Event::ModelFull:i==Shelf::WriteError?Event::ModelWriteFailed:Event::ModelRejected);
    NSString* error=i==Shelf::Full?label("已存满 32 份模型。","All 32 slots are full.","32 件までです。","Les 32 emplacements sont pris.","Las 32 ranuras están llenas.","32개가 모두 찼습니다."):
        i==Shelf::WriteError?tr(L"配置保存失败，请检查写入权限"):
        label("请选择有效的 .supack 或 .foxpack，最大 1 MiB。","Choose a valid .supack or .foxpack up to 1 MiB.","有効な .supack または .foxpack を選択してください（最大 1 MiB）。","Choisissez un .supack ou .foxpack valide de 1 Mio maximum.","Selecciona un .supack o .foxpack válido de hasta 1 MiB.","올바른 .supack 또는 .foxpack 파일을 선택하세요 (최대 1 MiB).");
    alert(packsTitle(),error);return -1;
}
void openContact(NSString* address){
    if(![[NSWorkspace sharedWorkspace] openURL:[NSURL URLWithString:address]]){
        record(Event::OpenFailed);
        alert(@"su-cursor",address);
    }
}
void showReleases(){openContact(@"https://github.com/sslbs09/su-cursor/releases/latest");}
// Opt-in reminders only query release metadata. Installation stays user-initiated.
#ifdef SU_SPARKLE
SPUStandardUpdaterController* updaterController=nil;
#endif
void checkRelease(bool automatic=false){
    if(selfTest)return;
    if(automatic){
        auto now=std::time(nullptr);
        NSUserDefaults* d=[NSUserDefaults standardUserDefaults];
        if(checking||!reminderDue(reminders,parentPID!=0,now,[d integerForKey:@"ReminderLastCheck"]))return;
        [d setInteger:now forKey:@"ReminderLastCheck"];
    }
    if(parentPID){
        alert(@"su-cursor",label("请在独立版中检查更新。","Check for updates in standalone mode.","単体版で更新を確認してください。","Cherchez les mises à jour en mode autonome.","Busca actualizaciones en modo independiente.","독립 실행 모드에서 업데이트를 확인하세요."));
        return;
    }
#ifdef SU_SPARKLE
    if(!automatic&&updaterController){
        record(Event::ManualCheck);
        if([[updaterController updater] canCheckForUpdates])[updaterController checkForUpdates:nil];
        return;
    }
#endif
    if(checking){backgroundCheck=false;return;}
    checking=true;backgroundCheck=automatic;
    record(automatic?Event::ReminderCheck:Event::ManualCheck);
    NSURL* url=[NSURL URLWithString:@"https://api.github.com/repos/sslbs09/su-cursor/releases/latest"];
    NSURLSessionDataTask* task=[[NSURLSession sharedSession] dataTaskWithURL:url
        completionHandler:^(NSData* data,NSURLResponse* response,NSError* error){
            @autoreleasepool {
                NSString* tag=nil;
                if(!error&&[response isKindOfClass:[NSHTTPURLResponse class]]&&
                   [(NSHTTPURLResponse*)response statusCode]==200&&[data length]&&[data length]<=1024*1024){
                    id json=[NSJSONSerialization JSONObjectWithData:data options:0 error:nullptr];
                    if([json isKindOfClass:[NSDictionary class]]){
                        id value=[json objectForKey:@"tag_name"];
                        id assets=[json objectForKey:@"assets"];
                        if([assets isKindOfClass:[NSArray class]]&&[value isKindOfClass:[NSString class]]&&[value length]<32){
                            for(NSUInteger i=0;i<[assets count];++i){
                                id a=[assets objectAtIndex:i];
                                if(![a isKindOfClass:[NSDictionary class]])continue;
                                id name=[a objectForKey:@"name"];
                                if([name isKindOfClass:[NSString class]]&&[name isEqualToString:@"su-cursor-macOS-Universal.zip"]){
                                    tag=value;break;
                                }
                            }
                        }
                    }
                }
                [[NSOperationQueue mainQueue] addOperationWithBlock:^{
                    checking=false;
                    bool quiet=backgroundCheck; backgroundCheck=false;
                    Version have{},remote{};
                    NSString* current=version();
                    const char* remoteText=[tag UTF8String];
                    bool ok=remoteText&&current&&std::strlen(remoteText)==[tag length]&&
                        releaseNumber(remoteText,remote)&&releaseNumber([current UTF8String],have);
                    bool newer=ok&&remote>have;
                    record(!ok?Event::ReleaseUnavailable:newer?Event::UpdateAvailable:Event::UpToDate);
                    if(quiet&&(!reminders||!newer||dialog||inMenu))return;
                    NSString* msg=!ok?label("暂时无法获取发行版本","Release unavailable","バージョンを取得できません","Version indisponible","Versión no disponible","버전을 가져올 수 없음"):
                        newer?label("有新版本","Update available","新しいバージョンがあります","Mise à jour disponible","Actualización disponible","새 버전 있음"):
                        label("已是最新版本","Up to date","最新です","À jour","Al día","최신 버전입니다");
                    NSString* body=ok?[NSString stringWithFormat:@"su-cursor %@   ·   GitHub %@",current,tag]:@"sslbs09/su-cursor";
                    if(newer){
#ifdef SU_SPARKLE
                        if(updaterController){
                            if(alert(msg,body,checkTitle()))checkRelease();
                            return;
                        }
#endif
                        NSString* download=label("下载 Mac 版","Download for Mac","Mac 版をダウンロード","Télécharger pour Mac","Descargar para Mac","Mac 버전 다운로드");
                        if(alert(msg,body,download)){
                            NSString* address=[NSString stringWithFormat:@"https://github.com/sslbs09/su-cursor/releases/download/%@/su-cursor-macOS-Universal.zip",tag];
                            record(Event::DownloadRequested);openContact(address);
                        }
                    }else if(alert(msg,body,releasesTitle()))showReleases();
                }];
            }
        }];
    [task resume];
}
NSScreen* screenAt(NSPoint p){
    NSArray* a=[NSScreen screens];
    for(NSUInteger i=0;i<[a count];i++){
        NSScreen* s=[a objectAtIndex:i];NSRect r=[s frame];
        if(p.x>=r.origin.x&&p.x<r.origin.x+r.size.width&&p.y>=r.origin.y&&p.y<r.origin.y+r.size.height)return s;
    }
    return [NSScreen mainScreen];
}
#include "Desktop.hpp"
#include "Feedback.hpp"
#include "NativePanel.hpp"
#include "Commands.hpp"
bool readParent(id controller){
    if(getppid()!=parentPID)return false;
    pollfd fd{STDIN_FILENO,POLLIN,0};
    int ready=poll(&fd,1,0);
    if(ready<0)return errno==EINTR;
    if(!ready)return true;
    if(!(fd.revents&POLLIN))return false;
    char input[512];
    ssize_t n=read(fd.fd,input,sizeof input);
    if(n<0)return errno==EINTR||errno==EAGAIN;
    if(!n)return false;
    for(ssize_t i=0;i<n;i++){
        auto cmd=player.link.feed(input[i]);
        if(cmd==Link::Quit)return false;
        if(cmd==Link::Open){openSettings(controller);continue;}
        if(cmd==Link::Pause||cmd==Link::Resume){
            if(paused!=(cmd==Link::Pause))pauseApp();
            publishState();
            if(std::puts(paused?"paused":"resumed")<0||std::fflush(stdout)!=0)return false;
        }
        if(player.special&&player.enabled&&!paused)player.link.queue(cmd,player.elapsed);
    }
    return true;
}
}
@interface SuController:NSObject<NSApplicationDelegate,NSMenuDelegate,NSWindowDelegate,WKScriptMessageHandler>
-(void)choose:(NSMenuItem*)sender;
@end
@implementation SuController
-(void)userContentController:(WKUserContentController*)sender didReceiveScriptMessage:(WKScriptMessage*)message{
    @autoreleasepool {handlePanel(message);}
}
-(void)windowWillClose:(NSNotification*)note{
    if([note object]==settingsWindow)closeSettings();
}
-(BOOL)applicationShouldHandleReopen:(NSApplication*)sender hasVisibleWindows:(BOOL)flag{
    openSettings(self);return YES;
}
-(void)applicationWillTerminate:(NSNotification*)note{
    record(Event::Exit);
#ifdef SU_SPARKLE
    [updaterController release];updaterController=nil;
#endif
    if(scrollToken)[NSEvent removeMonitor:scrollToken];
    if(keyToken)UnregisterEventHotKey(keyToken);
    if(keyHandler)RemoveEventHandler(keyHandler);
    closeSettings();
}
-(void)menuDidClose:(NSMenu*)m{inMenu=false;}
-(void)menuWillOpen:(NSMenu*)m{inMenu=true;}
-(void)menuNeedsUpdate:(NSMenu*)m{
    if(m!=menu)return;
    calendar();[menu removeAllItems];
    auto add=[&](NSMenu* dst,NSString* title,int tag,bool checked=false){
        NSMenuItem* item=[[[NSMenuItem alloc] initWithTitle:title action:@selector(choose:) keyEquivalent:@""] autorelease];
        [item setTarget:self];[item setTag:tag];[item setState:checked?NSControlStateValueOn:NSControlStateValueOff];[dst addItem:item];
        return item;
    };
    auto sub=[&](NSMenu* dst,NSString* title){
        NSMenu* list=[[[NSMenu alloc] initWithTitle:title] autorelease];
        [add(dst,title,-1) setSubmenu:list];return list;
    };
    auto numeric=[&](NSMenu* dst,const wchar_t* title,int base,std::initializer_list<int> values,int current,const char* unit){
        NSMenu* list=sub(dst,tr(title));
        for(int value:values){
            char text[32];std::snprintf(text,sizeof text,"%d%s",value,unit);
            add(list,string(text),base+value,current==value);
        }
    };
    auto line=[](NSMenu* list){[list addItem:[NSMenuItem separatorItem]];};
    add(menu,[NSString stringWithFormat:@"su-cursor  %@   ·   Neatb",version()],5);
    add(menu,tr(L"设置"),32);
    add(menu,(paused||!player.enabled)?tr(L"继续跟随"):tr(L"立即暂停"),1);
    line(menu);
    NSMenu* looks=sub(menu,tr(L"服装"));
    for(int i=0;i<8;i++)if(player.wardrobe.allowed(i))add(looks,tr(costumes[i]),10+i,!player.pack&&player.wardrobe.outfit==i);
    auto* coats=sub(menu,tr(L"毛色方案"));
    add(coats,tr(L"默认配色"),20,player.colorMode==0);
    for(int i:{0,1,2,5})add(coats,tr(FoxStyle::outfitTone(i).label),21+i,player.colorMode!=0&&toneIndex()==i);
    NSMenu* packs=sub(menu,packsTitle());
    add(packs,importTitle(),6);
    add(packs,label("内置狐狸","Built-in fox","標準のキツネ","Renard intégré","Zorro incluido","기본 여우"),7,selected<0);
    bool first=true;
    for(int i=0;i<Shelf::count;++i)if(auto& p=library->items[i]){
        if(first){line(packs);first=false;}
        add(packs,string(p->name.c_str()),500+i,selected==i);
    }
    if(!first){line(packs);add(packs,label("打开模型文件夹","Show models in Finder","フォルダを開く","Afficher dans le Finder","Ver en Finder","폴더 열기"),8);}
    NSMenu* cues=sub(menu,tr(L"动作"));
    if(!player.pack){
        for(int i=0;i<2;i++)add(cues,tr(signature[player.slot()][i]),300+Sequence::One+i);
        line(cues);
    }
    add(cues,label("蹭蹭脸","Cheek rub","すりすり","Frotter la joue","Frotar la mejilla","볼 비비기"),300+Sequence::Cheek);
    add(cues,label("鼻尖轻拱","Nose boop","鼻でつん","Coup de museau","Toque de hocico","코로 콕"),300+Sequence::Boop);
    add(cues,label("抱住不放","Hug the pointer","ぎゅっと抱く","Enlacer le pointeur","Abrazar el cursor","커서 안기"),300+Sequence::Hug);
    add(cues,label("摸肚子","Belly rub","おなかをなでる","Gratter le ventre","Acariciar la barriga","배 쓰다듬기"),300+Sequence::Belly);
    add(cues,nipTitle(),300+Sequence::Nuzzle);
    line(cues);
    for(auto pair:{std::pair<int,const wchar_t*>{Life::Both,L"双爪"},{Life::Sit,L"坐下"},{Life::Stretch,L"伸懒腰"},
                   {Life::Sniff,L"嗅嗅风"},{Life::Chase,L"追尾巴"},{Life::Sleep,L"睡觉"},{Life::Wake,L"醒来"}})
        add(cues,tr(pair.second),300+pair.first);
    add(cues,label("哈气","Hiss","威嚇","Feuler","Bufar","하악질"),300+Life::Hiss);
    NSMenu* games=sub(menu,label("桌面玩具","Desktop toys","おもちゃ","Jouets","Juguetes","장난감"));
    const wchar_t* toyNames[]={L"收起",L"毛线球",L"小老鼠",L"羽毛",L"小鱼",L"随机"};
    for(int i=0;i<6;i++)add(games,tr(toyNames[i]),40+i,player.toys.offered()==i);
    NSMenu* follow=sub(menu,tr(L"跟随"));
    numeric(follow,L"狐狸大小",100,{48,64,80,104,128,160},size," pt");
    numeric(follow,L"跟随距离",600,{35,55,75,100},player.distance,"%");
    numeric(follow,L"灵敏度",800,{65,85,100,125,160},player.sensitivity,"%");
    numeric(follow,L"入睡时间",1000,{20,40,60,120,300},player.sleepSeconds," s");
    line(follow);
    add(follow,label("奔跑缩小","Shrink when running","走るとき縮小","Réduire en courant","Encoger al correr","달릴 때 축소"),2,player.shrink);
    add(follow,label("连点哈气","Hiss after rapid taps","連打で威嚇","Feuler après des clics rapides","Bufar al hacer varios clics","연타 시 하악질"),3,player.hiss);
    add(follow,label("轻晃后撒娇","Cuddle after a wiggle","揺らすと甘える","Câlin après un geste","Mimos tras agitar","흔들면 애교"),9,player.automatic);
    add(follow,label("轻晃后偶尔误咬","Occasional playful nip","時々甘噛み","Mordiller parfois","Mordisquitos ocasionales","가끔 살짝 물기"),30,player.playful);
    line(menu);
    NSMenu* langs=sub(menu,@"Language");
    NSString* ls[]={tr(L"跟随系统"),@"简体中文",@"English",@"日本語",@"Français",@"Español",@"한국어"};
    for(int i=0;i<=6;i++)add(langs,ls[i],400+i,i==languageSetting);
    add(menu,checking?@"GitHub …":checkTitle(),31);
    add(menu,helpTitle(),33);
    line(menu);add(menu,tr(L"退出"),4);
}
-(void)choose:(NSMenuItem*)sender{
    int k=int([sender tag]);
    if(k<0)return;
    player.requested=0;
    if(k==32){openSettings(self);return;}
    if(k==33){requestHelp=true;openSettings(self);publishState();return;}
    if(k==4){[[NSApplication sharedApplication] terminate:self];return;}
    if(k==5){
        NSString* title=[NSString stringWithFormat:@"su-cursor %@  ·  macOS",version()];
        if(alert(title,@"Neatb\nX  @xsxsslbs\nBilibili  新手星\n1598184627@qq.com",releasesTitle()))showReleases();
        return;
    }
    if(k==31){checkRelease();return;}
    if(k==8){[[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:string(library->root.c_str())]];return;}
    if(k==1){
        if(!player.enabled){player.enabled=1;paused=false;}else pauseApp();
    }else if(k==2)player.shrink=!player.shrink;
    else if(k==3)player.hiss=!player.hiss;
    else if(k==6)importModel();
    else if(k==7)setPack(-1);
    else if(k==9)player.automatic=!player.automatic;
    else if(k==30)player.playful=!player.playful;
    else if(k>=10&&k<18)chooseLook(k-10);
    else if(k>=40&&k<=45){player.enabled=1;paused=false;player.toss(k-40);stage.playToy(k-40,seconds());}
    else if(k>=20&&k<=28)preset(k-21);
    else if(k>=148&&k<=260)size=k-100;
    else if(k>=301&&k<300+Sequence::Limit){startAction(k-300,false);}
    else if(k>=400&&k<=406){languageSetting=k-400;[customLabels release];customLabels=nil;[[NSUserDefaults standardUserDefaults] removeObjectForKey:@"Translations"];}
    else if(k>=500&&k<500+Shelf::count)setPack(k-500);
    else if(k>=630&&k<=720)player.distance=k-600;
    else if(k>=850&&k<=1000)player.sensitivity=k-800;
    else if(k>=1020&&k<=1300)player.sleepSeconds=k-1000;
    stateChanged();++generation;
}
-(void)tick:(NSTimer*)t{
    @autoreleasepool {
        if(parentPID&&!readParent(self)){[[NSApplication sharedApplication] terminate:self];return;}
        refresh();stageTick();
    }
}
-(void)applicationDidFinishLaunching:(NSNotification*)notification{
    NSString* folder=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/su-cursor"];
    const char* path=[folder fileSystemRepresentation];
    library=std::make_unique<Shelf>(path?path:"",validName);
    if(!selfTest){restoreSupport();library->load();preferences(false);}
    panel=surface(canvas,size);toyWindow=surface(toyView,32);locator=surface(ringView,24);
    [panel setAlphaValue:player.opacity/100.];
    [toyWindow setLevel:NSStatusWindowLevel+1];[locator setLevel:NSStatusWindowLevel+2];
    menu=[[NSMenu alloc] initWithTitle:@"su-cursor"];[menu setDelegate:self];
    if(selfTest)return;
    if(!parentPID){
        status=[[[NSStatusBar systemStatusBar] statusItemWithLength:NSVariableStatusItemLength] retain];
        NSString* mark=[[NSBundle mainBundle] pathForResource:@"Mark" ofType:@"png"];
        NSImage* image=mark?[[NSImage alloc] initWithContentsOfFile:mark]:nil;
        if(image){
            [image setSize:NSMakeSize(20,20)];[[status button] setImage:image];[image release];
        }else [[status button] setTitle:@"su"];
        [[status button] setToolTip:@"su-cursor   ·   Neatb"];
        [status setMenu:menu];
#ifdef SU_SPARKLE
        updaterController=[[SPUStandardUpdaterController alloc] initWithStartingUpdater:YES updaterDelegate:nil userDriverDelegate:nil];
#endif
    }
    previous=Clock::now();
    NSUserDefaults* d=[NSUserDefaults standardUserDefaults];
    updateFeedback([d dataForKey:@"Sticker"],true);
    if(!parentPID){
        loginStatus(false);
        if(!shortcut()){player.hotkey=0;record(Event::ShortcutUnavailable);}
        checkRelease(true);
    }
    scrollToken=[NSEvent addGlobalMonitorForEventsMatchingMask:NSEventMaskScrollWheel handler:^(NSEvent* event){
        if(!paused&&player.enabled&&player.roll&&!dialog&&std::abs([event scrollingDeltaY])>.001)
            player.wheel=([event scrollingDeltaY]>0?1:-1);
    }];
    if(parentPID){
        std::puts("ready");std::fflush(stdout);
        if(launchSettings)openSettings(self);
    }else if(launchSettings||![d integerForKey:@"VisitedPanel"]){
        openSettings(self);
        [d setInteger:1 forKey:@"VisitedPanel"];
    }
    NSTimer* timer=[NSTimer timerWithTimeInterval:1./60 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
    [[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
}
@end
// Invoke from the bundle on a Mac. Exercise AppKit without showing a window,
// loading the user's models, writing preferences or starting an update.
static bool testBundle(SuController* controller){
    [controller applicationDidFinishLaunching:nil];
    if(!panel||!menu||!canvas||!version())return false;
    NSString* mark=[[NSBundle mainBundle] pathForResource:@"Mark" ofType:@"png"];
    NSImage* icon=mark?[[NSImage alloc] initWithContentsOfFile:mark]:nil;
    if(!icon)return false;
    [icon release];
    for(lang=0;lang<6;lang++){
        [controller menuNeedsUpdate:menu];
        if([menu numberOfItems]<10||![tr(L"冬装") length])return false;
    }
    lang=1;
    player.wardrobe.day(2026,12,24);player.wardrobe.selectOutfit(1);
    auto pose=player.step(1./60,320,-240,0,size,size*2);
    renderer->post(pose,player.slot(),size*2);
    for(int i=0;!renderer->read(bitmap);i++){
        if(i>5000)return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    present(canvas,bitmap.pixels,bitmap.width,size);
    if(![canvas image]||bitmap.width!=size*2||bitmap.slot!=1)return false;
    openSettings(controller);
    for(int i=0;i<500&&(!pageReady||![previewImage image]);i++){
        @autoreleasepool {
            [[NSRunLoop mainRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.025]];
            stageTick();
        }
    }
    bool ok=pageReady&&[previewImage image]!=nil;
    [settingsWindow close];return ok&&!settingsWindow&&!web&&!previewRenderer;

}
int main(int argc,char** argv){
    @autoreleasepool {
        for(int i=1;i<argc;i++){
            if(!std::strcmp(argv[i],"--settings"))launchSettings=true;
            else if(!std::strcmp(argv[i],"--parent")){
                if(++i>=argc)return 2;
                char* end=nullptr;
                long pid=std::strtol(argv[i],&end,10);
                if(!end||*end||pid<=1||pid!=getppid())return 2;
                parentPID=pid;std::signal(SIGPIPE,SIG_IGN);
            }
        }
        NSApplication* app=[NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
        SuController* controller=[[SuController alloc] init];
        Renderer service;renderer=&service;
        if(argc==2&&!std::strcmp(argv[1],"--self-test")){
            selfTest=true;
            bool ok=testBundle(controller);
            std::puts(ok?"PASS AppKit bundle, six languages, WebKit bridge, preview, close and offscreen Retina frame":"FAIL AppKit bundle");
            [controller release];return ok?0:1;
        }
        [app setDelegate:controller];[app run];[app setDelegate:nil];[controller release];
    }
    return 0;
}
