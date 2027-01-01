#include "motion.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using Act = Motion::Act;
constexpr double dt=1./60., tau=6.283185307179586;
[[noreturn]] void fail(const char* rule,int line) {
    std::fprintf(stderr,"FAIL motion_test.cpp:%d %s\n",line,rule);
    std::exit(1);
}
#define CHECK(rule) do { if(!(rule)) fail(#rule,__LINE__); } while(0)

struct Scene {
    Motion m;
    double size=100, offset=.67, sensitivity=1, nap=60;
    double x=-635, y=-152;
    Scene() { m.reset(x,y,size); }
    const Pose& step(double dx=0,double dy=0,int buttons=0,int pressed=0,int wheel=0,double elapsed=dt) {
        x+=dx; y+=dy;
        double before=m.pose.yaw;
        m.step(elapsed,x,y,size,size*offset,sensitivity,nap,buttons,pressed,wheel);
        auto& p=m.pose;
        CHECK(std::isfinite(m.x) && std::isfinite(m.y));
        for(double z:{p.walk,p.run,p.blink,p.sit,p.stretch,p.lie,p.sleep,p.left,p.right,
                      p.drag,p.wheel,p.dizzy,p.brake,p.pounce,p.cape,p.curious,p.greet,p.wave,p.rock,p.nest}) CHECK(z>=0 && z<=1.000001);
        for(double z:{p.breath,p.bob,p.tail,p.ear,p.hat}) CHECK(std::abs(z)<=1.000001);
        CHECK(p.sit+p.stretch+p.lie<=1.000001 && p.sleep<=p.lie);
        CHECK(p.phase>=0 && p.phase<=tau && std::abs(p.yaw)<=tau*.5);
        CHECK(std::abs(std::remainder(p.yaw-before,tau))<=12*elapsed+1e-7);
        CHECK(std::abs(p.headYaw)<=.47 && std::abs(p.pitch)<.65 && std::abs(p.roll)<.55);
        return p;
    }
    void wait(int frames) { while(frames-->0) step(); }
    double range() const { return std::hypot(m.x-x,m.y-y); }
};

void follow() {
    Scene s;
    for(int i=0;i<160;++i) s.step(.65);
    CHECK(s.m.act==Act::Walk && s.m.pose.walk>.9 && s.m.pose.run<.1);
    CHECK(s.m.pose.yaw>1.3 && s.m.pose.yaw<1.7);
    for(int i=0;i<90;++i) s.step(6);
    CHECK(s.m.act==Act::Run && s.m.pose.run>.95 && s.m.pose.cape>.72);
    double facing=s.m.pose.yaw;
    bool turned=false;
    for(int i=0;i<100;++i) {
        auto& p=s.step(-6);
        if(std::abs(std::remainder(p.yaw-facing,tau))>2.8) turned=true;
    }
    CHECK(turned && s.m.pose.yaw< -1.4);
    double start=s.m.x, braking=0, hat=0;
    for(int i=0;i<36;++i) {
        auto& p=s.step();
        braking=std::max(braking,p.brake);
        hat=std::max(hat,std::abs(p.hat));
    }
    // The previous 10..13 px was pursuit lag carried past the stop.
    // At 360 px/s and ~22 ms of remaining lag the overshoot is ~8 px.
    std::printf("Braking distance %.2f px, brake %.3f and hat %.3f\n",start-s.m.x,braking,hat);
    CHECK(braking>.8 && hat>.3 && start-s.m.x>7 && start-s.m.x<9.5);
    CHECK(s.m.pose.cape<.21 && std::abs(s.range()-67)<.2);
    s.wait(90);
    CHECK(!s.m.active() && s.m.act==Act::Idle && s.m.pose.brake==0);
    std::puts("PASS walk, run, turn, brake, settle, independent hat/cape");
}

