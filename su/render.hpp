#pragma once
// Independent switches for byte-for-byte comparison against the scalar raster.
#ifndef FOX_CULL_COLUMNS
#define FOX_CULL_COLUMNS 1
#endif
#ifndef FOX_PAIR_CELLS
#define FOX_PAIR_CELLS 0
#endif
#ifndef FOX_PACKET_ROWS
#define FOX_PACKET_ROWS 1
#endif
#ifndef FOX_SOLID_OVALS
#define FOX_SOLID_OVALS 1
#endif
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif
#ifdef FOX_MESH
#include <cstdio>
#endif
namespace pet3d {
using Ink = uint32_t;
struct V {
    float x,y,z;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float k)const{return {x*k,y*k,z*k};}
    float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
    V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    V unit()const{return *this*(1.f/std::sqrt(std::max(.0000001f,dot(*this))));}
};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr float pi=3.14159265f;
// Periodic fibre patterns use a linear 4096-entry table. Unlike a screen
// texture this stays in bone space and works at every DPI and viewing angle.
struct Wave {
    float samples[4097];
    Wave(){for(int k=0;k<=4096;k++)samples[k]=float(std::sin(k*(6.283185307179586/4096)));}
    float lookup(float a,int shift)const{
        float x=a*(4096.f/(2*pi));
        int j=int(x);j-=x<j;
        int i=(j+shift)&4095;
        return samples[i]+(x-j)*(samples[i+1]-samples[i]);
    }
};
inline const Wave waves;
inline float sinWave(float a){return waves.lookup(a,0);}
inline float cosWave(float a){return waves.lookup(a,1024);}
inline int firstPixel(float x){int n=int(x);return n+(n<x);}
struct Frame {
    V o{0,0,0},x=X,y=Y,z=Z;
    V at(V a)const{return o+x*a.x+y*a.y+z*a.z;}
    Frame shift(V p)const{return {at(p),x,y,z};}
    Frame yaw(float a)const{float c=std::cos(a),s=std::sin(a);return {o,x*c-z*s,y,z*c+x*s};}
    Frame pitch(float a)const{float c=std::cos(a),s=std::sin(a);return {o,x,y*c-z*s,z*c+y*s};}
    Frame roll(float a)const{float c=std::cos(a),s=std::sin(a);return {o,x*c-y*s,y*c+x*s,z};}
    Frame bone(V a,V b)const{
        V up=(b-a).unit(), dir=up.cross(std::abs(up.z)>.9f?X:Z).unit();
        return {at((a+b)*.5f),at(dir)-o,at(up)-o,at(dir.cross(up))-o};
    }
};
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline Ink mix(Ink a,Ink b,int k){
    // 256*a + k*(b-a) is exact in each packed 16-bit channel.
    // The unsigned differences can wrap; the final channel sums cannot.
    const Ink rb=a&0xff00ff,g=a&0xff00;
    return ((((rb<<8)+((b&0xff00ff)-rb)*k)>>8)&0xff00ff)|
           ((((g<<8)+((b&0xff00)-g)*k)>>8)&0xff00);
}
inline Ink shade(Ink c,float v){
    return v>0?mix(c,0xfff9e9,int(sat(v)*88)):mix(c,0x7b3e60,int(sat(-v)*103));
}
struct Vertex {V r;Ink c;};
#ifdef FOX_GPU
#include "gpu/batch.hpp"
#endif
struct Paint {
#ifdef FOX_GPU
    Batch* batch=nullptr;
#endif
    // Root-to-tip markings live in the local frame, including during turns.
    static Ink blend(Ink a,Ink b,float t){return mix(a,b,int(256*sat(t)));}
    static Ink albedo(Ink color,Ink low,float x,float y,float z) {
        if(color==0xffc4d4 && low==0xef88a6){
            float ax=std::abs(x);
            // A warm cream bib that rises into both cheeks; pink on the crown.
            float rim=.18f*sat((z-.2f)*2);
            Ink c=blend(low,color,.48f+.47f*y+rim);
            float whiskers=sinWave(40*ax+17*y)+.52f*sinWave(83*ax+34*y+1);
            float mask=-y-.309f+.279f*ax+.036f*whiskers-.33f*sat(.38f-z);
            c=blend(c,0xfff1e6,(mask+.137f)*4.6f);
            float blush=1.f-(ax-.66f)*(ax-.66f)*20.f-(y+.186f)*(y+.186f)*41.f;
            c=blend(c,0xff8192,sat(blush)*sat(z*2)*.65f);
            float blaze=1.f-x*x*23.f-(y+.24f)*(y+.24f)*7.f;
            float sweep=y+.34f*x*x-.05f*sinWave(6*x+2*z);
            float texture=sinWave(sweep*123.f+3.f*sinWave(18*x))+.58f*sinWave(sweep*176.f+9*z);
            c=blend(c,0xffeddb,sat(.048f+.036f*texture)*sat(ax+.5f*y));
            return blend(c,0xfff4dd,sat(blaze)*sat(z)*.81f);
        }
        return low?blend(color,low,.5f-.5f*y):color;
    }
    Ink borderColor=0xfffff6ef;
    int borderExtra=0;
    int w;
    float scale;
    std::vector<Ink> pixels;
    std::vector<float> zmap;
    std::vector<int> left,right;
#ifdef FOX_MESH
    FILE* obj=nullptr; int vid=0;
    void face(Vertex a,Vertex b,Vertex c){
        if(!obj)return;
        for(Vertex v:{a,b,c}){
            std::fprintf(obj,"v %.6f %.6f %.6f %.4f %.4f %.4f\n",v.r.x,v.r.y,v.r.z,
                ((v.c>>16)&255)/255.f,((v.c>>8)&255)/255.f,(v.c&255)/255.f);
        }
        std::fprintf(obj,"f %d %d %d\n",vid+1,vid+2,vid+3); vid+=3;
    }
#endif
    void begin(int n,float span){
        w=n;scale=w/span; pixels.resize(w*w);zmap.resize(w*w);
        std::fill(pixels.begin(),pixels.end(),0);std::fill(zmap.begin(),zmap.end(),-1000.f);
    }
    V project(V a)const{return {a.x*scale+.5f*w-.5f,.5f*w-.5f-a.y*scale,a.z};}
#if FOX_SOLID_OVALS && (defined(__SSE2__) || defined(_M_X64))
    // The 8-bit material mix has an exact 16-bit numerator. Compute four
    // independent shades with the same truncation as mix(), including
    // a second truncation where the rim light is blended over that shade.
    struct Solid {
        __m128i bias,lightDelta,darkDelta;
        static __m128i channels(Ink color) {
            return _mm_unpacklo_epi8(_mm_set1_epi32(int(color|0xff000000u)),_mm_setzero_si128());
        }
        explicit Solid(Ink color){
            auto base=channels(color);
            bias=_mm_slli_epi16(base,8);
            lightDelta=_mm_sub_epi16(channels(0xfff9e9),base);
            darkDelta=_mm_sub_epi16(channels(0x7b3e60),base);
        }
        static __m128i weights(__m128 amount){
            __m128i k=_mm_cvttps_epi32(amount);
            return _mm_or_si128(k,_mm_slli_epi32(k,16));
        }
        __m128i shadePair(__m128i a,__m128i b)const{
            return _mm_srli_epi16(_mm_add_epi16(bias,_mm_add_epi16(
                _mm_mullo_epi16(lightDelta,a),_mm_mullo_epi16(darkDelta,b))),8);
        }
        static __m128i rim(__m128i c,__m128i k){
            auto diff=_mm_sub_epi16(channels(0xffeee5),c);
            return _mm_srli_epi16(_mm_add_epi16(_mm_slli_epi16(c,8),_mm_mullo_epi16(diff,k)),8);
        }
        __m128i shade4(__m128 light,__m128 t)const{
            const __m128 zero=_mm_setzero_ps();
            __m128i a=weights(_mm_min_ps(_mm_set1_ps(88),_mm_max_ps(zero,
                       _mm_mul_ps(light,_mm_set1_ps(88)))));
            __m128i b=weights(_mm_min_ps(_mm_set1_ps(103),_mm_max_ps(zero,
                       _mm_mul_ps(light,_mm_set1_ps(-103)))));
            __m128i lo=shadePair(_mm_unpacklo_epi32(a,a),_mm_unpacklo_epi32(b,b));
            __m128i hi=shadePair(_mm_unpackhi_epi32(a,a),_mm_unpackhi_epi32(b,b));
            auto threshold=_mm_set1_ps(.36f);
            if(_mm_movemask_ps(_mm_cmplt_ps(t,threshold))){
                __m128i k=weights(_mm_mul_ps(_mm_set1_ps(256),_mm_max_ps(zero,
                     _mm_mul_ps(_mm_sub_ps(threshold,t),_mm_set1_ps(1.65f)))));
                lo=rim(lo,_mm_unpacklo_epi32(k,k));
                hi=rim(hi,_mm_unpackhi_epi32(k,k));
            }
            return _mm_packus_epi16(lo,hi);
        }
        void span(Ink* dst,float* depth,int& x,int end,float x0,float iw,float h,
                  float z0,float zx,float zz,float v)const{
            __m128 coords=_mm_add_ps(_mm_set1_ps(float(x)),_mm_setr_ps(0,1,2,3));
            for(;x+3<=end;x+=4,coords=_mm_add_ps(coords,_mm_set1_ps(4))){
                __m128 u=_mm_mul_ps(_mm_sub_ps(coords,_mm_set1_ps(x0)),_mm_set1_ps(iw));
                __m128 t=_mm_sqrt_ps(_mm_max_ps(_mm_setzero_ps(),
                       _mm_sub_ps(_mm_set1_ps(h),_mm_mul_ps(u,u))));
                __m128 z=_mm_add_ps(_mm_add_ps(_mm_set1_ps(z0),_mm_mul_ps(_mm_set1_ps(zx),u)),
                       _mm_mul_ps(_mm_set1_ps(zz),t));
                __m128 old=_mm_loadu_ps(depth+x);
                __m128 pass=_mm_cmpgt_ps(_mm_sub_ps(z,old),_mm_setzero_ps());
                int mask=_mm_movemask_ps(pass);
                if(!mask)continue;
                __m128 light=_mm_sub_ps(_mm_set1_ps(.70f*v),_mm_mul_ps(_mm_set1_ps(.32f),u));
                light=_mm_sub_ps(_mm_add_ps(light,_mm_mul_ps(_mm_set1_ps(.50f),t)),_mm_set1_ps(.48f));
                __m128i color=shade4(light,t);
                auto dest=reinterpret_cast<__m128i*>(dst+x);
                if(mask!=15){
                    z=_mm_or_ps(_mm_and_ps(pass,z),_mm_andnot_ps(pass,old));
                    auto keep=_mm_castps_si128(pass);
                    color=_mm_or_si128(_mm_and_si128(keep,color),_mm_andnot_si128(keep,_mm_loadu_si128(dest)));
                }
                _mm_storeu_ps(depth+x,z);_mm_storeu_si128(dest,color);
            }
        }
    };
#endif
    // Orthographic ray / affine sphere intersection by Cholesky decomposition.
    void ball(Frame f,V radius,Ink color,bool flat=false,Ink low=0){
        V a=f.x*radius.x,b=f.y*radius.y,c=f.z*radius.z;
#ifdef FOX_MESH
        if(obj){
            auto point=[&](int i,int j){
                float h=pi*(j*.0625f-.5f),u=i*pi/14;
                return Vertex{f.o+(a*std::cos(u)+c*std::sin(u))*std::cos(h)+b*std::sin(h),albedo(color,low,std::cos(u)*std::cos(h),std::sin(h),std::sin(u)*std::cos(h))};
            };
            for(int j=0;j<16;j++)for(int i=0;i<28;i++){
                Vertex p=point(i,j),q=point(i+1,j),r=point(i+1,j+1),s=point(i,j+1);
                if(j)face(p,r,q);
                if(j!=15)face(p,s,r);
            }
            return;
        }
#endif


        auto pos=project(f.o);
        V rowX{a.x,b.x,c.x},rowY{a.y,b.y,c.y},rowZ{a.z,b.z,c.z};
        float ry=std::sqrt(rowY.dot(rowY));
        V j=rowY*(1/ry);
        float shear=rowX.dot(j);
        V i=rowX-j*shear;
        float rx=std::sqrt(i.dot(i)); i=i*(1/rx);
        V k=i.cross(j);
        float zx=rowZ.dot(i),zy=rowZ.dot(j),zz=std::abs(rowZ.dot(k));
        if(k.dot(rowZ)<0)k=k*(-1);
#ifdef FOX_GPU
        if(batch){
            batch->oval({f.o,1/rx,i,1/ry,j,shear,k,color|(flat?0x1000000u:0u),{zx,zy,zz},low},
                        std::sqrt(rowX.dot(rowX))+.0005f,ry+.0005f);
            return;
        }
#endif

        float iw=1/(rx*scale),ih=1/(ry*scale);
        const bool patterned=color==0xffc4d4 && low==0xef88a6;
        Ink* const dst=pixels.data(); float* const depth=zmap.data();
#if FOX_SOLID_OVALS && (defined(__SSE2__) || defined(_M_X64))
        Solid solid(color);
#endif
        int end=std::min(w-1,(int)(pos.y+ry*scale));
        for(int y=std::max(0,firstPixel(pos.y-ry*scale));y<=end;y++){
            float v=(pos.y-y)*ih, h=1-v*v, dx=std::sqrt(std::max(0.f,h))*scale*rx;
            float x0=pos.x+scale*v*shear;
            int right=std::min(w-1,(int)(x0+dx));
            float z0=f.o.z+zy*v; const int row=y*w;
            int x=std::max(0,firstPixel(x0-dx));
#if FOX_SOLID_OVALS && (defined(__SSE2__) || defined(_M_X64))
            if(!low && !flat && x+3<=right)
                solid.span(dst+row,depth+row,x,right,x0,iw,h,z0,zx,zz,v);
#endif
            for(;x<=right;x++){
                const int off=row+x;
                float u=(x-x0)*iw, t=std::sqrt(std::max(0.f,h-u*u));
                float z=z0+zx*u+zz*t;
                float separation=z-depth[off];
                if(separation<=0)continue;
                depth[off]=z;
                Ink base=color;
                if(low){
                    V local=i*u+j*v+k*t;
                    // Plain two-tone ellipsoids need only the local Y
                    // coordinate. The patterned material still sees full XYZ.
                    base=patterned ? albedo(color,low,local.x,local.y,local.z)
                                   : blend(color,low,.5f-.5f*local.y);
                }
                // Soft underfur and a narrow back-light catch along the silhouette.
                float light=.70f*v-.32f*u+.50f*t-.48f;
                Ink c=flat?base:shade(base,light);

                if(!flat && t<.36f)c=blend(c,0xffeee5,(.36f-t)*1.65f);
                dst[off]=0xff000000|c;
            }
        }
    }
    void oval(Frame f,V center,V r,Ink color,bool flat=false,Ink low=0){
        ball(f.shift(center),r,color,flat,low);
    }
    void line(Frame f,V a,V b,float r,Ink color,bool flat=false){
        ball(f.bone(a,b),{r,.5f*std::sqrt((a-b).dot(a-b))+.52f*r,r},color,flat);
    }
    void tri(Vertex a,Vertex b,Vertex c){
#ifdef FOX_MESH
        if(obj){face(a,b,c);return;}
#endif
#ifdef FOX_GPU
        if(batch){batch->triangle(a,b,c);return;}
#endif
        raster(screen(a),screen(b),screen(c));
    }
    struct Screen {
        V r; Ink c; int row;
#if FOX_CULL_COLUMNS
        int col;
#endif
    };
    Screen screen(Vertex v)const{
        V r=project(v.r);
#if FOX_CULL_COLUMNS
        return {r,v.c,firstPixel(r.y),firstPixel(r.x)};
#else
        return {r,v.c,firstPixel(r.y)};
#endif
    }
    static bool emptyFace(const Screen& a,const Screen& b,const Screen& c){
        if(a.row==b.row && a.row==c.row)return true;
#if FOX_CULL_COLUMNS
        // In one half-open column (k-1,k], k>=2, positive endpoints differ
        // by a factor <=2. Their subtraction is exact (Sterbenz), so the
        // original lerp cannot escape the interval even after rounding.
        if(a.col>=2 && a.col==b.col && a.col==c.col)return true;
#endif
        return false;
    }
#if FOX_PACKET_ROWS && (defined(__SSE2__) || defined(_M_X64))
    // Four scanlines, one triangle. Keep exact IEEE division for each
    // intersection. No gradients, finite differences or reciprocal estimates.
    static __m128 choose(__m128 test,__m128 yes,__m128 no){
        return _mm_or_ps(_mm_and_ps(test,yes),_mm_andnot_ps(test,no));
    }
    static __m128i ceil4(__m128 x){
        __m128i n=_mm_cvttps_epi32(x);
        return _mm_sub_epi32(n,_mm_castps_si128(_mm_cmplt_ps(_mm_cvtepi32_ps(n),x)));
    }
    void rows4(const Screen& a,const Screen& b,const Screen& c,int y,int y1){
        auto splat=[](float n){return _mm_set1_ps(n);};
        auto ay=splat(a.r.y),by=splat(b.r.y),cy=splat(c.r.y);
        auto ax=splat(a.r.x),bx=splat(b.r.x),cx=splat(c.r.x);
        auto az=splat(a.r.z),bz=splat(b.r.z),cz=splat(c.r.z);
        auto yy=_mm_add_ps(splat(float(y)),_mm_setr_ps(0,1,2,3));
        for(;y+3<y1;y+=4,yy=_mm_add_ps(yy,splat(4))){
            auto upper=_mm_cmplt_ps(yy,by);
            auto py=choose(upper,ay,by);
            auto u=_mm_div_ps(_mm_sub_ps(yy,ay),_mm_sub_ps(cy,ay));
            auto v=_mm_div_ps(_mm_sub_ps(yy,py),_mm_sub_ps(choose(upper,by,cy),py));
            auto px=choose(upper,ax,bx);
            auto lx=_mm_add_ps(ax,_mm_mul_ps(_mm_sub_ps(cx,ax),u));
            auto rx=_mm_add_ps(px,_mm_mul_ps(_mm_sub_ps(choose(upper,bx,cx),px),v));
            auto lcol=ceil4(lx),rcol=ceil4(rx);
            auto empty=_mm_cmpeq_epi32(lcol,rcol);
            if(_mm_movemask_epi8(empty)==65535)continue;
            auto pz=choose(upper,az,bz);
            auto lz=_mm_add_ps(az,_mm_mul_ps(_mm_sub_ps(cz,az),u));
            auto rz=_mm_add_ps(pz,_mm_mul_ps(_mm_sub_ps(choose(upper,bz,cz),pz),v));
            auto reverse=_mm_cmpgt_ps(lx,rx);
            auto minX=_mm_min_ps(lx,rx);
            auto width=_mm_sub_ps(_mm_max_ps(lx,rx),minX);
            auto inv=_mm_div_ps(splat(1),choose(_mm_castsi128_ps(empty),splat(1),width));
            alignas(16) int left[4],right[4],ca[4],cb[4];
            alignas(16) float origin[4],base[4],dz[4],step[4];
            _mm_store_si128(reinterpret_cast<__m128i*>(left),lcol);
            _mm_store_si128(reinterpret_cast<__m128i*>(right),rcol);
            _mm_store_si128(reinterpret_cast<__m128i*>(ca),_mm_cvttps_epi32(_mm_mul_ps(u,splat(256))));
            _mm_store_si128(reinterpret_cast<__m128i*>(cb),_mm_cvttps_epi32(_mm_mul_ps(v,splat(256))));
            auto lowZ=choose(reverse,rz,lz);
            _mm_store_ps(origin,minX); _mm_store_ps(base,lowZ);
            _mm_store_ps(dz,_mm_sub_ps(choose(reverse,lz,rz),lowZ));
            _mm_store_ps(step,inv);
            for(int i=0;i<4;++i){
                if(left[i]==right[i])continue;
                int x=std::max(0,std::min(left[i],right[i]));
                int end=std::min(w,std::max(left[i],right[i]));
                int row=(y+i)*w;
                for(;x<end;++x){
                    float t=(x-origin[i])*step[i],z=base[i]+dz[i]*t;
                    if(z<=zmap[row+x])continue;
                    Ink cl=mix(a.c,c.c,ca[i]);
                    Ink cr=y+i<b.row?mix(a.c,b.c,cb[i]):mix(b.c,c.c,cb[i]);
                    if(left[i]>right[i])std::swap(cl,cr);
                    zmap[row+x]=z;
                    pixels[row+x]=0xff000000|mix(cl,cr,int(t*256));
                    for(++x;x<end;++x){
                        t=(x-origin[i])*step[i];z=base[i]+dz[i]*t;
                        if(z<=zmap[row+x])continue;
                        zmap[row+x]=z;
                        pixels[row+x]=0xff000000|mix(cl,cr,int(t*256));
                    }
                    break;
                }
            }
        }
    }
#endif
    // Most triangles cover only a few samples. Reject empty rows before
    // sorting and defer endpoint colours until a sample passes the z test.
    void raster(const Screen& aa,const Screen& bb,const Screen& cc){
        if(emptyFace(aa,bb,cc))return;
        const Screen* a=&aa;const Screen* b=&bb;const Screen* c=&cc;
        if(a->r.y>b->r.y)std::swap(a,b);
        if(a->r.y>c->r.y)std::swap(a,c);
        if(b->r.y>c->r.y)std::swap(b,c);
        if(c->r.y-a->r.y<1e-5f)return;
        int y0=std::max(0,a->row),y1=std::min(w,c->row);
#if FOX_PACKET_ROWS && (defined(__SSE2__) || defined(_M_X64))
        if(y0+3<y1){
            rows4(*a,*b,*c,y0,y1);
            y0+=((y1-y0)&~3);
        }
#endif
        for(int y=y0;y<y1;y++){
            const Screen* p=y<b->row?a:b;
            const Screen* q=y<b->row?b:c;
            float u=(y-a->r.y)/(c->r.y-a->r.y),v=(y-p->r.y)/(q->r.y-p->r.y);
            float lx=a->r.x+(c->r.x-a->r.x)*u,rx=p->r.x+(q->r.x-p->r.x)*v;
            int begin=firstPixel(lx),end=firstPixel(rx);
            if(begin==end)continue;
            bool reverse=begin>end;
            float lz=a->r.z+(c->r.z-a->r.z)*u,rz=p->r.z+(q->r.z-p->r.z)*v;
            if(reverse){std::swap(begin,end);std::swap(lx,rx);std::swap(lz,rz);}
            end=std::min(w,end);
            float inv=1.f/(rx-lx),dz=rz-lz;
            int x=std::max(0,begin);
            const int row=y*w;
            for(;x<end;++x){
                float t=(x-lx)*inv,z=lz+dz*t;
                if(z<=zmap[row+x])continue;
                Ink cl=mix(a->c,c->c,int(u*256)),cr=mix(p->c,q->c,int(v*256));
                if(reverse)std::swap(cl,cr);
                zmap[row+x]=z;
                pixels[row+x]=0xff000000|mix(cl,cr,int(t*256));
                for(++x;x<end;++x){
                    t=(x-lx)*inv;z=lz+dz*t;
                    if(z<=zmap[row+x])continue;
                    zmap[row+x]=z;
                    pixels[row+x]=0xff000000|mix(cl,cr,int(t*256));
                }
                break;
            }
        }
    }
#if FOX_PAIR_CELLS
    // For monotone cells both faces intersect every row on the same
    // diagonal. Evaluate it once in ascending y as in raster(), then emit
    // each half in original order. Different rows never share a depth tap.
    void monotone(const Screen& top,const Screen& a,const Screen& bottom,const Screen& b){
        const int y0=std::max(0,top.row),y1=std::min(w,bottom.row);
        float height=bottom.r.y-top.r.y;
        if(height<1.e-5f)return;
        for(int y=y0;y<y1;++y){
            float u=(y-top.r.y)/height;
            float mid=top.r.x+(bottom.r.x-top.r.x)*u;
            int center=firstPixel(mid);
            float middleZ=top.r.z+(bottom.r.z-top.r.z)*u;
            const int row=y*w;
            auto half=[&](const Screen& bend){
                const Screen& p=y<bend.row?top:bend;
                const Screen& q=y<bend.row?bend:bottom;
                float v=(y-p.r.y)/(q.r.y-p.r.y);
                float side=p.r.x+(q.r.x-p.r.x)*v;
                int sidePixel=firstPixel(side);
                if(sidePixel==center)return;
                float sideZ=p.r.z+(q.r.z-p.r.z)*v;
                bool reverse=sidePixel<center;
                float lx=reverse?side:mid,lz=reverse?sideZ:middleZ;
                float rx=reverse?mid:side,rz=reverse?middleZ:sideZ;
                int x=std::max(0,std::min(center,sidePixel));
                int end=std::min(w,std::max(center,sidePixel));
                float inv=1.f/(rx-lx),dz=rz-lz;
                for(;x<end;++x){
                    float t=(x-lx)*inv,z=lz+dz*t;
                    if(z<=zmap[row+x])continue;
                    Ink cl=mix(top.c,bottom.c,int(u*256)),cr=mix(p.c,q.c,int(v*256));
                    if(reverse)std::swap(cl,cr);
                    do{
                        zmap[row+x]=z;
                        pixels[row+x]=0xff000000|mix(cl,cr,int(t*256));
                        while(++x<end){
                            t=(x-lx)*inv;z=lz+dz*t;
                            if(z>zmap[row+x])break;
                        }
                    }while(x<end);
                    break;
                }
            };
            half(a);half(b);
        }
    }
    void cell(const Screen& a,const Screen& b,const Screen& c,const Screen& d){
        if(a.row!=c.row){
            if(a.r.y<=std::min(b.r.y,d.r.y) && c.r.y>=std::max(b.r.y,d.r.y))
                return monotone(a,b,c,d);
            if(c.r.y<=std::min(b.r.y,d.r.y) && a.r.y>=std::max(b.r.y,d.r.y))
                return monotone(c,b,a,d);
        }
        raster(a,b,c);raster(a,c,d);
    }
#endif
    template<int N,int winding=0,class F>void loft(int bands,F vertex){
#ifdef FOX_GPU
        // The loft owns the seam, so indices may safely share neighbours
        // within this grid only. Preserve original depth ties and winding.
        if(batch){
            auto* next=batch->grid<N>(bands);
            if(!next)return;
            for(int j=0;j<=bands;++j)for(int i=0;i<=N;++i){
                const Vertex v=vertex(i*1.f/N,j);
                *next++={v.r,v.c&0x00ffffffu};
            }
            return;
        }
#endif
#ifdef FOX_MESH
        if(!obj)
#endif
        {
            // Reuse one projection for the six adjoining faces of a shared
            // vertex. Keep original primitive order for equal depth ties.
            Screen rows[2][N+1];
            Screen* prev=rows[0];Screen* next=rows[1];
            for(int j=0;j<=bands;++j){
                for(int i=0;i<=N;++i)next[i]=screen(vertex(i*1.f/N,j));
                if(j)for(int i=1;i<=N;++i){
#if FOX_PAIR_CELLS
                    cell(prev[i-1],prev[i],next[i],next[i-1]);
#else
                    // Only the skull and paw grids opt in. The camera is
                    // orthographic. Preserve both faces at the silhouette,
                    // all folds of the brush and all open clothing panels.
                    auto emit=[&](const Screen& a,const Screen& b,const Screen& c){
                         if constexpr(winding!=0) {
                            float area=(b.r.x-a.r.x)*(c.r.y-a.r.y)-(b.r.y-a.r.y)*(c.r.x-a.r.x);
                            if((winding<0?-area:area)<-0.05f)return;
                         }
                         raster(a,b,c);
                    };
                    emit(prev[i-1],prev[i],next[i]);
                    emit(prev[i-1],next[i],next[i-1]);
#endif
                }
                std::swap(prev,next);
            }
            return;
        }
        Vertex prev[N+1],next[N+1];
        for(int j=0;j<=bands;j++){
            for(int i=0;i<=N;i++){
                next[i]=vertex(i*1.f/N,j);
                if(i&&j){
                    tri(prev[i-1],prev[i],next[i]);
                    tri(prev[i-1],next[i],next[i-1]);
                }
            }
            std::copy(next,next+N+1,prev);
        }
    }
#if defined(__SSE2__) || defined(_M_X64)
    // Four adjacent supersamples, all in the interior. Use the same depth
    // threshold, cardinal/diagonal tests and wide edge taps as the scalar path.
    // Input alpha is either zero or 255; coverage can be read from its sign bit.
    template<bool wide> __m128i edgeSamples(int h,int margin)const{
        const Ink* src=pixels.data()+h;
        const float* z=zmap.data()+h;
        auto read=[&](int delta){return _mm_loadu_si128(reinterpret_cast<const __m128i*>(src+delta));};
        __m128i colors=read(0);
        __m128 nearZ=_mm_max_ps(
            _mm_max_ps(_mm_loadu_ps(z-1),_mm_loadu_ps(z+1)),
            _mm_max_ps(_mm_loadu_ps(z-w),_mm_loadu_ps(z+w)));
        __m128i covered=_mm_srai_epi32(colors,31);
        __m128i crease=_mm_and_si128(covered,_mm_castps_si128(
            _mm_cmpgt_ps(_mm_sub_ps(nearZ,_mm_loadu_ps(z)),_mm_set1_ps(.150f))));
        if(_mm_movemask_ps(_mm_castsi128_ps(crease))){
            // 204/256 and 52/256 reduced to 51/64 and 13/64, truncated per channel.
            __m128i zero=_mm_setzero_si128();
            auto shade4=[](__m128i channels){
                __m128i bias=_mm_set_epi16(255*13,113*13,53*13,74*13,255*13,113*13,53*13,74*13);
                return _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(channels,_mm_set1_epi16(51)),bias),6);
            };
            __m128i dark=_mm_packus_epi16(shade4(_mm_unpacklo_epi8(colors,zero)),
                                           shade4(_mm_unpackhi_epi8(colors,zero)));
            colors=_mm_or_si128(_mm_and_si128(crease,dark),_mm_andnot_si128(crease,colors));
        }
        if(_mm_movemask_ps(_mm_castsi128_ps(covered))==15)return colors;
        auto around=[&](int a,int b){
            return _mm_or_si128(_mm_or_si128(read(-a),read(a)),_mm_or_si128(read(-b),read(b)));
        };
        __m128i neighbours=_mm_or_si128(around(w+1,w-1),_mm_castps_si128(_mm_cmpgt_ps(nearZ,_mm_set1_ps(-999.f))));
        if constexpr(wide){
            int j=(margin*7+5)/10;
            neighbours=_mm_or_si128(neighbours,_mm_or_si128(around(margin,margin*w),around(j*w+j,j*w-j)));
        }
        __m128i outline=_mm_andnot_si128(covered,_mm_srai_epi32(neighbours,31));
        return _mm_or_si128(colors,_mm_and_si128(outline,_mm_set1_epi32(int(borderColor))));
    }
    template<bool wide> void pairs(Ink* dest,int y,int& x,int end,int margin)const{
        // Two output pixels from two rows of four samples. Widen before
        // accumulating BGRA so the only rounding is the final integer shift.
        __m128i zero=_mm_setzero_si128();
        for(;x+1<end;x+=2){
            int h=(y*w+x)*2;
            __m128i a=edgeSamples<wide>(h,margin),b=edgeSamples<wide>(h+w,margin);
            __m128i lo=_mm_add_epi16(_mm_unpacklo_epi8(a,zero),_mm_unpacklo_epi8(b,zero));
            __m128i hi=_mm_add_epi16(_mm_unpackhi_epi8(a,zero),_mm_unpackhi_epi8(b,zero));
            __m128i pair=_mm_add_epi16(_mm_unpacklo_epi64(lo,hi),_mm_unpackhi_epi64(lo,hi));
            __m128i result=_mm_packus_epi16(_mm_srli_epi16(pair,2),zero);
            _mm_storel_epi64(reinterpret_cast<__m128i*>(dest+x),result);
        }
    }
