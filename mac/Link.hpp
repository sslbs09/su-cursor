#pragma once
#include <string_view>
#include <array>

namespace macfox {
// Same stdin/stdout protocol as the Windows host. Reject a malformed line
// completely, even if its trailing bytes happen to spell a valid command.
struct Link {
    enum Request { None,Open,Pause,Resume,Quit,Birthday,Anniversary,Festival };
    std::array<double,3> expires{};
    char line[32]{};
    size_t used=0;
    bool discard=false;
    Request feed(char c){
        if(c!='\n'){
            if(c=='\r')return None;
            if(c<'a'||c>'z'||used==sizeof line)discard=true;
            else line[used++]=c;
            return None;
        }
        std::string_view value(line,discard?0:used);
        discard=false;used=0;
        return value=="settings"?Open:value=="pause"?Pause:value=="resume"?Resume:
               value=="quit"?Quit:value=="birthday"?Birthday:value=="anniversary"?Anniversary:
               value=="festival"?Festival:None;
    }
    void queue(Request r,double time){
        if(r>=Birthday&&r<=Festival)expires[r-Birthday]=time+60;
    }
    int pop(double time){
        for(int i=0;i<3;++i)if(expires[i]>time){
            expires[i]=0;return i+1;
        }
        return 0;
    }
};
}
