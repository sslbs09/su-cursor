#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Vector backend for the control points in su/toys.hpp. Positions are in the
// same 64-unit toy space on every display. Storage is premultiplied RGBA.
namespace toyart {
using ARGB=uint32_t;
struct PointF {
    float x,y;
    PointF(float x=0,float y=0):x(x),y(y){}
};
struct GraphicsPath {
    std::vector<PointF> path;
    void AddBezier(float a,float b,float c,float d,float e,float f,float g,float h){
        if(path.empty())path.emplace_back(a,b);
        for(int i=1;i<=18;i++){
            float t=i/18.f,u=1-t;
            path.emplace_back(u*u*u*a+3*t*u*u*c+3*t*t*u*e+t*t*t*g,
                              u*u*u*b+3*t*u*u*d+3*t*t*u*f+t*t*t*h);
        }
    }
    void AddEllipse(float x,float y,float w,float h){
        for(int i=0;i<=48;i++){
            float a=i*.1308996939f;
            path.emplace_back(x+w*.5f*(1+std::cos(a)),y+h*.5f*(1+std::sin(a)));
        }
    }
    void CloseFigure(){if(!path.empty())path.push_back(path.front());}
};
struct Canvas {
    struct Matrix {
        float x=0,y=0,angle=0,sx=1;
        bool clip=false;
    } m;
    int n;
    float scale;
    std::vector<ARGB> pixels;
    Matrix Save()const{return m;}
    void Restore(Matrix saved){m=saved;}
    void TranslateTransform(float x,float y){
        auto v=map({x,y});m.x=v.x;m.y=v.y;
    }
    void ScaleTransform(float x,float){m.sx*=x;}
    void RotateTransform(float angle){m.angle+=angle*.01745329252f;}
    void SetClip(GraphicsPath*){m.clip=true;}
    PointF map(PointF p)const{
        float c=std::cos(m.angle)*scale,s=std::sin(m.angle)*scale;
        return {m.x+(c*p.x-s*p.y)*m.sx,m.y+s*p.x+c*p.y};
    }
    void begin(int width){
        n=width*3;scale=n/64.f;
        m={n*.5f,n*.5f};pixels.assign(n*n,0);
    }
    static ARGB mix(ARGB a,ARGB b,float t){
        t=std::clamp(t,0.f,1.f);
        auto channel=[&](int k){return ARGB(((a>>k)&255)*(1-t)+((b>>k)&255)*t+.5f);};
        return 0xff000000u|(channel(16)<<16)|(channel(8)<<8)|channel(0);
    }
    void over(int x,int y,ARGB c){
        if(m.clip&&std::hypot(x+.5f-m.x,y+.5f-m.y)>16.f*scale)return;
        auto& dst=pixels[y*n+x];
        auto a=c>>24;
        auto blend=[&](int k,int l){return ((((c>>k)&255)*a+((dst>>l)&255)*(255-a)+127)/255)<<l;};
        dst=((a+((dst>>24)*(255-a)+127)/255)<<24)|blend(16,0)|blend(8,8)|blend(0,16);
    }
    void stroke(const GraphicsPath& path,ARGB c,float width){
        const float r=std::max(.55f,width*scale*.5f);
        auto p=map(path.path[0]);
        for(size_t i=1;i<path.path.size();i++){
            auto q=map(path.path[i]);float dx=q.x-p.x,dy=q.y-p.y;
            float inv=1.f/std::max(.00001f,dx*dx+dy*dy);
            int xb=std::max(0,int(std::min(p.x,q.x)-r)),xe=std::min(n,int(std::max(p.x,q.x)+r+1));
            int yb=std::max(0,int(std::min(p.y,q.y)-r)),ye=std::min(n,int(std::max(p.y,q.y)+r+1));
            for(int y=yb;y<ye;y++)for(int x=xb;x<xe;x++){
                float a=x+.5f-p.x,b=y+.5f-p.y,t=std::clamp((a*dx+b*dy)*inv,0.f,1.f);
                a-=dx*t;b-=dy*t;
                if(a*a+b*b<=r*r)over(x,y,c);
            }
            p=q;
        }
    }
    void fill(const GraphicsPath& shape,ARGB top,ARGB bottom){
        float lo=n,hi=0;
        std::vector<PointF> poly;poly.reserve(shape.path.size());
        for(auto v:shape.path){
            auto p=map(v);lo=std::min(lo,p.y);hi=std::max(hi,p.y);poly.push_back(p);
        }
        std::vector<float> nodes;nodes.reserve(8);
        for(int y=std::max(0,int(lo));y<n&&y+.5f<hi;y++){
            float line=y+.5f;
            nodes.clear();auto p=poly.back();
            for(auto q:poly){
                if((p.y>line)!=(q.y>line))nodes.push_back(p.x+(q.x-p.x)*(line-p.y)/(q.y-p.y));
                p=q;
            }
            std::sort(nodes.begin(),nodes.end());
            ARGB color=top==bottom?top:mix(top,bottom,(line-lo)/std::max(.01f,hi-lo));
            for(size_t j=1;j<nodes.size();j+=2)
                for(int x=std::max(0,int(std::ceil(nodes[j-1]-.5f)));x<n&&x+.5f<nodes[j];x++)over(x,y,color);
        }
    }
    void finish(std::vector<ARGB>& out)const{
        out.resize(n*n/9);
        for(int y=0;y<n;y+=3)for(int x=0;x<n;x+=3){
            ARGB pixel=0;
            for(int k=0;k<32;k+=8){
                unsigned energy=4;
                for(int i=0;i<3;i++)for(int j=0;j<3;j++)energy+=(pixels[(y+i)*n+x+j]>>k)&255;
                pixel|=(energy/9)<<k;
            }
            out[(y/3)*(n/3)+x/3]=pixel;
        }
    }
};
}
