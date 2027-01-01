#pragma once
#include "motion.hpp"
#include "model.hpp"
#include "nuzzle.hpp"
#include "festival.hpp"
#include "run-scale.hpp"
#include "Scene.hpp"
#include "Link.hpp"
#include <thread>
#include <condition_variable>
#include <mutex>
#include <chrono>
namespace macfox {
struct Player : Settings {
    festival::Wardrobe wardrobe;
    Motion motion;
    Life life;
    Sequence transitions;
    RunScale scale;
    BellyTouch belly;
    CuddlePlay cuddles;
    NuzzlePlay nip;
    PackPtr pack;
    Looks looks;
    Toys toys;
    Link link;
    bool playing=false,busy=false,volumeChanged=false;
    int held=0,requested=0,wheel=0,soundCue=0,volumeValue=50,offer=0;
    double toyDue=0;
    std::shared_ptr<Effects> effects=std::make_shared<Effects>();
    bool caption=false;
    Overlay overlay()const{
        Overlay o;o.cue=life.cue;o.phase=life.phase(elapsed);o.sign=life.sign;o.theme=theme;
        o.level=volumeValue;o.enabled=fx;o.caption=caption;o.effects=effects;
        o.accent=looks.book.cards[looks.book.current].accent;return o;
    }
    void toss(int k){
        requested=0;offer=k;toyDue=elapsed+5;still=0;
        if(!k)toys.launch(0,elapsed);
    }
    double lastX=0,lastY=0,elapsed=0,deadline=0,still=0,targetX=0,targetY=0,cx=0,cy=0;
    bool reset=true;
    int slot() const {return pack?0:wardrobe.outfit;}
    void gesture(int cue){
        // Let the user move the pointer away from the menu before anchoring.
        toys.reset();offer=0;requested=cue;deadline=elapsed+5.;still=0;
    }
    Pose step(double dt,double x,double y,int buttons,int side,int pixels=0,
              double left=-1e6,double right=1e6,double top=-1e6,double bottom=1e6){
        if(reset){
            lastX=x;lastY=y;held=buttons;
            motion.reset(x,y,side);reset=false;
            life={};transitions={};belly={};nip={};cuddles={};
        }
        elapsed+=dt;
        int edge=buttons&~held;
        double dx=x-lastX,dy=y-lastY;
        bool moved=dx!=0||dy!=0;
        lastX=x;lastY=y;held=buttons;
        int scroll=std::clamp(wheel,-3,3);wheel=0;
        int nap=naps?sleepSeconds:0;
        motion.step(dt,x,y,side,side*distance/100.,sensitivity/100.,nap,buttons,edge,scroll,roll);
        auto p=motion.pose;
        int look=slot();
        p.style=looks.style(look,*this);
        p.snowcap=wardrobe.snowcap();p.pack=pack;
        auto old=life.sequence;
        double idle=motion.quiet();
        still=moved||buttons||scroll?0:still+dt;
        if(elapsed>toyDue||edge)offer=0;
        if(offer&&still>=.22){
            life={};transitions={};toys.launch(offer,elapsed);offer=0;
        }
        cx=motion.x;cy=motion.y;
        bool reserved=requested||offer||life.cue||life.manual||transitions.settling;
        playing=toys.tick(elapsed,dt,side,{int(left),int(top),int(right),int(bottom)},
            {int(std::lround(x)),int(std::lround(y))},buttons,edge|(scroll?8:0),moved,
            reserved&&!toys.playing()?0:autoToy,idle,nap,cx,cy,p,toySize);
        if(life.manual||requested||playing)life.next=std::max(life.next,idle+.65);
        bool touching=life.cue==Sequence::Belly&&life.release<0&&
            belly.sample(dt,side,x-targetX,y-targetY,dx,dy,buttons!=0||scroll||playing);
        int hit=life.update(elapsed,touching?0:dx,1,buttons,edge,scroll,busy&&wait&&!playing,volumeChanged&&volume,
                            !touching&&p.dizzy>.01,roll,special&&!playing&&(!nap||idle+3<nap*.75),
                            touching?std::max(.12,idle):idle,look==1);
        volumeChanged=false;
        if(life.warning(elapsed,hiss&&!playing,moved,edge,buttons,scroll))hit=Life::Hiss;
        if(old!=life.sequence&&old%3==0&&hit!=Life::Hiss&&!pack)
            Sequence::start(life,Sequence::One+int((old/3)%2),look,elapsed,false);
        if(special&&!reserved&&!playing&&!life.cue&&!buttons&&!edge&&!scroll&&idle>.42){
            if(int event=link.pop(elapsed))Sequence::start(life,Sequence::Birthday+event-1,look,elapsed,false);
        }
        if(elapsed>deadline||edge||scroll)requested=0;
        const bool manual=requested&&still>=.22;
        const bool blocked=requested||playing||scroll||buttons||life.manual||(life.cue&&life.cue!=Life::Purr);
        bool after=nip.consider(elapsed,playful,hit==Life::Purr,life.cue==Life::Purr,blocked,idle);
        int close=cuddles.consider(automatic,hit==Life::Purr,life.cue==Life::Purr,blocked||after,idle);
        if(manual||after||close){
            int k=manual?requested:after?int(Sequence::Nuzzle):close;
            requested=0;
            Sequence::start(life,k,look,elapsed,manual);
            if(Sequence::atCursor(k)){
                targetX=x;targetY=y;belly={};
                life.sign=NuzzlePlay::facing(x,motion.x,left,right,side);
            }
        }
        if(Sequence::atCursor(life.cue)&&life.release<0&&elapsed-life.began>.09&&
           ((life.cue==Sequence::Belly?!touching:moved)||buttons||scroll||playing))life.release=elapsed;
        if(life.cue==Sequence::Belly)p.petInput=belly.level;
        transitions.apply(p,life,elapsed,look);
        soundCue=hit==Life::Hiss?0:hit;
        if(life.cue==Life::Hiss&&!life.exhaled&&life.release<0&&p.jaw>.42){
            life.exhaled=true;soundCue=Life::Hiss;
        }
        p.visualScale=scale.step(dt,p.walk*p.run,shrink&&!playing);
        if(p.contact>0){
            auto tip=pet3d::Cub::mouthTarget(p);
            const double ratio=double(side)/p.projectionSpan(pixels?pixels:side);
            cx+=(targetX-tip.x*ratio-cx)*p.contact;
            cy+=(targetY+tip.y*ratio-cy)*p.contact;
        }
        return p;
    }
};
struct Frame {
    std::vector<uint32_t> pixels;
    int width=0,slot=-1;
    Joints joints{};
    Toys::Study toy{};
    float span=0;
    bool snow=false;
    PackPtr pack;
    unsigned generation=0;
};
// Only the worker owns the software rasterizer. At most one unstarted pose
// is kept. The window location can continue updating during a slow draw.
class Renderer{
    struct Task{Pose p;int slot=0,n=0;unsigned generation=0;Overlay overlay;};
    std::mutex m;
    std::condition_variable wake;
    Task pending;
    Frame front;
    bool quit=false;
    std::thread worker;
    void loop(){
        auto raster=std::make_unique<pet3d::Cub>();
        Frame f;
        for(;;){
            Task next;
            {
                std::unique_lock<std::mutex> lk(m);
                wake.wait(lk,[&]{return quit||pending.n;});
                if(quit)return;
                next=pending;pending.n=0;
            }
            int n=next.n;
            f.width=n;f.slot=next.slot;f.snow=next.p.snowcap;
            f.pack=next.p.pack;f.generation=next.generation;
            f.pixels.assign(n*n,0);
            f.toy=next.overlay.toy;f.joints={};
            int width=f.toy.which?f.toy.body:n;
            f.span=next.p.projectionSpan(width);
            if(next.overlay.rig)next.p.debug=&f.joints;
            renderFox(*raster,f.pixels.data(),width,next.p,next.slot);
            next.overlay.apply(f.pixels.data(),width,next.p,next.slot);
            // BGRA to premultiplied RGBA. Preserve the renderer's alpha.
            for(auto& v:f.pixels)v=(v&0xff00ff00u)|((v&255u)<<16)|((v>>16)&255u);
            std::lock_guard<std::mutex> lk(m);std::swap(front,f);
        }
    }
public:
    Renderer():worker([this]{loop();}){}
    ~Renderer(){
        {std::lock_guard<std::mutex> lk(m);quit=true;}
        wake.notify_one();worker.join();
    }
    void post(Pose p,int slot,int n,unsigned generation=0,Overlay overlay={}){
        {std::lock_guard<std::mutex> lk(m);pending={p,slot,n,generation,std::move(overlay)};}
        wake.notify_one();
    }
    bool read(Frame& out){
        std::lock_guard<std::mutex> lk(m);
        if(!front.width)return false;
        out.width=0;std::swap(front,out);
        return true;
    }
};
}
