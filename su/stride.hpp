#pragma once
#include "render.hpp"
namespace pet3d {
// Positive Z is the direction of travel. During support the sole must
// travel BACK relative to the shoulder. A lifted foot recovers forward.
// Interpolate the four touchdown times, not the resulting Cartesian feet:
// a mix of two feet can skate or float throughout a change of gait.
struct Footfall {float forward, lift, pitch;};
struct Stride {
    float cycles,run;
    static float wrap(float x){return x-std::floor(x);}
    float touch(bool front,bool right)const{
        if(front)return right?.5f-.19f*run:.19f*run;
        return right?1.f-.22f*run:.5f+.16f*run;
    }
    float support()const{return .50f-.29f*run;}
    Footfall paw(bool front,bool right)const{
        float u=wrap(cycles-touch(front,right)),stance=support();
        float half=.175f+.14f*run;
        // Keep room for both pads at the gathered suspension. The support
        // distance, touchdown offsets and duty factor stay unchanged.
        float bias=(front?.024f:-.024f)*run;
        if(u<=stance)return {bias+half*(1-2*u/stance),0,0};
        // Parabolic toe-off and landing. Match the velocity of the support
        // stroke at both ends. Between them the carpus folds under the body.
        float swing=(u-stance)/(1-stance);
        // The faster the paw retracts, the earlier its carpus folds.
        float back=.155f-.119f*run;
        float extra=half*back*(1-stance)/stance;
        float extent=half+extra;
        float fwd;
        if(swing<back){
            float k=1-swing/back;
            fwd=-extent+extra*k*k;
        }else if(swing>1-back){
            float k=1-(1-swing)/back;
            fwd=extent-extra*k*k;
        }else{
            float t=(swing-back)/(1-2*back);
            fwd=extent*(2*t*t*(3-2*t)-1);
        }
        float arc=4*swing*(1-swing);
        float h=arc*arc;
        float curl=(front?-.46f:-.33f)+.62f*swing;
        return {bias+fwd,(.108f+run*(front?.077f:.052f))*h,h*curl*(.55f+.45f*run)};
    }
    // Load the shoulders first, then the haunches. Small staggered support
    // impulses leave a gathered and an extended suspension each cycle.
    float shoulder()const{return -cosWave(2*pi*(cycles-.355f));}
    float haunch()const{return -cosWave(2*pi*(cycles-.825f));}
};
}