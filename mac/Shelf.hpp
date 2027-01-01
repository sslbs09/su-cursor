#pragma once
#include "supack.hpp"
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>

// The directory is resolved once from the user's Application Support folder.
// The display name supplied by a model never becomes a path.
namespace macfox {
struct Shelf {
    static constexpr int count=32;
    std::array<PackPtr,count> items{};
    std::string root;
    using Check=bool(*)(const std::string&);
    Check validName;
    explicit Shelf(std::string directory,Check check):root(std::move(directory)),validName(check){}
    std::string path(int i)const{return root+"/"+std::to_string(i+1)+".supack";}
    bool ready()const{
        struct stat st{};
        return !root.empty()&&!lstat(root.c_str(),&st)&&S_ISDIR(st.st_mode);
    }
    static bool bytes(const char* file,std::string& out){
        if(!file)return false;
        int fd=open(file,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
        if(fd<0)return false;
        struct stat st{};
        bool ok=!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<=FoxPack::maxBytes;
        if(ok){
            out.resize(size_t(st.st_size));
            size_t done=0;
            while(done<out.size()){
                auto n=read(fd,out.data()+done,out.size()-done);
                if(n<0&&errno==EINTR)continue;
                if(n<=0){ok=false;break;}
                done+=size_t(n);
            }
            char extra;
            ok=ok&&read(fd,&extra,1)==0;
        }
        close(fd);
        return ok;
    }
    PackPtr parse(const std::string& raw)const{
        unsigned line=0;
        auto data=FoxPack::parse(raw,line);
        return data&&validName(data->name)?data:PackPtr{};
    }
    void load(){
        items={};
        if(!ready())return;
        std::string raw;
        for(int i=0;i<count;i++)if(bytes(path(i).c_str(),raw))items[i]=parse(raw);
    }
    enum {Invalid=-1,Full=-2,WriteError=-3};
    int importFile(const char* file){
        std::string raw,previous;
        if(!bytes(file,raw))return Invalid;
        auto parsed=parse(raw);
        if(!parsed)return Invalid;
        if(root.empty()||(!ready()&&mkdir(root.c_str(),0700))||!ready())return WriteError;
        for(int i=0;i<count;i++){
            if(bytes(path(i).c_str(),previous)&&previous==raw){
                items[i]=parsed;return i;
            }
        }
        for(int i=0;i<count;i++){
            auto target=path(i);
            int fd=open(target.c_str(),O_CREAT|O_EXCL|O_WRONLY|O_NOFOLLOW|O_CLOEXEC,0600);
            if(fd<0){
                if(errno==EEXIST)continue;
                return WriteError;
            }
            size_t done=0;
            while(done<raw.size()){
                auto n=write(fd,raw.data()+done,raw.size()-done);
                if(n<0&&errno==EINTR)continue;
                if(n<=0)break;
                done+=size_t(n);
            }
            if(close(fd)||done!=raw.size()){unlink(target.c_str());return WriteError;}
            items[i]=parsed;
            return i;
        }
        return Full;
    }
};
}
