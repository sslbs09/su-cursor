#pragma once
// One replaceable preview request. Only a cold preview waits for its first matching frame.
// Only the render thread touches its Cub. It never calls a Windows UI function.
class Turntable {
    std::thread worker;
    Toys playSample;
    RunScale sampleScale;
    double scaleTime=0;
    struct Job {int n=0,coat=0,k=0;bool rig=false;double phase=0;Pose p;Toys::Study toy;int facing=1;};
    std::mutex lock;
    std::condition_variable changed;
    bool closing=false;
    Job next,front;
    Joints skeleton;
    std::vector<uint32_t> ready;
    void run(){
        PreviewRaster raster;
        std::vector<uint32_t> bits;
        for(;;){
            Job work;
            {
                std::unique_lock<std::mutex> guard(lock);
                changed.wait(guard,[&]{return closing||next.n;});
                if(closing)return;
                work=next;next.n=0;
            }
            Joints joints;
            work.p.debug=work.rig?&joints:nullptr;
            bits.resize(work.n*work.n);
            raster.paint(bits.data(),work.n,work.p,work.coat);
            work.p.debug=nullptr;
            std::lock_guard<std::mutex> guard(lock);
            bits.swap(ready);front=work;skeleton=joints;
            changed.notify_one();
        }
    }
public:
    void stop(){
        playSample.clearStudy();
        if(!worker.joinable())return;
        {std::lock_guard<std::mutex> guard(lock);closing=true;}
        changed.notify_one();worker.join();
        closing=false;next=front={};std::vector<uint32_t>().swap(ready);
    }
    ~Turntable(){stop();}
    void draw(HDC dc){
        int n=z(viewSide);
        if(!preview.fit(n))return;
        if(!worker.joinable())worker=std::thread([this]{run();});
        double t=now();Pose p;p.time=t;p.yaw=angle;p.pitch=.06+.025*sin(t*2);p.tail=.65*sin(t*3);
        p.ear=std::pow(std::max(0.,cos(t*2)),38);p.breath=sin(t*2.57);p.blink=std::pow(std::max(0.,cos(t*1.41)),145);
        const int coat=runway.outfit();
        if(!runway.active())p.pack=packs::current.data;
        p.style=opt.styleFor(coat);p.snowcap=opt.snowcap();
        // Keep a safe margin when rotating large custom ears and tails.
        if(!runway.active()&&page!=1&&p.style.value[FoxStyle::Tail]<=100&&p.style.value[FoxStyle::Head]<=100)
            p.visualScale=1.051f;
        bool previewCard=page==2&&t-signatureAt<1.25;
        bool showWardrobeSig=(page==4&&!runway.active()&&demo>=Sequence::One&&demo<=Sequence::Two);
        int prop=!runway.active()&&page==1?toyDemo:0;
        int k=(page==1&&!prop)||showWardrobeSig?demo:previewCard?Life::Tap:0;
        double duration=Sequence::span(k,coat);
        double phase=duration?std::fmod(std::max(0.,t-(previewCard?signatureAt:demoStart)),duration+.33)/duration:0;
        if(runway.active()){
            p.yaw=runway.yaw(t);k=runway.cue();phase=runway.phase(t);
        }
        int facing=Sequence::atCursor(k)&&angle<0?-1:1;
        Sequence::pose(p,k,coat,phase,facing,true);
        if(k==Life::Run){
            p.visualScale=sampleScale.step(t-scaleTime,p.walk*p.run,opt.runScale);
        }else sampleScale={};
        scaleTime=t;
        auto sample=playSample.study(prop,n,opt.toySize,std::max(0.,t-demoStart),p);
        Job out;Joints rig;
        {
            std::unique_lock<std::mutex> guard(lock);
            next={n,coat,k,!runway.active()&&page==1&&bones,phase,p,sample,facing};
            changed.notify_one();
            // A new size or costume needs a matching first frame. Draw it
            // once, on the worker, without allocating another cache.
            // The predicate is already true on ordinary animation frames.
            changed.wait(guard,[&]{
                return closing||(front.n==n&&front.coat==coat&&front.p.snowcap==p.snowcap);
            });
            if(closing)return;
            out=front;rig=skeleton;
            std::copy(ready.begin(),ready.end(),preview.pixels);
        }
        if(!runway.active())decorate(preview.pixels,n,out.p,out.k,out.phase);
        const auto& toy=out.toy;
        int sz=toy.which?toy.body:n;
        int left=z(viewX)+toy.bx,top=z(viewY)+toy.by;
        bool showTarget=Sequence::atCursor(out.k)&&out.p.contact>0&&out.phase<1;
        int ax=0,ay=0;
        if(showTarget){
            POINT tip=mouthOffset(out.p,n);
            double aimX=.281,aimY=.152;
            if(out.k==Sequence::Cheek){aimX=.206;aimY=.119;}
            if(out.k==Sequence::Boop){aimX=.308;aimY=.145;}
            if(out.k==Sequence::Hug){aimX=.131;aimY=.344;}
            if(out.k==Sequence::Belly){aimX=-.175;aimY=.141;}
            int tx=int(n*(out.facing*aimX)),ty=int(n*aimY);
            // Move only the preview sprite inside its own card. This is an
            // illustrated target, never a replacement for the system cursor.
            left+=int(std::clamp(double(tx-tip.x),-.078*n,.078*n)*out.p.contact);
            top+=int(std::clamp(double(ty-tip.y),-.10*n,.10*n)*out.p.contact);
            ax=z(viewX)+n/2+tx;ay=z(viewY)+n/2+ty;
            if(out.k==Sequence::Belly){
                double u=out.phase,w=Life::ease((u-.443)/.058)*Life::ease((.739-u)/.08);
                ax+=int(n*.065*w*std::sin(u*Life::tau*4));
                ay+=int(n*.017*w*std::cos(u*Life::tau*4));
            }
        }
        AlphaBlend(dc,left,top,sz,sz,preview.dc,0,0,n,n,{AC_SRC_OVER,0,255,AC_SRC_ALPHA});
        if(showTarget){
            Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            BYTE alpha=BYTE(255*Life::ease(out.phase/.09)*Life::ease((.956-out.phase)/.10));
            Gdiplus::SolidBrush fill(Gdiplus::Color(alpha,255,250,244));
            Gdiplus::Pen outline(Gdiplus::Color(alpha,40,34,53),n*.0048f);
            Gdiplus::PointF pointer[]={{0,0},{.10f,.88f},{.32f,.69f},{.52f,1.07f},{.68f,.99f},{.48f,.6f},{.82f,.57f}};
            for(auto& v:pointer){v.X=ax+v.X*n*.073f;v.Y=ay+v.Y*n*.073f;}
            g.FillPolygon(&fill,pointer,7);g.DrawPolygon(&outline,pointer,7);
        }
        playSample.drawStudy(dc,z(viewX),z(viewY),toy);
        if(rig.count){
            const float span=out.p.projectionSpan(n);
            Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::Pen dark(Gdiplus::Color(155,8,25,43),n*.017f);
            Gdiplus::Pen light(Gdiplus::Color(255,90,255,234),n*.008f);
            Gdiplus::SolidBrush pearl(Gdiplus::Color(254,255,244,175));
            for(int i=0;i<rig.count;i++){
                auto l=rig.lines[i];
                float x=left+sz*(.5f+l.ax/span),y=top+sz*(.5f-l.ay/span);
                float u=left+sz*(.5f+l.bx/span),v=top+sz*(.5f-l.by/span);
                g.DrawLine(&dark,x,y,u,v);g.DrawLine(&light,x,y,u,v);
                g.FillEllipse(&pearl,u-.011f*n,v-.011f*n,.022f*n,.022f*n);
            }
        }
    }
} turntable;
