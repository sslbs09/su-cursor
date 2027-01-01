#pragma once
#include "pose.hpp"
#include <cmath>

// One owner for pursuit, gesture arbitration and pose envelopes. No clocks,
// platform APIs or allocations: a preview or a test can replay the same inputs.
struct Motion {
    double x=0,y=0;
    Pose pose{};

    enum class Act { Idle, Walk, Run, Brake, Tap, Drag, Wheel, Dizzy, Sit, Stretch, Lie, Sleep, Wake };
    Act act=Act::Idle;

    void reset(double mx,double my,double size) {
        *this=Motion{};
        prevX=mx; prevY=my;
        x=followX=mx-size*.536; y=followY=my-size*.402;
        pose.yaw=.45;
        ready=true;
    }

    double speedPixels() const {return std::hypot(vx,vy);}
    double quiet()const{return idle;}
    bool active() const { return busy; }

    // A stopped pointer can still have a raised paw, two ear flicks and
    // a head tilt. Start a fraction ahead of a blink/flick so the idle
    // timer cannot skip its attack. Leave settled breathing on the rest clock.
    bool actingAtRest() const {
        if(pose.sleep>.99)return false;
        if(idle>.39 && idle<2.49)return true;
        if(idle<=.39)return false;
        if(busy)return true;
        const auto nearBeat=[&](double lead,double length){
            return std::fmod(pose.time+lead+.13,6.)<length+.15;
        };
        return nearBeat(.55,.31)||nearBeat(3.15,.27)
            || nearBeat(1.,.205)||nearBeat(3.67,.21);
    }

    // At the asymptote of a rest pose the only remaining degrees of freedom
    // are the six-second detail cycle and which side the cub turned toward.
    // Keep this independent of the bitmap cache; disabling it changes no pose.
    int restFrame(int fps, Pose& sample) const {
        if(busy || idle<2.45 || std::abs(pose.yaw-standing)>.002)return -1;
        double nap=pose.sleep, down=pose.lie, seated=pose.sit;
        auto mixed=[](double k){return k>.0001 && k<.9999;};
        if(mixed(nap)||mixed(down)||mixed(seated)||pose.stretch>.0001)return -1;
        if(pose.curious>.0001 || pose.greet>.0001 || pose.rock>.0001)return -1;
        if(down>.5 && nap<.5 && pose.nest<.9999)return -1;
        if(act!=Act::Sleep&&act!=Act::Idle&&act!=Act::Sit&&act!=Act::Lie)return -1;
        int index=int(std::round(pose.time*fps))%(6*fps);
        Pose r;
        r.time=double(index)/fps;
        r.yaw=standing;r.sleep=nap>.5;r.lie=down>.5;r.sit=seated>.5;
        r.nest=r.lie;
        r.side=standing>=0?-1:1;
        r.headYaw=(-standing*.51+lookWave(r.time-.072))*(1-r.sleep);
        r.pitch=tiltWave(r.time-.048)*(1-r.lie);
        detail(r,r.time,0);
        sample=r;
        return index;
    }

