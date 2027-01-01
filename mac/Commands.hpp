#pragma once
void startAction(int k,bool demo){
    if(k<0||k>=Sequence::Limit)return;
    stage.play(k,seconds());
    if(!demo&&k>0){
        player.enabled=1;paused=false;player.gesture(k);
    }
}
void chooseLook(int slot){
    calendar();
    if(!player.wardrobe.selectOutfit(slot))return;
    stage.stop();player.requested=0;setPack(-1);librarySelection=-2;
}
void handlePanel(WKScriptMessage* message){
    if(!web||[message webView]!=web||![[message frameInfo] isMainFrame])return;
    NSArray* args=[message body];
    if(![args isKindOfClass:[NSArray class]]||[args count]!=4)return;
    for(int i=0;i<4;i++)if(![[args objectAtIndex:i] isKindOfClass:[NSString class]])return;
    auto name=text([args objectAtIndex:0]),key=text([args objectAtIndex:1]);
    int a=[[args objectAtIndex:1] intValue],b=[[args objectAtIndex:2] intValue];
    NSString* detail=[args objectAtIndex:3];
    if(name=="layout"){
        int width=[detail intValue];
        if(width>=64&&width<=512&&a>=0&&a<300&&b>=0&&b<400){previewX=a;previewY=b;previewSide=width;}
        return;
    }
    if(name=="ready"||name=="sync"){
        if(!pageReady)record(Event::SettingsReady);
        pageReady=true;publishState();return;
    }
    if(selfTest||dialog)return;
    auto& book=player.looks.book;
    bool ok=true,save=true;
    if(name=="close"){[settingsWindow close];return;}
    if(name=="exportLog"){
        std::string report="su-cursor "+text(version())+" / macOS";
#if defined(__aarch64__)
        report+=" arm64";
#else
        report+=" x86_64";
#endif
        report+="\nUTC  event\n"+recent.format(true);
        if(!saveFile(@"su-cursor-macOS.txt",report)){
            record(Event::SaveFailed);alert(helpTitle(),tr(L"配置保存失败，请检查写入权限"));
        }
        return;
    }
    if(name=="copyMail"){
        NSPasteboard* board=[NSPasteboard generalPasteboard];
        [board clearContents];
        if([board setString:@"1598184627@qq.com" forType:NSPasteboardTypeString])
            callWeb(@"notify",@[label("邮箱已复制","Email copied","メールアドレスをコピーしました","Adresse copiée","Correo copiado","이메일 복사 완료")]);
        else alert(helpTitle(),@"1598184627@qq.com");
        return;
    }
    if(name=="mail"){openContact(@"mailto:1598184627@qq.com");return;}
    if(name=="xProfile"){openContact(@"https://x.com/xsxsslbs");return;}
    if(name=="bilibili"){openContact(@"https://search.bilibili.com/upuser?keyword=%E6%96%B0%E6%89%8B%E6%98%9F");return;}
    if(name=="issues"){openContact(@"https://github.com/sslbs09/su-cursor/issues");return;}
    if(name=="modelGuide"){openContact(@"https://github.com/sslbs09/su-cursor/blob/main/docs/ModelPacks.md");return;}
    if(name=="set"){
        if(key=="Reminders"){
            if(!parentPID){
                reminders=b==1;
                [[NSUserDefaults standardUserDefaults] setInteger:int(reminders) forKey:@"UpdateReminders"];
            }
            publishState();return;
        }
        if(parentPID&&(key=="Login"||key=="Hotkey"||key=="Enabled"))return;
        if(key=="Login"){loginStatus(true);publishState();return;}
        if(!player.set(key,b))return;
        if(key=="MenuLanguage"){
            [customLabels release];customLabels=nil;
            [[NSUserDefaults standardUserDefaults] removeObjectForKey:@"Translations"];
        }
        if(key=="Hotkey"&&!shortcut()){record(Event::ShortcutUnavailable);player.hotkey=0;alert(@"su-cursor",tr(L"快捷键已占用"));}
        if(key=="Enabled"){paused=false;player.reset=true;}
    }else if(name=="outfit")chooseLook(a);
    else if(name=="turn"){stage.spin=false;stage.runway=-1;stage.angle=std::remainder(stage.angle+std::clamp(a,-3200,3200)*.001,Life::tau);nextPreview=0;return;}
    else if(name=="spin"){stage.runway=-1;stage.spin=!stage.spin;save=false;}
    else if(name=="stopStage"){stage.stop();save=false;}
    else if(name=="rig"){stage.rig=!stage.rig;save=false;}
    else if(name=="runway"){
        librarySelection=-2;
        if(stage.runway>=0)stage.stop();
        else stage.tour(player.wardrobe.outfit,seconds());
        save=false;
    }else if(name=="signature"&&player.wardrobe.allowed(a)&&(b==0||b==1)){
        if(stage.runway>=0){stage.tour(a,seconds());stage.variant=b;save=false;}
        else{chooseLook(a);startAction(Sequence::One+b,false);}
    }else if(name=="act"||name=="demo"){
        bool demo=name=="demo"||(a>=Sequence::Birthday&&a<=Sequence::Festival);
        startAction(a,demo);save=!demo;
    }else if(name=="toy"&&a>=0&&a<=5){
        stage.playToy(a,seconds());player.toss(a);if(a){player.enabled=1;paused=false;}
    }else if(name=="pause"){
        pauseApp();
        if(parentPID){std::puts(paused?"paused":"resumed");std::fflush(stdout);}
    }
    else if(name=="quit"){[[NSApplication sharedApplication] terminate:nil];return;}
    else if(name=="update"){checkRelease();return;}
    else if(name=="reset"){
        Settings def;
        for(std::string k:{"Size","Distance","Sensitivity","Opacity","Sleep","Ring","RunScale","Typing","Fullscreen","Eco"})
            def.each([&](const char* field,int& v,int,int){if(field==k)player.set(k,v);});
    }else if(name=="models"||name=="leaveLibrary"){
        stage.stop();librarySelection=name=="models"?selected:-2;save=false;
    }else if(name=="preview"&&a>=-1&&a<Shelf::count&&(a<0||library->items[a])){
        librarySelection=a;stage.stop();save=false;
    }else if(name=="use"&&librarySelection>=-1){
        setPack(librarySelection);stage.stop();
    }else if(name=="remove"&&librarySelection>=0&&librarySelection<Shelf::count&&library->ready()){
        int i=librarySelection;
        auto path=library->path(i);
        auto url=[NSURL fileURLWithPath:string(path.c_str())];
        if(library->items[i]&&[[NSFileManager defaultManager] trashItemAtURL:url resultingItemURL:nullptr error:nullptr]){
            if(i==selected)setPack(-1);
            library->items[i].reset();librarySelection=selected;stage.stop();record(Event::ModelRemoved);
        }else ok=false;
    }else if(name=="folder"){
        if(!library->ready()&&!library->root.empty())mkdir(library->root.c_str(),0700);
        if(library->ready())[[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:string(library->root.c_str())]];
        return;
    }else if(name=="importModel"){
        int item=importModel(false);
        if(item>=0){librarySelection=item;stage.stop();}
        save=false;
    }else if(name=="importColor"||name=="importStyle"||name=="sticker"||name=="importLang"){
        ok=importData(name);
    }else if(name=="exportColor"){ok=saveFile(@"Su.sucolor",currentCoat().encode());save=false;}
    else if(name=="exportStyle"){
        auto card=book.cards[book.current];
        if(card.title.empty())card.title=L"Su "+std::to_wstring(book.current+1);
        ok=saveFile(@"Su.sulook",StyleBook::encode(card));save=false;
    }else if(name=="exportLang"){
        if([detail length]>131072)return;
        ok=saveFile(@"su-cursor.lang.txt",text(detail));save=false;
    }else if(name=="style"&&a>=0&&a<book.count)book.current=a;
    else if(name=="copy")ok=book.duplicate();
    else if(name=="delete")book.erase();
    else if(name=="random"){
        ok=book.edit();
        if(ok){
            auto& s=book.cards[book.current].look;s.pattern=arc4random_uniform(6);s.decoration=arc4random_uniform(4);
            for(int i=0;i<8;i++)s.value[i]=FoxStyle::low[i]+arc4random_uniform(FoxStyle::high[i]-FoxStyle::low[i]+1);
            for(int i:{1,3,6})s.rgb[i]=arc4random_uniform(0xffffff);
        }
    }else if(name=="v"){
        ok=player.looks.edit(a,b);
        if(ok&&(a==0||a==2))player.match=0;
    }else if(name=="accent"&&a>=0&&a<=0xffffff){
        ok=book.edit();if(ok)book.cards[book.current].accent=a;
    }else if(name=="phrase"||name=="rename"){
        auto raw=utf16(detail);ok=(![detail length]||!raw.empty())&&(name!="rename"||!raw.empty())&&book.edit();
        if(ok)(name=="phrase"?book.cards[book.current].phrase:book.cards[book.current].title)=raw;
    }else if(name=="defaultFeedback"&&book.current>=6){
        book.cards[book.current].accent=FoxStyle::Automatic;book.cards[book.current].phrase.clear();book.changed=true;
    }else if(name=="word")word=utf16(detail);
    else if(name=="clear"){
        word.clear();updateFeedback(nil,true);
        [[NSUserDefaults standardUserDefaults] removeObjectForKey:@"Sticker"];
    }else if(name=="coatPreset"&&a>=0&&a<12)preset(a);
    else if(name=="clearFur"){
        player.looks.coats[player.colorMode==1?8:player.wardrobe.outfit]={};player.match=1;
    }else if(name=="fur"&&a>=0&&a<4&&b>=0&&b<=0xffffff){
        auto c=currentCoat();
        uint32_t* values[]={&c.fur,&c.ear,&c.shadow,&c.highlight};*values[a]=b;applyPaint(c);
    }else return;
    if(!ok){
        if(name=="remove"||name.rfind("export",0)==0||name.rfind("import",0)==0||name=="sticker")record(Event::FileFailed);
        alert(@"su-cursor",book.count>=StyleBook::capacity?label("造型已满","No free slots","空きなし","Complet","Completo","가득 참"):tr(L"文件不可用"));
    }
    if(save){updateFeedback(nil,false);stateChanged();}
    else{++previewGeneration;nextPreview=0;publishState();}
}
