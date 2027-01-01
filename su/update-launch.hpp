#pragma once
namespace packs {
HANDLE updateJob=nullptr,helpJob=nullptr,noticeJob=nullptr;
void closeHelpers(){
    for(auto job:{updateJob,helpJob,noticeJob})if(job)CloseHandle(job);
}
bool foreground(HANDLE& job){
    if(!job)return false;
    if(WaitForSingleObject(job,0)==WAIT_OBJECT_0){
        CloseHandle(job);job=nullptr;return false;
    }
    AllowSetForegroundWindow(GetProcessId(job));
    EnumWindows([](HWND h,LPARAM user)->BOOL{
        DWORD pid=0;GetWindowThreadProcessId(h,&pid);
        if(pid==DWORD(user)&&IsWindowVisible(h)){ShowWindow(h,SW_RESTORE);SetForegroundWindow(h);return FALSE;}
        return TRUE;
    },GetProcessId(job));
    return true;
}
// Each role has its own image so a pending notice never blocks manual checks.
bool launch(HANDLE& job,const wchar_t* file,const wchar_t* role){
    HRSRC r=FindResourceW(nullptr,MAKEINTRESOURCEW(211),RT_RCDATA);
    if(!r)return false;
    auto data=LockResource(LoadResource(nullptr,r));
    DWORD bytes=SizeofResource(nullptr,r);
    if(!data||!bytes)return false;
    wchar_t path[32768]{};
    if(!GetModuleFileNameW(nullptr,path,32768))return false;
    wstring dir=wstring(path).substr(0,wstring(path).find_last_of(L'\\'))+L"\\.su-cursor-update";
    if(!CreateDirectoryW(dir.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
    auto attr=GetFileAttributesW(dir.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return false;
    const auto exe=dir+L"\\"+file;
    GUID id{};if(FAILED(CoCreateGuid(&id)))return false;
    wchar_t guid[64]{};StringFromGUID2(id,guid,64);
    auto part=dir+L"\\"+guid+L".tmp";
    HANDLE out=CreateFileW(part.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(out==INVALID_HANDLE_VALUE)return false;
    DWORD wrote=0;bool ok=WriteFile(out,data,bytes,&wrote,nullptr)&&wrote==bytes&&FlushFileBuffers(out);
    CloseHandle(out);
    if(!ok||!MoveFileExW(part.c_str(),exe.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(part.c_str());return false;
    }
    wstring args=L"\""+exe+L"\" "+std::to_wstring(GetCurrentProcessId())+L" "+std::to_wstring(UINT_PTR(owner))+L" "+
       std::to_wstring(languageId)+L" \""+ini+L"\" "+(opt.light?L"light":L"dark")+L" "+role;
    STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION proc{};
    if(!CreateProcessW(exe.c_str(),args.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&proc))return false;
    CloseHandle(proc.hThread);job=proc.hProcess;
    return true;
}
void updater(){
    if(parent||foreground(updateJob))return;
    if(launch(updateJob,L"Check.exe",L"check")){recent::put(recent::UpdateStarted);return;}
    recent::put(recent::HelperFailed);
    MessageBoxW(panel,localText(L"无法启动更新。请将程序解压到可写的文件夹。",L"Extract the app to a writable folder first.",L"書き込み可能な場所に展開してください。",L"Décompressez dans un dossier accessible.",L"Extrae los archivos en una carpeta con escritura.",L"쓰기 가능한 폴더에 압축을 풀어 주세요."),updates(),MB_ICONWARNING);
}
void help(){
    if(foreground(helpJob))return;
    if(launch(helpJob,L"Help.exe",parent?L"linked":L"help")){recent::put(recent::HelpOpened);return;}
    recent::put(recent::HelperFailed);
    wstring msg=localText(L"请将程序解压到可写的文件夹。",L"Extract to a writable folder.",L"書き込み可能な場所に展開してください。",L"Décompressez dans un dossier accessible.",L"Extrae en una carpeta con escritura.",L"쓰기 가능한 폴더에 압축을 풀어 주세요.");
    msg+=L"\n\nNeatb   ·   X @xsxsslbs   ·   B站 新手星\n1598184627@qq.com";
    MessageBoxW(panel,msg.c_str(),helpTitle(),MB_ICONWARNING);
}
void checkReminder(){
    if(!recent::reminders())return;
    DWORD stamp=recent::seconds();
    if(!recent::due(stamp,GetPrivateProfileIntW(L"su-reminders",L"last",0,ini.c_str())))return;
    if(!WritePrivateProfileStringW(L"su-reminders",L"last",std::to_wstring(stamp).c_str(),ini.c_str())||
       !launch(noticeJob,L"Notice.exe",L"remind"))recent::put(recent::HelperFailed);
}
void report(WPARAM sender,LPARAM code){
    if(parent)return;
    if(code>=recent::NoUpdate&&code<=recent::Installing){
        if(updateJob&&sender==GetProcessId(updateJob))recent::put(recent::Event(code));
        return;
    }
    if(code<recent::ReminderFailed||code>recent::ReminderNew||!noticeJob||sender!=GetProcessId(noticeJob))return;
    recent::put(recent::Event(code));
    CloseHandle(noticeJob);noticeJob=nullptr;
    if(code!=recent::ReminderNew||!recent::reminders())return;
    auto alert=tray;
    alert.uFlags=NIF_INFO;alert.dwInfoFlags=NIIF_INFO|NIIF_RESPECT_QUIET_TIME;
    wcscpy_s(alert.szInfoTitle,L"su-cursor");
    wcsncpy_s(alert.szInfo,localText(L"发现新版本。点此查看，再决定是否安装。",L"New version available. Click to review before installing.",
        L"新しいバージョンがあります。クリックして確認できます。",L"Nouvelle version disponible. Cliquez pour la consulter.",
        L"Nueva versión disponible. Pulsa para revisarla.",L"새 버전이 있어요. 클릭하여 확인하세요."),_TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY,&alert);
}
}
