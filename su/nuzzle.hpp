#pragma once
#include "sequence.hpp"

// Opt-in only. Count completed strokes, never ordinary clicks or a preview.
// Arm on a real Purr and require a quiet release. New input disarms it.
struct NuzzlePlay {
    bool armed=false;
    unsigned turns=0;
    double next=0;
    bool consider(double t,bool enabled,bool stroke,bool active,bool blocked,double idle){
        if(!enabled){armed=false;turns=0;return false;}
        if(stroke)armed=t>=next&&!blocked;
        if(blocked){armed=false;return false;}
        if(!armed||active)return false;
        armed=false;
        if(idle<.30||++turns<3)return false;
        turns=0;next=t+45;
        return true;
    }
    static int facing(double x,double fox,double left,double right,int size){
        if(x<left+size*.70)return -1;
        if(x>right-size*.70)return 1;
        return x>=fox?1:-1;
    }
    // The underlying follow spring is never snapped to the cursor. Keep the
    // same contact point through a release, even if the mouse has moved away.
    static int center(int rest,double target,double offset,double amount,int lo,int hi){
        double desired=std::clamp(target-offset,double(lo),double(std::max(lo,hi)));
        return int(std::lround(rest+(desired-rest)*amount));
    }
};

// Only a completed gesture can start an automatic cuddle. A manual demo,
// normal mouse click, interrupted spin or a nip on this turn consumes none.
struct CuddlePlay {
    bool armed=false;
    int turn=0;
    int consider(bool enabled,bool stroke,bool active,bool blocked,double idle){
        if(!enabled||blocked){armed=false;return 0;}
        if(stroke)armed=true;
        if(!armed||active)return 0;
        armed=false;
        if(idle<.30)return 0;
        constexpr int moves[]={Sequence::Cheek,Sequence::Boop,Sequence::Hug};
        int k=moves[turn];turn=(turn+1)%3;return k;
    }
};

// Activity is measured within a fixed patch around the initial contact.
// Never steer, warp or capture the user's cursor. Gentle motion does not
// feed the ordinary wiggle recognizer while the fox waits for a belly rub.
struct BellyTouch {
    double level=0;
    bool sample(double dt,int size,double offsetX,double offsetY,double dx,double dy,bool busy){
        const double rx=std::max(15.,size*.154),ry=std::max(12.,size*.112);
        if(busy||offsetX*offsetX/(rx*rx)+offsetY*offsetY/(ry*ry)>1){
            level=0;return false;
        }
        const double step=std::clamp(dt,.001,.065);
        const double distance=std::hypot(dx,dy)/std::max(70,size);
        level=std::min(1.,level*std::exp(-step/.25)+std::min(.34,distance*4.9));
        return true;
    }
};
