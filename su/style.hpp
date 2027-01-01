#pragma once
#include <algorithm>
#include <cstdint>
#include <cwchar>

// Values live on the pose, so preview and desktop cannot share mutable paint.
// Packed RGB without alpha. Ratios are percentages relative to the Plush rig.
struct FoxStyle {
    static constexpr int outfitCount=8;
    enum Swatch { Fur, Mark, Ear, Iris, Pupil, Nose, Trim, Edge, Colors };
    enum Measure { Width, Head, Ears, Tail, Fluff, Eyes, Pupils, Stroke, Measures };
    static constexpr int low[Measures]={90,90,81,82,60,82,65,0};
    static constexpr int high[Measures]={112,109,112,119,156,117,138,2};
    uint32_t rgb[Colors]={0xffb2c3,0xc76d8a,0xffe9df,0x56acbe,0x08191d,0x34202a,0xdd4866,0xfff6ef};
    int value[Measures]={100,100,100,100,100,100,100,1};
    int pattern=0,decoration=0;
    // Transient paint travels with a pose. Legacy gallery records remain unchanged.
    static constexpr uint32_t Automatic=0x1000000,ByOutfit=0x1000001;
    uint32_t shadeRGB=ByOutfit,lightRGB=ByOutfit;
    // The panel, fur shader inputs and ear lining all use this one swatch.
    struct Tone { uint32_t fur,ear,shadow,light;const wchar_t* label; };
    static constexpr Tone outfitTone(int outfit){
        switch(outfit){
        case 1:case 3:case 4:case 6:case 7:return {0xffcada,0xffe9ee,0xcd829f,0xffe8ee,L"浅樱粉"};
        case 2:return {0xd7b6e3,0xffecfa,0x926da9,0xf2d6f1,L"淡粉紫"};
        case 5:return {0xf5a0ac,0xffdfcf,0xae536d,0xffcca8,L"暮金粉"};
        default:return {0xffb2c3,0xffe9df,0,0,L"樱粉"};
        }
    }
    // Override only coat and ear lining. Never mutate a gallery card.
    FoxStyle forOutfit(int outfit) const {
        const auto tone=outfitTone(outfit);
        FoxStyle result=*this;
        if(outfit>=1 && outfit<outfitCount){
            result.rgb[Fur]=tone.fur;
            result.rgb[Ear]=tone.ear;
        }
        return result;
    }
    float ratio(Measure at)const{return value[at]/100.f;}
};

