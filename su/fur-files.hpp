#pragma once
// SUCOLOR 1 is data, not a script. UTF-8 filenames are only used as display
// labels. Read once on entering the page, or when explicitly asked to refresh.
struct FurFiles {
    struct Entry {wstring name;Coat coat;};
    std::vector<Entry> items;
    static constexpr size_t limit=60;
    int skipped=0;
    bool unavailable=false;
    static wstring folder(){
        auto path=ini.substr(0,ini.find_last_of(L"\\/")+1);
        if(path.empty())path=L".\\";
        auto standard=path+L"SuColors",old=path+L"FoxColors";
        return GetFileAttributesW(standard.c_str())==INVALID_FILE_ATTRIBUTES &&
               GetFileAttributesW(old.c_str())!=INVALID_FILE_ATTRIBUTES ? old : standard;
    }
    static bool directory(bool create){
        auto path=folder();
        if(create)CreateDirectoryW(path.c_str(),nullptr);
        DWORD a=GetFileAttributesW(path.c_str());
        return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY)&&!(a&FILE_ATTRIBUTE_REPARSE_POINT);
    }
    static std::string encode(Coat c){
        wstring s=L"SUCOLOR 1\nfur="+Coat::hex(c.fur)+L"\near="+Coat::hex(c.ear)+L"\n";
        if(c.shadow!=FoxStyle::Automatic)
            s+=L"shadow="+Coat::hex(c.shadow)+L"\nhighlight="+Coat::hex(c.light)+L"\n";
        return std::string(s.begin(),s.end());
    }
    static bool decode(const std::string& data,Coat& out){
        if(data.empty()||data.size()>1024||data.find('\0')!=std::string::npos)return false;
        std::istringstream input(data.substr(data.compare(0,3,"\xef\xbb\xbf")==0?3:0));
        std::string line;
        unsigned mask=0;
        Coat c;
        while(std::getline(input,line)){
            if(!line.empty()&&line.back()=='\r')line.pop_back();
            if(line.empty())continue;
            if(!mask){if(line!="SUCOLOR 1"&&line!="FOXCOLOR 1")return false;mask=1;continue;}
            auto eq=line.find('=');
            if(eq==std::string::npos)return false;
            std::string key=line.substr(0,eq);
            unsigned bit=key=="fur"?2:key=="ear"?4:key=="shadow"?8:key=="highlight"?16:0;
            if(!bit||(mask&bit))return false;
            mask|=bit;
            uint32_t& val=bit==2?c.fur:bit==4?c.ear:bit==8?c.shadow:c.light;
            if(!Coat::readHex(wstring(line.begin()+eq+1,line.end()),val))return false;
        }
        if(mask!=7&&mask!=31)return false;
        out=c;return true;
    }
    static bool read(const wstring& path,Coat& c){
        HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
            FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        char buf[1025];DWORD n=0;BY_HANDLE_FILE_INFORMATION info{};
        bool ok=GetFileInformationByHandle(f,&info)&&!(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&
            !info.nFileSizeHigh&&info.nFileSizeLow<=1024&&ReadFile(f,buf,sizeof buf,&n,nullptr)&&n==info.nFileSizeLow;
        CloseHandle(f);
        return ok&&decode(std::string(buf,n),c);
    }
    void load(){
        items.clear();skipped=0;unavailable=false;
        if(!directory(false)){
            auto attributes=GetFileAttributesW(folder().c_str());
            unavailable=attributes!=INVALID_FILE_ATTRIBUTES||GetLastError()!=ERROR_FILE_NOT_FOUND;
            return;
        }
        WIN32_FIND_DATAW f{};
        wstring base=folder()+L"\\";
        HANDLE h=FindFirstFileW((base+L"*color").c_str(),&f);
        if(h==INVALID_HANDLE_VALUE){unavailable=GetLastError()!=ERROR_FILE_NOT_FOUND;return;}
        do{
            wstring file=f.cFileName;
            auto ext=file.find_last_of(L'.');
            if(ext==wstring::npos||(_wcsicmp(file.c_str()+ext,L".sucolor")&&_wcsicmp(file.c_str()+ext,L".foxcolor")))continue;
            if(items.size()>=limit){++skipped;break;}
            if((f.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))||
               ext==0||f.nFileSizeHigh||f.nFileSizeLow>1024){
                ++skipped;continue;
            }
            auto name=file.substr(0,ext);
            if(name.size()>4&&name.compare(0,4,L"Fox-")==0)name.erase(0,4);
            if(name.size()>3&&name.compare(0,3,L"Su-")==0)name.erase(0,3);
            Coat c;
            if(name.size()>24||!StyleBook::printable(name)||!read(base+file,c)){++skipped;continue;}
            items.push_back({name,c});
        }while(FindNextFileW(h,&f));
        FindClose(h);
        std::sort(items.begin(),items.end(),[](const auto& a,const auto& b){return a.name<b.name;});
    }
    bool save(const wstring& name,Coat c){
        if(!c.set()||items.size()>=limit||name.empty()||name.size()>24||!StyleBook::printable(name)||
           name.find_first_of(L"\\/:*?\"<>|")!=wstring::npos||name.front()==L' '||name.back()==L' '||name.back()==L'.'||
           !directory(true))return false;
        wstring path=folder()+L"\\Su-"+name+L".sucolor";
        auto data=encode(c);
        HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        DWORD n=0;bool ok=WriteFile(f,data.data(),DWORD(data.size()),&n,nullptr)&&n==data.size();
        return CloseHandle(f)&&ok;
    }
};
