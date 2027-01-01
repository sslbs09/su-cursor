#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include <locale>

// Immutable, data-only rig. A Pose holds the version it was sampled with,
// including when the preview thread is finishing a frame after a switch.
struct FoxPack {
    enum Joint { Body, Head, Eyes, FrontL, FrontR, BackL, BackR, Count };
    struct Part {
        bool triangle=false;
        uint32_t color=0;
        float xyz[9]{};
    };
    std::array<std::vector<Part>,Count> joints;
    std::string name;
    bool fox=false;
    uint32_t fur=0x1000000,ear=0x1000000,iris=0x1000000;
    unsigned tris=0,ovals=0;
    static constexpr unsigned maxBytes=1024*1024, maxTriangles=6000, maxOvals=80;
    static bool color(const std::string& word,uint32_t& out){
        if(word.size()!=7||word[0]!='#')return false;
        uint32_t rgb=0;
        for(int i=1;i<7;++i){
            char c=word[i];int n=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;
            if(n<0)return false;
            rgb=rgb*16+n;
        }
        out=rgb;return true;
    }
    static std::shared_ptr<const FoxPack> parse(const std::string& bytes,unsigned& line){
        line=0;
        if(bytes.size()>maxBytes||bytes.find('\0')!=std::string::npos)return {};
        auto data=std::make_shared<FoxPack>();
        std::istringstream in(bytes.substr(bytes.compare(0,3,"\xef\xbb\xbf")==0?3:0));
        int joint=-1;
        std::string row;
        bool mode=false;
        while(std::getline(in,row)){
            ++line;
            if(!row.empty()&&row.back()=='\r')row.pop_back();
            if(line==1){if(row!="SUPACK 1"&&row!="FOXPACK 1")return {};continue;}
            if(row.size()>512)return {};
            std::istringstream s(row);s.imbue(std::locale::classic());
            std::string key,v;
            if(!(s>>key)||key[0]==';')continue;
            if(key=="name"){
                if(!data->name.empty()||row.rfind("name ",0)!=0)return {};
                data->name=row.substr(5);
                if(data->name.empty()||data->name.size()>96||data->name.front()==' '||data->name.back()==' ')return {};
                for(unsigned char c:data->name)if(c<32||c==127)return {};
                continue;
            }
            if(!(s>>v))return {};
            if(key=="mode"){
                if(mode||(v!="fox"&&v!="outfit"))return {};
                mode=true;data->fox=v=="fox";
            }else if(key=="part"){
                static constexpr const char* slots[]={"body","head","eyes","front-l","front-r","back-l","back-r"};
                joint=0;while(joint<Count&&v!=slots[joint])++joint;
                if(joint==Count)return {};
            }else if(key=="fur"||key=="ear"||key=="iris"){
                auto& target=key=="fur"?data->fur:key=="ear"?data->ear:data->iris;
                if(target<=0xffffff||!color(v,target))return {};
            }else if(key=="tri"||key=="oval"){
                Part p;
                if(joint<0||!color(v,p.color))return {};
                p.triangle=key=="tri";
                for(int i=0;i<9;i++){
                    auto& x=p.xyz[i];
                    if(!(s>>x)||!std::isfinite(x)||std::abs(x)>(!p.triangle&&i>=6?180.f:1.45f))return {};
                }
                if(p.triangle){
                    if(++data->tris>maxTriangles)return {};
                    float a[3],b[3];double n=0;
                    for(int i=0;i<3;++i){a[i]=p.xyz[i+3]-p.xyz[i];b[i]=p.xyz[i+6]-p.xyz[i];}
                    for(int i=0;i<3;++i){int j=(i+1)%3;double x=a[i]*b[j]-b[i]*a[j];n+=x*x;}
                    if(n<1e-15)return {};
                }else{
                    if(++data->ovals>maxOvals)return {};
                    for(int i=3;i<6;++i)if(p.xyz[i]<.004f||p.xyz[i]>.95f)return {};
                }
                data->joints[joint].push_back(p);
            }else return {};
            if(s>>key)return {};
        }
        if(!mode||data->name.empty()||data->joints[Body].empty()||
           (data->fox&&data->joints[Head].empty())||(!data->fox&&!data->joints[Eyes].empty()))return {};
        return data;
    }
};
using PackPtr=std::shared_ptr<const FoxPack>;
