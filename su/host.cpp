// su-cursor | Windows 10+ native, no injected code or cursor scheme writes.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <bcrypt.h>
#include <windowsx.h>
#include <d2d1.h>
#include <dwrite.h>
#include <commdlg.h>
#include <objidl.h>
#include <gdiplus.h>
#include <imm.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <mmsystem.h>
#include <map>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <shellapi.h>
#include <wtsapi32.h>
#include <shellscalingapi.h>
#include <dwmapi.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <cstdio>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <vector>
#undef near
#include "cue-audio.hpp"
#include "motion.hpp"
#include "festival.hpp"
#include "run-scale.hpp"
#include "life.hpp"
#include "sequence.hpp"
#include "nuzzle.hpp"
#include "pacing.hpp"
#include "tracking.hpp"
#include "render_policy.hpp"
#include "ui-d2d.hpp"
#include "ui-tokens.hpp"
#include "ui-icons.hpp"
#ifdef FOX_GPU
#include "gpu/compositor.hpp"
#include "preview-raster.hpp"
#else
#include "draw.hpp"
inline void renderFox(uint32_t* pixels,int side,const Pose& pose,int outfit){
    drawSoftware(pixels,side,pose,outfit);
}
#endif

using std::wstring;
namespace {
constexpr UINT trayEvent=WM_APP+70, command=WM_APP+71;
enum { Settings=101, Pause, Resume, Quit, Skin, Toggle, FirstOutfit=112, LastOutfit=FirstOutfit+FoxStyle::outfitCount-1 };
constexpr const wchar_t* outfits[]={L"原皮",L"冬装",L"泳装",L"迷彩",L"救援",L"乐团",L"圣诞",L"旗袍"};
static_assert(sizeof(outfits)/sizeof(*outfits)==LastOutfit-FirstOutfit+1);
constexpr wchar_t name[]=L"su-cursor · 随行小狐狸";
HWND owner, pet, point, panel,toyWin;
StyleBook styles;
Life life;
Sequence transitions;
struct Moments {
    double expires[3]{};
    void queue(int k,double t){expires[k-Sequence::Birthday]=t+60;}
    int pop(double t){
        for(int i=0;i<3;i++)if(expires[i]>t){
            expires[i]=0;return Sequence::Birthday+i;
        }
        return 0;
    }
} moments;
void updateIcon();

void refreshUI();
void refreshTray(bool add=false);
void showSettings();
void act(int);
HANDLE parent, timer;
bool paused=false, locked=false, suspended=false, running=true, dirty=false;
double now(){
    static const auto f=[](){LARGE_INTEGER v; QueryPerformanceFrequency(&v);return double(v.QuadPart);}();
    LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart/f;
}
wstring ini;
#include "recent.hpp"
const wchar_t* profileSection=L"su";
void chooseProfileSection(){
    wchar_t sample[256]{};
    profileSection=!GetPrivateProfileSectionW(L"su",sample,256,ini.c_str()) &&
                    GetPrivateProfileSectionW(L"Fox",sample,256,ini.c_str()) ? L"Fox" : L"su";
}
#include "fur-palette.hpp"
struct Options : festival::Wardrobe {
    void localDay(){
        SYSTEMTIME local{};GetLocalTime(&local);
        day(local.wYear,local.wMonth,local.wDay);
    }
    FurPalette fur;
    int enabled=1,match=1,size=80,distance=67,sensitivity=100,alpha=100,dot=0,nap=60,typing=1,full=1,eco=0;
    int systemGpu=0,direct=1,roll=1,naps=1,autoToy=5,toySize=55,hiss=0,nuzzle=0,cuddles=0,special=1,wait=1,shrink=1,runScale=1,sound=0,gain=32,respond=0,hot=0,fx=1,theme=0,light=0,language=5;
    wstring word,stamp;
    const wchar_t* clickWord()const{
        const auto& local=styles.cards[styles.current].phrase;
        return local.empty()?word.c_str():local.c_str();
    }
    FoxStyle activeStyle() const {return styleFor(outfit);}
    FoxStyle styleFor(int target) const {
        auto& source=styles.cards[styles.current].look;
        return match?fur.apply(source,target):source;
    }
    void sync(bool write,StyleBook& book=styles){
        auto field=[&](const wchar_t* key,int& value,int lo=0,int hi=1) {
            if(!write)value=std::clamp(int(GetPrivateProfileIntW(profileSection,key,value,ini.c_str())),lo,hi);
            else if(!WritePrivateProfileStringW(profileSection,key,std::to_wstring(value).c_str(),ini.c_str()))failed=true;
        };
        failed=false;
        if(!parent)field(L"enabled",enabled);
        // Preserve RC7's on-disk key. 0 = cape, 1 = winter, 2 = swim, 3 = field, 4 = rescue, 5 = concert, 6 = Noel, 7 = qipao.
        if(!write)autoNoel=GetPrivateProfileIntW(profileSection,L"winter",6,ini.c_str())==6;
        field(L"winter",everyday,0,LastOutfit-FirstOutfit);
        field(L"noelDefault",autoNoel);
        field(L"specialDay",overrideDate,0,99991231);
        field(L"specialOutfit",overrideLook,0,LastOutfit-FirstOutfit);
        if(!write)localDay();
        field(L"size",size,32,160);field(L"distance",distance,32,150);
        field(L"sensitivity",sensitivity,50,200);field(L"opacity",alpha,20,100);
        field(L"point",dot);field(L"sleep",nap,5,600);field(L"typing",typing);
        field(L"fullscreen",full);field(L"eco",eco);
        field(L"systemGpu",systemGpu);field(L"direct",direct);field(L"roll",roll);field(L"naps",naps);field(L"toy",autoToy,0,5);field(L"toySize",toySize,35,100);
        field(L"hiss",hiss);field(L"nuzzleAfterPlay",nuzzle);field(L"cuddles",cuddles);field(L"special",special);field(L"busy",wait);field(L"shrink",shrink);field(L"runScale",runScale);
        field(L"sound",sound);field(L"gain",gain,0,100);field(L"volumeReact",respond);
        field(L"hotkey",hot);field(L"effects",fx);field(L"theme",theme,0,6);
        field(L"light",light);field(L"language",language,0,7);
        auto chars=[&](const wchar_t* k,wstring& str,size_t limit){
            if(write){
                wstring packed;
                for(auto c:str)packed+=std::to_wstring(int(c))+L" ";
                if(!WritePrivateProfileStringW(profileSection,k,packed.c_str(),ini.c_str()))failed=true;
            }else{
                wchar_t b[4096]{};GetPrivateProfileStringW(profileSection,k,L"",b,4096,ini.c_str());
                std::wistringstream in(b);int q=0;str.clear();
                while(in>>q&&q>=32&&q<65536&&str.size()<limit)str+=wchar_t(q);
            }
        };
        chars(L"phrase",word,24);chars(L"stamp",stamp,520);
        if(!book.sync(ini.c_str(),write))failed=true;
        if(!write && GetFileAttributesW(ini.c_str())!=INVALID_FILE_ATTRIBUTES)match=0;
        field(L"matchOutfit",match);
        if(!fur.sync(write))failed=true;
    }
    bool failed=false;
} opt;

// The profile API can take several milliseconds per persisted field. Save
// an immutable snapshot after edits settle. There is never more than one
// writer: any newer edits remain dirty until the current snapshot finishes.
// The profile path and linked/standalone mode are fixed for the host lifetime.
struct ProfileWriter {
    std::thread worker;
    std::atomic<bool> done{false};
    bool failed=false;
    void collect(){
        if(!worker.joinable())return;
        worker.join();
        if(failed)styles.changed=true;
        if(opt.failed!=failed){opt.failed=failed;recent::put(failed?recent::SaveFailed:recent::SaveRecovered);refreshUI();}
    }
    void submit(){
        if(worker.joinable() && !done.load())return;
        collect();
        if(!dirty)return;
        done.store(false);
        try{
            worker=std::thread([this,snapshot=opt,book=styles]()mutable{
                try{snapshot.sync(true,book);failed=snapshot.failed;}
                catch(...){failed=true;}
                done.store(true);
                if(owner)PostMessageW(owner,WM_APP+94,0,0);
            });
            styles.changed=false;
        }catch(...){
            opt.sync(true);
            refreshUI();
        }
        dirty=false;
        if(!parent)updateIcon();
    }
    void drain(){
        collect();
        if(dirty){opt.sync(true);dirty=false;}
    }
    ~ProfileWriter(){if(worker.joinable())worker.join();}
} profileWriter;
struct Surface {
    HDC dc=nullptr;
    HBITMAP bmp=nullptr;
    HGDIOBJ old=nullptr;
    uint32_t* pixels=nullptr;
    int n=0,rows=0;
    void clear(){
        if(dc){SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);}
        dc=nullptr; n=rows=0; pixels=nullptr;
    }
    ~Surface(){ clear(); }
    bool fit(int side,int height=0) {
        if(!height)height=side;
        if(n==side&&rows==height)return true;
        clear();
        BITMAPINFO b{}; b.bmiHeader={sizeof(BITMAPINFOHEADER),side,-height,1,32,BI_RGB};
        dc=CreateCompatibleDC(nullptr);
        bmp=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
        if(!bmp){clear();return false;}
        old=SelectObject(dc,bmp);n=side;rows=height;return true;
    }
    bool show(HWND win,int x,int y,int opacity){
        POINT dest{x-n/2,y-rows/2},src{};
        SIZE sz{n,rows};
        BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(opacity*255/100),AC_SRC_ALPHA};
        if(!UpdateLayeredWindow(win,nullptr,&dest,&sz,dc,&src,0,&blend,ULW_ALPHA))return false;
        if(!IsWindowVisible(win))SetWindowPos(win,HWND_TOPMOST,0,0,0,0,SWP_SHOWWINDOW|SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        return true;
    }
} body, ring;

