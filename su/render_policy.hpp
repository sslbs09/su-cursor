#pragma once
// ThreadPowerThrottling payload in the Windows SDK. Older MinGW headers
// declare the information class but omit THREAD_POWER_THROTTLING_STATE.
struct RenderPolicy {
    struct State { ULONG version=1,control=0,enabled=0; };
    static constexpr ULONG executionSpeed=1;
    static_assert(sizeof(State)==3*sizeof(ULONG));
    bool active=false,available=true,plugged=false,checked=false;
    double lastUse=-1;
    bool raised=false;
    void scheduling(bool interactive){
        HANDLE th=GetCurrentThread();
        if(raised&&!interactive){
            if(GetThreadPriority(th)!=THREAD_PRIORITY_ABOVE_NORMAL||
               SetThreadPriority(th,THREAD_PRIORITY_NORMAL))raised=false;
        } else if(!raised&&interactive&&GetThreadPriority(th)==THREAD_PRIORITY_NORMAL){
            raised=SetThreadPriority(th,THREAD_PRIORITY_ABOVE_NORMAL)!=0;
        }
    }
    void supply(){
        SYSTEM_POWER_STATUS status{};
        plugged=GetSystemPowerStatus(&status)&&status.ACLineStatus==1&&
                status.SystemStatusFlag==0;
        if(!plugged)stop();
    }
    void set(bool want){
        if(!want&&raised)scheduling(false);
        if(want==active || !available)return;
        HANDLE thread=GetCurrentThread();
        State prior;
        if(!GetThreadInformation(thread,ThreadPowerThrottling,&prior,sizeof prior)
           || prior.version!=1 || prior.control!=(active?executionSpeed:0) || prior.enabled!=0){
            // Respect an existing or externally changed thread policy.
            active=false;
            available=false;
            return;
        }
        State next;
        next.control=want?executionSpeed:0;
        if(SetThreadInformation(thread,ThreadPowerThrottling,&next,sizeof next)){
            active=want;
            if(active)scheduling(true);
        }
        else if(want)available=false;
    }
    void update(double t,bool interactive,bool interaction,bool economy){
        if(!checked){checked=true;supply();}
        if(interaction)lastUse=t;
        // A local one-step boost only on AC during input or a cue. Never raise process
        // priority or change affinity or global timer resolution.
        set(plugged && !economy && interactive && t-lastUse<.65);
    }
    void stop(){lastUse=-1;set(false);}
};
