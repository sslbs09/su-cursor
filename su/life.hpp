#pragma once
#include "pose.hpp"
#include <algorithm>
#include <cmath>

// Additive performance track. Does not own a cursor, a spring or a clock.
struct Life {
    enum Cue {None,Tap,Other,Purr,Tumble,Wait,Voice,Heal,Rest,Snow,Roll,Hunt,Chase,Sniff,Hood,
              Walk,Run,Sit,Stretch,Sleep,Wake,Both,Pull,Hiss,Last};
    static constexpr double tau=6.283185307179586;
    int cue=0,sign=1,again=0,strokes=0;
    double began=0,duration=0,cool=0,anchor=0,leg=0,lastTurn=0,previous=0,next=5.9;
    double release=-1;
    bool manual=false,dazed=false,exhaled=false;
    unsigned sequence=0;
    int taps=0;
    double tapped=-1,hissAfter=0;
    // Only react after a burst has ended. No pointer hooks, no suppression,
    // and no changes to normal tapping when this independent setting is off.
    bool warning(double t,bool enabled,bool moved,int edge,int held,int wheel){
        if(!enabled||moved||wheel||(held&6)||(edge&6)||t<hissAfter||manual){
            taps=0;return false;
        }
        if(edge&1){taps=t-tapped<.25?taps+1:1;tapped=t;}
        if(t-tapped>.33){taps=0;return false;}
        if(taps<4||held||t-tapped<.17)return false;
        taps=0;
        if(cue&&cue!=Tap)return false;
        play(Hiss,t);hissAfter=t+12;return true;
    }
    static double ease(double x){x=std::clamp(x,0.,1.);return x*x*(3-2*x);}
    static double beat(double x,double at,double half){
        return ease(1-std::abs(x-at)/half);
    }
    static double span(int k){
        constexpr double times[]={0,.43,.48,1.55,1.23,1.45,1.16,2.34,2.58,1.44,.59,1.94,2.12,1.86,1.87,
                                  3,2.7,2.3,2.7,3,2,.52,1.6,1.46};
        static_assert(sizeof(times)/sizeof(times[0])==Last);
        return k>0&&k<Last?times[k]:0;
    }
    void play(int k,double t,bool explicitMove=false,int direction=1){
        cue=k;exhaled=false;release=-1;began=t;duration=span(k);manual=explicitMove;sign=direction;again=0;
    }
    double phase(double t)const {return cue?std::clamp((t-began)/duration,0.,1.):0.;}
    // Return the new cue, once per attack, for optional audio.
    int update(double t,double dx,double scale,int buttons,int edge,int wheel,
               bool busy,bool volume,bool dizzy,bool allowRoll,bool special,double idle,bool winter){
        int hit=0;
        auto start=[&](int k,int s=1){play(k,t,false,s);hit=k;};
        if(cue&&t>=began+duration){
            if(cue==Roll&&again)start(Roll,again);else {cue=0;manual=false;}
        }
        if(idle<.1)next=5.9;
        if(buttons||edge||std::abs(dx)>550*scale||t-previous>.36){
            leg=0;strokes=0;
        }
        if(!buttons&&!edge&&std::abs(dx)>0&&t>=cool){
            if(dx*leg<0){
                if(std::abs(leg)>12*scale&&t-anchor<.49){
                    if(t-lastTurn>.36)strokes=0;
                    lastTurn=t;
                    if(++strokes>=5){
                        start(Purr,dx>0?1:-1);strokes=0;cool=t+2.8;
                    }
                }
                leg=0;
            }
            if(leg==0)anchor=t;
            leg+=dx;
        }
        previous=t;
        if(dizzy&&!dazed){start(Tumble,dx>=0?1:-1);cool=t+2.5;strokes=0;}
        dazed=dizzy;
        if(edge){
            if(cue!=Roll&&cue!=Chase&&cue!=Purr&&(!(cue==Tap||cue==Other)||t-began>.15))start(edge&2?Other:Tap);
        }else if(wheel&&allowRoll&&!buttons){
            int dir=wheel>0?-1:1;
            if(cue!=Roll)start(Roll,dir);else if(phase(t)>.24)again=dir;
        }else if(volume&&cue!=Roll&&cue!=Chase&&cue!=Purr&&!manual)start(Voice);
        else if(!cue&&!buttons&&busy&&idle>.35)start(Wait);
        else if(!cue&&special&&idle>=next){
            constexpr int set[]={Sniff,Heal,Hunt,Rest,Chase,Snow,Hood};
            int k=set[(sequence++)%7];
            if(k==Hood&&!winter)k=Rest;
            start(k);next=idle+14;
        }
        // Interrupt calm acts at the first real input. Full revolutions always
        // finish, with the ordinary tracking motor still active the entire time.
        if(idle<.01&&cue>=Heal&&cue!=Roll&&cue!=Chase&&!edge&&!hit&&t-began>.09&&release<0)release=t;
        if(release>=0&&t-release>.11){cue=0;manual=false;}
        return hit;
    }
    static void pose(Pose& p,int k,double u,int direction,bool manual,double weight=1.){
        if(k<=0||u<=0||u>=1)return;
        double a=tau*u,env=weight*ease(u/.19)*ease((1-u)/.21);
        auto set=[&](double& var,double target){var+=(target-var)*env;};
        if(k>=Heal||k==Purr||k==Tumble||manual){
            set(p.lie,0);set(p.stretch,0);set(p.sit,0);set(p.sleep,0);
            set(p.greet,0);set(p.curious,0);set(p.rock,0);set(p.nest,0);
        }
        if(manual||k==Heal||k==Rest||k==Hood||k==Hunt||k==Sniff||k==Hiss){
            set(p.walk,0);set(p.run,0);
        }
        double s=p.side;
        switch(k){
        case Tap:case Other:case Both:case Pull:
            if(manual){
                if(k!=Other)set(p.left,1);
                if(k!=Tap)set(p.right,1);
                if(k==Pull){set(p.drag,1);set(p.pitch,.18);set(p.tail,std::sin(a*2));}
                else set(p.pounce,beat(u,.36,.33));
            }break;
        case Hiss:{
            double inhale=beat(u,.145,.14);
            double snap=beat(u,.32,.155);
            double breath=ease((u-.18)/.112)*ease((.78-u)/.23);
            set(p.hiss,1);set(p.jaw,breath*(.9+.1*std::cos(4*a)));
            set(p.yaw,.10*p.yaw);set(p.headYaw,0);
            set(p.pitch,-.125*inhale+.122*breath+.038*snap);
            set(p.roll,.054*s*beat(u,.8,.15));set(p.blink,.32*inhale+.90*beat(u,.83,.098));
            set(p.tail,-.63+.21*std::sin(2*a));set(p.ear,0);
            set(p.pounce,.74*snap+.26*breath);set(p.cape,.6*breath);
            set(p.left,0);set(p.right,0);break;}
        case Purr:
            p.yaw+=direction*tau*ease(u);
            set(p.blink,.87);set(p.tail,.99*std::sin(3*a));set(p.pitch,.18);
            set(p.roll,.18*std::sin(3*a));set(p.ear,.75*std::cos(4*a));
            set(p.walk,.7);p.phase+=a*3;break;
        case Tumble:
            set(p.dizzy,.99);set(p.blink,.79);set(p.ear,-.75);
            p.turn=direction*(.64*beat(u,.43,.35)-.17*beat(u,.83,.14));
            set(p.lie,.84*beat(u,.59,.39));set(p.roll,.25*std::sin(3*a));break;
        case Wait:
            set(p.headYaw,.35*std::sin(a));set(p.pitch,.13+.13*std::cos(a));
            set(p.ear,std::sin(a*2));set(p.tail,.84*std::sin(a));break;
        case Voice:
            set(p.pitch,.21*beat(u,.28,.24)+.14*beat(u,.64,.22));set(p.ear,.88);
            set(p.bob,std::sin(2*a));set(p.curious,.81);break;
        case Heal:{
            // Listen, brace the shoulder, press twice and watch the patient.
            double tap=beat(u,.37,.136)+beat(u,.68,.131);
            set(p.sit,1);set(p.greet,.64+.34*tap);set(p.wave,.2+.76*tap);
            set(p.pitch,.098-.26*tap);set(p.roll,-s*.108);
            set(p.headYaw,-s*.115);set(p.blink,.62*tap);set(p.ear,.3+.6*tap);
            set(p.cape,.12+.22*tap);set(p.tail,.52*std::sin(a));break;}
        case Rest:
            set(p.sit,1);set(p.greet,.96);set(p.wave,.56-.42*std::cos(3*a));
            set(p.pitch,-.21*beat(u,.65,.20)+.06);set(p.roll,.085*s);
            set(p.blink,beat(u,.66,.16));set(p.tail,std::sin(a));break;
        case Snow:
            set(p.headYaw,.32*std::sin(5*a));set(p.roll,.22*std::sin(5*a+.3));
            set(p.ear,std::sin(5*a-.68));set(p.blink,.94);set(p.cape,.51+.28*std::sin(a*5));
            set(p.tail,.94*std::sin(4*a-1.14));set(p.hat,.9*std::sin(5*a-.85));break;
        case Roll:
            // A roll tucks the elbows while retaining a small visible tap.
            // Do not reset the input motor. A held press resumes on landing.
            set(p.left,p.left*.19);set(p.right,p.right*.19);set(p.pounce,0);
            p.turn=direction*tau*ease(u);set(p.lie,.68);set(p.blink,.95);
            set(p.ear,-.65);set(p.tail,.3*std::sin(a));set(p.hat,.68*std::sin(a));
            p.hop=.043*env;break;
        case Hunt:{
            double listen=beat(u,.19,.16),low=beat(u,.38,.19),land=beat(u,.714,.131);
            double v=std::clamp((u-.418)/.29,0.,1.);
            p.hop=weight*.151*4*v*(1-v);
            set(p.ear,listen-.6*low);set(p.stretch,.81*low);set(p.brake,land*.85);
            set(p.pounce,.85*beat(u,.64,.19));set(p.pitch,.16*listen-.29*land);
            set(p.roll,s*.22*listen);set(p.blink,.78*land);set(p.cape,.82*std::sin(v*3.141593));
            set(p.left,.78*land);set(p.right,.78*land);set(p.tail,.87*std::cos(a));break;}
        case Chase:
            p.yaw+=s*2*tau*ease(u);set(p.headYaw,s*.51);set(p.tail,s*.95);
            set(p.walk,.95);set(p.run,.54);p.phase+=a*5;set(p.bob,.64*std::sin(a*10));
            set(p.brake,.74*beat(u,.86,.14));break;
        case Sniff:
            set(p.curious,.7);set(p.headYaw,.29*std::sin(a));
            set(p.pitch,-.085+.079*std::cos(4*a));set(p.ear,.94*std::sin(a*2));
            set(p.tail,.85*std::cos(a));set(p.roll,.17*s);break;
        case Hood:
            set(p.sit,.82);set(p.greet,.95);set(p.wave,.64+.31*std::sin(a*2));
            set(p.roll,s*.27);set(p.pitch,-.21);set(p.ear,.77*std::cos(a*3));
            set(p.blink,.93*beat(u,.54,.24));set(p.hat,.95*std::sin(2*a));break;
        case Walk:case Run:
            set(p.walk,1);set(p.run,k==Run);p.phase+=(k==Run?9:5)*a;
            set(p.bob,.8*std::sin(p.phase*2));set(p.cape,k==Run?.67:.2);break;
        case Sit:set(p.sit,1);set(p.greet,.82);set(p.wave,.48+.48*std::sin(a*2));break;
        case Stretch:set(p.stretch,1);set(p.rock,.84*std::sin(a*.5));set(p.blink,.78);break;
        case Sleep:case Wake:{
            double d=k==Sleep?1:1-ease((u-.29)/.37);
            set(p.lie,d);set(p.nest,d);set(p.sleep,d);set(p.blink,d);set(p.pitch,.16*(1-d));break;}
        }
    }
};