#include "responses.hpp"
#include "effects.hpp"
#include "toys.hpp"
#include "language.hpp"
#include "pack-library.hpp"
Toys toys;
Effects effects;
Motion motion;
bool activeToy=false,wasBusy=false,menuSmall=false,artReady=true;
double shrinkFactor=1;
RunScale runScale;
POINT priorPoint{},nuzzleTarget{};
NuzzlePlay playful;
CuddlePlay cuddles;
BellyTouch belly;
int requestedCue=0;
double nuzzleRequest=-1;
POINT mouthOffset(const Pose& pose,int n){
#ifdef FOX_GPU
    auto tip=pet3d::Cub::mouthTarget(pose);
    double x=tip.x,y=-tip.y;
#else
    double x,y;
    softwareMouth(pose,x,y);
#endif
    const double scale=n/pose.projectionSpan(n);
    return {LONG(std::lround(x*scale)),LONG(std::lround(y*scale))};
}
Pose performance;
int volumeShown=50;
int effectKind(const Pose& p,int cue,double& u){
    if(!opt.fx)return 0;
    int kind=cue==Life::Hiss?15:cue<=Life::Chase?cue:0;
    if(cue==Sequence::Nuzzle)return p.contact>0&&((u>.227&&u<.382)||(u>.744&&u<.977))?21:0;
    if(cue>=Sequence::Birthday && cue<=Sequence::Festival)kind=16+cue-Sequence::Birthday;
    if(cue==Sequence::One||cue==Sequence::Two){
        // Use the same projected procedural grains as ordinary actions.
        if(opt.outfit==2)kind=19;
        if(opt.outfit==1&&cue==Sequence::One)kind=9;
        if(opt.outfit==5&&cue==Sequence::One)kind=20;
    }
    if(!kind&&p.sleep>.75){kind=14;u=std::fmod(p.time*.4,1.);}
    if(!kind&&opt.theme&&p.walk>.7&&p.run>.4){kind=13;u=std::fmod(p.time*1.6,1.);}
    return kind;
}
void paintEffect(uint32_t* buf,int n,const Pose& p,int kind,double u){
    if(kind)effects.paint(buf,n,kind,u,opt.theme,opt.clickWord(),volumeShown,kind==Life::Roll?life.sign:kind==13?(p.yaw>0?-1:1):(p.side<0?-1:1),&p,opt.outfit,styles.cards[styles.current].accent);
}
void decorate(uint32_t* buf,int n,const Pose& p,int cue,double u){
    int kind=effectKind(p,cue,u);
    paintEffect(buf,n,p,kind,u);
}
double cueTime=0;
void paintScene(int n){
    renderFox(body.pixels,n,performance,opt.outfit);
    decorate(body.pixels,n,performance,life.cue,cueTime);
}
FramePacing pacing;
Tracking tracking;
bool refreshChanged=true,freshPose=true;
void refreshRate(HMONITOR target){
    MONITORINFOEXW info{};info.cbSize=sizeof(info);
    DEVMODEW mode{};mode.dmSize=sizeof(mode);
    bool ok=GetMonitorInfoW(target,&info) && EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&mode);
    tracking.refresh(ok?mode.dmDisplayFrequency:60);
    refreshChanged=false;
}
RenderPolicy renderPolicy;
#ifdef FOX_GPU
std::unique_ptr<composition::Compositor> gpu;
bool gpuFailed=false;
HWND softwareLayer=nullptr,compositionLayer=nullptr;
void selectLayer(HWND active){
    if(pet==active)return;
    ShowWindow(pet,SW_HIDE);
    SetWindowTextW(pet,L"su-cursor Standby");
    pet=active;
    SetWindowTextW(pet,L"su-cursor");
}
struct Warmup {
    std::thread worker;
    std::unique_ptr<composition::Compositor> prepared;
    std::atomic<bool> ready{false};
    HRESULT status=S_OK;
    bool systemOnly=false;
    void launch(){
        if(worker.joinable()||gpu||gpuFailed||!opt.direct)return;
        ready.store(false);
        try {
            POINT cur{};UINT dx=96,dy=96;
            if(GetCursorPos(&cur))GetDpiForMonitor(MonitorFromPoint(cur,MONITOR_DEFAULTTONEAREST),MDT_EFFECTIVE_DPI,&dx,&dy);
            int side=std::max(24,MulDiv(opt.size,std::clamp(int(dx),72,384),96));
            worker=std::thread([this,side,coat=opt.outfit,tryLow=!systemOnly&&!opt.systemGpu,flip=tracking.hz==60](){
                HRESULT initialized=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
                try{
                    // The optional adapter must pass device, render target and
                    // initial presentation before the UI can adopt it.
                    if(tryLow){
                        if(auto low=composition::lowPowerAdapter()){
                            try{
                                auto probe=std::make_unique<composition::Compositor>();
                                probe->prepare(side,coat,low.Get(),flip);
                                prepared=std::move(probe);
                            }catch(HRESULT){ /* retry with the normal device below */ }
                        }
                    }
                    if(!prepared){
                        prepared=std::make_unique<composition::Compositor>();
                        prepared->prepare(side,coat);
                    }
                    status=S_OK;
                }catch(HRESULT e){status=e;}catch(...){status=E_OUTOFMEMORY;}
                if(SUCCEEDED(initialized))CoUninitialize();
                ready.store(true);
            });
        }catch(...){gpuFailed=true;recent::put(recent::GpuFailed);}
    }
    void take(){
        worker.join();ready.store(false);
        if(FAILED(status)){prepared.reset();throw status;}
        gpu=std::move(prepared);
        gpu->attach(compositionLayer);
    }
    void stop(){
        if(worker.joinable())worker.join();
        prepared.reset();ready.store(false);
    }
    ~Warmup(){stop();}
} warm;
std::vector<uint32_t> fxLayer;
void gpuPaint(int n){
    double u=cueTime;
    int adorn=effectKind(performance,life.cue,u);
    if(adorn){
        fxLayer.assign(n*n,0u);
        paintEffect(fxLayer.data(),n,performance,adorn,u);
    }
    // High refresh uses a single composition transaction for the new
    // pose and offset. Never switch transport in response to gait changes.
    gpu->draw(n,performance,opt.outfit,opt.alpha,adorn?fxLayer.data():nullptr,tracking.hz==60);
}
void releaseGPU(){
    if(!gpu)return;
    gpu.reset();
    selectLayer(softwareLayer);
}
#endif
// Cache only exact repeat phases of the settled pose. Never substitute a
// near-angle, low-resolution or scaled frame. Cap overhead at 8 MiB.
struct RestCache {
    int side=0,rate=0;
    int coat=-1;
    double yaw=0,sit=0,lie=0,sleep=0;
    std::vector<std::vector<uint32_t>> pixels;
    void clear(){pixels.clear();side=0;}

