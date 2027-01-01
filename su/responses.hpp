#pragma once
// Process-local effects. No audio file, capture device, keyboard content or
// global pointer scheme is needed. Suppress audio unless explicitly enabled.
struct SoundBank : CueAudio {
    std::vector<unsigned char> waves[6];
    double after=0;
    int level=-1;
    void stop(){
        if(level>=0)PlaySoundW(nullptr,nullptr,0);
        level=-1;
    }
    void play(int cue,double t,int gain){
        if(!cue||!gain||t<after||cue==Life::Wait)return;
        int k=cue==1?0:cue==2?1:cue==Life::Purr?2:cue==Life::Tumble?3:
              cue==Life::Voice||cue==Life::Heal?4:5;
        if(level!=gain){
            stop();for(auto& b:waves)b.clear();level=gain;
        }
        if(waves[k].empty())make(waves[k],k,gain);
        PlaySoundW(reinterpret_cast<LPCWSTR>(waves[k].data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT|SND_NOSTOP);
        after=t+.103;
    }
} sounds;

// Read only the endpoint's scalar level. Catch changes of default audio device
// without polling COM on the UI/render thread. No thread at default settings.
struct LevelReader {
    std::atomic<int> value{-1};
    HANDLE stopSignal=nullptr,thread=nullptr;
    int prior=-1;
    static DWORD WINAPI watch(void* arg){
        auto& self=*static_cast<LevelReader*>(arg);
        if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 1;
        IMMDeviceEnumerator* devices=nullptr;
        if(SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&devices)))){
            do{
                IMMDevice* dev=nullptr;
                if(SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&dev))){
                    IAudioEndpointVolume* gain=nullptr;
                    if(SUCCEEDED(dev->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_INPROC_SERVER,nullptr,(void**)&gain))){
                        float amount=0;BOOL mute=FALSE;
                        if(SUCCEEDED(gain->GetMasterVolumeLevelScalar(&amount))&&SUCCEEDED(gain->GetMute(&mute)))
                            self.value=mute?0:int(100*amount+.5);
                        gain->Release();
                    }
                    dev->Release();
                }
            }while(WaitForSingleObject(self.stopSignal,380)==WAIT_TIMEOUT);
            devices->Release();
        }
        CoUninitialize();return 0;
    }
    void enable(bool on){
        if(on&&!thread){
            stopSignal=CreateEventW(nullptr,TRUE,FALSE,nullptr);
            if(stopSignal)thread=CreateThread(nullptr,0,watch,this,0,nullptr);
            if(!thread&&stopSignal){CloseHandle(stopSignal);stopSignal=nullptr;}
        }else if(!on&&thread){
            SetEvent(stopSignal);WaitForSingleObject(thread,INFINITE);CloseHandle(thread);CloseHandle(stopSignal);
            thread=stopSignal=nullptr;prior=-1;value=-1;
        }
    }
    bool changed(){
        int next=value.load();bool yes=prior>=0&&next>=0&&prior!=next;prior=next;return yes;
    }
} levels;
bool hasKey=false;
void hotkey(bool on){
    if(on&&!hasKey)hasKey=RegisterHotKey(owner,119,MOD_NOREPEAT|MOD_ALT|MOD_CONTROL|MOD_SHIFT,'C');
    if(!on&&hasKey){UnregisterHotKey(owner,119);hasKey=false;}
}
// Opt-in only via the portable UI. Never replace an entry owned by another copy.
int loginState(int request=-1){
    if(parent)return -1;
    const auto key=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    const auto value=L"su-cursor";
    wchar_t file[32768]{},old[32768]{};
    if(!GetModuleFileNameW(nullptr,file,32768))return -1;
    wstring cmd=L"\""+wstring(file)+L"\"";
    DWORD bytes=sizeof old;
    auto status=RegGetValueW(HKEY_CURRENT_USER,key,value,RRF_RT_REG_SZ,nullptr,old,&bytes);
    if(status!=ERROR_FILE_NOT_FOUND&&(status!=ERROR_SUCCESS||cmd!=old))return -1;
    int current=status==ERROR_SUCCESS;
    if(request<0||request==current)return current;
    if(request&&cmd.size()>257)return -1;
    auto rc=request?RegSetKeyValueW(HKEY_CURRENT_USER,key,value,REG_SZ,cmd.c_str(),DWORD(2*cmd.size()+2)):
                    RegDeleteKeyValueW(HKEY_CURRENT_USER,key,value);
    return rc==ERROR_SUCCESS?request:-1;
}
