// JNI adapter for the portable desktop player. No system-wide input is polled.
#include <jni.h>
#include <android/bitmap.h>
#include <cstring>
#include "Player.hpp"

namespace {
using namespace macfox;
struct World {
    Player pet;
    Renderer worker;
    Frame frame;
    toyart::Canvas brush;
    std::vector<uint32_t> toy;
    unsigned revision=1;
    double last=-1;
    double turn=0,goal=0;
    bool redraw=true;
    bool fixed=false;
    int lastWidth=0, lastHeight=0, lastSize=0;
    float bounds[4]{};
    void silhouette(int n){
        int l=n,t=n,r=0,b=0;
        for(int y=0;y<n;++y){
            const auto* row=&frame.pixels[size_t(y)*n];
            int i=0;while(i<n&&row[i]<0x08000000u)++i;
            if(i==n)continue;
            int j=n;while(j>i&&row[j-1]<0x08000000u)--j;
            l=std::min(l,i);r=std::max(r,j);t=std::min(t,y);b=y+1;
        }
        if(l<r&&t<b){
            bounds[0]=.5f-float(l)/n;bounds[1]=.5f-float(t)/n;
            bounds[2]=float(r)/n-.5f;bounds[3]=float(b)/n-.5f;
        }
    }
    void dirty(){redraw=true;++revision;}
};
World& world(jlong h){return *reinterpret_cast<World*>(h);}
bool put(JNIEnv* env,jobject target,int n,const std::vector<uint32_t>& rgba){
    AndroidBitmapInfo a{};void* p=nullptr;
    if(!target||n<=0||rgba.size()<size_t(n*n)||AndroidBitmap_getInfo(env,target,&a)!=0||
       a.format!=ANDROID_BITMAP_FORMAT_RGBA_8888||a.width<unsigned(n)||a.height<unsigned(n)||
       AndroidBitmap_lockPixels(env,target,&p)!=0)return false;
    if(a.stride==unsigned(n*4))std::memcpy(p,rgba.data(),n*n*4);
    else for(int y=0;y<n;y++)std::memcpy(static_cast<char*>(p)+a.stride*y,rgba.data()+y*n,n*4);
    AndroidBitmap_unlockPixels(env,target);return true;
}
}
#define API(ret,fn) extern "C" JNIEXPORT ret JNICALL Java_studio_neatb_sucursor_Scene_##fn
API(jint,festival)(JNIEnv*,jclass,jint day){
    return festival::occasion(day/10000,day/100%100,day%100);
}
API(jlong,create)(JNIEnv*,jclass,jboolean fixed){
    auto* w=new World;
    w->fixed=fixed;
    w->pet.distance=51;
    w->pet.wardrobe.everyday=1;
    w->pet.wardrobe.autoNoel=false;
    return reinterpret_cast<jlong>(w);
}
API(void,dispose)(JNIEnv*,jclass,jlong h){delete reinterpret_cast<World*>(h);}
// Parsing happens on the library worker. Only the main thread touches a World.
// The worker's temporary reference and all queued poses own independent handles.
API(jlong,parsePack)(JNIEnv* env,jclass,jbyteArray content,jbyteArray info){
    const int n=env->GetArrayLength(content);
    if(n<1||n>int(FoxPack::maxBytes)||env->GetArrayLength(info)<98)return 0;
    std::string text(n,'\0');
    env->GetByteArrayRegion(content,0,n,reinterpret_cast<jbyte*>(text.data()));
    unsigned line=0;
    auto p=FoxPack::parse(text,line);
    if(!p||p->name.size()>96)return 0;
    jbyte header[]={jbyte(p->fox),jbyte(p->name.size())};
    env->SetByteArrayRegion(info,0,2,header);
    env->SetByteArrayRegion(info,2,p->name.size(),reinterpret_cast<const jbyte*>(p->name.data()));
    return reinterpret_cast<jlong>(new PackPtr(std::move(p)));
}
API(void,releasePack)(JNIEnv*,jclass,jlong pack){delete reinterpret_cast<PackPtr*>(pack);}
API(void,setPack)(JNIEnv*,jclass,jlong h,jlong pack){
    auto& w=world(h);auto& p=w.pet;
    p.pack=pack?*reinterpret_cast<PackPtr*>(pack):PackPtr{};
    p.toys.reset();p.offer=p.requested=0;p.life={};p.transitions={};
    w.dirty();
}
API(jint,configure)(JNIEnv*,jclass,jlong h,jint day,jint outfit,jint color,jint toySize,jint flags,jint sleep){
    auto& w=world(h);
    auto& p=w.pet;
    p.wardrobe.day(day/10000,day/100%100,day%100);
    const int old=p.wardrobe.outfit;
    p.wardrobe.selectOutfit(outfit);
    if(old!=p.wardrobe.outfit){p.toys.reset();p.offer=p.requested=0;p.life={};p.transitions={};}
    p.colorMode=0;
    if(color>=0&&color<8){
        p.colorMode=1;p.looks.coats[8]=PaintSet::tone(color);
    }
    p.autoToy=(flags&1)&&!w.fixed?5:0;
    p.shrink=!!(flags&2);p.hiss=!!(flags&4);p.fx=!!(flags&8);p.automatic=!!(flags&16);
    p.naps=sleep>0;p.sleepSeconds=std::clamp(int(sleep),10,600);
    p.toySize=std::clamp(int(toySize),35,100);
    w.dirty();
    return p.wardrobe.outfit;
}
API(void,command)(JNIEnv*,jclass,jlong h,jint k){
    auto& w=world(h);auto& p=w.pet;
    if(k==110)w.goal+=1.5707963267948966;
    else if(k==111)w.turn=w.goal=0;
    else if(k>=100&&k<=105&&!w.fixed){
        p.toys.reset();p.toss(k-100);
    }else if(k>0&&k<Sequence::Limit&&!(p.pack&&(k==24||k==25))){
        p.gesture(k);p.still=.25;
    }else if(!k){p.reset=true;p.toys.reset();p.offer=p.requested=0;}
    w.dirty();
}
API(void,step)(JNIEnv* env,jclass,jlong h,jfloat delta,jfloat x,jfloat y,jint held,
    jint width,jint height,jint side,jint pixels,jobject body,jobject toy,jfloatArray result){
    auto& w=world(h);auto& p=w.pet;
    if(side<16||pixels<16||pixels>768||width<1||height<1||env->GetArrayLength(result)<16)return;
    if(width!=w.lastWidth||height!=w.lastHeight||side!=w.lastSize){
        p.reset=true;p.toys.reset();w.dirty();w.lastWidth=width;w.lastHeight=height;w.lastSize=side;
    }
    // Limit very long jumps across the home screen so the pet can catch up on foot.
    if(!p.reset&&!w.fixed){
        const double limit=std::max(120.,side*3.5);
        const double dist=std::hypot(x-p.lastX,y-p.lastY);
        if(dist>limit){x=p.lastX+(x-p.lastX)*limit/dist;y=p.lastY+(y-p.lastY)*limit/dist;}
    }
    const double dt=std::clamp(double(delta),.0001,.10);
    auto pose=p.step(dt,x,y,held,side,pixels,0,width,0,height);
    // Rotate only the sampled wardrobe preview. The live gait stays in world space.
    bool turning=w.turn!=w.goal;
    if(turning){
        w.turn+=(w.goal-w.turn)*(1-std::exp(-dt*14.0));
        if(std::abs(w.goal-w.turn)<.002)w.turn=w.goal=std::remainder(w.goal,6.283185307179586);
    }
    pose.yaw+=w.turn;
    auto snap=p.toys.snapshot();
    const bool active=turning||p.motion.active()||p.motion.actingAtRest()||p.life.cue||p.transitions.settling||
                      p.scale.settling()||p.playing||p.requested||p.offer||held;
    if(w.redraw||active||p.elapsed-w.last>=(pose.sleep>.98?.24:.078)){
        w.worker.post(pose,p.slot(),pixels,w.revision,p.overlay());
        w.last=p.elapsed;w.redraw=false;
    }
    auto& f=w.frame;
    bool copied=w.worker.read(f)&&f.generation==w.revision&&f.width==pixels&&put(env,body,pixels,f.pixels);
    if(copied)w.silhouette(pixels);
    int tn=0;
    if(snap.kind&&snap.alpha>.005){
        tn=std::min(snap.side,256);
        Toys::draw(snap,tn,w.brush,w.toy);
        if(!put(env,toy,tn,w.toy))tn=0;
    }
    auto fit=[](double x,int length,double r){return float(std::clamp(x,std::min(length*.5,r),std::max(length*.5,length-r)));};
    float a[]={fit(p.cx,width,.41*side),fit(p.cy,height,.39*side),float(copied),float(active||tn>0),
        float(snap.x),float(snap.y),float(snap.side),float(tn),float(snap.alpha),float(snap.kind),
        float(p.life.cue),float(pose.sleep),w.bounds[0],w.bounds[1],w.bounds[2],w.bounds[3]};
    env->SetFloatArrayRegion(result,0,16,a);
}