    void paint(int n,int fps){

        Pose sample;
        if(life.cue||transitions.settling||activeToy||motion.actingAtRest()||performance.visualScale!=1){paintScene(n);return;}
        int index=motion.restFrame(fps,sample);
        sample.pack=packs::current.data;sample.style=opt.activeStyle();sample.snowcap=opt.snowcap();
        if(side!=n || coat!=opt.outfit)clear();
        if(index<0){
            paintScene(n);
            return;
        }
        if(6u*fps*n*n*sizeof(uint32_t)>8u*1024*1024){
            renderFox(body.pixels,n,sample,opt.outfit);
            decorate(body.pixels,n,performance,0,0);
            return;
        }
        if(side!=n || rate!=fps || yaw!=sample.yaw || sit!=sample.sit || lie!=sample.lie || sleep!=sample.sleep){
            clear();
            side=n;rate=fps;coat=opt.outfit;yaw=sample.yaw;
            sit=sample.sit;lie=sample.lie;sleep=sample.sleep;
            pixels.resize(6*fps);
        }
        auto& frame=pixels[index];
        if(frame.empty()){
            frame.resize(n*n);
            renderFox(frame.data(),n,sample,coat);
        }
        std::copy(frame.begin(),frame.end(),body.pixels);
        // Cache the six-second base pose only. Sleeping particles follow
        // their own clock and must never get baked into the cached pixels.
        decorate(body.pixels,n,performance,0,0);
    }
} cache;
bool initialized=false, visible=false, wake=true;
int held=0,edge=0,scroll=0;
bool rephase=false;
double keyActivity=-1e9;
double keyed=-10, received=-1, last,deadline, checkAt=0, saveAt=0, lastSubmit=0;
HMONITOR screen;
MONITORINFO monitor{sizeof(monitor)};
int dpi=96;
bool fullscreen=false,cloaked=false;
HWND lastForeground;
FILE* metrics=nullptr;
double followingPx=0,stepPx=0;
int sampledX=0,sampledY=0;
// Diagnostic stamps only. Timestamp the actual wait return and message pump.
double returned=0,processed=0;
int origin=-1;
bool highResolution=false;