void paws() {
    for(int key:{1,2,4}) {
        Scene s;
        s.wait(60);
        double left=0,right=0,range=s.range();
        for(int i=0;i<54;++i) {
            auto& p=s.step(0,0,0,i==0?key:0,0,i==0?.23:dt);
            left=std::max(left,p.left); right=std::max(right,p.right);
            range=std::min(range,s.range());
            CHECK(p.walk==0 && p.run==0 && p.drag==0);
        }
        CHECK((key&5)?left>.88:left==0);
        CHECK((key&6)?right>.88:right==0);
        CHECK(range<56 && std::abs(s.range()-67)<.01);
        CHECK(s.m.pose.left<.01 && s.m.pose.right<.01 && s.m.pose.pounce==0);
    }
    Scene hold;
    for(int i=0;i<150;++i) {
        auto& p=hold.step(1,0,1,i==0);
        if(i>30) CHECK(hold.m.act==Act::Drag && p.drag>.96 && p.left>.65 && p.pounce==0);
    }
    for(int i=0;i<54;++i) CHECK(hold.step().pounce==0);
    CHECK(hold.m.pose.drag<.001 && hold.m.pose.left<.001);
    Scene burst;
    int peaks=0;
    for(int i=0;i<100;++i) {
        double old=burst.m.pose.pounce;
        auto& p=burst.step(0,0,0,1<<(i%3));
        if(old<.8 && p.pounce>=.8) ++peaks;
        CHECK(p.drag==0);
    }
    burst.wait(60);
    CHECK(peaks>=5 && peaks<=7 && burst.m.act==Act::Idle);
    CHECK(burst.m.pose.left<.01 && burst.m.pose.right<.01 && !burst.m.active());
    std::printf("PASS left, right, both, long drag, 100 synthetic edges -> %d pounces in burst, settled\n",peaks);
}

void feedback() {
    Scene up,down;
    double peak=0,pitchDelta=0;
    for(int i=0;i<120;++i) {
        bool moving=i<40;
        auto& a=up.step(0,0,0,0,moving?1:0);
        auto& b=down.step(0,0,0,0,moving?-1:0);
        peak=std::max(peak,a.wheel);
        pitchDelta=std::max(pitchDelta,a.pitch-b.pitch);
    }
    CHECK(peak>.95 && pitchDelta>.19 && !up.m.active() && !down.m.active());
    Scene shakes;
    bool dizzy=false;
    for(int i=0;i<75;++i) {
        auto& p=shakes.step((i/7)%2?-13:13);
        if(p.dizzy>.8) dizzy=true;
    }
    CHECK(dizzy);
    shakes.wait(120);
    CHECK(shakes.m.pose.dizzy==0 && !shakes.m.active());
    Scene jitter;
    for(int i=0;i<160;++i) CHECK(jitter.step((i%2)?7:-7).dizzy==0);
    std::puts("PASS repeated wheel in both directions, shake response, jitter rejection and recovery");
}

void rest() {
    Scene awake;
    double blink=0,ear=0,tail=0,breath=0,look=0;
    for(int i=0;i<450;++i) {
        auto& p=awake.step();
        blink=std::max(blink,p.blink); ear=std::max(ear,std::abs(p.ear));
        tail=std::max(tail,std::abs(p.tail)); breath=std::max(breath,p.breath);
        look=std::max(look,p.pitch);
    }
    CHECK(blink>.9 && ear>.75 && tail>.4 && breath>.95 && look>.1);
    constexpr std::array<Act,4> sequence={Act::Sit,Act::Stretch,Act::Lie,Act::Sleep};
    for(int nap:{5,60,600}) {
        Scene s;
        s.nap=nap;
        size_t seen=0;
        for(double elapsed=0;elapsed<nap+1;) {
            double h=s.m.active()?dt:(s.m.pose.sleep>.96?.32:.125);
            s.step(0,0,0,0,0,h);
            elapsed+=h;
            if(seen<sequence.size() && sequence[seen]==s.m.act) ++seen;
        }
        CHECK(seen==sequence.size() && s.m.pose.blink>.99 && !s.m.active());
        auto tap=s;
        double paw=0;
        for(int i=0;i<45;++i) paw=std::max(paw,tap.step(0,0,0,i?0:2).right);
        CHECK(paw>.86 && tap.m.pose.sleep<.01);
        s.step(4,0,0,0,0,.32);
        CHECK(s.m.act==Act::Wake && s.m.active());
        for(int i=0;i<60;++i) s.step(4);
        CHECK(s.m.act==Act::Run && s.m.pose.lie<.01 && s.m.pose.sleep<.01);
    }
    std::puts("PASS idle detail, sit -> stretch -> lie -> sleep, click/move wake (5, 60, 600 simulated seconds)");
}

