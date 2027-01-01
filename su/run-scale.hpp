#pragma once
#include <algorithm>
#include <cmath>

// Only change the orthographic projection, never the tracking integrator,
// render targets, DPI, collision radius or the configured follow distance.
struct RunScale {
    static constexpr float minimum=.90f;
    double release=0, amount=0;
    bool running=false;
    bool settling()const{return running?(amount<1||release<.10):amount>0;}
    float step(double dt,double gait,bool enabled,double menu=1.){
        dt=std::clamp(dt,0.,1./30.);
        if(!enabled){running=false;release=0;}
        else if(gait>=.68){running=true;release=.10;}
        else if(running&&gait<.34){
            release-=dt;
            if(release<=0)running=false;
        }else if(running)release=.10;
        const double goal=running?1.:0.;
        if(amount!=goal){
            amount+=(goal-amount)*(1.-std::exp(-(running?13.:10.)*dt));
            if(std::abs(goal-amount)<.002)amount=goal;
        }
        // The menu already shrinks the window. Use the smaller of the
        // two desired sizes, so menu avoidance never compounds the zoom.
        float scale=1.f-(1.f-minimum)*float(amount);
        return menu<1.?std::min(1.f,scale/float(std::max(.01,menu))):scale;
    }
};