void raw(bool on){
    RAWINPUTDEVICE devs[2]={{1,2,0,nullptr},{1,6,0,nullptr}};
    for(auto& d:devs) {
        bool enable=on && (d.usUsage==2 || opt.typing || opt.autoToy || opt.special);
        d.dwFlags=enable?RIDEV_INPUTSINK:RIDEV_REMOVE;
        d.hwndTarget=enable?owner:nullptr;
        if(!RegisterRawInputDevices(&d,1,sizeof d)&&enable)recent::put(recent::InputFailed);
    }
}
// Typing suppression consumes device class only. Never obtain keyboard contents.
void input(LPARAM l){
    RAWINPUTHEADER header{};UINT len=sizeof header;
    auto h=(HRAWINPUT)l;
    if(GetRawInputData(h,RID_HEADER,&header,&len,sizeof header)!=sizeof header)return;
    double t=now();
    if(header.dwType==RIM_TYPEKEYBOARD){
        if(!panel || GetForegroundWindow()!=panel){
            keyActivity=t;
            if(opt.typing)keyed=t;
            if(visible&&(opt.typing||activeToy||life.cue))wake=true;
        }
        return;
    }
    if(header.dwType!=RIM_TYPEMOUSE)return;
    RAWINPUT r{};len=sizeof r;
    if(GetRawInputData(h,RID_INPUT,&r,&len,sizeof header)==UINT(-1))return;
    auto& m=r.data.mouse;
    int flags=m.usButtonFlags;
    for(int i=0;i<3;++i){
        if(flags&(1<<(i*2))) {held|=1<<i;edge|=1<<i;}
        if(flags&(2<<(i*2)))held&=~(1<<i);
    }
    if(flags&(RI_MOUSE_WHEEL|RI_MOUSE_HWHEEL))scroll+=short(m.usButtonData)>0?1:-1;
    if(m.lLastX||m.lLastY||flags){
        keyed=-10;
        if(received<0)received=t;
        if(visible&&!fullscreen&&!cloaked){
            bool moved=false;
            if(pacing.waitingStep && pacing.probeUntil>=t && (m.lLastX||m.lLastY)){
                POINT pt{};
                moved=GetCursorPos(&pt)&&(pt.x!=priorPoint.x||pt.y!=priorPoint.y);
            }
            double due=pacing.onset(t,last,deadline,moved);
            if(due<deadline){deadline=due;rephase=true;}
        }
        if(m.lLastX||m.lLastY)pacing.packet(t);
        else if(flags&(RI_MOUSE_LEFT_BUTTON_DOWN|RI_MOUSE_RIGHT_BUTTON_DOWN|RI_MOUSE_MIDDLE_BUTTON_DOWN))pacing.button(t);
        if(!fullscreen&&!cloaked&&deadline-t>.018)wake=true;
    }
}
bool coversScreen(){
    HWND h=GetForegroundWindow();
    if(!h||h==panel||h==GetShellWindow()||h==GetDesktopWindow()||IsIconic(h))return false;
    wchar_t c[64];GetClassNameW(h,c,64);
    if(!wcscmp(c,L"Progman")||!wcscmp(c,L"WorkerW")||!wcscmp(c,L"Shell_TrayWnd"))return false;
    RECT r{};
    if(FAILED(DwmGetWindowAttribute(h,DWMWA_EXTENDED_FRAME_BOUNDS,&r,sizeof r))&&!GetWindowRect(h,&r))return false;
    const RECT& a=monitor.rcMonitor;
    return r.left<=a.left && r.top<=a.top && r.right>=a.right && r.bottom>=a.bottom;
}
void hide(){
    nuzzleRequest=-1;playful.armed=cuddles.armed=false;
    if(visible){ShowWindow(pet,SW_HIDE);ShowWindow(point,SW_HIDE);}
    if(visible){toys.reset();ShowWindow(toyWin,SW_HIDE);life=Life{};transitions=Sequence{};sounds.stop();initialized=false;}
    visible=false;held=edge=scroll=0;received=-1;lastSubmit=0;pacing.reset();tracking.reset();renderPolicy.stop();
}
bool inactive(){return !opt.enabled||paused||locked||suspended;}
void reconfigure(bool changed=true){
    if(changed)effects.primeText(opt.clickWord());
    tracking.reset();
    if(changed){dirty=true;saveAt=now()+.26;}
    hotkey(opt.hot&&!parent);
    levels.enable(opt.respond&&!inactive());
    if(!opt.sound||inactive())sounds.stop();
    if(changed)cache.clear();
    raw(!inactive());
    if(inactive()||!opt.special)moments=Moments{};
    if(inactive()){hide();body.clear();ring.clear();cache.clear();initialized=false;}
#ifdef FOX_GPU
    if(!opt.direct){gpuFailed=true;releaseGPU();}
    if(!inactive())warm.launch();
    if(!opt.enabled){releaseGPU();warm.stop();}
#endif
    if(!opt.dot){ShowWindow(point,SW_HIDE);ring.clear();}
    if(!opt.typing)keyed=-10;
    wake=true; checkAt=0; refreshUI();
}
void locator(POINT cur){
    int radius=MulDiv(7,dpi,96);
    if(ring.n!=2*radius+1){
        if(!ring.fit(2*radius+1))return;
        for(int y=-radius;y<=radius;++y)for(int x=-radius;x<=radius;++x){
            double d=std::hypot(x,y)/radius;
            uint32_t color=d<.18?0xff173351:d<.32?0xffffffff:d<.65?0:d<.8?0xffef7198:d<.98?0xffffffff:0;
            ring.pixels[(radius+y)*ring.n+x+radius]=color;
        }
    }
    ring.show(point,cur.x,cur.y,100);
}
void record(double t,double start,int n,int flags,double built=0,double raster=0){
    if(!metrics)return;
    auto& p=motion.pose;
    fprintf(metrics,"%.5f,%d,%.3f,%.3f,%.3f,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%.2f,%d,%d,%d,%d,%.2f,%d,%.5f\n",
       t,n,lastSubmit?(t-lastSubmit)*1000:0,(t-start)*1000,received<0?-1:(t-received)*1000,dpi,opt.outfit,flags,p.yaw,p.walk,p.run,p.left,p.right,p.drag,p.wheel,p.brake,p.dizzy,p.sit,p.stretch,p.lie,p.sleep,p.blink,raster*1000,built?(t-built)*1000:0,int(renderPolicy.active),deadline?std::max(0.,start-deadline)*1000:0.,deadline?(returned-deadline)*1000:0.,(processed-returned)*1000,(start-processed)*1000,origin,int(highResolution),tracking.hz,int(tracking.fast),int(n&&freshPose),n?followingPx:0.,life.cue,int(activeToy),styles.current,toys.selected(),n?stepPx:0.,
#ifdef FOX_GPU
        int(n&&gpu&&pet==compositionLayer),
#else
        0,
#endif
        n?double(performance.visualScale):1.
    );
    lastSubmit=n?t:0;
}
double calendarCheck=0;
void checkCalendar(double t){
    if(t<calendarCheck)return;
    calendarCheck=t+1;
    auto previous=opt.occasionToday;
    int before=opt.outfit;
    opt.localDay();
    if(previous==opt.occasionToday&&before==opt.outfit)return;
    cache.clear();wake=true;
    if(!parent)updateIcon();
    refreshUI();
}
double frame(double t) {
    checkCalendar(t);
    POINT cur{};
    if(inactive()||!GetCursorPos(&cur)){
        hide();record(t,t,0,0);return 1;
    }
    // A monitor's physical bounds are stable between display changes.
    HMONITOR m=screen;
    const RECT& bounds=monitor.rcMonitor;
    if(!screen||t>=checkAt||cur.x<bounds.left||cur.x>=bounds.right||cur.y<bounds.top||cur.y>=bounds.bottom)
        m=MonitorFromPoint(cur,MONITOR_DEFAULTTONEAREST);
    if(m!=screen||t>=checkAt){
        const bool refresh=screen!=m||refreshChanged||checkAt==0;
        if(refresh){
            if(screen!=m||refreshChanged)refreshRate(m);
            screen=m;GetMonitorInfoW(screen,&monitor);
            UINT dx=96,dy=96;GetDpiForMonitor(screen,MDT_EFFECTIVE_DPI,&dx,&dy);
            dpi=std::clamp(int(dx),72,384);
        }
        fullscreen=opt.full&&coversScreen();
        HWND fg=GetForegroundWindow();
        if(visible && !fullscreen && fg!=lastForeground){
            constexpr UINT raise=SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE;
            SetWindowPos(pet,HWND_TOPMOST,0,0,0,0,raise);
            if(opt.dot)SetWindowPos(point,HWND_TOPMOST,0,0,0,0,raise);
        }
        lastForeground=fg;
        DWORD cloak=0; DwmGetWindowAttribute(pet,DWMWA_CLOAKED,&cloak,sizeof cloak);
        cloaked=(cloak&DWM_CLOAKED_SHELL)!=0;
        checkAt=t+.26;
    }
    if(fullscreen||cloaked||(opt.typing&&t-keyed<1.25)){
        hide();record(t,t,0,0);return .26;
    }
    // Menu and wait-cursor hints may trail a frame. Never defer monitor,
    // visibility or typing decisions. Catch up once even under sustained load.
    static double hintDue=0;
    if(t>=hintDue && (t-hintDue>.032 || (!edge && t-deadline<.002))){
        CURSORINFO cursor{sizeof(cursor)};
        static HCURSOR waitCursor=LoadCursorW(nullptr,IDC_WAIT),opening=LoadCursorW(nullptr,IDC_APPSTARTING);
        wasBusy=opt.wait&&GetCursorInfo(&cursor)&&(cursor.hCursor==waitCursor||cursor.hCursor==opening);
        GUITHREADINFO gt{sizeof(gt)};
        menuSmall=opt.shrink&&GetGUIThreadInfo(0,&gt)&&(gt.flags&(GUI_INMENUMODE|GUI_POPUPMENUMODE|GUI_SYSTEMMENUMODE));
        hintDue=t+.231;
    }
    double targetScale=menuSmall?.66:1.;
    shrinkFactor+=(targetScale-shrinkFactor)*(1-std::exp(-14*std::clamp(t-last,0.,.05)));
    if(std::abs(targetScale-shrinkFactor)<.001)shrinkFactor=targetScale;
    int n=std::max(24,int(std::round(MulDiv(opt.size,dpi,96)*shrinkFactor)));
    if(!initialized)priorPoint=cur;
    if(!initialized){runScale={};motion.reset(cur.x,cur.y,n);initialized=true;last=t;}
    // Reconcile missed releases after a desktop switch.
    int live=(GetAsyncKeyState(VK_LBUTTON)<0)|((GetAsyncKeyState(VK_RBUTTON)<0)<<1)|((GetAsyncKeyState(VK_MBUTTON)<0)<<2);
    edge|=live&~held;held=live;
    int logicalHeld=held;
    if(GetSystemMetrics(SM_SWAPBUTTON)){
        auto swap=[](int v){return (v&4)|((v&1)<<1)|((v&2)>>1);};
        logicalHeld=swap(held);edge=swap(edge);
    }
    double dt=std::clamp(t-last,.0002,.32);last=t;
    double nap=opt.naps?opt.nap:0;
    motion.step(dt,cur.x,cur.y,n,n*opt.distance/100.,opt.sensitivity/100.,nap,logicalHeld,edge,std::clamp(scroll,-3,3),opt.roll);
    performance=motion.pose;performance.pack=packs::current.data;performance.style=opt.activeStyle();performance.snowcap=opt.snowcap();
    double x=motion.x,y=motion.y,idle=std::min(motion.quiet(),t-keyActivity);
    bool moved=cur.x!=priorPoint.x||cur.y!=priorPoint.y||t-keyActivity<.1;
    int offered=toys.offered();
    // A due toy must not steal a cue (especially one anchored to the
    // pointer). A deliberately thrown ball and input cancellation still work.
    const bool reserved=life.cue||transitions.settling||nuzzleRequest>=0;
    const int idleToy=reserved&&!toys.playing()?0:opt.autoToy;
    activeToy=toys.tick(t,dt,n,monitor.rcWork,cur,logicalHeld,edge|(scroll?8:0),moved,idleToy,idle,nap,x,y,performance,opt.toySize);
    if(panel&&offered!=toys.offered())refreshUI();
    bool volume=opt.respond&&levels.changed();
    if(volume)volumeShown=levels.prior;
    bool playIdle=opt.special&&!activeToy&&(!nap||idle+3<nap*.75);
    // Don't immediately replay a due idle gesture when a manual cue ends.
    if(life.manual || nuzzleRequest>=0)life.next=std::max(life.next,idle+.65);
    const unsigned previousIdle=life.sequence;
    bool touching=life.cue==Sequence::Belly&&life.release<0&&
        belly.sample(dt,n,cur.x-nuzzleTarget.x,cur.y-nuzzleTarget.y,
                     cur.x-priorPoint.x,cur.y-priorPoint.y,
                     edge||scroll||logicalHeld||activeToy||t-keyActivity<.10);
    int hit=life.update(t,touching?0:cur.x-priorPoint.x,dpi/96.,logicalHeld,edge,scroll,wasBusy&&!activeToy,
                        volume,!touching&&motion.pose.dizzy>.01,opt.roll,playIdle,
                        touching?std::max(idle,.12):idle,opt.outfit==1);
    if(life.warning(t,opt.hiss&&!activeToy,moved,edge,logicalHeld,scroll))hit=Life::Hiss;
    if(life.sequence!=previousIdle && previousIdle%3==0 && hit!=Life::Hiss){
        Sequence::start(life,Sequence::One+(previousIdle/3)%2,opt.outfit,t,false);
        hit=0;
    }
    if(parent&&opt.special&&!activeToy&&!life.cue&&!logicalHeld&&!edge&&!scroll&&idle>.42){
        if(int event=moments.pop(t))Sequence::start(life,event,opt.outfit,t,false);
    }
    bool manualTouch=nuzzleRequest>=0&&t<=nuzzleRequest+.30&&!logicalHeld&&!scroll;
    if(manualTouch||t>nuzzleRequest+.30)nuzzleRequest=-1;
    bool blocked=manualTouch||activeToy||wasBusy||logicalHeld||edge||scroll||life.manual||
                 (life.cue&&life.cue!=Life::Purr);
    bool afterPlay=playful.consider(t,opt.nuzzle,hit==Life::Purr,life.cue==Life::Purr,blocked,idle);
    int closeCue=cuddles.consider(opt.cuddles,hit==Life::Purr,life.cue==Life::Purr,blocked||afterPlay,idle);
    if(manualTouch||afterPlay||closeCue){
        nuzzleTarget=cur;belly={};
        int k=manualTouch?requestedCue:afterPlay?int(Sequence::Nuzzle):closeCue;
        Sequence::start(life,k,opt.outfit,t,manualTouch);
        life.sign=NuzzlePlay::facing(cur.x,x,monitor.rcWork.left,monitor.rcWork.right,n);
        hit=0;
    }
    if(Sequence::atCursor(life.cue)&&life.release<0&&t-life.began>.09&&
       ((life.cue==Sequence::Belly?!touching:moved)||activeToy||logicalHeld||scroll))life.release=t;
    if(life.cue==Sequence::Belly)performance.petInput=belly.level;
    if(opt.sound&&hit!=Life::Hiss)sounds.play(hit,t,opt.gain);
    priorPoint=cur;cueTime=life.phase(t);
    transitions.apply(performance,life,t,opt.outfit);
    // Match the optional existing breath effect to jaw opening, even for
    // manual playback. No audio device is opened by the default action.
    if(life.cue==Life::Hiss && life.release<0 && !life.exhaled && performance.jaw>.42){
        life.exhaled=true;
        if(opt.sound)sounds.play(Life::Hiss,t,opt.gain);
    }
    performance.visualScale=runScale.step(dt,performance.walk*performance.run,opt.runScale&&!activeToy,shrinkFactor);
    bool moving=runScale.settling()||motion.active()||life.cue||transitions.settling||activeToy||shrinkFactor!=targetScale;
    int flags=edge|(scroll?8:0);edge=scroll=0;
    const bool acting=life.cue||transitions.settling||activeToy||motion.actingAtRest();
    // Pointer activity can end seconds before the gesture does. Keep the
    // same short-lived AC scheduling policy until the last animated pose.
    renderPolicy.update(t,moving||acting,acting||received>=0||held||flags||motion.pose.walk>.02,opt.eco);
    const RECT& work=monitor.rcWork;
    int cx=std::clamp((int)std::round(x),int(work.left)+n/2,std::max(int(work.left)+n/2,int(work.right)-(n+1)/2));
    int cy=std::clamp((int)std::round(y),int(work.top)+n/2,std::max(int(work.top)+n/2,int(work.bottom)-(n+1)/2));
    if(performance.contact>0){
        POINT tip=mouthOffset(performance,n);
        cx=NuzzlePlay::center(cx,nuzzleTarget.x,tip.x,performance.contact,work.left+n/5,work.right-n/5);
        cy=NuzzlePlay::center(cy,nuzzleTarget.y,tip.y,performance.contact,work.top+n/3,work.bottom-n/3);
    }
    double built=0,raster=0;
    if(metrics){
        followingPx=std::hypot(double(cur.x-cx),double(cur.y-cy));
        stepPx=lastSubmit?std::hypot(double(cx-sampledX),double(cy-sampledY)):0;
        sampledX=cx;sampledY=cy;
    }
    int rate=motion.pose.sleep>.96?4:(opt.eco?8:12);
    const double normal=pacing.interval(t,moving||acting,rate);
    // A cue changes the mesh even when the desktop origin never moves.
    // Keep the original 60 Hz software/eco path. Warm-up can still finish
    // while the first head tilt is in progress.
    bool highRate=false;
#ifdef FOX_GPU
    highRate=acting && gpu && !opt.eco;
#endif
    double step=tracking.tick(t,motion.speedPixels(),normal,motion.active()&&!opt.eco,highRate);
    toys.show(toyWin,opt.alpha);
    freshPose=true;
#ifdef FOX_GPU
    if(!gpuFailed && (gpu || (warm.ready.load() && !moving && motion.quiet()>.32 && !life.cue && !activeToy))){
        try{
            double begin=metrics?now():0;
            if(!gpu){
                warm.take();
                recent::put(recent::GpuReady);
                tracking.reset();
                cache.clear();body.clear();
            }
            const bool alternate=tracking.canReuse(visible,gpu->size==n,flags);
            freshPose=!alternate||tracking.prepared;
            tracking.prepared=!freshPose;
            if(freshPose)gpuPaint(n);
            if(metrics){built=now();raster=freshPose?built-begin:0;}
            gpu->present(cx,cy,work,freshPose);
            selectLayer(compositionLayer);
            visible=true;
            if(opt.dot)locator(cur);
        }catch(HRESULT error){
            if(metrics)OutputDebugStringW(L"Fox GPU unavailable, using software.\n");
            (void)error;
            const bool retryDefault=gpu&&gpu->hybrid&&!warm.systemOnly;
            recent::put(retryDefault?recent::GpuFallback:recent::GpuFailed);
            releaseGPU();gpuFailed=!retryDefault;tracking.reset();
            if(retryDefault){warm.systemOnly=true;warm.launch();}
        }
    }
    if(!gpu)
#endif
    {
        const bool reuse=tracking.canReuse(visible,body.n==n,flags);
        if(body.fit(n)){
            const bool paintAfter=reuse&&!tracking.prepared;
            if(reuse){
                freshPose=tracking.prepared;
                raster=tracking.paintCost;
            }else{
                double begin=metrics?now():0;
                cache.paint(n,rate);
                if(metrics)raster=now()-begin;
            }
            tracking.prepared=false;
            tracking.paintCost=0;
            if(metrics)built=now();
            // Always present a single sprite-sized layer. Never shift a second origin under it.
            visible=body.show(pet,cx,cy,opt.alpha);
            if(opt.dot)locator(cur);
            record(now(),t,visible?n:0,flags,built,raster);
            received=-1;
            if(paintAfter&&visible){
                double begin=metrics?now():0;
                cache.paint(n,rate);
                if(metrics)tracking.paintCost=now()-begin;
                tracking.prepared=true;
            }
            return step;
        }
        hide();
    }
    record(now(),t,visible?n:0,flags,built,raster);received=-1;
    return step;
}


