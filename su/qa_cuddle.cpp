// Sweep the rendered joint endpoints, independently of the target returned
// by the host. Covers mirroring, input cancellation and automatic playback.
#include "nuzzle.hpp"
#include "model.hpp"
#include <cassert>
#include <cstdio>
using namespace pet3d;
int main(){
    static_assert(Sequence::Cheek==30&&Sequence::Boop==31&&Sequence::Hug==32);
    static Cub cub;
    int checks=0;
    for(int k=Sequence::Cheek;k<=Sequence::Hug;k++){
        for(int sign:{-1,1}){
            double prev=0;
            int presses=0;
            for(int i=0;i<=1000;i++){
                Pose p;
                Sequence::pose(p,k,1,i/1000.,sign,true);
                assert(p.contact>=0&&p.contact<=1&&!p.jaw&&!p.hiss&&!p.lick);
                if(i==0||i==1000)assert(!p.holding&&!p.cheek&&!p.contact&&!p.noseTouch&&!p.squeeze&&!p.plantL&&!p.plantR);
                double amount=k==Sequence::Hug?p.squeeze:k==Sequence::Boop?p.contact:p.pounce;
                double level=k==Sequence::Boop?.97:.05;
                if(amount>level&&prev<=level)++presses;
                prev=amount;
            }
            assert(presses==2);
            for(double cut:{.07,.25,.40,.66,.88}){
                Life a;Sequence seq;Sequence::start(a,k,1,0,true);a.sign=sign;
                int frame=int(a.duration*cut*60);
                Pose p;
                for(int j=0;j<=frame+28;++j){
                    double t=j/60.;
                    a.update(t,j==frame?11:0,1,0,0,0,false,false,false,true,false,j<frame?10.:(j-frame)/60.,true);
                    p={};p.walk=j>=frame?1.:0.;seq.apply(p,a,t,1);
                }
                assert(!a.cue&&!p.contact&&!p.cheek&&!p.clasp&&!p.holding&&!p.noseTouch&&!p.squeeze&&!p.plantL&&!p.plantR&&p.walk==1);
            }
            for(int n:{32,80,150,320})for(int slot=0;slot<8;slot++)for(int style:{-1,0,1})for(int phase:{0,1}){
                Pose p;p.side=-sign;p.yaw=-sign*2.95;p.breath=.21;
                if(style)for(int a=0;a<FoxStyle::Measures;a++)p.style.value[a]=style<0?FoxStyle::low[a]:FoxStyle::high[a];
                p.style=p.style.forOutfit(slot);
                double u=k==Sequence::Boop?(phase?.676:.381):k==Sequence::Hug?(phase?.69:.425):(phase?.623:.352);
                Sequence::pose(p,k,slot,u,sign,true);
                assert(p.contact==1);
                Joints rig;p.debug=&rig;
                cub.begin(n*2,p.projectionSpan(n));cub.build(p,slot);
                V actual{};
                if(k==Sequence::Hug){
                    // 5 spine/head + 6 tail, then 3 links per limb, forepaw first.
                    assert(rig.count>=23);
                    const auto &r=rig.lines[12],&l=rig.lines[18];
                    actual={(r.bx+l.bx)*.5f,(r.by+l.by)*.5f,0};
                    assert(l.bx>r.bx);
                    // Both sole centres must be planted. Wrist midpoint above
                    // the toes exposes any regression to a palms-up embrace.
                    const auto ar=cub.base.at({-.15f,.086f,.965f});
                    const auto al=cub.base.at({.15f,.086f,.965f});
                    assert(p.lie>.80&&!p.left&&!p.right);
                    assert(r.ay>r.by&&l.ay>l.by);
                    assert(std::abs(actual.y-(ar.y+al.y)*.5f)<.019f);
                }else if(k==Sequence::Boop)actual=cub.head.at({0,-.199f,.571f+.042f});
                else{
                    float x=sign*(.752f-.152f*float(p.rub)),y=-.309f-.096f*float(p.rub);
                    actual=cub.head.at(Cub::skull({x,y,std::sqrt(1-x*x-y*y)}));
                }
                V aim=Cub::mouthTarget(p);
                double scale=n/p.projectionSpan(n);
                int x=NuzzlePlay::center(-120,-350,std::round(aim.x*scale),p.contact,-1100,0);
                int y=NuzzlePlay::center(320,440,std::round(-aim.y*scale),p.contact,0,950);
                assert(std::abs(x+actual.x*scale+350)<=.501&&std::abs(y-actual.y*scale-440)<=.501);
                ++checks;
            }
        }
    }
    int bellyChecks=0;
    for(int n:{32,80,150,320})for(int slot=0;slot<8;slot++)for(int sign:{-1,1}){
        BellyTouch touch;
        assert(touch.sample(.016,n,0,0,0,0,false)&&!touch.level);
        for(int i=0;i<32;i++)assert(touch.sample(.016,n,sign*n*.054,1,2,1,false));
        assert(touch.level>.39);
        Pose waiting,pet;waiting.petInput=0;pet.petInput=touch.level;
        pet.style=waiting.style=pet.style.forOutfit(slot);
        Sequence::pose(waiting,Sequence::Belly,slot,.49,sign,true);
        Sequence::pose(pet,Sequence::Belly,slot,.49,sign,true);
        // The dry cue requests a rub: visible eyes, gaze towards the user.
        // Verify both directions before the first stroke and after release.
        for(double u:{.34,.375,.43,.49,.62,.70,.76}){
            Pose q;q.petInput=0;q.style=pet.style;
            Sequence::pose(q,Sequence::Belly,slot,u,sign,true);
            cub.begin(n*2,q.projectionSpan(n));cub.build(q,slot);
            assert(q.blink<.12&&q.contact>.99);
            assert(cub.head.z.z>.89f*std::sqrt(cub.head.z.dot(cub.head.z)));
        }
        assert(waiting.rollFold==sign && pet.rollFold==sign);
        assert(pet.contact==1&&sign*pet.bank>1.5&&pet.tuck>waiting.tuck);
        assert(pet.blink>waiting.blink+.25&&std::abs(pet.kick)>.1);
        cub.begin(n*2,pet.projectionSpan(n));cub.build(pet,slot);
        V actual=cub.base.at({0,.157f,.018f}),aim=Cub::mouthTarget(pet);
        assert((actual-aim).dot(actual-aim)<1.e-9f);
        assert(!touch.sample(.016,n,n,0,10,0,false)&&!touch.level);
        assert(!touch.sample(.016,n,0,0,1,1,true));
        Life a;Sequence seq;Sequence::start(a,Sequence::Belly,slot,0,true);a.sign=sign;
        Pose p;
        for(int j=0;j<233;j++){
            double t=j/60.;
            a.update(t,j==204?n:0,1,0,0,0,false,false,false,true,false,j<204?1.:(j-204)/60.,true);
            p={};seq.apply(p,a,t,slot);
        }
        assert(!a.cue&&!p.contact&&!p.bank&&!p.tuck&&!p.kick&&!p.rollFold);
        ++bellyChecks;
    }
    printf("PASS %d belly rubs, 448 open-eye orientations, pressure, projected contact, leave, button and fade-out\n",bellyChecks);
    CuddlePlay c;
    for(int i=0;i<7;i++){
        assert(!c.consider(false,true,true,false,0));
        assert(!c.consider(true,false,false,false,.8));
        assert(!c.consider(true,true,true,false,0));
        assert(!c.consider(true,false,false,false,.2));
        assert(!c.consider(true,true,true,false,0));
        assert(!c.consider(true,false,true,true,.8));
        assert(!c.consider(true,false,false,false,.8));
        Life a;int result=0;
        for(int j=1;j<=180;++j){
            double now=j/60.,dx=j<=48?(j%16<8?3.:-3.):0.;
            int hit=a.update(now,dx,1,0,0,0,false,false,false,true,false,std::max(0.,now-.8),true);
            int event=c.consider(true,hit==Life::Purr,a.cue==Life::Purr,false,std::max(0.,now-.8));
            if(event){assert(!result);result=event;}
        }
        assert(result==Sequence::Cheek+i%3);
    }
    std::printf("PASS three double beats, %d contacts within 0.51 px per axis, 30 interrupts, gesture cycles\n",checks);
}
