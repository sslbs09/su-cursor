#pragma once
#include <array>
#include <string_view>
namespace macfox {
using Version=std::array<unsigned,3>;
inline bool releaseNumber(std::string_view text,Version& version){
    if(!text.empty()&&text.front()=='v')text.remove_prefix(1);
    for(int part=0;part<3;++part){
        unsigned value=0;
        if(text.empty()||text.front()<'0'||text.front()>'9')return false;
        while(!text.empty()&&text.front()>='0'&&text.front()<='9'){
            if(value>99999)return false;
            value=value*10+unsigned(text.front()-'0');
            text.remove_prefix(1);
        }
        version[part]=value;
        if(part==1&&text.empty()){version[2]=0;return true;}
        if(part==2)return text.empty();
        if(text.empty()||text.front()!='.')return false;
        text.remove_prefix(1);
    }
    return false;
}
}
