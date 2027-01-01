#pragma once
namespace packs {
constexpr int openLibrary=1901,openUpdate=1902,openHelp=1903;
constexpr size_t capacity=32;
void show();
void updater();
void help();
const wchar_t* helpTitle(){
    return localText(L"帮助与反馈",L"Help & feedback",L"ヘルプとご意見",L"Aide et avis",L"Ayuda y opinión",L"도움말 및 의견");
}
struct Entry {
    wstring file,name;
    PackPtr data;
};
Entry current;
wstring folder(){
    auto slash=ini.find_last_of(L"\\/");
    auto base=(slash==wstring::npos?L".":ini.substr(0,slash));
    auto standard=base+L"\\SuPacks",old=base+L"\\FoxPacks";
    return GetFileAttributesW(standard.c_str())==INVALID_FILE_ATTRIBUTES &&
           GetFileAttributesW(old.c_str())!=INVALID_FILE_ATTRIBUTES ? old : standard;
}
bool managed(const wstring& file){
    return ((file.size()==71&&file.substr(64)==L".supack")||(file.size()==72&&file.substr(64)==L".foxpack"))&&file.find_first_not_of(L"0123456789abcdef")==64;
}
bool writableDir(bool create){
    const auto path=folder();
    if(create&&!CreateDirectoryW(path.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
    DWORD a=GetFileAttributesW(path.c_str());
    return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY)&&!(a&FILE_ATTRIBUTE_REPARSE_POINT);
}
wstring digest(const std::string& raw){
    BCRYPT_ALG_HANDLE alg=nullptr;
    BCRYPT_HASH_HANDLE hash=nullptr;
    UCHAR bytes[32]{};wstring result;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
    if(BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0){
        if(BCryptHashData(hash,(PUCHAR)raw.data(),ULONG(raw.size()),0)>=0&&BCryptFinishHash(hash,bytes,32,0)>=0){
            for(auto b:bytes){result+=L"0123456789abcdef"[b>>4];result+=L"0123456789abcdef"[b&15];}
        }
        BCryptDestroyHash(hash);
    }
    BCryptCloseAlgorithmProvider(alg,0);return result;
}
Entry read(const wstring& path,std::string& raw,unsigned& line){
    line=0;
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(h==INVALID_HANDLE_VALUE)return {};
    BY_HANDLE_FILE_INFORMATION i{};DWORD n=0;bool ok=false;
    if(GetFileInformationByHandle(h,&i)&&!(i.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&
        !i.nFileSizeHigh&&i.nFileSizeLow&&i.nFileSizeLow<=FoxPack::maxBytes){
        raw.resize(i.nFileSizeLow);ok=ReadFile(h,raw.data(),i.nFileSizeLow,&n,nullptr)&&n==raw.size();
    }
    CloseHandle(h);if(!ok)return {};
    auto data=FoxPack::parse(raw,line);if(!data)return {};
    wchar_t name[49]{};
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,data->name.c_str(),-1,name,49))return {};
    for(auto ch:name)if((ch>=0x202a&&ch<=0x202e)||(ch>=0x2066&&ch<=0x2069))return {};
    auto id=digest(raw);
    if(id.size()!=64)return {};
    return {id+L".supack",name,std::move(data)};
}
Entry load(const wstring& file){
    if(!managed(file)||!writableDir(false))return {};
    unsigned line=0;std::string raw;
    auto item=read(folder()+L"\\"+file,raw,line);
    if(!item.data||item.file.compare(0,64,file,0,64))return {};
    item.file=file;
    return item;
}
void restore(){
    wchar_t buf[128]{};
    GetPrivateProfileStringW(L"FoxPacks",L"active",L"",buf,128,ini.c_str());
    wchar_t selected[128]{};
    GetPrivateProfileStringW(L"SuPacks",L"active",buf,selected,128,ini.c_str());
    current=load(selected);
    if(*selected&&wcscmp(selected,L"builtin")&&!current.data)recent::put(recent::PackMissing);
}
bool select(const Entry& item){
    if(!item.file.empty()&&(!managed(item.file)||!item.data))return false;
    if(!WritePrivateProfileStringW(L"SuPacks",L"active",item.file.empty()?L"builtin":item.file.c_str(),ini.c_str()))return false;
    current=item;return true;
}
std::vector<Entry> list(){
    std::vector<Entry> items;
    if(!writableDir(false))return items;
    WIN32_FIND_DATAW fd{};
    HANDLE it=FindFirstFileW((folder()+L"\\*pack").c_str(),&fd);
    if(it!=INVALID_HANDLE_VALUE){
        do {
            auto e=load(fd.cFileName);
            if(e.data)items.push_back(std::move(e));
        }while(items.size()<capacity&&FindNextFileW(it,&fd));
        FindClose(it);
    }
    std::sort(items.begin(),items.end(),[](const Entry& a,const Entry& b){return a.name<b.name||(a.name==b.name&&a.file<b.file);});
    return items;
}
enum Result{Added,Duplicate,Invalid,Full,IO};
Result install(const wstring& path,Entry& item,unsigned& line){
    std::string raw;
    item=read(path,raw,line);
    if(!item.data)return Invalid;
    if(!writableDir(true))return IO;
    if(load(item.file).data)return Duplicate;
    auto existing=load(item.file.substr(0,64)+L".foxpack");
    if(existing.data){item=std::move(existing);return Duplicate;}
    if(list().size()>=capacity)return Full;
    auto dest=folder()+L"\\"+item.file;
    HANDLE h=CreateFileW(dest.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return IO;
    DWORD n=0;
    bool ok=WriteFile(h,raw.data(),DWORD(raw.size()),&n,nullptr)&&n==raw.size()&&FlushFileBuffers(h);
    CloseHandle(h);
    if(!ok){DeleteFileW(dest.c_str());return IO;}
    return Added;
}
bool forget(const Entry& item){
    // A removed copy can be imported again from the file the user supplied.
    return !item.file.empty()&&item.file!=current.file&&load(item.file).data&&
        DeleteFileW((folder()+L"\\"+item.file).c_str());
}
const wchar_t* title(){
    return localText(L"狐狸与服装",L"Foxes & outfits",L"キツネと衣装",L"Renards et tenues",L"Zorros y trajes",L"여우와 의상");
}
const wchar_t* updates(){
    return localText(L"检查更新",L"Check updates",L"更新を確認",L"Mises à jour",L"Actualizar",L"업데이트 확인");
}
}
