#pragma once
#include "ToyArt.hpp"
#include "Settings.hpp"
#include "cue-audio.hpp"
#define SU_PORTABLE
#include "toys.hpp"
#include "effects.hpp"
#undef SU_PORTABLE
namespace macfox {
struct Overlay {
    int cue=0,sign=1,theme=0,level=50;
    double phase=0;
    bool enabled=false,rig=false,caption=false;
    uint32_t accent=0x1000000;
    std::shared_ptr<Effects> effects;
    Toys::Study toy{};
    void apply(uint32_t* bgra,int n,const Pose& p,int outfit)const{
        if(!enabled||!effects)return;
        double u=phase;
        int k=cue==Life::Hiss?15:cue<=Life::Chase?cue:0;
        if(cue==Sequence::Nuzzle){
            if(p.contact<=0||!((u>.227&&u<.382)||(u>.744&&u<.977)))return;
            k=21;
        }
        if(cue>=Sequence::Birthday&&cue<=Sequence::Festival)k=16+cue-Sequence::Birthday;
        if(cue==Sequence::One||cue==Sequence::Two){
            if(outfit==2)k=19;
            if(outfit==1&&cue==Sequence::One)k=9;
            if(outfit==5&&cue==Sequence::One)k=20;
        }
        if(!k&&p.sleep>.75){k=14;u=std::fmod(p.time*.4,1.);}
        if(!k&&theme&&p.walk>.7&&p.run>.4){k=13;u=std::fmod(p.time*1.6,1.);}
        if(k)effects->paint(bgra,n,k,u,theme,caption?L"caption":L"",level,
            k==Life::Roll?sign:k==13?(p.yaw>0?-1:1):(p.side<0?-1:1),&p,outfit,accent);
    }
};
struct Stage {
    int action=0,toy=0,runway=-1,variant=0,first=0,library=-2;
    bool rig=false,spin=false;
    double angle=-.68,start=0,last=0;
    Toys study;
    void stop(){action=toy=0;runway=-1;spin=false;angle=-.68;library=-2;}
    void play(int k,double t){stop();action=k;start=t;}
    void playToy(int k,double t){stop();toy=k;start=t;}
    void tour(int outfit,double t){stop();first=runway=outfit;variant=0;start=t;}
    Pose sample(double t,int n,const festival::Wardrobe& w,const Settings& prefs,
                const Looks& looks,const PackPtr& selected,Overlay& overlay,int& outfit){
        double dt=std::clamp(t-last,0.,.1);last=t;
        if(spin)angle=std::remainder(angle+dt*1.45,Life::tau);
        Pose p;p.time=t;p.yaw=angle;p.pitch=.06+.025*std::sin(t*2);p.tail=.65*std::sin(t*3);
        p.ear=std::pow(std::max(0.,std::cos(t*2)),38);p.breath=std::sin(t*2.57);
        p.blink=std::pow(std::max(0.,std::cos(t*1.41)),145);
        int k=action;double u=0;
        if(runway>=0){
            k=Sequence::One+variant;
            if(!w.allowed(runway)||t-start>Sequence::span(k,runway)+.86){
                do{runway=(runway+1)%8;if(runway==first)variant^=1;}while(!w.allowed(runway));
                k=Sequence::One+variant;start=t;
            }
            double span=Sequence::span(k,runway);
            p.yaw=(variant^(runway==4)?1.:-1.)*(1.46-1.23*Life::ease((t-start)/(span+.86)));
            u=std::clamp((t-start-.35)/span,0.,1.);
            outfit=runway;
        }else{
            p.pack=selected;outfit=selected?0:w.outfit;
            if(k){
                u=(t-start)/Sequence::span(k,outfit);
                if(u>=1){k=action=0;u=0;}
            }
        }
        p.style=looks.style(outfit,prefs);p.snowcap=w.snowcap();
        if(k)Sequence::pose(p,k,outfit,std::clamp(u,0.,1.),p.yaw>0?1:-1,true);
        overlay.cue=k;overlay.phase=u;overlay.rig=rig;
        if(toy)overlay.toy=study.study(toy,n,prefs.toySize,t-start,p);
        return p;
    }
};
}