    // Coordinates are physical pixels. Buttons and pressed are masks (1,2,4).
    // pressed latches even a complete down/up between two rendered frames.
    void step(double dt,double mx,double my,double size,double distance,
              double sensitivity,double sleepSec,int buttons,int pressed,int wheel,bool allowWheel=true) {
        if(!ready) reset(mx,my,size);
        dt=bound(dt, .0001,.35);
        size=high(1.,size);
        sensitivity=bound(sensitivity,.5,2.);
        distance=bound(distance,size*.32,size*1.5);
        sleepSec=sleepSec<=0?1e12:bound(sleepSec,5.,600.);
        double dx=mx-prevX,dy=my-prevY,travel=std::hypot(dx,dy);
        // On the first pixel after rest, translate before steering the
        // trailing offset. Otherwise turning can cancel most of the move.
        const bool smallStart=idle>.30 && travel<=2 && pose.lie<.1;
        bool warp=travel>high(8*size,720.);
        if(warp || !configured || (pose.lie>.5 && distance!=lastDistance)) {
            // Do not sweep a virtual desktop (including gaps) on a pointer jump.
            followX=mx-axisX*distance; followY=my-axisY*distance;
            vx=vy=0; shakeTime=0; reversals=0; lastFast=0;
        }
        configured=true;
        lastDistance=distance;
        const int edge=(pressed | (buttons & ~lastButtons)) & 7;
        lastButtons=buttons;
        bool input=travel>0 || buttons || edge || wheel;
        if(input) {
            if(pose.sleep>.05 || pose.lie>.3 || pose.stretch>.35) wake=.38;
            idle=0;
        }
        if(edge) {
            // Only one pending tap. A new edge never restarts the current paw.
            pending=edge;
            dizzyTime=wheelTime=0;
            pendingWheel=0;
        }
        // Still count a scroll as input for waking and ending idle play.
        // A disabled wheel must not leave a queued tilt or a hat bounce.
        if(!allowWheel){wheelTime=0;pendingWheel=0;wheelDir=0;}
        if(allowWheel && wheel && !(edge || buttons || stroke || pending)) {
            pendingWheel=wheel>0 ? 1 : -1;
            dizzyTime=0;
        }
        if(!warp && travel>0) {
            const double speed=travel/(dt*size);
            // Count vigorous *excursions*, not jitter or just frame sign changes.
            if(speed>6.4 && !buttons && !edge && dizzyLock<=0) {
                double ux=dx/travel,uy=dy/travel;
                if(lastFast>0 && (ux*fastX+uy*fastY)<-.54) {
                    if(segment>.36) {
                        if(shakeTime<=0) reversals=0;
                        shakeTime=.42;
                        if(++reversals>=3 && !stroke && !pending) {
                            dizzyTime=.92; dizzyLock=2.2; reversals=0; wheelTime=0; pendingWheel=0;
                        }
                    }
                    segment=0;
                }
                if(lastFast<=0) segment=0;
                fastX=ux; fastY=uy; lastFast=.16; segment+=travel/size;
            }
            // Offset follows a turning arc. It never snaps to the opposite side.
            double angle=std::atan2(axisX,axisY);
            double turn=wrap(std::atan2(dx,dy)-angle);
            // When turning back at walking pace, rotating the offset can
            // consume most of the cursor's translation near a right angle.
            // Limit just that component and smoothly restore the normal
            // arc on either side. Use the filtered pursuit velocity so a
            // single quantized mouse pixel cannot switch gait by itself.
            double cross=std::abs(axisX*dy-axisY*dx)/travel;
            double reserve=smooth(.48,.95,cross)*(1-smooth(.29,.73,speedPixels()/size));
            double maxTurn=smallStart?0.:low(9*dt,(.76-.398*reserve)*travel/distance);
            double da=bound(turn*(1-std::exp(-2*maxTurn)),-maxTurn,maxTurn);
            axisX=std::sin(angle+da); axisY=std::cos(angle+da);
        }
        // Substeps keep the spring stable across lower idle frame rates.
        // A fresh edge after an idle frame starts now, not dt seconds ago.
        if(input && dt>.05) dt=.025;
        int count=int(std::ceil(dt*120));
        for(int i=0;i<count;++i) {
            double t=double(i+1)/count;
            tick(dt/count,mx-(warp?0:dx*(1-t)),my-(warp?0:dy*(1-t)),
                 size,distance,sensitivity,sleepSec,buttons,input);
        }
        // Keep a bounded lead for the displayed centre only. At normal
        // speeds this is ~9 ms. Limit it on abrupt reversals and never
        // feed it back into velocity, gait, taps or sleeping poses.
        if(!warp && pose.lie<1.){
            double ex=mx-axisX*distance-followX,ey=my-axisY*distance-followY;
            double err=std::hypot(ex,ey);
            double lead=.22*err+.60*low(err,1.);
            if(err>1.e-6){
                double amount=low(lead,.085*size)*(1.-pose.lie)*(1.-.23*pose.pounce)/err;
                x+=ex*amount;y+=ey*amount;
            }
        }
        prevX=mx; prevY=my;
    }

private:
    static constexpr double turnCircle=6.283185307179586;
    static double high(double a,double b) { return a>b?a:b; }
    static double low(double a,double b) { return a<b?a:b; }
    static double bound(double a,double l,double h) { return low(high(a,l),h); }
    static double wrap(double a) { return std::remainder(a,turnCircle); }
    static double smooth(double a,double b,double v) {
        double f=bound((v-a)/(b-a),0.,1.); return f*f*(3-2*f);
    }
    static double mix(double a,double b,double k) { return a+(b-a)*k; }
    static void approach(double& v,double goal,double rate,double dt) {
        v=mix(v,goal,1-std::exp(-rate*dt));
    }
    static double bell(double t,double length) {
        return smooth(0,.34*length,t)*(1-smooth(.45*length,length,t));
    }
    static double lookWave(double t){return .057*std::sin(t*turnCircle/6);}
    static double tiltWave(double t){return .038*std::sin(t*turnCircle/6+.5*std::sin(t*turnCircle/6));}
    static void detail(Pose& p,double t,double lag){
        double k=t*turnCircle/6;
        p.tail=bound(lag+mix(.58,.31,p.walk)*std::sin(3*k+.76*std::sin(k))
                     +.1*std::sin(6*k)+.235*p.curious*std::sin(11*k),-1,1)*(1-.91*p.sleep);
        p.breath=std::sin(2*k+.49*std::sin(k))*(1-.4*p.walk);
        p.ear=(.82*bell(std::fmod(t+.55,6.),.31)-.8*bell(std::fmod(t+3.15,6.),.27)
               +.18*std::sin(3*k))*(1-.85*p.sleep);
        double blink=high(bell(std::fmod(t+1.,6.),.205),bell(std::fmod(t+3.67,6.),.21));
        p.blink=high(p.sleep,blink);
    }
    double prevX=0,prevY=0,axisX=.8,axisY=.6,vx=0,vy=0,idle=0;
    double followX=0,followY=0,lastDistance=0;
    double fastX=0,fastY=0,segment=0,shakeTime=0,lastFast=0;
    double wake=0,wheelTime=0,dizzyTime=0,dizzyLock=0,age=0,releaseAge=0;
    double brakeAge=1,brakeStrength=0,peak=0,tailLag=0,hatSpeed=0;
    double facing=.45,standing=.45;
    int reversals=0,lastButtons=0,pending=0,stroke=0,wheelDir=0,pendingWheel=0;
    bool ready=false,busy=true,configured=false,unbroken=false;

