// Offline geometry sweep. FOX_GPU fills the same vertex and index arrays as
// the hardware path, without a desktop, graphics device or swap chain.
#include <cassert>
#include <cstdio>
#include <cstring>
#define FOX_GPU
#include "model.hpp"
#include "sequence.hpp"
using namespace pet3d;
static Batch::Point points[Batch::maxPoints];
static Batch::Oval shapes[Batch::maxShapes];
static uint16_t indices[Batch::maxIndices];

int main(){
    Cub cub;
    unsigned frames=0,peak=0,faces=0,ovals=0;
    Batch::GridHistory grids;
    for(int slot=0;slot<8;++slot)for(int side:{-1,1})for(int variant=0;variant<5;++variant){
        Pose base;
        base.side=-side;
        base.style=base.style.forOutfit(slot);
        if(variant){
            for(int i=0;i<=FoxStyle::Pupils;i++){
                bool large=(variant==2 || (variant>=3 && (i%2)==(variant-3)));
                base.style.value[i]=large?FoxStyle::high[i]:FoxStyle::low[i];
            }
        }
        for(int cue=Sequence::Nuzzle;cue<=Sequence::Belly;++cue){
            int count=cue==Sequence::Belly?40:12;
            for(int i=0;i<=count;++i){
                double u=double(i)/count;
                Pose p=base;
                p.snowcap=variant==2 && slot!=6;
                p.time=6.5*u;p.breath=std::sin(2.52*p.time);p.yaw=side*.66;
                if(cue==Sequence::Belly && variant>=3)p.petInput=variant-3;
                Sequence::pose(p,cue,slot,u,side,true);
                Batch b;
                b.points=points;b.indices=indices;b.shapes=shapes;b.reuse(grids);
                cub.batch=&b;cub.w=1536;cub.scale=cub.w/p.projectionSpan(768);
                cub.build(p,slot);cub.batch=nullptr;
                // The head is free to settle only after contact moves from
                // the muzzle to the belly. Keep the rolled skull in reach of
                // the shoulder and leave non-roll gestures exactly aligned.
                Frame torso,skull;
                float chest,hip;
                Cub::place(p,{float(p.phase)/(2*pi),sat(p.run)},torso,skull,chest,hip);
                V delta=cub.head.o-skull.o;
                V root=torso.at({0,chest+.184f,.359f});
                V span=cub.head.o-root;
                if(std::abs(p.bank)*1.18<1)assert(delta.dot(delta)<1e-10f);
                else{
                    V offset=Cub::mouthTarget(p)-torso.at({0,.157f,.018f});
                    assert(offset.dot(offset)<1e-10f);
                }
                if(std::abs(p.bank)>1.5)assert(span.dot(span)<.58f*.58f);
                assert(!b.overflow && b.used && b.indexCount && b.indexCount%3==0);
                for(unsigned k=0;k<b.used;++k){
                    V r=points[k].r;
                    assert(std::isfinite(r.x)&&std::isfinite(r.y)&&std::isfinite(r.z));
                }
                for(unsigned k=0;k<b.indexCount;++k)assert(indices[k]<b.used);
                peak=std::max(peak,b.used);faces=std::max(faces,b.indexCount);ovals=std::max(ovals,b.count);
                ++frames;
            }
        }
    }
    std::printf("PASS %u poses, peaks %u points / %u indices / %u shapes\n",frames,peak,faces,ovals);
}
