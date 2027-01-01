#pragma once
// Persist UTF-16 code units in .sulook, including surrogate pairs on a Mac.
std::wstring utf16(NSString* text){
    std::wstring out;
    for(NSUInteger i=0;i<[text length]&&i<24;i++)out+=wchar_t([text characterAtIndex:i]);
    if(!StyleBook::printable(out))return {};
    return out;
}
NSString* native(const std::wstring& s){
    std::vector<unichar> chars(s.begin(),s.end());
    return chars.empty()?@"":[NSString stringWithCharacters:chars.data() length:chars.size()];
}
std::wstring word;
bool hasSticker=false;
NSDictionary* customLabels=nil;
int savedPalette=-1;
void preferences(bool write){
    if(selfTest)return;
    NSUserDefaults* d=[NSUserDefaults standardUserDefaults];
    auto value=[&](NSString* key,int v,int lo,int hi){
        if(write){[d setInteger:v+1 forKey:key];return v;}
        NSInteger stored=[d integerForKey:key];
        return stored>lo&&stored<=hi+1?int(stored-1):v;
    };
    auto& w=player.wardrobe;
    w.everyday=value(@"DailyLook",write?w.everyday:1,0,7);
    w.autoNoel=value(@"AutoNoel",write?w.autoNoel:0,0,1);
    w.overrideDate=value(@"DayKey",w.overrideDate,0,21001231);
    w.overrideLook=value(@"DayLook",w.overrideLook,0,7);
    player.each([&](const char* n,int& field,int lo,int hi){
        if(parentPID&&!std::strcmp(n,"Enabled"))return;
        field=value(string(n),field,lo,hi);
    });
    int pack=value(@"Pack",selected+1,0,Shelf::count)-1;
    auto& book=player.looks.book;
    if(write){
        [d setObject:native(word) forKey:@"ClickText"];
        if(book.changed){
            NSMutableArray* entries=[NSMutableArray array];
            for(int i=6;i<book.count;i++){
                auto raw=StyleBook::encode(book.cards[i]);
                if(!raw.empty())[entries addObject:string(raw.c_str())];
            }
            [d setObject:entries forKey:@"Cards"];
            book.changed=false;
        }
        [d setInteger:book.current forKey:@"CurrentCard"];
        NSMutableArray* palette=[NSMutableArray array];
        for(auto& paint:player.looks.coats)[palette addObject:string(paint.encode().c_str())];
        [d setObject:palette forKey:@"Palette"];
        if(customLabels)[d setObject:customLabels forKey:@"Translations"];
    }else{
        setPack(pack);
        word=utf16([d stringForKey:@"ClickText"]);
        customLabels=[[d dictionaryForKey:@"Translations"] retain];
        NSArray* entries=[d arrayForKey:@"Cards"];
        for(NSUInteger i=0;i<[entries count]&&i<24;i++){
            id raw=[entries objectAtIndex:i];
            if([raw isKindOfClass:[NSString class]]&&[raw length]<4096)book.append([raw UTF8String]);
        }
        book.current=std::clamp(int([d integerForKey:@"CurrentCard"]),0,book.count-1);
        book.changed=false;
        NSArray* palette=[d arrayForKey:@"Palette"];
        if([palette count]==9){
            for(int i=0;i<9;i++){
                id text=[palette objectAtIndex:i];
                if([text isKindOfClass:[NSString class]])player.looks.coats[i].decode([text UTF8String]);
            }
        }else{
            int prior=value(@"Fur",0,0,8)-1;
            if(prior>=0){
                player.looks.coats[8]=PaintSet::tone(prior);
                player.colorMode=1;
            }
        }
    }
    language();calendar();
}
int toneIndex(){
    auto paint=player.looks.style(player.wardrobe.outfit,player);
    for(int i:{0,1,2,5})if(paint.rgb[0]==FoxStyle::outfitTone(i).fur)return i;
    return -1;
}
PaintSet currentCoat(){
    auto s=player.looks.style(player.wardrobe.outfit,player);
    int t=toneIndex();
    PaintSet c{ s.rgb[0],s.rgb[2],s.shadeRGB,s.lightRGB };
    if(c.shadow>0xffffff){
        c.shadow=t>0?FoxStyle::outfitTone(t).shadow:0xb9718f;
        c.highlight=t>0?FoxStyle::outfitTone(t).light:0xffe9ef;
    }
    return c;
}
void applyPaint(PaintSet color){
    if(!player.colorMode)player.colorMode=2;
    player.match=1;
    player.looks.coats[player.colorMode==1?8:player.wardrobe.outfit]=color;
}
void preset(int i){
    if(i<0){player.colorMode=0;player.match=1;return;}
    if(i<8){applyPaint(PaintSet::tone(i));return;}
    constexpr PaintSet extra[]={{0xf095b8,0xffe8eb},{0xd99ca7,0xffe9ea},{0xc8a2ce,0xffebfd},{0xffdfbd,0xfff0e9}};
    if(i<12)applyPaint(extra[i-8]);
}
NSString* openPath(NSArray* extensions){
    dialog=true;
    [[NSApplication sharedApplication] activateIgnoringOtherApps:YES];
    auto* picker=[NSOpenPanel openPanel];
    [picker setCanChooseDirectories:NO];[picker setAllowsMultipleSelection:NO];
    [picker setCanChooseFiles:YES];[picker setAllowedFileTypes:extensions];
    auto result=[picker runModal];dialog=false;
    return result==NSModalResponseOK?[[picker URL] path]:nil;
}
bool saveFile(NSString* name,const std::string& data){
    if(data.empty())return false;
    dialog=true;
    NSSavePanel* picker=[NSSavePanel savePanel];
    [picker setNameFieldStringValue:name];
    auto result=[picker runModal];dialog=false;
    if(result!=NSModalResponseOK)return true;
    return [[NSData dataWithBytes:data.data() length:data.size()] writeToURL:[picker URL] atomically:YES];
}
