#include "pacing.hpp"
#include "tracking.hpp"
#include "motion.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
    using P=FramePacing;
    constexpr double step=P::period;
    for(int rate:{4,8,12}){
        P p;
        assert(p.interval(1,false,rate)==1./rate);
        p.packet(1.001);
        for(int f=0;f<3;++f)assert(p.interval(1.002+f*step,false,rate)==step);
        assert(p.interval(1.002+3*step,false,rate)==1./rate);
        p.packet(2);
        assert(p.interval(2,true,rate)==step);
        assert(p.interval(2.2,false,rate)==1./rate);
        for(int f=0;f<30;f++){
            p.packet(3+step*f);
            if(f>3)assert(p.interval(3+step*f,false,rate)==1./rate);
            else p.interval(3+step*f,false,rate);
        }
        p.reset();
        assert(p.interval(5,false,rate)==1./rate);
    }
    for(int rate:{60,90,120,144,165,240}){
        P timeline;
        Tracking track;
        track.refresh(rate);
        double due=1;
        for(int i=0;i<240;i++) assert(track.tick(i*step,i%2?103.:82.,step,true)==step);
        for(int i=0;i<1200;i++){
            double dt=track.tick(due,530.,step,true);
            assert(dt==1./std::min(180,rate));
            assert(track.canReuse(true,true,0)==(rate>=120&&i!=0));
            assert(!track.canReuse(true,false,0)&&!track.canReuse(true,true,1));
            due=timeline.next(due,due+(i%2?.002:.0005),dt,i==0);
        }
        assert(std::abs(due-(1+1200./std::min(180,rate)))<1.e-8);
        assert(track.tick(due+.25,16.,step,true)==step);
        assert(track.tick(due+.5,1000.,step,false)==step);
    }
    puts("PASS display cadence, 60/90/120/144/165/240 Hz, resize, edges and slow motion");
    // The dormant cursor still has authored motion, including a paw-up
    // blink before the first seat. A moving cue cannot reuse an old pose.
    for(int rate:{60,75,90,120,144,165,240,360}){
        Tracking tr;tr.refresh(rate);
        tr.tick(0,400,step,true);
        for(int f=0;f<4;f++){
            auto dt=tr.tick(.1+f*.008,f?0.:500.,step,true,true);
            assert(std::abs(dt*rate-(rate>180?2:1))<1.e-7);
            assert(!tr.canReuse(true,true,0)&&!tr.prepared);
        }
        assert(tr.tick(1,0,.25,false,true)==.25);
        assert(!tr.canReuse(true,true,0));
    }
    Motion mo;mo.reset(0,0,100);
    bool blink=false,peek=false,rest=false;
    for(int i=0;i<66*60;i++){
        mo.step(step,0,0,100,67,1,60,0,0,0);
        if(mo.pose.curious>.02 || (mo.pose.blink>.12 && i<58*60)){
            assert(mo.actingAtRest()||mo.active());
            peek|=mo.pose.curious>.5;blink|=mo.pose.blink>.5;
        }
        if(i>61*60)assert(!mo.actingAtRest());
        if(i>155&&i<300&&!mo.actingAtRest())rest=true;
    }
    assert(peek&&blink&&rest);
    puts("PASS cue cadence and active head tilt, blink, sleep");
    // Two closely spaced packets: the first can still have the old desktop point.
    P onset;
    assert(onset.interval(0,false,12)==1./12);
    assert(onset.onset(.076,0,.083,false)==.076);
    assert(onset.onset(.001,0,.083,true)==.004);
    onset.packet(.076);
    assert(onset.interval(.076,false,12)==step);
    assert(onset.onset(.081,.076,.092,false)==.092);
    assert(onset.onset(.081,.076,.092,true)==.081);
    assert(onset.interval(.081,true,12)==step);
    assert(onset.onset(.096,.081,.098,true)==.098);
    onset.packet(.097);
    assert(onset.onset(.097,.081,.098,true)==.098);
    onset.reset();
    assert(onset.onset(.115,.10,.117,true)==.117);
    puts("PASS idle onset, 4ms lower bound, delayed motion and no extra active submits");
    P tap;
    tap.button(1);
    assert(tap.interval(1.001,true,12)==step);
    assert(std::abs(tap.reserve(1.031,1.014,1.015)-1.0293)<1.e-9);
    assert(tap.reserve(1.016,1.,1.001)==1.016);
    assert(tap.reserve(1.046,1.029,1.03)==1.046);
    assert(tap.reserve(1.031,1.014,1.02)==1.031);
    tap.packet(1.02);
    assert(tap.reserve(1.031,1.014,1.015)==1.031);
    tap.button(2);
    tap.reset();
    assert(tap.reserve(2.031,2.014,2.015)==2.031);
    for(int hz:{12,17,31}){
        P burst;
        double due=1.,input=1.;
        for(int i=0;i<720;++i){
            if(due>=input){burst.button(input);input+=1./hz;}
            double next=burst.next(due,due+.001,step,!i);
            assert(next-due>=.0145999 && next-due<.0185);
            due=next;
        }
        assert(std::abs(due-13)<.0018);
    }
    puts("PASS 12, 17 and 31 Hz click reserve, no extra submit, movement reset");
    P p;
    double start=1,deadline=start;
    for(int i=0;i<1800;++i){
        double t=deadline+(i%60==6?.009:0.);
        double finish=t+(i%60==26?.014:.001);
        deadline=p.next(t,finish,step,i==0);
        assert(deadline-t>=step-.002001 && deadline-finish>=.002999);
        if(i%60==59)assert(std::abs(deadline-start-(i+1)*step)<1e-9);
    }
    double stalled=p.next(40,40.095,step,false);
    assert(stalled-40.095> .014 && stalled-40.095<=step);
    double steady=stalled;
    for(int i=0;i<120;++i)steady=p.next(steady,steady+.009,step,false);
    assert(std::abs(steady-stalled-2.)<1.e-8);
    assert(std::abs(p.next(47,47.001,step,false)-47-step)<1.e-9);
    assert(std::abs(p.next(48,48.001,.25,true)-48.25)<1.e-9);
    puts("PASS delayed cursor, 4/8/12 Hz rest, bounded probing, 1800 frames with 9ms jitter, missed frame and resume");
}
