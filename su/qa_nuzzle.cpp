#include "nuzzle.hpp"
#include "model.hpp"
#include <cassert>
#include <cstdio>
using namespace pet3d;
int main(){
    static_assert(Sequence::Birthday==26&&Sequence::Festival==28&&Sequence::Nuzzle==29);
    auto k=Sequence::Nuzzle;
    Life a;Sequence::start(a,k,1,0,true);
    assert(a.cue==k&&a.duration==3.72&&a.manual);
    int bites=0,laps=0;
    double previous=0,jaw=0;
    for(int i=0;i<=1000;i++){
        Pose p;
        Sequence::pose(p,k,1,i/1000.,1,true);
        if(p.lick>.001&&previous<=.001)++laps;
        if(p.jaw>.7&&jaw<=.7)++bites;
        assert(p.lick>=0&&p.lick<=1&&p.contact>=0&&p.contact<=1&&p.hiss==0);
        if(!i||i==1000)assert(p.contact==0&&p.remorse==0&&p.lick==0&&p.jaw==0);
        previous=p.lick;jaw=p.jaw;
    }
    assert(bites==1&&laps==2);
    int checks=0;
    for(int n:{32,47,64,80,160,320})for(int slot=0;slot<8;slot++)
    for(int sign:{-1,1})for(int scale:{81,100,112})for(double u:{.19,.562,.751}){
        Pose p;p.style=p.style.forOutfit(slot);
        p.style.value[FoxStyle::Head]=scale;
        Sequence::pose(p,k,slot,u,sign,true);
        assert(p.contact==1);
        Cub cub;
        cub.begin(n*2,p.projectionSpan(n));
        cub.build(p,slot);
        auto actual=cub.head.at(u<.4?V{0,-.276f,.556f}:Cub::tonguePoint(1,0,p.lick));
        auto dest=Cub::mouthTarget(p);
        double z=n/p.projectionSpan(n);
        int cx=NuzzlePlay::center(-300,-480,std::round(dest.x*z),p.contact,-1200,0);
        int cy=NuzzlePlay::center(200,400,std::round(-dest.y*z),p.contact,0,950);
        assert(std::abs(cx+actual.x*z+480)<=.501&&std::abs(cy-actual.y*z-400)<=.501);
        ++checks;
    }
    for(int sign:{-1,1})for(int frame:{10,35,55,83,97,124,150,173,190}){
        Life life;Sequence seq;Sequence::start(life,k,1,0,true);life.sign=sign;
        Pose p;double t=0;
        for(int j=0;j<=frame+28;j++){
            t=j/60.;
            life.update(t,j==frame?11:0,1,0,0,0,false,false,false,true,false,j<frame?10.:t-frame/60.,true);
            p={};p.walk=j>=frame?1.:0.;seq.apply(p,life,t,1);
        }
        assert(!life.cue&&p.lick==0&&p.contact==0&&p.remorse==0&&p.walk==1);
    }
    NuzzlePlay autoPlay;
    for(int i=0;i<10;i++)assert(!autoPlay.consider(i,false,true,true,false,.51));
    for(int i=1;i<=3;i++){
        assert(!autoPlay.consider(i*3,true,true,true,false,0));
        assert(autoPlay.consider(i*3+1.6,true,false,false,false,.6)==(i==3));
    }
    assert(!autoPlay.consider(12,true,true,true,false,0));
    assert(!autoPlay.armed);
    assert(!autoPlay.consider(66,true,true,true,false,0));
    assert(!autoPlay.consider(67,true,false,true,true,0));
    assert(!autoPlay.consider(68,true,false,false,false,.6));
    assert(!autoPlay.armed&&autoPlay.turns==0);
    printf("PASS one nip, two licks, %d contacts within 0.51px/axis away from edges, interrupt, opt-in, cooldown\n",checks);
}
