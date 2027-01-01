#pragma once
// Fox's play area uses physical screen pixels. The single host thread owns this
// object. It never captures input, changes the pointer, or writes back to Motion.
class Toys {
    enum { Ball=1, Mouse, Plume, Fish, Surprise };
    static constexpr double pi=3.141592653589793;
#ifdef SU_PORTABLE
public:
    struct POINT {int x=0,y=0;};
    struct RECT {int left=0,top=0,right=0,bottom=0;};
    struct Snapshot {
        int kind=0,side=0,face=1;
        double x=0,y=0,phase=0,spin=0,alpha=0;
        bool held=false;
    };
    Snapshot snapshot()const{return {kind,canvas,face,x,y,phase,spin,fade,heldBall};}
private:
    static bool EqualRect(const RECT* a,const RECT* b){
        return a->left==b->left&&a->top==b->top&&a->right==b->right&&a->bottom==b->bottom;
    }
#else
    Surface sprite;
#endif
    int requested=0,kind=0,face=1,unit=0,canvas=0,lastAlpha=-1;
    bool automatic=false,loose=false,heldBall=false,shown=false,redraw=false;
    double start=0,end=0,due=12,fade=0,phase=0,spin=0,lastFlick=0;
    double x=0,y=0,vx=0,vy=0,gripX=0,gripY=0;
    RECT area{};
    POINT previous{};
    unsigned pick=0;
    int lastPick=0;
    // The fox still owns all movement distances. Only the toy canvas and
    // its contact geometry change. At 100% preserve the RC8 footprint.
    static int diameter(int size,int percent){
        const double scale=std::clamp(percent,35,100)*.01;
        // Avoid the old 32 px minimum dwarfing a small fox. Keep at least
        // 12 pixels so the yarn and its loose end remain distinct.
        return std::max(12,int(std::lround(scale*std::max(.56*size,32.*scale))));
    }
    double margin()const{return canvas*.5+.5;}
    double hitSize()const{return std::max(6.,.298*canvas);}

    static double smooth(double v){
        v=std::clamp(v,0.,1.); return v*v*(3.-2.*v);
    }
    static double band(double t,double a,double b,double c,double d){
        return smooth((t-a)/(b-a))*(1.-smooth((t-c)/(d-c)));
    }
    static double limit(double v,double lo,double hi){
        return hi<lo?(lo+hi)*.5:std::clamp(v,lo,hi);
    }
    static double mix(double a,double b,double blend){return a+(b-a)*blend;}

