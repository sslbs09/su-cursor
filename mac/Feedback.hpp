#pragma once
std::wstring cachedPhrase;
NSData* savedIcon=nil;
bool feedbackImage(Effects& fx,NSData* image,const std::wstring& caption){
    bool labelOnly=!caption.empty();
    if(!labelOnly&&!image)return true;
    const int w=labelOnly?768:192,h=labelOnly?72:192;
    NSImage* icon=nil;
    if(!labelOnly){
        if([image length]<32||[image length]>1024*1024)return false;
        const auto* b=(const unsigned char*)[image bytes];
        if(std::memcmp(b,"\x89PNG\r\n\x1a\n",8)||std::memcmp(b+12,"IHDR",4))return false;
        for(int i:{16,20})if(b[i]||b[i+1]||b[i+2]*256+b[i+3]>2048)return false;
        icon=[[[NSImage alloc] initWithData:image] autorelease];
        if(![icon isValid])return false;
    }
    NSBitmapImageRep* rep=[[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr pixelsWide:w pixelsHigh:h
        bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace
        bytesPerRow:w*4 bitsPerPixel:32] autorelease];
    if(!rep||![rep bitmapData])return false;
    auto context=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    if(!context)return false;
    std::memset([rep bitmapData],0,w*h*4);
    [NSGraphicsContext saveGraphicsState];[NSGraphicsContext setCurrentContext:context];
    int used=w;
    if(labelOnly){
        NSString* text=native(caption);
        NSDictionary* attrs=@{NSFontAttributeName:[NSFont boldSystemFontOfSize:46],
            NSForegroundColorAttributeName:[NSColor colorWithCalibratedRed:.29 green:.17 blue:.27 alpha:1.]};
        NSSize measured=[text sizeWithAttributes:attrs];
        if(measured.width>w-8){
            attrs=@{NSFontAttributeName:[NSFont boldSystemFontOfSize:46.*(w-8)/measured.width],
                NSForegroundColorAttributeName:[NSColor colorWithCalibratedRed:.29 green:.17 blue:.27 alpha:1.]};
            measured=[text sizeWithAttributes:attrs];
        }
        used=std::clamp((int(std::ceil(measured.width))+15)&~7,8,w);
        [text drawAtPoint:NSMakePoint((used-measured.width)/2,(h-measured.height)/2) withAttributes:attrs];
    }else{
        NSSize s=[icon size];double scale=std::min(w/std::max(s.width,1.),h/std::max(s.height,1.));
        [icon drawInRect:NSMakeRect((w-s.width*scale)/2,(h-s.height*scale)/2,s.width*scale,s.height*scale)];
    }
    [NSGraphicsContext restoreGraphicsState];
    std::vector<uint32_t> pixels(used*h);
    auto* src=[rep bitmapData];
    for(int y=0;y<h;y++)for(int x=0;x<used;x++){
        auto* p=src+(y*w+x)*4;
        pixels[y*used+x]=uint32_t(p[3])<<24|uint32_t(p[0])<<16|uint32_t(p[1])<<8|p[2];
    }
    fx.tile(labelOnly,used,h,pixels);
    return true;
}
bool updateFeedback(NSData* icon,bool replace){
    auto& card=player.looks.book.cards[player.looks.book.current];
    const auto phrase=card.phrase.empty()?word:card.phrase;
    if(!replace&&phrase==cachedPhrase)return true;
    auto fx=std::make_shared<Effects>();
    NSData* image=replace?icon:savedIcon;
    if(image&&!feedbackImage(*fx,image,{}))return false;
    if(!phrase.empty()&&!feedbackImage(*fx,nil,phrase))return false;
    if(replace){
        [image retain];[savedIcon release];savedIcon=image;
        hasSticker=image!=nil;
    }
    cachedPhrase=phrase;player.caption=!phrase.empty();
    player.effects=std::move(fx);
    return true;
}
bool translateFile(const std::string& raw){
    if(raw.size()>131072||raw.find('\0')!=std::string::npos)return false;
    std::istringstream input(raw.substr(raw.rfind("\xef\xbb\xbf",0)==0?3:0));std::string line;
    NSMutableDictionary* labels=[NSMutableDictionary dictionary];
    while(std::getline(input,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        auto n=line.find('=');
        if(line.empty()||line[0]=='#'||n==0||n>240||n+1>=line.size()||line.size()>900)continue;
        NSString* k=string(line.substr(0,n).c_str()),*v=string(line.substr(n+1).c_str());
        if(k&&v&&[k length]<=120&&[v length]<=220)[labels setObject:v forKey:k];
    }
    if(![labels count])return false;
    [customLabels release];customLabels=[labels copy];languageSetting=2;return true;
}
bool importData(const std::string& type){
    NSArray* suffixes=type=="importStyle"?@[@"sulook",@"foxlook"]:type=="importColor"?@[@"sucolor",@"foxcolor"]:
        type=="sticker"?@[@"png"]:@[@"txt"];
    NSString* path=openPath(suffixes);
    if(!path)return true;
    std::string raw;
    if(!Shelf::bytes([path fileSystemRepresentation],raw))return false;
    if(type=="importStyle")return player.looks.book.append(raw);
    if(type=="importColor"){PaintSet c;if(!c.decode(raw))return false;applyPaint(c);return true;}
    if(type=="sticker"){
        NSData* icon=[NSData dataWithBytes:raw.data() length:raw.size()];
        if(!updateFeedback(icon,true))return false;
        [[NSUserDefaults standardUserDefaults] setObject:icon forKey:@"Sticker"];
        return true;
    }
    return translateFile(raw);
}