#include <string>
#include <sstream>
struct StyleBook {
    struct Card {
        FoxStyle look;
        std::wstring title;
        // Leave the old appearance record intact. Per-card feedback is
        // optional and is copied or removed with the matching gallery slot.
        std::wstring phrase;
        uint32_t accent=0x1000000;
        bool personal()const{return !phrase.empty()||accent<=0xffffff;}
    };
    static constexpr int presets=6,capacity=presets+24;
    Card cards[capacity];
    int current=0,count=presets;
    bool changed=false;
    StyleBook(){
        auto add=[&](int id,uint32_t fur,uint32_t mark,uint32_t ear,uint32_t iris,int coat,int ornament){
            auto& s=cards[id].look;
            s.rgb[FoxStyle::Fur]=fur;s.rgb[FoxStyle::Mark]=mark;
            s.rgb[FoxStyle::Ear]=ear;s.rgb[FoxStyle::Iris]=iris;
            s.pattern=coat;s.decoration=ornament;
        };
        add(1,0xf58b4e,0x703f49,0xffdeb3,0x76987a,1,0);
        add(2,0xe5ebff,0x8498c6,0xedddff,0x707edb,2,3);
        add(3,0x51516d,0xe6b990,0xe0a799,0xe1a449,3,1);
        add(4,0xd5b0eb,0x765795,0xffecf4,0x68c3ad,4,2);
        add(5,0xfbdbac,0x995857,0xf3c4b0,0x589dba,5,0);
        cards[2].look.rgb[FoxStyle::Trim]=0x65b3dd;
        cards[3].look.rgb[FoxStyle::Trim]=0xefa156;
        cards[4].look.rgb[FoxStyle::Trim]=0x824581;
    }
    template<class PoseT> void apply(PoseT& pose)const{pose.style=cards[current].look;}
    bool duplicate(){
        if(count==capacity)return false;
        cards[count]=cards[current];
        current=count++;
        for(int i=1;;++i){
            std::wstring next=L"Su "+std::to_wstring(i);
            if(std::none_of(cards+presets,cards+current,[&](const Card& c){return c.title==next;})){
                cards[current].title=next;break;
            }
        }
        changed=true;
        return true;
    }
    bool edit(){
        if(current<presets&&!duplicate())return false;
        changed=true;
        return true;
    }
    void erase(){
        if(current<presets)return;
        for(int i=current;i<count-1;i++)cards[i]=cards[i+1];
        cards[--count]=Card{};
        current=std::min(current,count-1);
        changed=true;
    }
    // Only ASCII decimal fields are stored, including the UTF-16 title units.
    // This is safe in an existing ANSI su-cursor.ini and in a Unicode profile.
    static std::wstring pack(const Card& slot){
        auto& s=slot.look;
        std::wostringstream out;
        out<<s.pattern<<L' '<<s.decoration;
        for(auto c:s.rgb)out<<L' '<<c;
        for(int q:s.value)out<<L' '<<q;
        for(auto c:slot.title)out<<L' '<<int(c);
        return out.str();
    }
    static bool unpack(const wchar_t* raw,Card& slot){
        std::wistringstream in(raw);
        FoxStyle s;
        if(!(in>>s.pattern>>s.decoration)||s.pattern<0||s.pattern>5||s.decoration<0||s.decoration>3)return false;
        for(auto& c:s.rgb)if(!(in>>c)||c>0xffffff)return false;
        for(int j=0;j<FoxStyle::Measures;++j)
            if(!(in>>s.value[j])||s.value[j]<FoxStyle::low[j]||s.value[j]>FoxStyle::high[j])return false;
        std::wstring title;
        int c;
        while(in>>c){
            if(c<32||c>65535||title.size()>=24)return false;
            title+=wchar_t(c);
        }
        if(!in.eof()||title.empty())return false;
        slot={s,title};
        return true;
    }
    static bool printable(const std::wstring& s){
        if(s.size()>24)return false;
        bool pair=false;
        for(unsigned c:s){
            if(c<32||c==127||c>65535)return false;
            if(pair){if(c<0xdc00||c>0xdfff)return false;pair=false;}
            else if(c>=0xd800&&c<=0xdbff)pair=true;
            else if(c>=0xdc00&&c<=0xdfff)return false;
        }
        return !pair;
    }
    static std::wstring feedback(const Card& c){
        std::wstring s=std::to_wstring(c.accent);
        for(unsigned ch:c.phrase)s+=L" "+std::to_wstring(ch);
        return s;
    }
    static bool feedback(const std::wstring& raw,Card& c){
        std::wistringstream in(raw);
        unsigned accent;
        if(!(in>>accent)||accent>0x1000000)return false;
        std::wstring text;
        for(unsigned ch;in>>ch;){
            if(ch>65535||text.size()>=24)return false;
            text+=wchar_t(ch);
        }
        if(!in.eof()||!printable(text))return false;
        Card candidate=c;candidate.phrase=text;candidate.accent=accent;
        if(feedback(candidate)!=raw)return false;
        c=std::move(candidate);
        return true;
    }
    // A look file has no paths, application settings, images or commands.
    static std::string encode(const Card& c){
        if(c.title.empty()||!printable(c.title)||!printable(c.phrase))return {};
        std::wstring w=L"SULOOK 1\n"+pack(c)+L"\n"+feedback(c)+L"\n";
        return std::string(w.begin(),w.end());
    }
    static bool decode(const std::string& raw,Card& dest){
        if(raw.size()>512)return false;
        const bool old=raw.compare(0,10,"FOXLOOK 1\n")==0;
        if(!old&&raw.compare(0,9,"SULOOK 1\n"))return false;
        const size_t header=old?10:9;
        auto sep=raw.find('\n',header);
        if(sep==std::string::npos||raw.back()!='\n'||sep+1>=raw.size())return false;
        std::wstring body(raw.begin()+header,raw.begin()+sep),extra(raw.begin()+sep+1,raw.end()-1);
        Card c;
        if(!unpack(body.c_str(),c)||!feedback(extra,c)||encode(c)!=(old?"SULOOK 1\n"+raw.substr(header):raw))return false;
        dest=std::move(c);return true;
    }
    bool append(const std::string& raw){
        Card c;
        if(count==capacity||!decode(raw,c))return false;
        cards[count]=std::move(c);current=count++;changed=true;
        return true;
    }
    bool sync(const wchar_t* file,bool write);
};

#if defined(_WINDOWS_) || defined(_INC_WINDOWS)
inline bool StyleBook::sync(const wchar_t* file,bool write){
    if(write&&!changed)return true;
    const auto group=L"FoxGallery";
    int old=std::clamp(int(GetPrivateProfileIntW(group,L"count",presets,file)),presets,capacity);
    if(!write){
        count=presets;
        for(int i=presets;i<old;i++){
            wchar_t buf[512]{};
            GetPrivateProfileStringW(group,std::to_wstring(i).c_str(),L"",buf,512,file);
            if(unpack(buf,cards[count])){
                auto key=L"feedback"+std::to_wstring(i);
                GetPrivateProfileStringW(group,key.c_str(),L"",buf,512,file);
                if(*buf)feedback(buf,cards[count]);
                ++count;
            }
        }
        current=int(GetPrivateProfileIntW(group,L"active",0,file));
        if(current<0||current>=count)current=0;
        changed=false;
        return true;
    }
    auto save=[&](const std::wstring& key,const wchar_t* value){
        if(value){
            wchar_t previous[512]{};
            GetPrivateProfileStringW(group,key.c_str(),L"",previous,512,file);
            if(std::wcscmp(previous,value)==0)return true;
        }
        return WritePrivateProfileStringW(group,key.c_str(),value,file)!=FALSE;
    };
    for(int i=presets;i<count;i++){
        auto key=std::to_wstring(i);
        if(!save(key,pack(cards[i]).c_str())||!save(L"feedback"+key,feedback(cards[i]).c_str()))return false;
    }
    for(int i=count;i<old;i++){
        auto key=std::to_wstring(i);
        if(!save(key,nullptr)||!save(L"feedback"+key,nullptr))return false;
    }
    if(!save(L"count",std::to_wstring(count).c_str())||!save(L"active",std::to_wstring(current).c_str()))return false;
    changed=false;
    return true;
}
#endif