    // The pointer may cover the entire ball in one packet. Intersect the swept
    // segment instead of testing just the sample at the end of a fast flick.
    void ballInput(double t,double dt,POINT cur,int held,int edge){
        const double dx=cur.x-previous.x,dy=cur.y-previous.y;
        const double travel=std::hypot(dx,dy),hitRadius=hitSize();
        const double k=std::clamp(((x-previous.x)*dx+(y-previous.y)*dy)/
                                std::max(1.,travel*travel),0.,1.);
        const bool hit=std::hypot(cur.x-x,cur.y-y)<=hitRadius;
        const double dtSafe=std::clamp(dt,.002,.09);
        const double speed=travel/dtSafe;
        const bool flick=!held && t-lastFlick>.115 && speed>2.45*unit &&
            travel<6.*unit && std::hypot(x-previous.x-dx*k,y-previous.y-dy*k)<hitRadius;
        if(hit && (edge&2)){end=t;heldBall=false;return;}
        if(hit && (edge&1)){
            heldBall=true;
            gripX=x-cur.x;gripY=y-cur.y;
            vx=vy=0;
        }
        if(heldBall){
            if(held&1){
                const double w=1.-std::exp(-35.*dtSafe);
                vx=mix(vx,dx/dtSafe,w);vy=mix(vy,dy/dtSafe,w);
                spin+=(cur.x+gripX-x)/(.25*canvas);
                x=cur.x+gripX;y=cur.y+gripY;
            }else{
                heldBall=false;
                const double cap=std::min(1.,11.*unit/std::max(1.,std::hypot(vx,vy)));
                vx*=cap;vy*=cap;
                lastFlick=t;
            }
        }else if(flick){
            const double push=std::min(8.*unit,.64*speed)/travel;
            vx=dx*push;vy=dy*push;
            lastFlick=t;
        }else return;
        loose=true;automatic=false;end=t+18;redraw=true;
    }
    void coast(double dt){
        // Closed-form drag stops at rest anywhere on the desktop. At work-area
        // edges only the normal velocity changes, so glancing bounces slide.
        if(heldBall || (!vx&&!vy))return;
        const int parts=std::clamp(int(std::ceil(dt*120)),1,40);
        const double damp=std::exp(-1.92*dt/parts),radius=margin();
        auto axis=[&](double& at,double& v,double low,double high){
            at+=v*(1.-damp)/1.92;
            v*=damp;
            double bounded=limit(at,low+radius,high-radius);
            if(at!=bounded){
                v*=-.66;
                at=bounded;
            }
        };
        for(int i=0;i<parts;++i){
            double from=x;
            axis(x,vx,area.left,area.right);axis(y,vy,area.top,area.bottom);
            spin+=(x-from)/(.25*canvas);
        }
        if(std::hypot(vx,vy)<unit*.034)vx=vy=0;
        redraw=true;
    }
    // Coordinates below are fractions of the fox sprite. Limit the lunge to a
    // fraction of a paw's reach: the RC4 pursuit spring remains in charge.
    void play(double a,double w,double& cx,double& cy,Pose& p){
        double ahead=.41,down=.235,lean=0,lift=0,look=0,pitch=-.12;
        double seat=0,crouch=0,swap=0,reach=0,other=0,dart=0,tilt=0;
        switch(kind){
        case Ball:{
            // Two low pats, a pause, then a high lob with both paws.
            double beat=a/.89,q=beat-std::floor(beat);
            bool lob=int(beat)%3==2;
            double path=1.-std::pow(1.-q,2.);
            swap=(int(beat)%2==0?1.:-1.)*(1.-2.*path);
            const double arc=4.*q*(1.-q);
            ahead=.34+.135*swap;
            down=.247-.097*swap-arc*(lob?.337:.044);
            spin=swap*1.135;
            pitch=-.16+arc*(lob?.37:.033);look=.29*swap;
            tilt=.1*swap;
            crouch=.11+.19*(1.-arc);
            reach=1.-smooth(std::min(q,1.-q)/.32);
            other=lob?.53*(1.-smooth(q/.38)):0.;
            lean=.042*reach;
            break;
        }
        case Mouse:{
            // A wind-up dash, a crouch, then a single leap and a nose check.
            const double u=std::fmod(a,4.1),stalk=band(u,.08,.54,1.52,1.82);
            const double spring=band(u,1.59,1.91,2.04,2.34);
            const double caught=band(u,1.94,2.2,2.96,3.56);
            const double flight=band(u,0,.74,1.05,2.11);
            ahead=.43+.27*flight-.061*caught+.013*std::sin(40*u)*caught;
            down=.252+.086*std::sin(2*pi*flight)+.02*caught;
            spin=.17*std::sin(22*u)*flight-.2*caught;
            crouch=.56*stalk+.39*caught;dart=spring;
            pitch=-.11-.175*caught+.058*std::sin(u*11)*caught;
            tilt=.16*band(u,2.28,2.73,3.24,3.66);
            look=.16*std::sin(2*pi*flight);
            lift=.103*spring;lean=.106*band(u,1.52,1.96,2.89,3.66);
            reach=.91*spring+.31*caught;other=.78*spring+.28*caught;
            break;
        }
        case Plume:{
            // A seated cub tracks the swinging tuft, then swats on the downswing.
            double swing=2*pi*a/1.68;
            swap=std::sin(swing);
            double swat=std::pow(.5+.5*std::cos(2*swing),5.);
            ahead=.34+.159*swap;
            down=-.087+.17*swat+.061*std::sin(swing*.5);
            spin=.49*std::cos(swing)+.074*std::sin(17*a);
            look=.31*swap;pitch=.151-down*.65;tilt=.15*swap;
            seat=.91-.35*swat;lift=.034*swat;lean=.037*swat;
            reach=.9*swat;other=.07;
            break;
        }
        case Fish:{
            // Three little hops, catch it between both paws, then let go.
            const double u=std::fmod(a,4.95),q=std::fmod(u,.72)/.72;
            const double leap=4*q*(1.-q)*(1.-smooth((u-1.99)/.17));
            const double hug=band(u,2.11,2.59,3.96,4.58);
            swap=std::sin(u*6.);
            ahead=.43-.165*hug+.019*swap;
            down=.257-.154*leap-.077*hug+.012*std::sin(16.*u)*hug;
            spin=.37*std::sin(q*2*pi)*(1.-hug)+.19*hug;
            seat=.74*hug;crouch=.24*(1.-hug);look=-.096*hug;
            pitch=-.216+.21*leap+.05*std::sin(14.*u)*hug;
            reach=.67*hug+.56*(1.-leap)*(1.-hug);
            other=.65*hug;tilt=.112*std::sin(5*u)*hug;
            lean=.064*hug;
            break;
        }
        }
        // Bring the contact point inward as the silhouette shrinks.
        // Keep the long portions of the throw and chase at their old reach.
        const double inset=(diameter(unit,100)-canvas)/double(unit);
        if(kind==Ball){
            ahead-=.17*inset*swap*reach;
            down-=.17*inset*reach*(.5-.5*swap);
        }else if(kind==Mouse){
            ahead-=.24*inset*std::min(1.,reach*2.3);
        }else if(kind==Plume){
            ahead-=.22*inset*reach;
        }else{
            ahead-=.21*inset*(1.-seat)*reach;
        }
        x=cx+face*unit*ahead;y=cy+unit*down;
        cx+=face*unit*w*lean;cy-=unit*w*lift;
        auto blend=[&](double& v,double target){v=mix(v,target,w);};
        const double left=.5+.5*std::tanh(5.*swap*face);
        if(p.sleep>.01)blend(p.blink,0.);
        blend(p.left,mix(other,reach,left));blend(p.right,mix(reach,other,left));
        blend(p.pounce,dart);blend(p.stretch,crouch);blend(p.sit,seat);
        blend(p.sleep,0.);blend(p.lie,0.);blend(p.nest,0.);blend(p.greet,0.);
        blend(p.curious,0.);blend(p.rock,0.);blend(p.walk,0.);blend(p.run,0.);
        p.yaw+=w*std::remainder(face*(1.02+.093*std::sin(3*a))-p.yaw,2.*pi);
        blend(p.headYaw,face*look);blend(p.pitch,pitch);blend(p.roll,face*tilt);
        blend(p.tail,.74*std::sin((kind==Mouse?9.2:5.4)*a));blend(p.ear,.54*std::sin(8.6*a));
        blend(p.hat,.22*std::sin(8*a)-.6*dart);blend(p.cape,.77*dart);
    }

#ifdef SU_PORTABLE
public:
    // Painting a snapshot never mutates the live ball's physics.
    static void draw(const Snapshot& frame,int width,toyart::Canvas& g,std::vector<uint32_t>& out){
        using namespace toyart;
        int kind=frame.kind,face=frame.face;
        double phase=frame.phase,spin=frame.spin;
        if(!kind||width<1||width>1024){out.clear();return;}
        g.begin(width);
        constexpr ARGB cream=0xfffffaf0,dark=0xff482e4b,shine=0xcfffffff;
        auto dot=[&](ARGB c,float x,float y,float rx,float ry){
            GraphicsPath path;path.AddEllipse(x-rx,y-ry,2*rx,2*ry);g.fill(path,c,c);
        };
        auto cord=[&](ARGB c,float w,PointF a,PointF b,PointF c0,PointF d){
            GraphicsPath path;path.AddBezier(a.x,a.y,b.x,b.y,c0.x,c0.y,d.x,d.y);g.stroke(path,c,w);
        };
        auto jewel=[&](GraphicsPath& path,ARGB a,ARGB b){
            g.stroke(path,cream,4.7f);g.fill(path,a,b);g.stroke(path,dark,1.2f);
        };
#else
    void paint(){
        using namespace Gdiplus;
        Bitmap b(canvas,canvas,canvas*4,PixelFormat32bppPARGB,(BYTE*)sprite.pixels);
        Graphics g(&b);
        g.Clear(Color(0u));
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        const float s=float(canvas)/64;
        g.TranslateTransform(canvas*.5f,canvas*.5f);g.ScaleTransform(s,s);
        constexpr ARGB cream=0xfffffaf0,dark=0xff482e4b,shine=0xcfffffff;
        auto dot=[&](ARGB c,float px,float py,float rx,float ry){
            SolidBrush fill{Color(c)};
            g.FillEllipse(&fill,px-rx,py-ry,2*rx,2*ry);
        };
        auto cord=[&](ARGB c,float weight,PointF a,PointF b0,PointF c0,PointF d){
            Pen line(Color(c),weight);
            line.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
            g.DrawBezier(&line,a,b0,c0,d);
        };
        auto jewel=[&](GraphicsPath& path,ARGB a,ARGB b0){
            RectF bounds;
            path.GetBounds(&bounds);
            LinearGradientBrush shade(PointF(0,bounds.Y-1),PointF(0,bounds.GetBottom()+1),Color(a),Color(b0));
            Pen halo(Color(cream),4.7f),key(Color(dark),1.2f);
            halo.SetLineJoin(LineJoinRound);
            g.DrawPath(&halo,&path);g.FillPath(&shade,&path);g.DrawPath(&key,&path);
        };
#endif
        if(kind==Mouse||kind==Fish)g.ScaleTransform(-float(face),1.f);
        const float sway=float(std::sin(phase*13.));
        g.RotateTransform(float(spin*180./pi));
        if(kind==Ball){
            cord(cream,6,{9,9},{16,24},{21,6},{24,14});
            cord(0xffb23963,2.9f,{9,9},{16,24},{21,6},{24,14});
            GraphicsPath orb;orb.AddEllipse(-16,-16,32,32);
            jewel(orb,0xffffc59c,0xffbe2e65);
            auto state=g.Save();
            g.SetClip(&orb);
            for(float v:{-11.f,-5.f,1.f,7.f,13.f}){
                cord(0xa993245d,2.8f,{-18,v},{-9,v-6},{4,v-4},{19,v+9});
                cord(0xaaffead1,1.8f,{-18,v-2},{-9,v-8},{4,v-6},{19,v+7});
            }
            for(float v:{-2.f,4.f,10.f}){
                cord(0xffb43561,6.5f,{v-15,16},{v-10,3},{v-5,-9},{v+9,-14});
                cord(0xfff37c87,4.5f,{v-15,16},{v-10,3},{v-5,-9},{v+9,-14});
                cord(0xbffff4d5,1.6f,{v-16,16},{v-11,3},{v-6,-9},{v+8,-14});
            }
            g.Restore(state);
            dot(shine,-7,-10,3,1.55f);
        }else if(kind==Mouse){
            for(int pass=0;pass<2;pass++){
                cord(pass?0xffe98ca0:cream,pass?2.8f:6.f,{-11,3},{-23,9},{-17,-7},{-25,3+sway*3});
                cord(pass?0xffbc741d:cream,pass?2.6f:6.f,{-6,-7},{-6,-10},{-5,-14},{-5,-16});
                for(int i:{-1,1}){
                    float wide=2.5f+float(std::abs(std::cos(5.4*phase)))*2;
                    float center=-5+i*wide;
                    dot(pass?0xffdc9538:cream,center,-16,wide+1-pass,5.5f-pass);
                    dot(cream,center,-16,wide*.43f,2.2f);
                }
            }
            dot(dark,-7,8,3.8f,4);dot(dark,8,8,3.8f,4);
            GraphicsPath back;
            back.AddBezier(-16,2,-14,-15,8,-12,17,4);
            back.AddBezier(17,4,18,11,-18,13,-16,2);
            back.CloseFigure();
            jewel(back,0xffede9ff,0xff8188b5);
            dot(cream,-.5f,-8,8,8);dot(dark,-.5f,-8,6.6f,6.6f);
            dot(0xffffafb2,-.5f,-8,5.2f,5.2f);
            dot(dark,9,0,2.5f,2.7f);dot(shine,8,-1,1,1);
            dot(0xffd5406c,17,4,2.7f,2.7f);
        }else if(kind==Plume){
            // Two hand-fitted barbs and a brass bead at the base.
            for(int i=0;i<2;i++){
                auto state=g.Save();
                g.TranslateTransform(0,13);
                g.RotateTransform(i?23.f+sway*5:-29.f+sway*6);
                GraphicsPath leaf;
                float tip=i?-36:-30;
                leaf.AddBezier(0.f,0.f,-13.f,-12.f,-9.f,tip+7,-.5f,tip);
                leaf.AddBezier(-.5f,tip,10.f,tip+6,11.f,-10.f,0.f,0.f);
                leaf.CloseFigure();
                jewel(leaf,i?0xfffed1da:0xff64dfd9,i?0xffce306e:0xff226494);
                cord(shine,1.8f,{0,2},{1,-4},{2,-11},{0,tip+6});
                cord(shine,1.4f,{1,-9},{2,-9},{4,-11},{6,-14});
                cord(shine,1.4f,{0,-14},{-3,-15},{-4,-17},{-6,-20});
                g.Restore(state);
            }
            GraphicsPath bell;bell.AddEllipse(-6,10,12,12);
            jewel(bell,0xffe58d16,0xffffd65a);
            dot(cream,-2,14,2,1.6f);dot(dark,1,19,1.4f,1.5f);
        }else{
            GraphicsPath fin;
            fin.AddBezier(-9.f,0.f,-24.f,-17+sway*2,-20.f,-7.f,-19.f,sway*2);
            fin.AddBezier(-19.f,sway*2,-21.f,8.f,-22.f,15.f,-9.f,0.f);
            fin.CloseFigure();
            jewel(fin,0xffffc370,0xffe05b44);
            GraphicsPath body;
            body.AddBezier(-13,0,-5,-15,16,-14,19,0);
            body.AddBezier(19,0,15,15,-5,13,-13,0);
            body.CloseFigure();
            jewel(body,0xff187fbd,0xff8de4db);
            for(float v:{-6.f,0.f}){
                cord(0xffe0fcff,2.6f,{v,-6},{v+4,-2},{v+4,2},{v,6});
            }
            dot(cream,11,-2,4,4);dot(dark,12,-2,2.4f,2.4f);
            dot(shine,11,-3,.9f,.9f);
            dot(0xffff9b8c,10,4,3,1.6f);
        }
#ifdef SU_PORTABLE
        g.finish(out);
#endif
    }

public:
    int selected()const{return kind;}
    int offered()const{return requested?requested:kind;}
    // UI-only instance. Snapshot the toy with its owner's pose so that the
    // cached preview frame and the moving toy stay in phase.
    struct Study {
        int which=0,side=0,left=0,top=0,body=0,bx=0,by=0;
        double age=0,angle=0;
    };
    Study study(int choice,int size,int percent,double age,Pose& pose){
        if(choice<1||choice>Surprise)return {};
        if(choice==Surprise)choice=1+int(std::fmod(age/5.,4.));
        kind=choice;face=1;unit=int(size*.68);canvas=diameter(unit,percent);
        double cx=size*.36,cy=size*.49;
        play(age,1,cx,cy,pose);
        auto at=[&](double q,int n){return std::clamp(int(std::round(q))-n/2,0,size-n);};
        return {kind,canvas,at(x,canvas),at(y,canvas),unit,at(cx,unit),at(cy,unit),age,spin};
    }
#ifndef SU_PORTABLE
    void drawStudy(HDC dc,int sx,int sy,const Study& f){
        if(!f.which||!sprite.fit(f.side))return;
        kind=f.which;face=1;canvas=f.side;phase=f.age;spin=f.angle;
        paint();
        AlphaBlend(dc,sx+f.left,sy+f.top,canvas,canvas,sprite.dc,0,0,canvas,canvas,{AC_SRC_OVER,0,255,AC_SRC_ALPHA});
    }
    void clearStudy(){sprite.clear();}
#endif

    bool playing()const{return kind&&!loose;}
    void reset(){
        requested=kind=0;
        due=12;loose=heldBall=automatic=false;
    }
    void launch(int which,double t){
        if(which<1 || which>Surprise){reset();due=1.e8;return;}
        requested=which;
        start=t;
    }
    bool tick(double t,double dt,int n,const RECT& work,POINT cur,int held,int edge,
              bool moved,int idleMode,double idle,double nap,double& cx,double& cy,Pose& p,int percent=55){
        // Give the greeting room to finish and leave the complete stretch/nap
        // transition intact. Long idle sessions have quiet intervals between toys.
        if(idle<1)due=12;
        const double timeLeft=nap>0?nap*.75-2.75-idle:1.e8;
        bool beginAuto=!kind&&!requested&&idleMode>=1&&idleMode<=Surprise&&
                       idle>=due&&timeLeft>5&&!moved&&!held&&!edge;
        if(!kind&&!requested&&!beginAuto)return false;
        const int side=diameter(n,percent);
        if(beginAuto||requested){
            automatic=beginAuto;
            int choice=automatic?idleMode:requested;
            if(choice==Surprise){
                // Cycle a shuffled draw without exposing mouse coordinates.
                if(!pick)pick=unsigned(std::fmod(t,1000.)*1.e6);
                pick=1664525u*pick+1013904223u;
                choice=1+int(pick>>30);
                if(choice==lastPick)choice=1+choice%4;
                lastPick=choice;
            }
            // Only deliberate yarn throws are free objects. A surprise ball
            // plays with the fox and yields to input just like the other toys.
            loose=!automatic&&requested==Ball;
            heldBall=false;
            kind=choice;requested=0;
            if(beginAuto || start>t || start<t-.1)start=t;
            double length=loose?18.:(automatic?std::min(14.,timeLeft):9.);
            end=start+length;
            due=idle+length+11;
            unit=n;canvas=side;
            area=work;previous=cur;
            // Play on the side away from the target, or inward near a border.
            face=cur.x>=cx?-1:1;
            if(cx<work.left+.91*n)face=1;
            else if(cx>work.right-.91*n)face=-1;
            x=cx+face*.38*n;y=cy+.21*n;
            spin=0;vx=face*3.96*n;vy=(cy-work.top>1.1*n?-2.17:2.17)*n;
            lastFlick=start;fade=0;
            redraw=true;
        }
        if(!EqualRect(&area,&work)||t>=end){
            if(loose)due=idle+11;
            kind=0;return false;
        }
        // Menus can briefly shrink the fox. Resize in place while the menu
        // opens and closes instead of dismissing a newly selected toy.
        if(n!=unit||side!=canvas){
            const double scale=double(n)/unit;
            vx*=scale;vy*=scale;
            const double gripScale=double(side)/canvas;
            gripX*=gripScale;gripY*=gripScale;
            unit=n;canvas=side;
            redraw=true;
        }
        const double age=t-start;
        const double oldFade=fade;
        if(kind==Ball&&age>.15&&end-t>.145)ballInput(t,dt,cur,held,edge);
        previous=cur;
        double release=.33;
        if(!loose){
            if((automatic&&(idleMode==0||timeLeft<0)) ||
               ((automatic||age>.16)&&(moved||edge||held||idle<.01))){
                end=std::min(end,t+.122);
            }
            release=.122;
        }
        if(end<=t){kind=0;return false;}
        fade=smooth(age/.19)*smooth((end-t)/release);
        if(oldFade!=fade)redraw=true;
        if(loose){
            coast(std::clamp(std::min(age,dt),.0001,.32));
        }else{
            phase=age;
            double bx=limit(cx,work.left+n*.5,work.right-n*.5);
            double by=limit(cy,work.top+n*.5,work.bottom-n*.5);
            play(age,fade,bx,by,p);
            cx=bx;cy=by;
            redraw=true;
        }
        const double border=margin();
        x=limit(x,work.left+border,work.right-border);
        y=limit(y,work.top+border,work.bottom-border);
        return !loose||redraw||heldBall||end-t<.52;
    }
#ifndef SU_PORTABLE
    void show(HWND toyWin,int opacity){
        if(!toyWin)return;
        const int alpha=std::clamp(int(std::lround(fade*opacity)),0,100);
        if(!kind||!alpha){
            if(shown){ShowWindow(toyWin,SW_HIDE);shown=false;}
            return;
        }
        if(!redraw&&shown&&alpha==lastAlpha)return;
        if(!sprite.fit(canvas)){
            reset();ShowWindow(toyWin,SW_HIDE);shown=false;return;
        }
        paint();
        shown=sprite.show(toyWin,int(std::lround(x)),int(std::lround(y)),alpha);
        lastAlpha=alpha;
        redraw=false;
    }
#endif
};
