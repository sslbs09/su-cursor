#pragma once
// Values only. No filenames, names or gallery indices are needed while drawing.
struct Coat {
    using S=FoxStyle;
    uint32_t fur=S::Automatic,ear=S::Automatic,shadow=S::Automatic,light=S::Automatic;
    bool set()const{return fur<=0xffffff;}
    bool operator==(const Coat& c)const{
        return fur==c.fur&&ear==c.ear&&shadow==c.shadow&&light==c.light;
    }
    static Coat current(const S& s,int outfit){
        Coat c{s.rgb[S::Fur],s.rgb[S::Ear],s.shadeRGB,s.lightRGB};
        if(c.shadow==S::ByOutfit){
            auto t=S::outfitTone(outfit);
            bool use=outfit>0&&c.fur==t.fur;
            c.shadow=use?t.shadow:S::Automatic;c.light=use?t.light:S::Automatic;
        }
        return c;
    }
    static wstring hex(uint32_t c){
        wchar_t b[8];swprintf(b,8,L"#%06X",unsigned(c));return b;
    }
    static bool readHex(const wstring& s,uint32_t& out){
        if(s.size()!=7||s[0]!=L'#'||s.find_first_not_of(L"0123456789abcdefABCDEF",1)!=wstring::npos)return false;
        out=uint32_t(wcstoul(s.c_str()+1,nullptr,16));return true;
    }
    wstring pack()const{
        if(!set())return L"-";
        return hex(fur)+hex(ear)+(shadow==S::Automatic?L"":hex(shadow)+hex(light));
    }
    static bool unpack(const wstring& s,Coat& out){
        Coat c;
        if((s.size()!=14&&s.size()!=28)||!readHex(s.substr(0,7),c.fur)||!readHex(s.substr(7,7),c.ear))return false;
        if(s.size()==28&&(!readHex(s.substr(14,7),c.shadow)||!readHex(s.substr(21,7),c.light)))return false;
        out=c;return true;
    }
};
struct FurPalette {
    enum { Defaults,Uniform,Separate,Gallery };
    int mode=Defaults;
    static constexpr int all=FoxStyle::outfitCount;
    Coat slots[all+1];
    FoxStyle apply(const FoxStyle& source,int outfit)const{
        if(mode==Defaults)return source.forOutfit(outfit);
        const Coat& paint=slots[mode==Uniform?all:outfit];
        if(!paint.set())return source.forOutfit(outfit);
        auto s=source;
        s.rgb[FoxStyle::Fur]=paint.fur;s.rgb[FoxStyle::Ear]=paint.ear;
        s.shadeRGB=paint.shadow;s.lightRGB=paint.light;
        return s;
    }
    bool sync(bool write){
        // One bounded INI record keeps both modes intact across mode switches.
        if(write){
            wstring s=L"3 "+std::to_wstring(mode);
            for(auto& c:slots)s+=L" "+c.pack();
            return WritePrivateProfileStringW(profileSection,L"furPalette",s.c_str(),ini.c_str())!=0;
        }
        *this=FurPalette{};
        wchar_t raw[320]{};
        auto length=GetPrivateProfileStringW(profileSection,L"furPalette",L"",raw,320,ini.c_str());
        if(!length||length==319)return true;
        std::wistringstream input(raw);
        FurPalette next;
        wstring version,token;
        if(!(input>>version>>next.mode)||(version!=L"1"&&version!=L"2"&&version!=L"3")||next.mode<Defaults||next.mode>Separate)return true;
        // Palette 22 stored six outfits followed by one common swatch.
        const int last=version==L"1"?6:version==L"2"?7:all;
        for(int i=0;i<=last;i++){
            auto& c=next.slots[i==last?all:i];
            if(!(input>>token)||(token!=L"-"&&!Coat::unpack(token,c)))return true;
        }
        if(input>>token || (next.mode==Uniform&&!next.slots[all].set()))return true;
        *this=next;
        return true;
    }
};

// The first page includes both displaced Fit 13–Pulse 20 tones. The next
// two preserve the source hair and earlier wardrobe colours from Concert 12.
struct Candidate {const wchar_t* name;Coat value;};
constexpr Candidate wardrobeColor(int outfit){
    auto t=FoxStyle::outfitTone(outfit);
    return {t.label,{t.fur,t.ear,t.shadow,t.light}};
}
constexpr Candidate candidates[]={
    {L"樱粉",{0xffb2c3,0xffe9df}},
    wardrobeColor(3),wardrobeColor(2),wardrobeColor(5),
    {L"玫瑰粉",{0xd787a6,0xffe1e8,0x964972,0xffc9d5}},
    {L"豆沙粉",{0xcc98b8,0xf8e0f2,0x885581,0xf4cee4}},
    {L"玫瑰棕粉",{0xbb837f,0xffe8de,0x956467,0xefc5bb}},
    {L"雾粉紫",{0xe0c6d1,0xfbf0fa,0xb398b4,0xeddce8}},
    {L"柔樱粉",{0xfbdfdc,0xfff1e7,0xd7aaa9,0xffefea}},
    {L"浅豆沙",{0xd1b4b2,0xf7e6df,0x987978,0xe6cfcc}},
    {L"暖光杏粉",{0xed9b61,0xffd6b3,0xb5643e,0xf9b879}},
    {L"暖雪",{0xfff0db,0xffdbcf}},
    {L"奶杏",{0xffcb8e,0xffe4ca}},
    {L"沙金",{0xc79968,0xf7d2b3}},
    {L"雾灰",{0xbfc5d0,0xffddd6}},
    {L"蜜桃金",{0xf59d62,0xffdbb0}}
};
