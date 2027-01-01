#pragma once
// Procedural, pose-relative particles. Only explicit user captions and PNGs use tiles.
// Screen-space units run from 0 to 100. The backing surface uses premultiplied BGRA.
class Effects {
    using U = uint32_t;
    static constexpr float pi = 3.14159265f, tau = 2*pi;
    static constexpr U milk=0xfffaf0, ink=0x5a3758;
    static float sat(float a){return std::clamp(a,0.f,1.f);}
    static float frac(float t){return t-std::floor(t);}
    static float len(float x,float y){return std::sqrt(x*x+y*y);}
    static float pulse(float t){return sat(7*t)*sat(3.6f*(1-t));}

    // A pair of packed byte lanes, with rounding that leaves transparent pixels
    // transparent. We never interpolate straight-alpha edges against black.
    static U pairs(U a,U b,U p,U q) {
        constexpr U m=0x00ff00ffu;
        U rb=(a&m)*p+(b&m)*q+0x00800080u;
        U ag=((a>>8)&m)*p+((b>>8)&m)*q+0x00800080u;
        return ((rb>>8)&m)|(ag&0xff00ff00u);
    }
    static void over(U& dst,U rgb,float opacity){
        if(opacity<=.00196f)return;
        U a=U(256*sat(opacity)+.5f);
        dst=pairs(rgb|0xff000000,dst,a,256-a);
    }
    // Render the sticker or caption once, out of the animation path. Plain
    // pixel vectors can safely outlive GdiplusShutdown. Mips avoid aliasing on
    // very small pets, especially fine lettering and transparent PNG edges.
    struct Tile {
        int width=0,height=0;
        std::vector<U> base, half, quarter, eighth;
        void prepare(int w,int h){
            width=w;height=h;base.assign(w*h,0);
        }
        static void halve(const std::vector<U>& in,std::vector<U>& out,int w,int h){
            out.resize(w*h/4);
            for(int y=0;y<h;y+=2)for(int x=0;x<w;x+=2){
                const U* p=in.data()+w*y+x;
                out[y/2*(w/2)+x/2]=pairs(pairs(p[0],p[1],128,128),pairs(p[w],p[w+1],128,128),128,128);
            }
        }
        void finish(){
            halve(base,half,width,height);
            halve(half,quarter,width/2,height/2);
            halve(quarter,eighth,width/4,height/4);
        }
        void place(U* dst,int n,float cx,float cy,float w,float a)const{
            if(base.empty()||a<=0)return;
            float pix=w*n*.01f;
            if(pix<1)return;
            int mip=pix*6<width?3:pix*3<width?2:pix*1.5f<width?1:0;
            const U* data=(mip==3?eighth:mip==2?quarter:mip==1?half:base).data();
            int sw=width>>mip,sh=height>>mip;
            float px=(cx-.5f*w)*n*.01f,py=cy*n*.01f-pix*sh/(2*sw),scale=sw/pix;
            int x1=std::min(n,int(px+pix+.5f)),y1=std::min(n,int(py+sh/scale+.5f));
            U fade=U(sat(a)*256+.5f);
            for(int y=std::max(0,int(py+.5f));y<y1;++y){
                float sy=std::clamp((y+.5f-py)*scale-.5f,0.f,float(sh-1));
                int iy=int(sy);U v=U((sy-iy)*256);
                const U *s=data+iy*sw,*t=iy<sh-1?s+sw:s;
                for(int x=std::max(0,int(px+.5f));x<x1;++x){
                    float sx=std::clamp((x+.5f-px)*scale-.5f,0.f,float(sw-1));
                    int ix=int(sx),jx=std::min(sw-1,ix+1);U u=U((sx-ix)*256);
                    U src=pairs(pairs(s[ix],s[jx],256-u,u),pairs(t[ix],t[jx],256-u,u),256-v,v);
                    U cov=((src>>24)*fade+127)/255;
                    U& pixel=dst[y*n+x];
                    if(cov)pixel=pairs(src,pixel,fade,256-cov);
                }
            }
        }
    } seal, letters;
    std::wstring caption;

#ifndef SU_PORTABLE
    // Inspect bytes before decoding. Keep a read-only handle open during decode
    // to prevent a concurrent replacement with a different-sized image.
    static bool pngHeader(HANDLE file,int& w,int& h){
        LARGE_INTEGER size{};
        if(!GetFileSizeEx(file,&size)||size.QuadPart<45||size.QuadPart>4*1024*1024)return false;
        std::vector<BYTE> b(size.LowPart);
        DWORD got=0;
        if(!ReadFile(file,b.data(),size.LowPart,&got,nullptr)||got!=size.LowPart)return false;
        auto be=[&](DWORD i){return (U(b[i])<<24)|(U(b[i+1])<<16)|(U(b[i+2])<<8)|b[i+3];};
        if(be(0)!=0x89504e47||be(4)!=0x0d0a1a0a||be(8)!=13||be(12)!=0x49484452)return false;
        if(!be(16)||!be(20)||be(16)>2048||be(20)>2048)return false;
        w=int(be(16));h=int(be(20));
        for(DWORD i=33;i<=got-12;){
            DWORD len=be(i);
            if(len>got-i-12||be(i+4)==0x6163544c)return false; // acTL = APNG
            if(be(i+4)==0x49454e44)return true;
            i+=12+len;
        }
        return false;
    }

#endif
    // Stack-local drawing state for one presentation. Shape rasterization has
    // no driver calls, no allocation and touches only the local footprint.
    struct Art {
        U* dst;
        int n;
        float scale,inv,inset=0;
        Art(U* p,int size):dst(p),n(size),scale(size*.01f),inv(100.f/size){}
        template<class F> void patch(float x,float y,float w,float h,F fn){
            int left=std::max(0,int(inset+(x-w)*scale)-1),right=std::min(n,int(inset+(x+w)*scale)+2);
            int top=std::max(0,int(inset+(y-h)*scale)-1),bottom=std::min(n,int(inset+(y+h)*scale)+2);
            for(int j=top;j<bottom;++j)for(int i=left;i<right;++i)
                fn(dst[j*n+i],(i+.5f-inset)*inv-x,(j+.5f-inset)*inv-y);
        }
        void edge(U& pixel,float d,U color,U line,float a,float width=1.2f)const{
            float alpha=sat(.5f+(width-d)*scale);
            if(alpha<=0)return;
            U k=U(256*sat(.5f-d*scale));
            over(pixel,pairs(color,line,k,256-k),alpha*a);
        }
        void dot(float x,float y,float r,U color,float a){
            if(a<=0||r<=0)return;
            patch(x,y,r,r,[&](U& p,float u,float v){over(p,color,a*sat(.5f+(r-len(u,v))*scale));});
        }
        void box(float x,float y,float halfW,float halfH,float corner,U fill,float a){
            patch(x,y,halfW+2,halfH+2,[&](U& p,float u,float v){
                float dx=std::max(0.f,std::abs(u)-halfW+corner);
                float dy=std::max(0.f,std::abs(v)-halfH+corner);
                edge(p,len(dx,dy)-corner,fill,ink,a,1.15f);
            });
        }

