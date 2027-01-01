#pragma once
#include <algorithm>

// The pose and the desktop layer have different costs. At 120 Hz and above,
// present the latest location each tick and prepare the next full pose
// after the intervening submit. This is single-threaded. Pose pixels are
// always painted at the current DPI, never scaled or morphed.
struct Tracking {
    int hz=60,actionHz=60;
    bool entering=false, fast=false, prepared=false;
    double through=-1,paintCost=0;
    void reset(){entering=false;fast=false;prepared=false;through=-1;paintCost=0;}
    void refresh(unsigned rate){
        hz=rate>=90 && rate<=1000?int(std::min(180u,rate)):60;
        // Use whole display intervals for high refresh. Keep ordinary
        // pointer tracking and its lower-cost intermediate submits separate.
        actionHz=rate>=70 && rate<=1000?int(rate/((rate+179)/180)):60;
        reset();
    }
    double tick(double t,double speed,double regular,bool eligible,bool acting=false){
        if(acting && regular==1./60){
            reset();
            return 1./actionHz;
        }
        if(!eligible || hz==60 || regular!=1./60){
            reset();
            return regular;
        }
        // Stay on the 60 Hz path while travelling roughly 1-2 px per frame.
        if(speed>(fast?103.:135.))through=t+.13;
        if(t>through){reset();return regular;}
        entering=!fast;fast=true;
        return 1./hz;
    }
    // The first frame of a burst and input edges paint synchronously.
    // A prepared frame is presented only once as a fresh pose.
    bool canReuse(bool shown,bool sameSize,int edges)const{
        return fast&&!entering&&hz>=120&&shown&&sameSize&&edges==0;
    }
};
