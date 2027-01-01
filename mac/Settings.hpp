#pragma once
#include <algorithm>
#include <string>
#include <array>
#include <cstdio>
#include "style.hpp"
#include "supack.hpp"

namespace macfox {
struct Settings {
    int enabled=1,side=80,distance=67,sensitivity=100,opacity=100,sleepSeconds=60;
    int shrink=1,hiss=0,automatic=0,playful=0,autoToy=5,toySize=55,naps=1,special=1;
    int eco=0,ring=0,typing=1,fullscreen=1,roll=1,smallMenu=1,wait=1;
    int sound=0,gain=32,volume=0,fx=1,theme=0,light=0,hotkey=0;
    int colorMode=0,match=1,language=0;
    // One list serves the UI, persistent defaults and validation.
    template<class F> void each(F f){
        f("Enabled",enabled,0,1);f("Size",side,32,160);f("Distance",distance,32,150);
        f("Sensitivity",sensitivity,50,200);f("Opacity",opacity,20,100);f("Sleep",sleepSeconds,5,600);
        f("RunScale",shrink,0,1);f("Hiss",hiss,0,1);f("Affection",automatic,0,1);f("Nip",playful,0,1);
        f("AutoToy",autoToy,0,5);f("ToySize",toySize,35,100);f("Naps",naps,0,1);
        f("Special",special,0,1);f("Eco",eco,0,1);f("Ring",ring,0,1);f("Typing",typing,0,1);
        f("Fullscreen",fullscreen,0,1);f("Roll",roll,0,1);f("SmallMenu",smallMenu,0,1);
        f("Wait",wait,0,1);f("Sound",sound,0,1);f("Gain",gain,0,100);f("Volume",volume,0,1);
        f("Effects",fx,0,1);f("Theme",theme,0,6);f("Light",light,0,1);f("Hotkey",hotkey,0,1);
        f("ColorMode",colorMode,0,2);f("Match",match,0,1);f("MenuLanguage",language,0,6);
    }
    bool set(const std::string& key,int value){
        bool found=false;
        each([&](const char* name,int& field,int lo,int hi){
            if(key==name&&value>=lo&&value<=hi){field=value;found=true;}
        });
        return found;
    }
};
struct PaintSet {
    using S=FoxStyle;
    uint32_t fur=S::Automatic,ear=S::Automatic,shadow=S::Automatic,highlight=S::Automatic;
    bool set()const{return fur<=0xffffff&&ear<=0xffffff;}
    static PaintSet tone(int i){
        auto c=S::outfitTone(i);
        return {c.fur,c.ear,i?c.shadow:S::Automatic,i?c.light:S::Automatic};
    }
    static std::string hex(uint32_t rgb){
        char b[16];std::snprintf(b,sizeof b,"#%06X",unsigned(rgb&0xffffff));return b;
    }
    std::string encode()const{
        if(!set())return {};
        std::string raw="SUCOLOR 1\nfur="+hex(fur)+"\near="+hex(ear)+"\n";
        if(shadow<=0xffffff&&highlight<=0xffffff)raw+="shadow="+hex(shadow)+"\nhighlight="+hex(highlight)+"\n";
        return raw;
    }
    bool decode(std::string raw){
        if(raw.size()>2048)return false;
        if(raw.rfind("\xef\xbb\xbf",0)==0)raw.erase(0,3);
        raw.erase(std::remove(raw.begin(),raw.end(),'\r'),raw.end());
        std::istringstream s(raw);std::string row;PaintSet c;
        if(!std::getline(s,row)||(row!="SUCOLOR 1"&&row!="FOXCOLOR 1"))return false;
        while(std::getline(s,row)){
            if(row.empty()||row[0]==';')continue;
            auto k=row.find('=');if(k==std::string::npos)return false;
            auto key=row.substr(0,k);uint32_t* dst=key=="fur"?&c.fur:key=="ear"?&c.ear:
                key=="shadow"?&c.shadow:key=="highlight"?&c.highlight:nullptr;
            if(!dst||*dst!=S::Automatic||!FoxPack::color(row.substr(k+1),*dst))return false;
        }
        if(!c.set()||(c.shadow==S::Automatic)!=(c.highlight==S::Automatic))return false;
        *this=c;return true;
    }
};
struct Looks {
    StyleBook book;
    std::array<PaintSet,9> coats{};
    FoxStyle style(int slot,const Settings& cfg)const{
        auto s=book.cards[book.current].look;
        if(!cfg.match)return s;
        int i=std::clamp(slot,0,7);
        auto& c=coats[cfg.colorMode==1?8:i];
        if(cfg.colorMode==0||!c.set())return s.forOutfit(i);
        s.rgb[FoxStyle::Fur]=c.fur;s.rgb[FoxStyle::Ear]=c.ear;
        s.shadeRGB=c.shadow;s.lightRGB=c.highlight;return s;
    }
    bool edit(int key,int value){
        if(key<0||key>17)return false;
        if(key<8&&(value<0||value>0xffffff))return false;
        if(key>=8&&key<16&&(value<FoxStyle::low[key-8]||value>FoxStyle::high[key-8]))return false;
        if(key>=16&&(value<0||value>(key==16?5:3)))return false;
        if(!book.edit())return false;
        auto& s=book.cards[book.current].look;
        if(key<8)s.rgb[key]=value;
        else if(key<16)s.value[key-8]=value;
        else if(key==16)s.pattern=value;
        else s.decoration=value;
        return true;
    }
};
}