HICON icon;
NOTIFYICONDATAW tray{};
UINT taskbar;
void refreshTray(bool add){
    if(parent)return;
    tray.cbSize=sizeof tray;tray.hWnd=owner;tray.uID=1;
    tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
    tray.uCallbackMessage=trayEvent;tray.hIcon=icon;
    wstring tip=wstring(L"su-cursor · ")+tr(L"随行小狐狸")+L" ("+(packs::current.data?packs::current.name:wstring(tr(outfits[opt.outfit])))+L") · "+tr(!opt.enabled?L"已关闭":paused?L"继续跟随":L"设置");
    wcsncpy_s(tray.szTip,tip.c_str(),_TRUNCATE);
    Shell_NotifyIconW(add?NIM_ADD:NIM_MODIFY,&tray);
}
// All built-in locale selectors change the same preference. No need to
// restart raw input, discard poses, or touch the graphics backend.
void chooseLanguage(int id){
    if(!((id>=0&&id<=5)||id==Korean))return;
    opt.language=id;
    initLanguage();
    dirty=true;saveAt=now()+.15;wake=true;
    refreshTray();refreshUI();
}
constexpr int trayLanguageBase=930;
[[maybe_unused]] HMENU localeMenu(){
    HMENU items=CreatePopupMenu();
    if(!items)return nullptr;
    for(auto id:localeOrder){
        if(id==5)AppendMenuW(items,MF_SEPARATOR,0,nullptr);
        wstring label=id==5?wstring(L"Auto   ·   ")+languages[systemLocale(GetUserDefaultUILanguage())]:languages[id];
        AppendMenuW(items,MF_STRING|(opt.language==id?MF_CHECKED:0),trayLanguageBase+id,label.c_str());
    }
    return items;
}
void announcePause(){
    if(parent){
        DWORD count;
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),paused?"paused\n":"resumed\n",paused?7:8,&count,nullptr);
    }
}
void act(int id){
    // A native menu can be kept open across midnight. Revalidate on use.
    if(id==Skin||(id>=FirstOutfit&&id<=LastOutfit)){
        calendarCheck=0;checkCalendar(now());
    }
    if(Sequence::atCursor(id-200)){
        if(inactive())return;
        if(toys.playing())toys.launch(0,now());
        requestedCue=id-200;nuzzleRequest=now();wake=true;return;
    }
    nuzzleRequest=-1;
    if(id>=200+Sequence::Birthday&&id<=200+Sequence::Festival){
        if(parent&&opt.special&&!inactive()){moments.queue(id-200,now());wake=true;}
        return;
    }
    if(id==200+Sequence::One||id==200+Sequence::Two){
        if(toys.playing())toys.launch(0,now());
        Sequence::start(life,id-200,opt.outfit,now(),true);wake=true;return;
    }
    if(id>200&&id<200+Life::Last){
        if(toys.playing())toys.launch(0,now());
        life.play(id-200,now(),true);if(opt.sound&&id-200!=Life::Hiss)sounds.play(id-200,now(),opt.gain);wake=true;return;
    }
    if(id>=300&&id<=305){
        if(id!=300&&inactive())return;
        toys.launch(id-300,now());life=Life{};wake=true;refreshUI();return;
    }
    if(id>=400&&id<400+styles.count){opt.match=0;styles.current=id-400;styles.changed=true;reconfigure();refreshTray();return;}
    switch(id){
    case 121:opt.cuddles^=1;cuddles.armed=false;reconfigure();refreshUI();return;
    case 120:opt.nuzzle^=1;playful.armed=false;reconfigure();refreshUI();return;
    case 111:opt.hiss^=1;reconfigure();refreshUI();return;
    case 110:opt.sound^=1;reconfigure();return;
    case packs::openLibrary:packs::show();return;
    case packs::openUpdate:packs::updater();return;
    case packs::openHelp:packs::help();return;
    case Settings:showSettings();return;
    case Quit:running=false;PostQuitMessage(0);return;
    case Pause:case Resume:paused=id==Pause;announcePause();break;
    case Toggle:opt.enabled^=1; paused=false;break;
    case Skin:opt.selectOutfit(opt.nextOutfit());break;
    case FirstOutfit:case FirstOutfit+1:case FirstOutfit+2:case FirstOutfit+3:case FirstOutfit+4:case FirstOutfit+5:case FirstOutfit+6:case LastOutfit:
        if(!opt.selectOutfit(id-FirstOutfit))return;
        id=Skin;break;
    default:return;
    }
    if(id==Skin&&packs::current.data&&!packs::select({}))MessageBeep(MB_ICONWARNING);
    reconfigure(id==Skin||id==Toggle);refreshTray();
}
namespace ui { namespace tailor { const wchar_t* label(int); } }
// Native menus and file/color pickers run nested message loops. Keep tracking
// active in those loops, without installing a permanent polling timer.
struct ModalTracking {
    inline static int depth=0;
    ModalTracking(){if(++depth==1)SetTimer(owner,92,USER_TIMER_MINIMUM,nullptr);}
    ~ModalTracking(){if(--depth==0){KillTimer(owner,92);wake=true;checkAt=0;}}
};
#include "menu-swatches.hpp"
namespace trayMenu { void show(); }
namespace packs { void report(WPARAM,LPARAM); }
void menu(){trayMenu::show();}
LRESULT CALLBACK events(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_TIMER:if(wp==92&&ModalTracking::depth&&running){
        double t=now();
        if(wake||t>=deadline-.002){deadline=t+frame(t);wake=false;}
        return 0;
    }break;
    case WM_HOTKEY:if(wp==119&&hasKey){keyed=-10;act(Toggle);}return 0;
    case WM_INPUT:input(lp);break;
    case WM_TIMECHANGE:calendarCheck=0;wake=true;return 0;
    case WM_WTSSESSION_CHANGE:
        calendarCheck=0;
        if(wp==WTS_SESSION_LOCK||wp==WTS_SESSION_UNLOCK){locked=wp==WTS_SESSION_LOCK;reconfigure(false);}return 0;
    case WM_POWERBROADCAST:
        calendarCheck=0;
        if(wp==PBT_APMPOWERSTATUSCHANGE || wp==PBT_APMRESUMEAUTOMATIC || wp==PBT_APMRESUMESUSPEND)renderPolicy.supply();
        if(wp==PBT_APMSUSPEND||wp==PBT_APMRESUMEAUTOMATIC||wp==PBT_APMRESUMESUSPEND){
            suspended=wp==PBT_APMSUSPEND;reconfigure(false);
        }
        return TRUE;
    case WM_SETTINGCHANGE:
        calendarCheck=0;
        if(opt.language==5&&languageId!=systemLocale(GetUserDefaultUILanguage())){
            initLanguage();refreshTray();refreshUI();
        }
        [[fallthrough]];
    case WM_DISPLAYCHANGE:refreshChanged=true;checkAt=0;wake=true;break;
    case WM_APP+94:if(profileWriter.done.load())profileWriter.collect();return 0;
    case WM_APP+95:packs::report(wp,lp);return 0;
    case WM_ENDSESSION:if(wp)profileWriter.drain();break;
    case WM_CLOSE:act(Quit);return 0;
    case command:act((int)wp);return 0;
    case trayEvent:
        if(lp==NIN_BALLOONUSERCLICK&&!parent)act(packs::openUpdate);
        if(lp==WM_RBUTTONUP)menu();
        if(lp==WM_LBUTTONUP)showSettings();
        if(lp==WM_MBUTTONUP)act(paused?Resume:Pause);
        return 0;
    default:if(taskbar&&msg==taskbar)refreshTray(true);
    }
    return DefWindowProcW(win,msg,wp,lp);
}
LRESULT CALLBACK transparent(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NCHITTEST)return HTTRANSPARENT;
#ifdef FOX_GPU
    // Only the diagnostic process asks about the rendered sub-rectangle.
    if(msg==WM_APP+93 && win==pet && metrics && wp==3)return !gpuFailed&&opt.direct&&!gpu;
    if(msg==WM_APP+93 && win==pet && metrics && gpu){
        if(wp==0)return gpu->size;
        if(wp==1)return gpu->lastX;
        if(wp==2)return gpu->lastY;
        if(wp==4)return gpu->adapter.VendorId;
        if(wp==5)return gpu->chain?2:gpu->hybrid?1:0;
    }
