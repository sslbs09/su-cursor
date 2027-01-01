#include "life.hpp"
#include "motion.hpp"
#include <cassert>
#include <cstdio>
int main(){
    Life a;
    int hits=0;
    for(int i=0;i<120;i++){
        if(a.update(i/60.,i/10%2?3:-3,1,0,0,0,false,false,false,true,true,0,false)==Life::Purr)hits++;
    }
    assert(hits==1);
    Life roll;
    roll.update(2,0,1,0,0,1,false,false,false,true,true,0,true);
    assert(roll.sign==-1&&roll.cue==Life::Roll);
    roll.update(2.4,0,1,0,0,-1,false,false,false,true,true,0,true);
    roll.update(2.6,0,1,0,0,0,false,false,false,true,true,0,true);
    assert(roll.sign==1&&roll.cue==Life::Roll);
    Life b;
    for(int i=0;i<150;i++){
        b.update(i/60.,i%2?2:-2,1,0,0,0,false,false,false,true,true,0,false);
        assert(b.cue==0);
    }
    b.update(3,0,1,0,0,0,true,false,false,true,true,.7,false);
    assert(b.cue==Life::Wait);
    b.update(4,0,1,0,0,0,false,true,false,true,true,1,false);
    assert(b.cue==Life::Voice);
    for(int k=1;k<Life::Last;k++)for(int j=0;j<=120;j++){
        Pose p;auto u=j/120.;Life::pose(p,k,u,1,true);
        assert(std::abs(p.turn)<=6.284&&p.hop>=0&&p.hop<.16);
        assert(p.left>=0&&p.left<=1&&p.greet>=0&&p.greet<=1);
        if(j==0||j==120)assert(!p.turn&&!p.hop&&!p.yaw);
    }
    for(bool enabled:{false,true}){
        Life x;
        for(int i=0;i<4;i++)assert(!x.warning(.12*i,enabled,false,1,0,0));
        assert(!x.warning(.48,enabled,false,0,0,0));
        assert(x.warning(.56,enabled,false,0,0,0)==enabled);
        if(!enabled)continue;
        assert(x.cue==Life::Hiss);
        Pose h;Life::pose(h,x.cue,.34,1,false);
        assert(h.hiss>.99&&h.jaw>.65&&h.pounce>.4);
        x.update(.81,4,1,0,0,0,false,false,false,true,false,0,false);
        x.update(.94,0,1,0,0,0,false,false,false,true,false,.13,false);
        assert(x.cue==0);
        for(int i=0;i<4;i++)assert(!x.warning(1+.11*i,true,false,1,0,0));
        assert(!x.warning(1.53,true,false,0,0,0));
        for(int i=0;i<4;i++)assert(!x.warning(19+.11*i,true,false,1,0,0));
        assert(!x.warning(19.53,true,true,0,0,0));
    }
    std::puts("PASS hiss default, automatic, interruption, cooldown and motion cancel");
    Motion m;
    for(int i=0;i<6400;i++)m.step(.125,0,0,80,54,1,0,0,0,0);
    assert(m.pose.sleep==0&&m.pose.sit>.9);
    std::puts("PASS action envelopes, gentle shake, jitter, wheel queue, volume, busy, naps off");
}
