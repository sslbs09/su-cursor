#pragma once
// Panel state is derived from the live player. The preview never owns a second
// preference file. Its rasterizer exists only while the window is open.
NSWindow* settingsWindow=nil;
WKWebView* web=nil;
SuOverlayView* previewImage=nil;
SuOverlayView* previewToy=nil;
std::unique_ptr<Renderer> previewRenderer;
Frame previewFrame;
Stage stage;
double previewX=34,previewY=117,previewSide=350,nextPreview=0;
unsigned previewGeneration=0;
bool pageReady=false;
int librarySelection=-2;
std::string text(NSString* s){const char* p=[s UTF8String];return p?p:"";}
double seconds(){return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();}
id encodeJSON(id object){
    NSData* data=[NSJSONSerialization dataWithJSONObject:object options:0 error:nullptr];
    return data?[[[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding] autorelease]:nil;
}
void callWeb(NSString* function,id object){
    if(!pageReady||!web)return;
    NSString* data=encodeJSON(object);if(!data)return;
    NSString* script=[NSString stringWithFormat:@"%@(%@)",function,data];
    [web evaluateJavaScript:script completionHandler:nil];
}
void publishState(){
    if(!web||!pageReady)return;
    auto& book=player.looks.book;
    auto& card=book.cards[book.current];
    auto& look=card.look;
    NSMutableArray* values=[NSMutableArray array];
    for(auto n:look.rgb)[values addObject:@(n)];
    for(auto n:look.value)[values addObject:@(n)];
    [values addObject:@(look.pattern)];[values addObject:@(look.decoration)];
    NSMutableArray* titles=[NSMutableArray array];
    for(int i=0;i<book.count;i++)[titles addObject:native(book.cards[i].title)];
    NSMutableArray* packs=[NSMutableArray array];
    for(int i=0;i<Shelf::count;i++)if(auto& p=library->items[i])[packs addObject:@[@(i),string(p->name.c_str())]];
    auto c=currentCoat();
    auto chosen=librarySelection>=0?library->items[librarySelection]:PackPtr{};
    NSDictionary* view=@{
        @"lang":@(lang),@"linked":@(int(parentPID!=0)),@"paused":@(int(paused)),@"outfit":@(player.wardrobe.outfit),@"holiday":@(int(player.wardrobe.snowcap())),
        @"active":@(selected),@"preview":@(librarySelection),@"packs":packs,
        @"Reminders":@(int(reminders&&!parentPID)),@"openHelp":@(int(requestHelp)),
        @"modelName":player.pack?string(player.pack->name.c_str()):@"",
        @"previewName":chosen?string(chosen->name.c_str()):@"",
        @"action":@(stage.action),@"spin":@(int(stage.spin)),@"rig":@(int(stage.rig)),@"toy":@(stage.toy),
        @"touring":@(stage.runway),@"coat":@[@(c.fur),@(c.ear),@(c.shadow),@(c.highlight)],@"tone":@(toneIndex()),
        @"current":@(book.current),@"titles":titles,@"values":values,@"accent":@(card.personal()&&card.accent<=0xffffff?card.accent:0xf47b91),
        @"phrase":native(card.phrase),@"word":native(word),@"sticker":@(int(hasSticker)),
        @"Login":@(int(login)),@"canLogin":@(int(loginSupported)),@"custom":customLabels?:[NSMutableDictionary dictionary]
    };
    NSMutableDictionary* state=[NSMutableDictionary dictionaryWithDictionary:view];
    player.each([&](const char* key,int& val,int,int){[state setObject:@(val) forKey:string(key)];});
    callWeb(@"receive",state);
    requestHelp=false;
}
void stateChanged(){
    preferences(true);++generation;++previewGeneration;force=true;nextPreview=0;
    if(paused||!player.enabled)hideDesktop();
    if(!player.sound)[playingSound stop];
    [panel setAlphaValue:player.opacity/100.];
    publishState();
}
void rigLines(Frame& f,int n){
    for(int i=0;i<f.joints.count;i++){
        auto j=f.joints.lines[i];
        double x=n*(.5+j.ax/f.span),y=n*(.5-j.ay/f.span);
        double dx=n*(j.bx-j.ax)/f.span,dy=n*(j.ay-j.by)/f.span;
        int count=std::max(1,int(std::hypot(dx,dy)));
        for(int k=0;k<=count;k++){
            int x0=int(x+dx*k/count),y0=int(y+dy*k/count),r=std::max(2,n/(k==count?100:240));
            for(int a=-r;a<=r;a++)for(int b=-r;b<=r;b++){
                int d=a*a+b*b;
                if(d<=r*r&&unsigned(x0+a)<unsigned(n)&&unsigned(y0+b)<unsigned(n))
                    f.pixels[(y0+b)*n+x0+a]=d<(r-1)*(r-1)?0xffddf880:0xff4d2941;
            }
        }
    }
}
void stageTick(){
    if(!pageReady||!previewRenderer||(!selfTest&&(![settingsWindow isVisible]||[settingsWindow isMiniaturized])))return;
    const double now=seconds();
    int n=std::clamp(int(std::lround(previewSide*std::max(1.,[settingsWindow backingScaleFactor]))),128,1024);
    if(now>=nextPreview){
        auto chosen=librarySelection==-2?player.pack:librarySelection<0?PackPtr{}:library->items[librarySelection];
        auto o=player.overlay();
        int outfit,old=stage.runway,action=stage.action;
        auto p=stage.sample(now,n,player.wardrobe,player,player.looks,chosen,o,outfit);
        if(old!=stage.runway||action!=stage.action)publishState();
        previewRenderer->post(p,outfit,n,previewGeneration,o);
        nextPreview=now+1./(stage.action||stage.toy||stage.runway>=0||stage.spin?60:24)-.001;
    }
    if(!previewRenderer->read(previewFrame)||previewFrame.generation!=previewGeneration||previewFrame.width!=n)return;
    auto& toy=previewFrame.toy;
    const double factor=previewSide/n;
    auto place=[&](NSImageView* image,int left,int top,int width){
        double h=[[settingsWindow contentView] bounds].size.height;
        [image setFrame:NSMakeRect(previewX+left*factor,h-previewY-(top+width)*factor,width*factor,width*factor)];
    };
    int width=toy.which?toy.body:n;
    if(stage.rig)rigLines(previewFrame,width);
    place(previewImage,toy.bx,toy.by,width);
    present(previewImage,previewFrame.pixels,width,width*factor);
    [previewToy setHidden:!toy.which];
    if(toy.which){
        Toys::Snapshot f{toy.which,toy.side,1,0,0,toy.age,toy.angle,1,false};
        Toys::draw(f,toy.side,toyArt,toyPixels);
        place(previewToy,toy.left,toy.top,toy.side);
        present(previewToy,toyPixels,toy.side,toy.side*factor);
    }
}
void openSettings(id controller){
    if(settingsWindow){[settingsWindow makeKeyAndOrderFront:nil];[[NSApplication sharedApplication] activateIgnoringOtherApps:YES];return;}
    NSRect work=[[NSScreen mainScreen] visibleFrame];
    double zoom=std::min({1.,(work.size.width-26)/1088.,(work.size.height-56)/728.});
    if(zoom<.3)zoom=1;
    NSRect bounds=NSMakeRect(0,0,std::round(1088*zoom),std::round(728*zoom));
    settingsWindow=[[NSWindow alloc] initWithContentRect:bounds styleMask:NSWindowStyleMaskTitled|
        NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
    [settingsWindow setReleasedWhenClosed:NO];[settingsWindow setDelegate:controller];
    [settingsWindow setTitle:@"su-cursor"];[settingsWindow center];
    WKWebViewConfiguration* config=[[[WKWebViewConfiguration alloc] init] autorelease];
    [config setWebsiteDataStore:[WKWebsiteDataStore nonPersistentDataStore]];
    [[config userContentController] addScriptMessageHandler:controller name:@"su"];
    web=[[WKWebView alloc] initWithFrame:bounds configuration:config];
    NSView* content=[settingsWindow contentView];
    [content setWantsLayer:YES];[content addSubview:web];
    auto addView=[&](){
        SuOverlayView* img=[[[SuOverlayView alloc] initWithFrame:NSMakeRect(0,0,0,0)] autorelease];
        [img setImageScaling:NSImageScaleAxesIndependently];
        [content addSubview:img];return img;
    };
    previewImage=addView();previewToy=addView();
    previewRenderer=std::make_unique<Renderer>();
    librarySelection=-2;stage={};nextPreview=0;
    NSURL* url=[[NSBundle mainBundle] URLForResource:@"Panel" withExtension:@"html"];
    if(url)[web loadFileURL:url allowingReadAccessToURL:[url URLByDeletingLastPathComponent]];
    if(!selfTest){
        [[NSApplication sharedApplication] activateIgnoringOtherApps:YES];
        [settingsWindow makeKeyAndOrderFront:nil];
    }
}
void closeSettings(){
    if(!settingsWindow)return;
    pageReady=false;requestHelp=false;
    [[[web configuration] userContentController] removeScriptMessageHandlerForName:@"su"];
    [web stopLoading];[web removeFromSuperview];[web release];web=nil;
    previewImage=nil;previewToy=nil;
    [settingsWindow setDelegate:nil];[settingsWindow autorelease];settingsWindow=nil;
    previewRenderer.reset();previewFrame={};librarySelection=-2;
}
