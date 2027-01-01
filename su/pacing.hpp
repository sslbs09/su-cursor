#pragma once
#include <algorithm>

// Input packets and the desktop position are not an atomic snapshot. A raw
// packet can be the first sign of motion even though the cursor has not yet
// advanced a pixel. Keep the regular 60 Hz timer for at most three follow-ups.
struct FramePacing {
    static constexpr double period=1./60;
    double probeUntil=-1,phase=0,typical=.002;
    double buttonAt=-1.;
    void button(double t){buttonAt=t;}
    // Delayed wakes on this system cluster on the first two timers after
    // a stationary click. Keep the original phase, compensating only in
    // that window. Movement cancels it. No polling or extra submit.
    double reserve(double target,double start,double finish)const{
        double elapsed=target-buttonAt;
        if(buttonAt<0 || elapsed<=.020 || elapsed>.045 || finish-start>=period)return target;
        return std::min(target,std::max({target-.0017,start+.0146,finish+.0125}));
    }
    // Only shorten a sleeping deadline. Don't insert frames into steady
    // animation, or let stationary raw packets keep the high-rate clock alive.
    bool resting=false,waitingStep=false;
    double onset(double now,double last,double due,bool moved)const{
        if(!resting && !(waitingStep && moved && now<=probeUntil))return due;
        return std::min(due,std::max(now,last+.004));
    }
    bool lastPacket=false;
    void packet(double now) {
        buttonAt=-1.;
        if(resting && probeUntil<0)waitingStep=true;
        lastPacket=true;
        if(probeUntil<0)probeUntil=now+2.5*period;
    }
    void reset(){resting=false;resetProbe();buttonAt=-1.;}
    void resetProbe(){waitingStep=false;probeUntil=-1;lastPacket=false;}
    double interval(double now,bool active,int idleHz){
        resting=false;
        if(active){resetProbe();return period;}
        buttonAt=-1.;
        if(!lastPacket && now>probeUntil)resetProbe();
        lastPacket=false;
        resting=now>=probeUntil;
        return resting?1./idleHz:period;
    }

    // Retain the long-run phase. Bound recovery so a late submit does not
    // trigger an immediate second render into the same refresh interval.
    double next(double start,double finish,double interval,bool restart) {
        if(restart || start-phase>=interval)phase=start;
        phase+=interval;
        double target=phase;
        if(interval<period){
            // High-refresh tracking: use absolute deadlines. Do not burst
            // after a slow update or reset phase for the alternating draw.
            return std::max(target,start+interval*.72);
        }
        if(interval==period){
            // Once the submit itself overran an entire refresh, abandon the
            // missed phase. Retiming from the return avoids an immediate
            // burst. Shorter delays recover gradually around the usual work
            // cost, including when the normal DPI workload is higher.
            const double cost=std::max(0.,finish-start);
            if(cost>=period)return phase=finish+period-.002;
            typical+=(cost-typical)*.125;
            target=std::max(target,start+period-.002);
            target=std::max(target,finish+std::max(.003,period-typical-.003));
            target=reserve(target,start,finish);
        }
        return target;
    }
};
