#pragma once
// Local journal schema shared with update/SupportData.cs. No free text, paths,
// input data or per-frame metrics. Only the host's UI thread appends records.
namespace recent {
enum Event : DWORD {
    Started=1,Linked=2,Ready=3,Stopped=4,WindowFailed=5,TimerFailed=6,WaitFailed=7,
    SaveFailed=8,SaveRecovered=9,StampFailed=10,InputFailed=11,GpuFailed=12,GpuReady=13,
    GpuFallback=14,HotkeyBusy=15,
    PackMissing=20,PackImported=21,PackDuplicate=22,PackInvalid=23,PackFull=24,
    PackWriteFailed=25,PackApplied=26,PackRemoved=27,PackRemoveFailed=28,
    UpdateStarted=30,UpdateReady=31,HelperFailed=32,HelpOpened=33,
    NoUpdate=40,NewVersion=41,NoRelease=42,NetworkFailed=43,PackageRejected=44,
    UpdateFailed=45,Installing=46,ReminderFailed=47,ReminderCurrent=48,ReminderNew=49
};
struct Record { DWORD stamp, event; };
static_assert(sizeof(Record)==8);
constexpr DWORD capacity=128;
inline wstring path;
inline DWORD seconds(){
    FILETIME t;GetSystemTimeAsFileTime(&t);
    return DWORD((((ULONGLONG)t.dwHighDateTime<<32)|t.dwLowDateTime)/10000000ULL-11644473600ULL);
}
inline void put(Event event){
    if(path.empty())return;
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,nullptr,
                         OPEN_ALWAYS,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(h==INVALID_HANDLE_VALUE)return;
    BY_HANDLE_FILE_INFORMATION info{};
    constexpr char header[]="SUR1";
    DWORD count=0;
    if(GetFileInformationByHandle(h,&info)&&info.nNumberOfLinks==1&&
       !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))&&
       !info.nFileSizeHigh&&info.nFileSizeLow<=4+capacity*sizeof(Record)){
        char signature[4]{};
        bool valid=info.nFileSizeLow==0 ?
            WriteFile(h,header,4,&count,nullptr)&&count==4 :
            ReadFile(h,signature,4,&count,nullptr)&&count==4&&!memcmp(signature,header,4);
        if(valid){
            DWORD n=info.nFileSizeLow<4?0:(info.nFileSizeLow-4)/sizeof(Record);
            if(n==capacity){
                Record tail[capacity/2];
                SetFilePointer(h,4+sizeof(tail),nullptr,FILE_BEGIN);
                valid=ReadFile(h,tail,sizeof(tail),&count,nullptr)&&count==sizeof(tail);
                SetFilePointer(h,4,nullptr,FILE_BEGIN);
                valid=valid&&WriteFile(h,tail,sizeof(tail),&count,nullptr)&&count==sizeof(tail);
                n=capacity/2;
            }
            Record row{seconds(),event};
            if(valid&&SetFilePointer(h,4+n*sizeof(row),nullptr,FILE_BEGIN)!=INVALID_SET_FILE_POINTER&&
               WriteFile(h,&row,sizeof(row),&count,nullptr)&&count==sizeof(row))SetEndOfFile(h);
        }
    }
    CloseHandle(h);
}
inline bool reminders(){
    return GetPrivateProfileIntW(L"su-reminders",L"enabled",0,ini.c_str())==1;
}
inline bool due(DWORD now,DWORD last){
    return last>now||now-last>=86400u;
}
}