        // Positions are evaluated directly at the current animation time. There
        // is no simulation clock to catch up after a sleep, pause or missed frame.
        struct Point {float x,y;};
        enum Material {Light, Ice, Water, Mist};
        static float noise(unsigned i){
            i=(i^61u)^(i>>16); i*=9u; i^=i>>4; i*=0x27d4eb2du; i^=i>>15;
            return float(i>>8)*(1.f/16777216.f);
        }
        static float life(float u){
            float x=sat(8*u)*sat((1-u)*2.2f);
            return x*x*(3-2*x);
        }
        static U blend(U c,U d,float k){
            U w=U(sat(k)*256+.5f);
            return pairs(c,d,256-w,w);
        }
        float yawC=1,yawS=0,headSize=1;
        Point face{50,57};
        bool summer=false;
        U accent=0x1000000; // Outside RGB means use the per-cue palette.
        Point project(float x,float y,float z)const{
            float zoom=n<=48?30.21f:31.45f;
            return {50+zoom*(yawC*x+yawS*z),
                    50+zoom*(.702f-.831f*y+.556f*(yawC*z-yawS*x))};
        }
        void follow(const Pose* pose,int outfit){
            summer=outfit==2;
            if(!pose)return;
            auto& p=*pose;
            if(p.visualScale!=1){
                scale*=p.visualScale;inv/=p.visualScale;
                inset=.5f*n*(1.f-p.visualScale);
            }
            yawS=std::sin(float(p.yaw));yawC=std::cos(float(p.yaw));
            // Approximate eye-level clearance from the same foreshortening
            // as the body. Never modify a pose or request a second model pass.
            face=project(float(-.074*p.side*p.greet),float(.99-.38*p.lie-.2*p.stretch+.13*p.sit+.07*p.hiss),
                         float(.99+.11*p.pounce-.08*p.sit+.10*p.lie));
            headSize=p.style.ratio(FoxStyle::Head);
        }
        // A continuous, premultiplied footprint along the projected velocity.
        // Small footprints keep a subpixel filter. The body of a droplet has
        // an upper reflection and lower caustic, without a drawn silhouette.
        void grain(float x,float y,float dx,float dy,float r,U hue,float a,Material m=Light){
            if(a<.005f||r<=0)return;
            float speed=len(dx,dy),sx=speed>.0001f?dx/speed:1,sy=speed>.0001f?dy/speed:0;
            float b=std::max(.53f*inv,r),h=b+speed;
            float spill=m==Light?2.1f:1.f;
            float ex=(b+std::abs(dx))*spill,ey=(b+std::abs(dy))*spill;
            float inset=std::min(std::min(x,100-x),std::min(y,100-y));
            a*=sat((inset-1)/(std::max(ex,ey)+1));
            if(a<.005f)return;
            float wx=1/h,wy=1/b;
            float fx=x-face.x,fy=y-face.y;
            float guard=.01f/(headSize*headSize);
            bool nearby=std::abs(fx)<ex+17*headSize&&std::abs(fy)<ey+14*headSize;
            patch(x,y,ex,ey,[&](U& pixel,float u,float v){
                float l=(u*sx+v*sy)*wx,k=(v*sx-u*sy)*wy,d=l*l+k*k;
                if(d>=spill*spill)return;
                float fade=a;
                if(nearby){
                    float xx=fx+u,yy=fy+v;
                    fade*=sat((.63f*xx*xx+yy*yy)*guard-1);
                }
                if(m==Light){
                    float halo=1-d*.226757f,core=sat(1-d);
                    over(pixel,blend(hue,0xfffef2,core*core),fade*(.26f*halo*halo+.74f*core));
                }else if(m==Mist){
                    over(pixel,hue,fade*(1-d)*(1-d));
                }else{
                    float X=sx*l-sy*k,Y=sy*l+sx*k;
                    float light=sat(.28f-X*.43f-Y*.29f);
                    float glint=sat(1-9*((X+.31f)*(X+.31f)+(Y+.36f)*(Y+.36f)));
                    float depth=1-d;
                    float rim=(m==Water?sat(.72f*Y+.29f*d):.23f*depth);
                    U c=blend(hue,0xf9ffff,light*.75f+rim+.9f*glint);
                    float alpha=m==Water?.44f+.47f*d+.62f*glint:1;
                    over(pixel,c,fade*sat(alpha)*sat(depth*(.7f+.54f*b*scale)));
                }
            });
        }
        // Projected contact points on the near ground plane. Each sub-burst
        // uses fixed birth velocities; gravity and drag bend the trajectories.
        void scatter(Point from,float dir,float time,float strength,Material m,U hue,int count){
            if(time<=0||time>=1)return;
            for(int i=0;i<count;i++){
                int seed=i+(dir>0?35:0);
                float mass=noise(seed+12),depth=noise(seed+47);
                float u=(time-.135f*noise(seed+19))/(.60f+.25f*depth);
                if(u<=0||u>=1)continue;
                float vx=dir*(10+28*noise(seed+28)),vy=9+22*mass;
                float f=u*(1.3f-.39f*u),z=.45f+.66f*depth;
                float x=from.x+vx*f,y=from.y+u*((vy+7)*u-vy*1.63f)+6*(depth-.4f);
                float r=(m==Water?1.32f:m==Light?.99f:1.06f)*z*(1-.26f*u);
                float lag=m==Light?.044f:m==Water?.014f:.009f;
                grain(x,y,lag*vx*(1.3f-.78f*u),lag*(2*(vy+7)*u-vy*1.63f),r,
                      hue,strength*life(u)*(.76f+.24f*z),m);
            }
        }
        void rise(Point from,float dir,float t,U hue,float alpha,int count){
            for(int i=0;i<count;i++){
                float u=frac(t+noise(i+37)),size=.70f+.59f*noise(i+90);
                float sway=std::sin(5*u+tau*noise(i+125));
                float x=from.x+dir*(2+18*noise(i+42)*u)+6*sway;
                float y=from.y-u*(19+18*noise(i+138))+3*(i%3);
                grain(x,y,.31f*dir*sway,-.35f,size,hue,alpha*size*life(u));
            }
        }
        void orbit(float t,float dir,int turns,U hue,float a){
            for(int i=0;i<14;i++){
                float u=t-.012f*i;
                if(u<0)continue;
                float q=dir*turns*tau*u*u*(3-2*u),s=std::sin(q),c=std::cos(q);
                float drift=noise(i+7)*.33f,r=39+drift*i;
                float streak=turns*u*(1-u)*5;
                grain(50+c*r,50+s*r,-s*streak,c*streak,1.33f-i*.059f,
                      i%3==1?0xffefd7:hue,a*(1-i/15.f));
            }
        }
        void power(int theme,float t,float dir,bool running){
            float a=running?.94f:pulse(t),x=50+dir*23,y=72;
            if(a<=0)return;
            switch(theme){
            case 1:{
                // Discharge into the air with a short ionized afterglow.
                float q=t*tau;
                y+=6;
                float px=x,py=y;
                for(int i=1;i<=7;i++){
                    float s=std::sin(q*3+i*2.3f),c=std::cos(q*2+i*3.6f);
                    float nx=x+dir*(i*2.3f+2.25f*s),ny=y-2.8f*i+1.6f*c;
                    float glow=1-.047f*i;
                    grain(.5f*(px+nx),.5f*(py+ny),.62f*(nx-px),.62f*(ny-py),
                          .83f,0x3094ff,a*glow);
                    grain(nx,ny,.2f*s,.42f*c,.92f,0xbaffff,a*glow);
                    px=nx;py=ny;
                }
                rise({x+5*dir,y},dir,t,0x77c3ff,.87f*a,6);break;
            }
            case 2:
                for(int i=0;i<16;i++){
                    float u=frac(t+noise(i+55)),v=noise(i+12);
                    float dx=dir*(1.4f+v+std::cos(7*u+i)),dy=-1.2f-2*u;
                    float px=x+dir*(13*u+5*v)+3*std::sin(u*6+i);
                    float py=y-u*(19+13*v);
                    float size=.62f+(1-u)*1.68f*v;
                    grain(px,py,dx*.42f,dy*.61f,size,blend(0xffca4d,0xff431b,u),a*life(u));
                }break;
            case 3:
                for(int i=0;i<15;i++){
                    float u=frac(t+noise(i+152)),z=noise(i+11),q=tau*u+5*i;
                    float px=x+dir*(7+8*z)+4*std::sin(q),py=y-43+49*u;
                    grain(px,py,.24f*std::cos(q),.32f*std::sin(q),.54f+.65f*z,
                          0xc2eeff,a*life(u),Ice);
                }break;
            case 4:
                for(int i=0;i<2;i++){
                    float u=frac(t+.5f*i),r=4+17*u;
                    for(int j=0;j<19;j++){
                        float q=.06f+j*.325f,c=std::cos(q),s=std::sin(q);
                        grain(x+r*c,y+7+.37f*r*s,-.21f*r*s,.077f*r*c,.65f,
                              summer?0x69d9fb:0xffb073,a*life(u)*(1-.47f*u));
                    }
                }break;
            case 5:
                for(int i=0;i<14;i++){
                    float u=frac(t+noise(i+84)),z=noise(i+55),v=std::sin(5*u+i);
                    float px=x+dir*(2+16*u),py=y-8-z*24+5*v;
                    grain(px,py,3.3f*dir,1.6f*v,1.25f+1.7f*z,
                          i%3?0x8563da:0x382766,a*life(u)*.59f,Mist);
                    if(i%3==0)grain(px,py,dir,v*.5f,.77f,0xdaaeff,a*life(u));
                }break;
            case 6:
                rise({x,y},dir,t,0xffbe60,a,10);
                rise({x+5*dir,y-4},dir,t,0xff91be,a,8);break;
            }
        }
        void action(int kind,float t,float dir,int volume){
            float a=pulse(t);
            switch(kind){
            case 21:{
                // Two warm glints at the startled pause, then a small floating
                // heart after the last lick. They follow the face in either turn.
                const float side=yawS<0?-1.f:1.f;
                const float x=std::clamp(face.x+side*(15*headSize+1),10.f,90.f);
                const float y=std::clamp(face.y-11.f*headSize,18.f,70.f);
                if(t>.227f&&t<.382f){
                    float u=(t-.227f)/.155f;
                    for(int i=0;i<2;i++){
                        float vx=side*(i?.97f:.45f),vy=i?-.243f:-.893f;
                        float half=(i?1.56f:2.29f)*pulse(u);
                        float d=3+4.3f*u;
                        patch(x+vx*d,y+vy*d,5,5,[&](U& p,float a,float b){
                            float s=std::clamp(a*vx+b*vy,-half,half);
                            float r=len(a-s*vx,b-s*vy);
                            edge(p,r-.79f,0xffc862,0xfff7df,pulse(u),.48f);
                        });
                    }
                }
                if(t>.744f&&t<.977f){
                    float u=(t-.744f)/.233f,alpha=pulse(u),r=1.54f+.62f*alpha;
                    float px=x+side*(1.5f+1.4f*std::sin(pi*u)),py=y+2-12*u;
                    patch(px,py,6,6,[&](U& p,float a,float b){
                        float v=b-.16f*side*a;
                        float d=std::abs(a)-.83f*r,h=v+.39f*r;
                        float dist=h<std::max(0.f,d)?len(d,h)-r:(d+h)*.7071f-r;
                        edge(p,dist,0xfd789c,0xfff7eb,alpha,.50f);
                    });
                    dot(px-r,py-.77f*r,.29f*r,milk,alpha);
                }
                break;
            }
            case 16:case 17:case 18:{
                // Native particles only. Two candle-coloured bursts, paired
                // pink streams, or a gathering amber orbit.
                if(kind==18){orbit(t,dir,1,0xffbe68,a);break;}
                for(float s:{-1.f,1.f}){
                    float u=(t-(s<0?.08f:.19f))/.79f;
                    if(u<=0||u>=1)continue;
                    if(kind==17)rise({50+s*23,54},s,u,0xff86ab,a,12);
                    else scatter({50+s*20,39},s,u,1,Light,s<0?0xffca65:0xff89ad,16);
                }
                break;}
            case 19:case 20:
                for(int i=0;i<3;++i){
                    float u=(t-.135f-.19f*i)/.39f;
                    if(u<=0||u>=1)continue;
                    float s=kind==20?dir:(i%2?1.f:-1.f);
                    Point at=project(s*(kind==20?.705f:.31f),kind==20?.94f:.29f,.82f);
                    scatter(at,s,u,1,kind==20?Light:Water,kind==20?0xffca65:0x4ac6ff,8);
                }
                break;
            case 1:case 2:{
                float s=kind==1?1.f:-1.f;
                Point paw=project(s*.26f,.40f,.99f);
                float side=paw.x>50?1.f:-1.f;
                if(summer)scatter(paw,side,t,1,Water,accent<=0xffffff?accent:0x3cbbf1,14);
                else scatter(paw,side,t,1,Light,accent<=0xffffff?accent:kind==1?0xffc168:0xff85ae,10);
                break;
            }
            case 3:
                for(float s:{-1.f,1.f})
                    rise({50+s*25,56},s,t,accent<=0xffffff?accent:0xff8fbd,a,9);
                break;
            case 4:case 5:{
                // Depth tint and trailing particles follow the dizziness,
                // or a tighter arc over the ear when the system is busy.
                int count=kind==4?24:11;
                for(int i=0;i<count;i++){
                    int tail=i%(kind==4?8:11);
                    float q=tau*(t*(kind==4?1.75f:2.f)+float(i/8)/3.f)-tail*.15f;
                    float c=std::cos(q),s=std::sin(q);
                    float x=kind==4?50+26*c:50+29*dir+7*c;
                    float y=kind==4?19+6*s:25+7*s;
                    grain(x,y,-1.2f*s,.48f*c,1.33f+.29f*s-tail*.08f,
                          kind==4?0xffbd65:0x4deabf,a*(.84f+.15f*s)*(1.f-tail*.09f));
                }break;
            }
            case 6:{
                // Five small intensity pulses retain the volume indication.
                for(int i=0;i<5;i++){
                    bool on=volume>20*i;
                    float amp=on?.6f+2.5f*std::abs(std::sin(t*tau*2+i*.54f)):0;
                    grain(50+32*dir+3.5f*(i-2),29,0,amp,.97f,
                          on?0x5ef1dc:0x95889e,a*(on?1:.43f));
                }
                break;
            }
            case 7:
                for(float hit:{.37f,.68f}){
                    float k=(t-hit+.038f)/.352f;
                    if(k<=0||k>=1)continue;
                    Point paw=project(.80f*dir,1.03f,.79f);
                    for(int i=0;i<15;i++){
                        float u=(k-.09f*noise(i+78))/.90f;
                        if(u<=0||u>=1)continue;
                        float q=tau*noise(i+111)+1.5f*u;
                        float r=2+13*u+3*noise(i+354);
                        grain(paw.x+r*std::cos(q)+dir*u*9,paw.y+r*.57f*std::sin(q)-21*u*u,
                              .34f*std::cos(q),-.82f*u,.54f+.82f*noise(i+44),
                              i%4==0?0xf7ffb1:0x39ffd4,life(u));
                    }
                }
                break;
            case 8:
                rise({50+dir*24,49},dir,t,0xffd67a,a,10);
                rise({50+dir*22,46},dir,t,0xb5dcff,.8f*a,7);break;
            case 9:
                for(float s:{-1.f,1.f})
                    for(int i=0;i<3;i++){
                        float k=(t-.148f*i-(s>0?.09f:0))/.61f;
                        scatter({face.x+s*11,face.y-12+float(i)*3},s,k,.96f,
                                summer?Water:Ice,summer?0x54c4ff:0xc5edff,9);
                    }
                break;
            case 10:case 12:
                orbit(t,dir,kind==10?1:2,kind==10?0xffc36f:0xff89bd,a);break;
            case 11:
                for(float s:{-1.f,1.f})
                    scatter(project(s*.238f,.24f,.97f),s,(t-.686f)/.31f,1,
                            summer?Water:Ice,summer?0x48bffc:0xc5edff,14);
                break;
            case 14:
                // Faint suspended dust in the breathing air, not lettering.
                rise({50+dir*21,52},dir,t,0x92c7f9,.66f,8);break;
            case 15:
                for(int i=0;i<17;i++){
                    float u=(t-.211f-.26f*noise(i+17))/.36f;
                    if(u<=0||u>=1)continue;
                    float s=(i%2?1.f:-1.f)*(.57f+.43f*noise(i+74)),v=1-(1-u)*(1-u);
                    float x=face.x+v*(s*29+yawS*10),y=face.y+5+v*(2+4*noise(i+125))-3*u*u;
                    grain(x,y,s*3.4f,1.8f-1.4f*u,1.20f+2.88f*u,
                          0xe8fcff,.22f*life(u),Mist);
                }break;
            }
        }
    };

public:
#ifdef SU_PORTABLE
    // Native caption and sticker decoders pass premultiplied BGRA.
    void tile(bool isText,int w,int h,const std::vector<U>& bgra){
        auto& dst=isText?letters:seal;
        dst={};
        if(w<=0||h<=0||w>1024||h>1024||w%8||h%8||bgra.size()!=size_t(w*h))return;
        dst.prepare(w,h);dst.base=bgra;dst.finish();
    }
    void primeText(const wchar_t*){}
#else
    // Replacement is atomic. Invalid or overlarge files leave the old seal
    // available. An empty path explicitly removes it.
    bool load(const wchar_t* path){
        if(!path||!*path){seal={};return true;}
        if((path[0]==L'\\'||path[0]==L'/')&&(path[1]==L'\\'||path[1]==L'/'))return false;
        if(path[1]==L':'){
            wchar_t root[]={path[0],L':',L'\\',0};
            if(GetDriveTypeW(root)==DRIVE_REMOTE)return false;
        }
        HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        struct Close{HANDLE h;~Close(){CloseHandle(h);}} guard{file};
        int w=0,h=0;
        if(!pngHeader(file,w,h))return false;
        Gdiplus::Bitmap src(path,FALSE);
        if(src.GetLastStatus()!=Gdiplus::Ok||src.GetWidth()!=UINT(w)||src.GetHeight()!=UINT(h))return false;
        Tile ready;
        constexpr int size=192;
        ready.prepare(size,size);
        {
            Gdiplus::Bitmap tile(size,size,size*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(ready.base.data()));
            Gdiplus::Graphics g(&tile);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            int dw=std::max(1,size*w/std::max(w,h)),dh=std::max(1,size*h/std::max(w,h));
            if(g.DrawImage(&src,(size-dw)/2,(size-dh)/2,dw,dh)!=Gdiplus::Ok)return false;
        }
        ready.finish();seal=std::move(ready);return true;
    }
    // Optionally call on text change to keep first-use font discovery off the
    // click frame. Missing fonts fall back to Segoe UI and system font linking.
    void primeText(const wchar_t* custom){
        if(!custom||!*custom){caption.clear();letters={};return;}
        size_t count=0;
        bool emoji=false,han=false,kana=false,hangul=false;
        while(count<32&&custom[count]){
            unsigned c=custom[count++];
            emoji|=(c>=0xd800&&c<=0xdbff)||(c>=0x2600&&c<=0x27bf);
            han|=c>=0x3400&&c<=0x9fff;
            kana|=c>=0x3040&&c<=0x30ff;
            hangul|=(c>=0xac00&&c<=0xd7af)||(c>=0x3130&&c<=0x318f)||(c>=0x1100&&c<=0x11ff);
        }
        if(count&&custom[count-1]>=0xd800&&custom[count-1]<=0xdbff)--count;
        if(caption.size()==count&&caption.compare(0,count,custom,count)==0)return;
        caption.assign(custom,count);letters={};
        if(!count)return;
        const wchar_t* face=emoji?L"Segoe UI Emoji":kana?L"Yu Gothic UI":hangul?L"Malgun Gothic":han?L"Microsoft YaHei UI":L"Segoe UI";
        Gdiplus::Font chosen(face,48.f,emoji?Gdiplus::FontStyleRegular:Gdiplus::FontStyleBold,Gdiplus::UnitPixel);
        Gdiplus::Font fallback(L"Segoe UI",48.f,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        const Gdiplus::Font* font=chosen.GetLastStatus()==Gdiplus::Ok?&chosen:&fallback;
        Tile ready;
        {
            U offscreen=0;
            Gdiplus::Bitmap probe(1,1,4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(&offscreen));
            Gdiplus::Graphics measure(&probe);
            Gdiplus::StringFormat fmt;
            fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            fmt.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            Gdiplus::RectF bounds;
            if(measure.MeasureString(caption.c_str(),int(count),font,Gdiplus::PointF(),&fmt,&bounds)!=Gdiplus::Ok)return;
            int w=std::clamp((int(bounds.Width)+15)&~7,72,440);
            constexpr int h=80;
            ready.prepare(w,h);
            Gdiplus::Bitmap tile(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(ready.base.data()));
            Gdiplus::Graphics g(&tile);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
            fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
            fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::SolidBrush brush(Gdiplus::Color(255,79,44,74));
            if(g.DrawString(caption.c_str(),int(count),font,Gdiplus::RectF(0,0,float(w),float(h)),&fmt,&brush)!=Gdiplus::Ok)return;
        }
        ready.finish();letters=std::move(ready);
    }
#endif
    void paint(U* pixels,int n,int kind,double phase,int theme,const wchar_t* custom,int volume,int side,
               const Pose* pose=nullptr,int outfit=0,U accent=0x1000000){
        if(!pixels||n<1||kind<1||kind>21||!(phase>=0&&phase<=1))return;
        float t=float(phase),dir=side<0?-1.f:1.f;
        Art art(pixels,n);art.follow(pose,outfit);art.accent=accent;
        if(theme>0&&(kind<=2||kind==4||kind==6||kind==10||kind==11||kind==12||kind==13))
            art.power(theme,t,dir,kind==13);
        if(kind==13)return;
        art.action(kind,t,dir,std::clamp(volume,0,100));
        float a=pulse(t);
        if(a<=0)return;
        if((kind<=2||kind==6)&&custom&&*custom){
            primeText(custom);
            if(!letters.base.empty()){
                float w=std::min(72.f,letters.width*.24f),h=w*letters.height/letters.width;
                float x=50+dir*(kind==6?-1:1)*std::min(30.f,46-.5f*w);
                float y=12+1.6f*(1-a);
                art.dot(x-6*dir,y+.43f*h+3,2.6f,ink,a);
                art.dot(x-6*dir,y+.43f*h+3,1.6f,milk,a);
                art.box(x,y,w*.5f+2,std::max(7.f,h*.45f),5,milk,a);
                letters.place(pixels,n,x,y,w,a);
            }
        }else if(kind<=2&&!seal.base.empty()){
            float x=50+dir*33,y=26-8*t,r=11+2*std::sin(pi*t);
            art.dot(x,y,r+1.5f,ink,a);
            art.dot(x,y,r+.45f,milk,a);
            seal.place(pixels,n,x,y,1.65f*r,a);
        }
    }
};
