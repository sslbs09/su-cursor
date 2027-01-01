#pragma once
// macOS adapters. All UI and input sampling stays on the main thread.
NSPanel *toyWindow=nil,*locator=nil;
NSImageView *toyView=nil,*ringView=nil;
toyart::Canvas toyArt;
std::vector<uint32_t> toyPixels;
double lastToyAngle=-1000;
int lastToyPixels=0;
NSSound* playingSound=nil;
id scrollToken=nil;
double nextAudio=0;
EventHotKeyRef keyToken=nullptr;
EventHandlerRef keyHandler=nullptr;
bool login=false,loginSupported=false;
void stateChanged();
void hideDesktop(){
    [panel orderOut:nil];[toyWindow orderOut:nil];[locator orderOut:nil];
    [playingSound stop];shown=false;player.reset=true;player.toys.reset();player.link.expires={};force=true;
}
void pauseApp(){
    paused=!paused;player.requested=0;player.offer=0;
    if(paused)hideDesktop();
    else{player.enabled=1;player.reset=true;force=true;}
}
OSStatus hotAction(EventHandlerCallRef,EventRef event,void*){
    EventHotKeyID key{};
    if(GetEventParameter(event,kEventParamDirectObject,typeEventHotKeyID,nullptr,sizeof(key),nullptr,&key)||
       key.signature!=0x73756372||key.id!=41)return eventNotHandledErr;
    pauseApp();stateChanged();return noErr;
}
bool shortcut(){
    if(parentPID||!player.hotkey){
        if(keyToken){UnregisterEventHotKey(keyToken);keyToken=nullptr;}
        return true;
    }
    if(keyToken)return true;
    EventTypeSpec ev{kEventClassKeyboard,kEventHotKeyPressed};
    if(!keyHandler&&InstallEventHandler(GetApplicationEventTarget(),hotAction,1,&ev,nullptr,&keyHandler))return false;
    EventHotKeyID idKey{0x73756372,41};
    return !RegisterEventHotKey(kVK_ANSI_C,controlKey|optionKey|shiftKey,idKey,GetApplicationEventTarget(),0,&keyToken);
}
void loginStatus(bool toggle){
    if(@available(macOS 13.0,*)){
        SMAppService* service=[SMAppService mainAppService];
        loginSupported=service!=nil;
        if(toggle){
            NSError* error=nil;
            BOOL ok=login?[service unregisterAndReturnError:&error]:[service registerAndReturnError:&error];
            if(!ok)record(Event::LoginFailed);
            if(!ok&&error)alert(@"su-cursor",[error localizedDescription]);
        }
        login=([service status]==SMAppServiceStatusEnabled);
        if(toggle&&[service status]==SMAppServiceStatusRequiresApproval)
            [SMAppService openSystemSettingsLoginItems];
    }
}
int levelOfOutput(){
    AudioObjectPropertyAddress addr{kAudioHardwarePropertyDefaultOutputDevice,kAudioObjectPropertyScopeGlobal,kAudioObjectPropertyElementMain};
    AudioDeviceID device=kAudioObjectUnknown;UInt32 n=sizeof(device);
    if(AudioObjectGetPropertyData(kAudioObjectSystemObject,&addr,0,nullptr,&n,&device)||!device)return -1;
    addr.mSelector=kAudioDevicePropertyVolumeScalar;addr.mScope=kAudioObjectPropertyScopeOutput;
    for(UInt32 index:{0u,1u}){
        addr.mElement=index;
        float level=0;n=sizeof(level);
        if(!AudioObjectGetPropertyData(device,&addr,0,nullptr,&n,&level))
            return std::clamp(int(std::lround(100*level)),0,100);
    }
    return -1;
}
// Read only layer, bounds and owner of the foreground windows. No screenshots.
bool coversDisplay(NSScreen* screen){
    auto* front=[[NSWorkspace sharedWorkspace] frontmostApplication];
    if(!front||[[NSApplication sharedApplication] isActive])return false;
    auto visible=CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly|kCGWindowListExcludeDesktopElements,kCGNullWindowID);
    if(!visible)return false;
    NSArray* list=(NSArray*)visible;
    NSRect primary=[(NSScreen*)[[NSScreen screens] objectAtIndex:0] frame],r=[screen frame];
    double y=primary.size.height-r.origin.y-r.size.height;
    bool full=false;
    for(NSUInteger i=0;i<[list count]&&!full;i++){
        NSDictionary* item=[list objectAtIndex:i];
        if([[item objectForKey:(NSString*)kCGWindowOwnerPID] intValue]!=[front processIdentifier]||
           [[item objectForKey:(NSString*)kCGWindowLayer] intValue]!=0)continue;
        CGRect rect{};
        if(!CGRectMakeWithDictionaryRepresentation((CFDictionaryRef)[item objectForKey:(NSString*)kCGWindowBounds],&rect))continue;
        full=std::abs(rect.origin.x-r.origin.x)<1&&std::abs(rect.origin.y-y)<1&&
             rect.size.width>=r.size.width-1&&rect.size.height>=r.size.height-1;
    }
    CFRelease(visible);return full;
}
void sampleSystem(){
    static int old=-1;
    int level=player.volume?levelOfOutput():-1;
    player.volumeChanged=old>=0&&level>=0&&old!=level;
    if(level>=0)player.volumeValue=level;
    old=level;
    auto* app=[[NSWorkspace sharedWorkspace] frontmostApplication];
    player.busy=player.wait&&app&&![app isFinishedLaunching];
}
void soundEffect(){
    int cue=player.soundCue;
    if(!cue||!player.sound||player.gain<=0||cue==Life::Wait||player.elapsed<nextAudio)return;
    int k=cue==Life::Tap?0:cue==Life::Other?1:cue==Life::Purr?2:cue==Life::Tumble?3:
          cue==Life::Voice||cue==Life::Heal?4:5;
    std::vector<unsigned char> pcm;
    CueAudio::make(pcm,k,player.gain);
    [playingSound stop];[playingSound release];
    playingSound=[[NSSound alloc] initWithData:[NSData dataWithBytes:pcm.data() length:pcm.size()]];
    [playingSound play];nextAudio=player.elapsed+.103;
}
NSPanel* surface(NSImageView*& view,int n){
    auto frame=NSMakeRect(0,0,n,n);
    NSPanel* win=[[NSPanel alloc] initWithContentRect:frame
        styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
    [win setOpaque:NO];[win setBackgroundColor:[NSColor clearColor]];[win setHasShadow:NO];
    [win setIgnoresMouseEvents:YES];[win setHidesOnDeactivate:NO];[win setLevel:NSStatusWindowLevel];
    [win setCollectionBehavior:NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorFullScreenAuxiliary|NSWindowCollectionBehaviorIgnoresCycle];
    view=[[[NSImageView alloc] initWithFrame:frame] autorelease];
    [view setImageScaling:NSImageScaleAxesIndependently];[win setContentView:view];
    return win;
}
void present(NSImageView* target,const std::vector<uint32_t>& px,int n,double points){
    if(!target||n<1||px.size()<size_t(n*n))return;
    NSBitmapImageRep* rep=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr
        pixelsWide:n pixelsHigh:n bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO
        colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:n*4 bitsPerPixel:32];
    if(rep&&[rep bitmapData]){
        std::memcpy([rep bitmapData],px.data(),size_t(n)*n*4);
        NSImage* image=[[NSImage alloc] initWithSize:NSMakeSize(points,points)];
        [rep setSize:NSMakeSize(points,points)];[image addRepresentation:rep];
        [target setImage:image];[image release];
    }
    [rep release];
}
void drawExtras(double dpi,NSPoint mouse){
    auto t=player.toys.snapshot();
    if(!t.kind||t.alpha<.005){
        if([toyWindow isVisible])[toyWindow orderOut:nil];
        lastToyPixels=0;
    }else{
        int width=std::max(12,int(std::round(t.side*dpi)));
        if(t.kind!=1||t.spin!=lastToyAngle||lastToyPixels!=width){
            Toys::draw(t,width,toyArt,toyPixels);present(toyView,toyPixels,width,t.side);
            lastToyAngle=t.spin;lastToyPixels=width;
        }
        [toyWindow setFrame:NSMakeRect(t.x-t.side*.5,-t.y-t.side*.5,t.side,t.side) display:NO];
        [toyWindow setAlphaValue:t.alpha*player.opacity/100.];
        if(![toyWindow isVisible])[toyWindow orderFrontRegardless];
    }
    if(!player.ring){if([locator isVisible])[locator orderOut:nil];return;}
    if(![locator isVisible]){
        std::vector<uint32_t> ring(48*48);
        for(int y=0;y<48;++y)for(int x=0;x<48;++x){
            double d=std::abs(std::hypot(x-23.5,y-23.5)-17);
            ring[y*48+x]=d<1.5?0xffd0bcff:d<3?0x99312232:0;
        }
        present(ringView,ring,48,24);
        [locator orderFrontRegardless];
    }
    [locator setFrameOrigin:NSMakePoint(mouse.x-12,mouse.y-12)];
}
void refresh(){
    auto t=Clock::now();
    double dt=std::chrono::duration<double>(t-previous).count();previous=t;
    if(paused||!player.enabled||dialog)return;
    if(dt>.5){player.reset=true;player.toys.reset();player.link.expires={};calendarCheck=-1;}
    NSPoint cursor=[NSEvent mouseLocation];NSScreen* screen=screenAt(cursor);
    if(!screen)return;
    static Clock::time_point poll;
    static bool full=false;
    if(t>=poll){
        poll=t+std::chrono::milliseconds(250);
        full=player.fullscreen&&coversDisplay(screen);
        sampleSystem();
    }
    if(full||(player.typing&&CGEventSourceSecondsSinceLastEventType(kCGEventSourceStateCombinedSessionState,kCGEventKeyDown)<1.25)){
        if(shown||player.toys.selected())hideDesktop();
        return;
    }
    if(player.elapsed>=calendarCheck){calendar();calendarCheck=player.elapsed+1;}
    NSRect work=[screen visibleFrame];
    double dpi=[screen backingScaleFactor];
    static double menuScale=1;
    double target=(player.smallMenu&&inMenu)?.76:1.;
    menuScale+=(target-menuScale)*(1-std::exp(-16*dt));
    int side=std::max(24,int(std::lround(size*menuScale)));
    int n=std::clamp(int(std::round(side*dpi)),24,640);
    auto pose=player.step(std::clamp(dt,.0001,.1),cursor.x,-cursor.y,inMenu?0:int([NSEvent pressedMouseButtons]&7),
                          side,n,work.origin.x,work.origin.x+work.size.width,-work.origin.y-work.size.height,-work.origin.y);
    double x=std::clamp(player.cx-side*.5,work.origin.x,work.origin.x+std::max(0.,work.size.width-side));
    double y=std::clamp(-player.cy-side*.5,work.origin.y,work.origin.y+std::max(0.,work.size.height-side));
    x=std::round(x*dpi)/dpi;y=std::round(y*dpi)/dpi;
    if(previousSide!=side){
        [panel setFrame:NSMakeRect(x,y,side,side) display:NO];previousSide=side;force=true;
    }else if(x!=oldX||y!=oldY)[panel setFrameOrigin:NSMakePoint(x,y)];
    oldX=x;oldY=y;
    soundEffect();drawExtras(dpi,cursor);
    const bool moving=player.motion.active()||player.motion.actingAtRest()||player.life.cue||
        player.transitions.settling||player.scale.settling()||player.playing;
    if(force||moving||player.elapsed-submit>=(pose.sleep>.96?.25:1./(player.eco?8:12))-.001){
        renderer->post(pose,player.slot(),n,generation,player.overlay());submit=player.elapsed;force=false;
    }
    if(!renderer->read(bitmap)||bitmap.generation!=generation||bitmap.pack!=player.pack||
       bitmap.slot!=player.slot()||bitmap.snow!=player.wardrobe.snowcap()||bitmap.width!=n)return;
    present(canvas,bitmap.pixels,n,side);
    if(!shown){[panel orderFrontRegardless];shown=true;}
}