    void tick(double dt,double mx,double my,double size,double distance,
              double sensitivity,double sleepSec,int buttons,bool input) {
        auto& p=pose;
        p.time+=dt;
        double t=p.time;
        if(!input) idle+=dt;
        wake=high(0,wake-dt); wheelTime=high(0,wheelTime-dt);
        dizzyTime=high(0,dizzyTime-dt); dizzyLock=high(0,dizzyLock-dt);
        lastFast=high(0,lastFast-dt); shakeTime=high(0,shakeTime-dt);

        // A single crossfade partition keeps the three resting shapes disjoint.
        double sitAt=low(8,sleepSec*.21),lieAt=sleepSec*.75;
        double stretchAt=lieAt-low(2.5,sleepSec*.31);
        double sit=smooth(sitAt,sitAt+.54,idle);
        double stretch=smooth(stretchAt,stretchAt+.56,idle);
        double lie=smooth(lieAt,lieAt+.65,idle);
        double restRate=idle<sitAt ? 17. : 11.;
        approach(p.sit,sit*(1-stretch),restRate,dt);
        approach(p.stretch,stretch*(1-lie),restRate,dt);
        approach(p.lie,lie,restRate,dt);
        approach(p.sleep,smooth(sleepSec-.48,sleepSec,idle),restRate,dt);
        p.sleep=low(p.sleep,p.lie);
        double free=1-bound(p.lie+p.sit+p.stretch,0,1);

        // A short pause gets the inquisitive paw. On a longer pause, the
        // cub settles, waves once and bows before resting on its brush.
        // Keep button strokes independent and release these gestures on input.
        double seatTime=idle-sitAt;
        double peek=sitAt>=2.42?smooth(.70,1.20,idle)*(1-smooth(1.59,2.29,idle)):0.;
        double hello=stretchAt-sitAt>3.14 ?
            smooth(.88,1.35,seatTime)*(1-smooth(2.16,2.80,seatTime)):0.;
        double sway=bell(seatTime-1.41,.61);
        double bob=bell(idle-stretchAt-.56,low(1.16,lieAt-stretchAt-.62));
        approach(p.curious,peek*free,19,dt);
        approach(p.greet,hello*p.sit,17,dt);
        approach(p.wave,sway*hello,19,dt);
        approach(p.rock,bob*p.stretch,19,dt);
        approach(p.nest,smooth(lieAt+.69,lieAt+1.76,idle)*p.lie,14,dt);

        // Down-up cycle has a minimum duration. Holding extends the contact
        // section; once released it must complete recovery before another jab.
        if(!stroke && (pending || buttons) && free>.78) {
            stroke=pending ? pending : buttons;
            pending=0; age=releaseAge=0; unbroken=true;
        }
        if(stroke) {
            if(!(buttons&stroke)) unbroken=false;
            age+=dt;
            if(!unbroken) releaseAge+=dt;
            if(age>=.275 && releaseAge>=.115) stroke=0;
            if((buttons&~stroke) && !pending) pending=buttons;
        }
        bool held=stroke && unbroken && age>.16;
        double contact=stroke?smooth(.015,.1,age)*(held ? .80+.07*std::sin(t*10) :
                       1-smooth(.135,.255,low(age,.16+releaseAge))):0;
        approach(p.left,(stroke&5)?contact:0,43,dt);
        approach(p.right,(stroke&6)?contact:0,43,dt);
        approach(p.drag,held?1:0,15,dt);
        p.pounce=stroke?bell(age,.26)*free:0;
        if(wheelTime<=0 && pendingWheel) {
            wheelTime=.36; wheelDir=pendingWheel; pendingWheel=0;
        }
        p.wheel=bell(.36-wheelTime,.36)*free;
        p.dizzy=bell(.92-dizzyTime,.92)*free;

        // Second-order pursuit in physical coordinates. Pounce is a display
        // offset, never feedback into the gait or the direction of travel.
        double gx=mx-axisX*distance,gy=my-axisY*distance;
        // ~34 ms steady tracking lag at default sensitivity. Make up
        // large tracking errors faster without snapping to the pointer.
        double urgency=smooth(.27,1.05,std::hypot(gx-followX,gy-followY)/size);
        double w=(46.5+21.5*urgency)*std::sqrt(sensitivity);
        double gain=w*w*dt*high(free,wake>0?.64:0.), drag=1/(1+1.85*w*dt);
        vx=(vx+(gx-followX)*gain)*drag;
        vy=(vy+(gy-followY)*gain)*drag;
        followX+=vx*dt; followY+=vy*dt;
        double speed=std::hypot(vx,vy)/size;
        if(speed<.006 && std::hypot(gx-followX,gy-followY)<.10) {
            followX=gx; followY=gy; speed=vx=vy=0;
        }
        const double range=std::hypot(mx-followX,my-followY);
        double reach=low(.13*size,range*.23)*p.pounce/high(range,.01);
        x=mix(followX,mx,reach); y=mix(followY,my,reach);
        brakeAge+=dt;
        peak=high(speed,peak*std::exp(-dt*2.5));
        if(peak>1.05 && speed<peak*.63 && brakeAge>.38 && !stroke) {
            brakeAge=0; brakeStrength=smooth(.75,3.1,peak); peak=0;
        }
        p.brake=brakeStrength*bell(brakeAge,.35)*free;
        double pace=low(speed,2.);
        approach(p.walk,smooth(.01,.32,pace)*free*(1-.58*p.pounce),16,dt);
        approach(p.run,smooth(.56,1.28,pace)*free,10,dt);
        double freq=low(4.25,1.12+pace*2.28);
        p.phase=std::fmod(p.phase+turnCircle*freq*dt*smooth(.01,.22,p.walk),turnCircle);
        p.bob=p.walk*mix(-std::cos(2*p.phase),-std::cos(p.phase),p.run);

        // Follow the direction of travel. Ease back to a three-quarter view
        // after the stop, with the gaze leading the body.
        double aim=std::atan2(mx-x,my-y);
        if(speed>.08 && idle<.29 && !stroke) {
            facing=std::atan2(vx,vy);
            if(std::abs(std::sin(facing))>.15) standing=facing>0?.44:-.44;
        }
        if(p.sit+p.lie+p.stretch+p.curious+p.greet+p.nest<.002)p.side=standing>=0?-1:1;
        if(stroke || buttons) facing=speed>.35 ? aim : bound(aim,-1.43,1.43);
        else if(idle>.42) facing=standing;
        double rate=idle>.42?5.1:12.;
        double delta=bound(wrap(facing-p.yaw)*rate,-rate,rate);
        p.yaw=wrap(p.yaw+delta*dt);
        double attention=1-smooth(.25,.88,idle);
        double gaze=mix(-standing*.51+lookWave(t),
                        bound(wrap(aim-p.yaw),-.46,.46),attention);
        approach(p.headYaw,gaze*(1-p.sleep),13,dt);
        double tilt=.13*bell(idle-.41,1.7)+tiltWave(t)
                    +.13*bell(.38-wake,.38)+.17*p.wheel*wheelDir
                    -.145*p.brake-.095*p.pounce;
        approach(p.pitch,tilt*(1-p.lie),19,dt);
        double lean=.012*delta+.21*p.dizzy*std::sin(dizzyTime*19)
                   +.08*(p.left-p.right)+.06*bell(idle-.6,1.25)+.043*p.side*p.curious;
        approach(p.roll,lean*(1-p.lie),16,dt);
        approach(tailLag,-delta*.046,7,dt);
        detail(p,t,tailLag);
        // Two listening flicks settle asymmetrically as the paw lifts.
        // Tie them to this pause, not to the global idle phase.
        double listen=bell(idle-.79,.33)-.57*bell(idle-1.14,.29);
        p.ear=bound(p.ear+.69*p.curious*listen,-1.,1.);
        p.blink=high(p.blink,.80*p.curious*bell(idle-1.54,.33));
        // Different filters for the textile hem (air lift) and hat (inertia).
        double lift=(.42*p.walk+.48*p.run+.08*p.bob)*(1-p.lie);
        approach(p.cape,lift,lift>p.cape?10:6,dt);
        double hatGoal=-.46*p.bob-.03*delta+.82*p.brake-.5*p.pounce+.2*p.wheel*wheelDir;
        hatSpeed+=(hatGoal-p.hat)*dt*310;
        hatSpeed*=std::exp(-dt*15);
        p.hat=bound(p.hat+hatSpeed*dt,-1,1);

        act=wake>0?Act::Wake:held?Act::Drag:stroke?Act::Tap:
            wheelTime>0?Act::Wheel:dizzyTime>0?Act::Dizzy:p.brake>.08?Act::Brake:
            p.run>.45?Act::Run:p.walk>.1?Act::Walk:p.sleep>.5?Act::Sleep:
            p.lie>.5?Act::Lie:p.stretch>.5?Act::Stretch:p.sit>.5?Act::Sit:Act::Idle;
        bool transition=(idle>=sitAt && idle<sitAt+.8) ||
            (idle>=stretchAt && idle<stretchAt+.9) || (idle>=lieAt && idle<lieAt+.96)
            || (idle>=sleepSec-.5 && idle<sleepSec+.21);
        // Motor activity and the short detail bursts above are independent.
        transition=transition || hello>0 || p.greet>.002
                   || p.stretch>.003 || (idle>lieAt+.62 && idle<lieAt+1.92);
        busy=idle<.64 || speed>.022 || std::abs(delta)>.19 || wake>0 || stroke || pending
             || wheelTime>0 || dizzyTime>0 || transition;
    }
};
