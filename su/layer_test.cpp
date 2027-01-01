// Check the exact dirty rectangle contract without opening a desktop window.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <vector>
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstdint>
struct Surface {
    int n=0;
    std::vector<uint32_t> buffer;
    uint32_t* pixels=nullptr;
    HDC dc=(HDC)this;
    void clear(){n=0;buffer.clear();pixels=nullptr;}
    bool fit(int size){n=size;buffer.resize(n*n);pixels=buffer.data();return true;}
    bool show(HWND,int,int,int){return false;}
};
static bool visible=false;
static bool failOnce=false;
static POINT corner{};
static std::vector<uint32_t> screen;
static int dim=0,full=0,partial=0;
static BYTE alpha;
static bool submit(HWND,const UPDATELAYEREDWINDOWINFO* q){
    assert(q->pptDst && q->psize);
    if(failOnce){failOnce=false;return false;}
    Surface* src=reinterpret_cast<Surface*>(q->hdcSrc);
    if(q->pptDst)corner=*q->pptDst;
    if(q->psize){
        dim=q->psize->cx;
        assert(dim==q->psize->cy);
        screen.resize(dim*dim);
    }
    assert(dim==src->n);
    alpha=q->pblend->SourceConstantAlpha;
    RECT r{0,0,dim,dim};
    if(q->prcDirty){r=*q->prcDirty;++partial;}else ++full;
    assert(r.left>=0&&r.right<=dim&&r.top>=0&&r.bottom<=dim);
    for(int y=r.top;y<r.bottom;y++)
        std::copy_n(src->pixels+y*dim+r.left,r.right-r.left,screen.data()+y*dim+r.left);
    return true;
}
#define IsWindowVisible(h) visible
#define SetWindowPos(...) (visible=true)
#define UpdateLayeredWindowIndirect submit
#include "layer.hpp"
int main(){
    int frame=0;
    for(int clipped:{0,1})for(RECT area: {RECT{0,0,1920,1040},RECT{-2048,-120,0,1300}}){
        for(int n:{32,80,83,140,160,280,320}){
            Surface sprite;
            sprite.fit(n);
            for(int f=0;f<148;++f){
                int x=std::clamp(int(area.left+440+360*std::sin(f*.025)+f/40*305),int(area.left),int(area.right)-n);
                int y=std::clamp(int(area.top+538+488*std::cos(f*.025)),int(area.top),int(area.bottom)-n);
                if(f%29==0){x=area.right-n;y=area.top;}
                if(f%41==0){x=area.left;y=area.bottom-n;}
                if(f%53==0)visible=false;
                int opacity=f>77?37:100;
                for(int t=0;t<n*n;t++)sprite.pixels[t]=(t+frame)%17?0xff000000u|(t*127u+frame):0;
                RECT clip{0,0,n,n};
                if(clipped && f%9){
                    clip={f*7%(n/2),f*11%(n/2),n-f*3%(n/2),n-f*5%(n/2)};
                    if(f%11==0)clip={n-3,0,n,4};
                    if(f%11==1)clip={0,n-3,4,n};
                    for(int k=0;k<n*n;k++)
                        if(k/n<clip.top||k/n>=clip.bottom||k%n<clip.left||k%n>=clip.right)sprite.pixels[k]=0;
                }
                assert(movingLayer.show(nullptr,sprite,x+n/2,y+n/2,opacity,area,clip));
                assert(visible && dim>=n && !movingLayer.simple);
                assert(corner.x>=area.left && corner.x+dim<=area.right);
                assert(corner.y>=area.top && corner.y+dim<=area.bottom);
                assert(alpha==opacity*255/100);
                int ox=x-corner.x,oy=y-corner.y;
                assert(ox>=0 && oy>=0 && ox+n<=dim && oy+n<=dim);
                for(int j=0;j<dim;++j){
                    const auto row=screen.data()+j*dim;
                    if(j<oy||j>=oy+n){
                        assert(std::all_of(row,row+dim,[](uint32_t p){return !p;}));
                    }else{
                        assert(std::all_of(row,row+ox,[](uint32_t p){return !p;}));
                        assert(std::equal(row+ox,row+ox+n,sprite.pixels+n*(j-oy)));
                        assert(std::all_of(row+ox+n,row+dim,[](uint32_t p){return !p;}));
                    }
                }
                ++frame;
            }
        }
    }
    assert(partial>full);
    Surface s;s.fit(81);
    failOnce=true;
    assert(!movingLayer.show(nullptr,s,700,400,100,RECT{0,0,1920,1040}));
    assert(movingLayer.simple && !movingLayer.plane.n);
    printf("PASS %d frames, %d full, %d partial, including negative origins, jumps, alpha, resizes, show, fallback\n",frame,full,partial);
}