#endif
    if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(msg==WM_DPICHANGED){checkAt=0;wake=true;return 0;}
    return DefWindowProcW(win,msg,wp,lp);
}
HWND make(const wchar_t* cls,const wchar_t* title,WNDPROC proc,DWORD ex,DWORD style){
    WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=cls;
    c.hIcon=icon;c.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    RegisterClassW(&c);
    return CreateWindowExW(ex,cls,title,style,0,0,0,0,nullptr,nullptr,c.hInstance,nullptr);
}
#include "panel.hpp"
#include "tray-menu.hpp"
#include "pack-window.hpp"
#include "update-launch.hpp"

DWORD WINAPI commands(void*){
    char buf[64],c;DWORD count;unsigned len=0;
    while(ReadFile(GetStdHandle(STD_INPUT_HANDLE),&c,1,&count,nullptr)&&count){
        if(c=='\r')continue;
        if(c=='\n'){
            buf[len]=0;len=0;
            int id=!strcmp(buf,"settings")?Settings:!strcmp(buf,"pause")?Pause:
                !strcmp(buf,"resume")?Resume:!strcmp(buf,"quit")?Quit:
                !strcmp(buf,"birthday")?200+Sequence::Birthday:
                !strcmp(buf,"anniversary")?200+Sequence::Anniversary:
                !strcmp(buf,"festival")?200+Sequence::Festival:0;
            if(id)PostMessageW(owner,command,id,0);
            if(id==Quit)return 0;
        }else if(len+1<sizeof buf)buf[len++]=c;
    }
    PostMessageW(owner,command,Quit,0);
    return 0;
}
HICON smallFox(){
    Surface s;if(!s.fit(64))return nullptr;Pose p;p.pack=packs::current.data;p.style=opt.activeStyle();p.snowcap=opt.snowcap();if(opt.light)p.style.rgb[FoxStyle::Edge]=0x285c58;renderFox(s.pixels,64,p,opt.outfit);
    ICONINFO info{};info.fIcon=TRUE;info.hbmColor=s.bmp;info.hbmMask=CreateBitmap(64,64,1,1,nullptr);
    HICON h=CreateIconIndirect(&info);DeleteObject(info.hbmMask);return h;
}
void updateIcon(){
    static int lastCoat=-1,lastSlot=-1,lastLight=-1,lastHat=-1;
    static FoxStyle previous;
    static wstring lastPack;
    auto style=opt.activeStyle();
    if(lastPack==packs::current.file&&lastHat==opt.snowcap()&&lastSlot==styles.current&&lastCoat==opt.outfit&&lastLight==opt.light&&memcmp(&previous,&style,sizeof(style))==0)return;
    lastPack=packs::current.file;lastHat=opt.snowcap();lastSlot=styles.current;lastCoat=opt.outfit;lastLight=opt.light;previous=style;
    HICON next=smallFox();
    if(next){
        HICON old=icon;icon=next;
        for(HWND target:{owner,pet,panel})
            if(target)SetClassLongPtrW(target,GCLP_HICON,reinterpret_cast<LONG_PTR>(next));
        refreshTray();if(old)DestroyIcon(old);
    }
}
int start(int argc,wchar_t** argv){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);
    ini=wstring(path).substr(0,wstring(path).find_last_of(L'\\')+1)+L"su-cursor.ini";
    if(GetFileAttributesW(ini.c_str())==INVALID_FILE_ATTRIBUTES){
        auto legacy=ini.substr(0,ini.find_last_of(L'\\')+1)+L"FoxCursor.ini";
        if(GetFileAttributesW(legacy.c_str())!=INVALID_FILE_ATTRIBUTES)ini=legacy;
    }
    bool settings=false;
    wstring log,updateEvent;
    for(int i=1;i<argc;++i){
        wstring a=argv[i];
        if(a==L"--parent"&&i+1<argc){
            parent=OpenProcess(SYNCHRONIZE,FALSE,wcstoul(argv[++i],nullptr,10));
            if(!parent)return 2;
        }else if(a==L"--config"&&i+1<argc)ini=argv[++i];
        else if(a==L"--settings")settings=true;
        else if(a==L"--update-ready"&&i+1<argc)updateEvent=argv[++i];
        else if(a==L"--metrics"&&i+1<argc)log=argv[++i];
        else return 3;
    }
    wchar_t configPath[32768]{};
    DWORD configLength=GetFullPathNameW(ini.c_str(),32768,configPath,nullptr);
    if(!configLength||configLength>=32768)return 3;
    ini=configPath;
    chooseProfileSection();
    wstring key=L"SuCursorHost-"+std::to_wstring(std::hash<wstring>{}(ini));
    HANDLE unique=CreateMutexW(nullptr,FALSE,(L"Local\\"+key).c_str());
    if(!unique)return 4;
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        HWND prev=FindWindowW(key.c_str(),nullptr);
        if(prev)PostMessageW(prev,command,Settings,0);
        return 5;
    }
    recent::path=ini+L".recent";
    recent::put(parent?recent::Linked:recent::Started);
    if(!log.empty()){
        int fd=_wopen(log.c_str(),_O_CREAT|_O_EXCL|_O_WRONLY|_O_BINARY,_S_IREAD|_S_IWRITE);
        if(fd>=0)metrics=_fdopen(fd,"wb");
        if(metrics)setvbuf(metrics,nullptr,_IOFBF,256*1024);
        if(metrics)fprintf(metrics,"time,side,interval_ms,work_ms,input_ms,dpi,winter,events,yaw,walk,run,left,right,drag,wheel,brake,dizzy,sit,stretch,lie,sleep,blink,draw_ms,present_ms,high_qos,late_ms,wait_late_ms,pump_ms,other_ms,origin,hi_timer,refresh,fast,fresh_pose,following_px,cue,toy,style,object,step_px,gpu,run_scale\n");
    }
    opt.sync(false);initLanguage();packs::restore();icon=smallFox();