#endif
    void finish(Ink* out,int n){
        const Ink edge=0xff71354a;
        const int d=w/n;
        // Skip ranges outside the projected silhouette, keeping exactly the
        // same neighbour samples (including the wider high-DPI outline).
        std::fill(out,out+n*n,0u);
        int margin=(w<420?1:std::min(5,w/210))+borderExtra;
        std::vector<int>& first=left;std::vector<int>& last=right;
        first.assign(n,n);last.assign(n,0);
        for(int row=0;row<w;row++){
            const auto src=pixels.data()+row*w;
            int l=0,r=w;
#if defined(__SSE2__) || defined(_M_X64)
            auto blank=[](const Ink* p){
                __m128i c=_mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
                return !_mm_movemask_ps(_mm_castsi128_ps(c));
            };
            while(l+4<=w && blank(src+l))l+=4;
            if(l<w)while(r>=4 && blank(src+r-4))r-=4;
#endif
            while(l<w && !src[l])++l;
            if(l==w)continue;
            while(!src[r-1])--r;
            for(int y=std::max(0,(row-margin)/d);y<=std::min(n-1,(row+margin)/d);y++){
                first[y]=std::min(first[y],std::max(0,(l-margin)/d));
                last[y]=std::max(last[y],std::min(n,(r+margin+d-1)/d));
            }
        }
        auto scalar=[&](int y,int x){
            unsigned rb=0,ag=0;
            for(int j=0;j<d;j++)for(int i=0;i<d;i++){
                int h=(y*d+j)*w+x*d+i;
                Ink c=pixels[h];
                if(x>0 && x<n-1 && y>0 && y<n-1){
                    float z=zmap[h],near=std::max(std::max(zmap[h-1],zmap[h+1]),std::max(zmap[h-w],zmap[h+w]));
                    if(!c){
                        bool outline=near>-999||pixels[h-w-1]||pixels[h-w+1]||pixels[h+w-1]||pixels[h+w+1];
                        if(!outline && margin>1){
                            int k=margin,j=(k*7+5)/10;
                            if(x>=k&&y>=k&&x<n-k&&y<n-k)
                                outline=pixels[h-k]||pixels[h+k]||pixels[h-k*w]||pixels[h+k*w]||
                                    pixels[h-j*w-j]||pixels[h-j*w+j]||pixels[h+j*w-j]||pixels[h+j*w+j];
                        }
                        if(outline)c=borderColor;
                    }else if(near-z>.150f)c=0xff000000|mix(c,edge,52);
                }
                rb+=c&0xff00ff;ag+=(c>>8)&0xff00ff;
            }
            int s=d==1?0:2;
            out[y*n+x]=((rb>>s)&0xff00ff)|(((ag>>s)&0xff00ff)<<8);
        };
        for(int y=0;y<n;y++){
            int x=first[y];
#if defined(__SSE2__) || defined(_M_X64)
            if(d==2 && y>=margin && y<n-margin){
                for(;x<margin && x<last[y];++x)scalar(y,x);
                const int end=std::min(last[y],n-margin);
                if(margin>1)pairs<true>(out+y*n,y,x,end,margin);
                else pairs<false>(out+y*n,y,x,end,margin);
            }
#endif
            for(;x<last[y];++x)scalar(y,x);
        }
    }
};
}
