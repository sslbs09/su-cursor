#pragma once
#include <array>
#include <charconv>
#include <cstdio>
#include <ctime>
#include <string>
#include <string_view>

namespace macfox {
// Only a timestamp and a stable, allowlisted event number survive between runs.
// Do not include exception strings, paths, preferences or input data in this format.
enum class Event {
    Standalone, Linked, Exit, SettingsReady, ModelImported, ModelRejected,
    ModelFull, ModelWriteFailed, MissingModel, ModelRemoved, FileFailed,
    LoginFailed, ShortcutUnavailable, ManualCheck, ReminderCheck, ReleaseUnavailable,
    UpToDate, UpdateAvailable, DownloadRequested, OpenFailed, SaveFailed, Count
};
struct Journal {
    struct Record {std::time_t when; Event code;};
    static constexpr std::size_t limit=80;
    std::array<Record,limit> records{};
    std::size_t size=0,head=0;
    void add(std::time_t t,Event code){
        if(t<=0||t>253402300799LL||unsigned(code)>=unsigned(Event::Count))return;
        records[(head+size)%limit]={t,code};
        if(size==limit)head=(head+1)%limit;
        else ++size;
    }
    std::string format(bool readable)const{
        static constexpr const char* names[]={
            "launch.standalone","launch.linked","shutdown","panel.ready",
            "model.imported","model.rejected","model.limit","model.write_failed",
            "model.missing","model.removed","file.operation_failed",
            "login.failed","shortcut.unavailable","update.manual","update.reminder",
            "update.unavailable","update.current","update.available","download.requested",
            "link.open_failed","report.write_failed"
        };
        static_assert(sizeof(names)/sizeof(names[0])==unsigned(Event::Count));
        std::string out;
        for(std::size_t i=0;i<size;i++){
            auto entry=records[(head+i)%limit];
            unsigned id=unsigned(entry.code);
            if(!readable){
                out+=std::to_string(entry.when)+" "+std::to_string(id)+"\n";
                continue;
            }
            char date[32];
            auto tm=std::gmtime(&entry.when);
            if(tm&&std::strftime(date,sizeof date,"%Y-%m-%dT%H:%M:%SZ",tm)){
                out+=date;out+="  ";out+=names[id];out+='\n';
            }
        }
        return out;
    }
    void restore(std::string_view bytes){
        head=size=0;
        if(bytes.size()>limit*20)return;
        while(!bytes.empty()){
            auto end=bytes.find('\n');
            if(end==bytes.npos)break;
            auto line=bytes.substr(0,end);
            bytes.remove_prefix(end+1);
            auto split=line.find(' ');
            if(split==line.npos)continue;
            std::time_t stamp{};unsigned id{};
            auto time=std::from_chars(line.data(),line.data()+split,stamp);
            auto code=std::from_chars(line.data()+split+1,line.data()+end,id);
            if(time.ec==std::errc{}&&code.ec==std::errc{}&&
               time.ptr==line.data()+split&&code.ptr==line.data()+end&&id<unsigned(Event::Count))
                add(stamp,Event(id));
        }
    }
};
inline bool reminderDue(bool enabled,bool linked,std::time_t now,std::time_t previous){
    return enabled&&!linked&&now>0&&(previous<=0||previous>now||now-previous>=24*60*60);
}
}