#ifdef FOX_GPU
    gpuFailed=!opt.direct;
#endif
    effects.primeText(opt.clickWord());
    if(!opt.stamp.empty()&&!(artReady=effects.load(opt.stamp.c_str())))recent::put(recent::StampFailed);
    owner=make(key.c_str(),name,events,WS_EX_TOOLWINDOW,WS_POPUP);
    DWORD ex=WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TOPMOST;
    pet=make(L"SuCursorLayer",L"su-cursor",transparent,ex,WS_POPUP);
#ifdef FOX_GPU
    softwareLayer=pet;
    // Never switch a populated ULW bitmap to constant-alpha composition.
    // It would leave an opaque redirected background on some drivers.
    compositionLayer=make(L"SuCursorLayer",L"su-cursor Standby",transparent,ex,WS_POPUP);
    if(!compositionLayer)gpuFailed=true;
#endif
    point=make(L"SuCursorLayer",L"su-cursor Locator",transparent,ex,WS_POPUP);
    toyWin=make(L"SuCursorLayer",L"su-cursor Toy",transparent,ex,WS_POPUP);
    if(!owner||!pet||!point||!toyWin){recent::put(recent::WindowFailed);return 6;}
    WTSRegisterSessionNotification(owner,NOTIFY_FOR_THIS_SESSION);
    taskbar=RegisterWindowMessageW(L"TaskbarCreated");refreshTray(true);
    timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
    highResolution=timer!=nullptr;
    if(!timer)timer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
    if(!timer){recent::put(recent::TimerFailed);return 7;}
    reconfigure(false);
    if(opt.hot&&!hasKey&&!parent)recent::put(recent::HotkeyBusy);
    recent::put(recent::Ready);
    HANDLE reader=nullptr;
    if(parent){
        reader=CreateThread(nullptr,0,commands,nullptr,0,nullptr);
        if(!reader)return 8;
        DWORD count;WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),"ready\n",6,&count,nullptr);
    }
    // Only a fresh universal download requests the panel on its first run.
    // Embedded and existing profiles keep their original start behaviour.
    const bool welcome=!parent&&GetPrivateProfileIntW(profileSection,L"showWelcome",0,ini.c_str())==1;
    if(settings||welcome)showSettings();
    if(welcome&&panel&&!WritePrivateProfileStringW(profileSection,L"showWelcome",nullptr,ini.c_str())){
        opt.failed=true;refreshUI();
    }
    if(!updateEvent.empty()&&updateEvent.rfind(L"Local\\SUCursorReady-",0)==0&&owner&&pet&&timer){
        recent::put(recent::UpdateReady);
        HANDLE signal=OpenEventW(EVENT_MODIFY_STATE,FALSE,updateEvent.c_str());
        if(signal){SetEvent(signal);CloseHandle(signal);}
    }
    if(!parent&&updateEvent.empty()&&!metrics)packs::checkReminder();
    HANDLE handles[]={timer,parent};
    double armed=0,period=0,flushAt=now()+2;
    while(running){
        if(metrics)returned=now();
        MSG msg;
        for(int i=0;i<128&&PeekMessageW(&msg,nullptr,0,0,PM_REMOVE);++i){
            if(msg.message==WM_QUIT){running=false;break;}
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        if(metrics)processed=now();
        if(!running||(parent&&WaitForSingleObject(parent,0)==WAIT_OBJECT_0))break;
        double t=now();
        if(wake||t>=deadline-.00012){
            double interval=frame(t);
            deadline=pacing.next(t,now(),interval,wake||rephase||interval!=period);
            rephase=false;
            period=interval;wake=false;
            if(metrics&&t>flushAt&&deadline-now()>.003){fflush(metrics);flushAt=t+2;}
        }
        if(dirty&&t>=saveAt&&deadline-now()>.002)profileWriter.submit();
        if(deadline!=armed){
            LARGE_INTEGER due;due.QuadPart=-std::max(1LL,(long long)((deadline-now())*1e7));
            if(!SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE)){recent::put(recent::TimerFailed);break;}
            armed=deadline;
        }
        DWORD rc=MsgWaitForMultipleObjectsEx(parent?2:1,handles,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        origin=(rc==WAIT_OBJECT_0);
        if(rc==WAIT_OBJECT_0)armed=0;
        if(rc==WAIT_FAILED){recent::put(recent::WaitFailed);break;}
    }
    hotkey(false);levels.enable(false);sounds.stop();raw(false);
    packs::closeHelpers();
    renderPolicy.stop();
    profileWriter.drain();
    if(reader){CancelSynchronousIo(reader);WaitForSingleObject(reader,250);CloseHandle(reader);}
    dirty=false;
    if(!parent)Shell_NotifyIconW(NIM_DELETE,&tray);
    else CloseHandle(parent);
    WTSUnRegisterSessionNotification(owner);
    if(packs::window)DestroyWindow(packs::window);
    if(panel)DestroyWindow(panel);
#ifdef FOX_GPU
    releaseGPU();warm.stop();
    if(compositionLayer)DestroyWindow(compositionLayer);
#endif
    effects.load(L"");DestroyWindow(toyWin);DestroyWindow(point);DestroyWindow(pet);DestroyWindow(owner);
    DestroyIcon(icon);CloseHandle(timer);recent::put(recent::Stopped);CloseHandle(unique);
    if(metrics)fclose(metrics);
    return 0;
}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
    int argc;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    Gdiplus::GdiplusStartupInput gd;ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&gd,nullptr)!=Gdiplus::Ok)return 9;
    int rc=start(argc,argv);LocalFree(argv);Gdiplus::GdiplusShutdown(token);return rc;
}
