// Run the policy state machine on a stub. No host input or OS policy writes.
#include <cstdint>
#include <cstring>
#include <cassert>
#include <cstdio>
using ULONG=std::uint32_t;
using HANDLE=void*;
struct SYSTEM_POWER_STATUS{int ACLineStatus=1,SystemStatusFlag=0;} status;
enum { ThreadPowerThrottling };
enum { THREAD_PRIORITY_NORMAL=0, THREAD_PRIORITY_ABOVE_NORMAL=1 };
static int priority=0;
static int GetThreadPriority(HANDLE){return priority;}
static int SetThreadPriority(HANDLE,int n){priority=n;return 1;}
static ULONG observed[3]={1,0,0};
static int updates=0;
static bool support=true;
static HANDLE GetCurrentThread(){return nullptr;}
static bool GetSystemPowerStatus(SYSTEM_POWER_STATUS* p){*p=status;return true;}
static bool GetThreadInformation(HANDLE,int,void* p,ULONG n){
    if(!support)return false;
    assert(n==sizeof observed);
    std::memcpy(p,observed,n);return true;
}
static bool SetThreadInformation(HANDLE,int,const void* p,ULONG n){
    assert(n==sizeof observed);
    std::memcpy(observed,p,n);
    ++updates;
    return true;
}
#include "render_policy.hpp"
int main(){
    RenderPolicy r;
    auto run=[&](double t,bool active,bool event,bool eco,bool high){
        r.update(t,active,event,eco);
        assert(priority==int(high));
        assert(r.active==high && observed[0]==1 && observed[1]==unsigned(high) && observed[2]==0);
    };
    run(0,false,false,false,false);
    run(1,true,true,false,true);
    run(1.3,true,false,false,true);
    assert(updates==1);
    run(1.7,true,false,false,false);
    run(2,true,true,true,false);
    run(3,true,true,false,true);
    status.ACLineStatus=0;r.supply();
    assert(!r.active);
    run(4,true,true,false,false);
    status.ACLineStatus=255;r.supply();
    run(5,true,true,false,false);
    status={1,1};r.supply();
    run(6,true,true,false,false);
    status={1,0};r.supply();
    run(7,true,true,false,true);
    r.stop();
    run(7.1,true,false,false,false);
    run(7.2,true,true,false,true);
    run(7.3,false,false,false,false);
    priority=2;
    r.update(10,true,true,false);
    assert(r.active && !r.raised && priority==2);
    r.stop();assert(priority==2);
    priority=0;
    r.update(12,true,true,false);assert(priority==1);
    priority=-1;r.stop();assert(priority==-1);
    priority=0;
    int prior=updates;
    observed[1]=1;observed[2]=1;
    RenderPolicy external;external.update(1,true,true,false);
    assert(!external.active && observed[2]==1 && prior==updates);
    support=false;
    RenderPolicy unsupported;unsupported.update(1,true,true,false);
    assert(!unsupported.active && prior==updates);
    puts("PASS AC interactive hint, timeout, economy, battery, power saver, pause, idle, existing/supported policy");
}