void gestures() {
    // Verify both choices of foreleg and the cached version of the sleeping
    // pose, including an interrupted greeting and the very short nap mode.
    for(int sign:{-1,1}) for(int nap:{5,12,60}) for(int rate:{8,12}){
        Scene s; s.nap=nap;
        for(int i=0;i<75;i++)s.step(3*sign);
        double peek=0,greet=0,wave=0,bow=0,nest=0;
        bool interrupted=false, cached=false;
        Pose cachedPose;
        for(double t=0;t<nap+2;){
            double h=s.m.active()?dt:1./rate;
            Pose p=s.step(0,0,0,0,0,h);
            t+=h;
            CHECK(p.side==-sign);
            CHECK(p.left==0&&p.right==0&&p.pounce==0);
            peek=std::max(peek,p.curious);
            greet=std::max(greet,p.greet);
            wave=std::max(wave,p.wave);
            bow=std::max(bow,p.rock);
            nest=std::max(nest,p.nest);
            int index=s.m.restFrame(rate,cachedPose);
            if(index>=0){
                CHECK(cachedPose.side==p.side && p.greet<.0001 && p.curious<.0001);
                if(p.sleep>.99) {
                    CHECK(cachedPose.nest==1 && cachedPose.sleep==1);
                    cached=true;
                }
            }
            if(p.wave>.72&&!interrupted){
                Scene tap=s;
                double peak=0;
                for(int i=0;i<36;i++){
                    auto& q=tap.step(0,0,0,i==0?4:0);
                    peak=std::max(peak,std::min(q.left,q.right));
                    if(q.left>.4)CHECK(q.greet<.19);
                }
                CHECK(peak>.86 && tap.m.pose.greet<.001);
                interrupted=true;
            }
        }
        CHECK(cached && nest>.98 && bow>.72);
        if(nap==5) CHECK(peek==0 && greet==0 && wave==0);
        else CHECK(peek>.95 && greet>.95 && wave>.90 && interrupted);
        s.step(4);
        s.wait(25);
        CHECK(s.m.pose.nest<.005 && s.m.pose.sleep<.005);
    }
    std::puts("PASS both sides, 8/12 Hz idle, curious, greeting, interrupt, bow and tail cradle");
}

void boundaries() {
    for(double scale:{1.,1.25,1.5,2.}) for(double size:{32.,80.,160.})
        for(double offset:{.32,.67,1.5}) for(double sensitivity:{.5,2.}) {
            Scene s;
            s.size=scale*size; s.offset=offset; s.sensitivity=sensitivity;
            for(int i=0;i<180;++i)
                s.step(std::sin(.07*i)*.12*s.size,std::cos(.07*i)*.06*s.size,
                       i>45 && i<80 ? 2 : 0, i==45 ? 2 : 0,i==82 ? -1 : 0,
                       i%3==0?.026:.013);
            s.step(7141,-2428);
            CHECK(std::abs(s.range()-s.size*s.offset)<.001);
            s.wait(180);
            CHECK(std::abs(s.range()-s.size*s.offset)<.1 && !s.m.active());
        }
    std::puts("PASS 72 synthetic size, scale, sensitivity and offset combinations, negative coordinates and long jumps");
}
}

int main() {
    for(int rate:{60,120,144,165}){
        Scene s;
        s.size=160;
        for(int i=0;i<rate*2;i++)s.step(600./rate,0,0,0,0,1./rate);
        double ms=(s.x-s.m.x-s.size*s.offset)/600*1000;
        std::printf("Follow error at %d Hz beyond normal offset %.2f ms\n",rate,ms);
        CHECK(ms>0 && ms<29);
        double prev=s.m.x;
        for(int i=0;i<rate;i++){
            s.step(0,0,0,0,0,1./rate);
            CHECK(std::abs(s.m.x-prev)<12);prev=s.m.x;
        }
    }
    for(int n:{32,80,160,320})for(int i=0;i<8;i++){
        Scene s;s.size=n;s.wait(86);
        double x=s.m.x,y=s.m.y;
        double dx=std::round(cos(i*tau/8)),dy=std::round(sin(i*tau/8));
        s.step(dx,dy,0,0,0,.004);
        CHECK((s.m.x-x)*dx+(s.m.y-y)*dy>.62);
        s.wait(65);
        CHECK(std::abs(s.m.x-x-dx)<.001&&std::abs(s.m.y-y-dy)<.001);
    }
    follow(); paws(); feedback(); rest(); gestures(); boundaries();
    for(int rate:{4,8,12}){
        Scene s;
        s.nap=60;
        for(int k=0;k<1080;k++)s.step();
        Pose a,b;
        int i=s.m.restFrame(rate,a);
        CHECK(i>=0 && i<6*rate && a.sit==1);
        for(int k=0;k<360;k++)s.step();
        CHECK(i==s.m.restFrame(rate,b));
        CHECK(a.tail==b.tail && a.blink==b.blink && a.breath==b.breath);
        s.step(1);
        CHECK(s.m.restFrame(rate,b)==-1);
    }
    std::puts("PASS settled 6-second phase repeat and immediate input invalidation");
}
