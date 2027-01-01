// Small equipment uses the same local frames as the cloth it is pinned to.
// Ink and brass edges are meshes, not decals or screen-space sprites.
void clinicalBadge(Frame f,bool id){
    if(id){
        pocket(f,.102f,.064f,.013f,0x375477,0x1d344e,.23f);
        pocket(f.shift({0,-.007f,.014f}),.093f,.049f,.004f,0xfffaf2,0xa3bdce,.18f);
        pocket(f.shift({-.057f,-.005f,.019f}),.024f,.036f,.003f,0x6398b8,0x2c5d74);
        for(int k=0;k<3;++k){
            float y=.016f-.021f*k;
            line(f,{-.015f,y,.023f},{k==2?.034f:.069f,y,.023f},.004f,k?0x8295a6:0x1f5174,true);
        }
        pocket(f.shift({0,.074f,.003f}),.019f,.043f,.008f,0x253853,0x142836);
        pocket(f.shift({0,.055f,.022f}),.029f,.014f,.005f,0xb3bfcb,0x597080);
        oval(f,{0,.099f,.013f},{.008f,.008f,.005f},0xe2eef3);
    }else{
        // Vertical pass in a thin sleeve. Keep the dark lanyard and
        // clip separate from the laminated yellow insert.
        pocket(f.shift({0,.108f,-.006f}),.013f,.042f,.004f,0x282834,0x141420,.11f);
        pocket(f.shift({0,.139f,-.007f}),.021f,.015f,.005f,0x33333b,0x191920,.14f);
        pocket(f.shift({0,.12f,0}),.014f,.005f,.003f,0xa9a29b,0x534c4b);
        pocket(f,.065f,.094f,.005f,0xe3e1dd,0x7f8394,.075f);
        pocket(f.shift({.003f,-.002f,.006f}),.052f,.082f,.002f,0xefd16e,0xc3a450,.06f);
        // Print on the card and a narrow frosted edge along the clear sleeve.
        auto ink=[&](float x,float y,float w,float h,float slant,Ink c){
            V a=f.at({x-w,y-h,.009f}),b=f.at({x+w,y-h,.009f}),
              d=f.at({x-w+slant,y+h,.009f}),e=f.at({x+w+slant,y+h,.009f});
            tri({a,c},{b,c},{d,c});tri({d,c},{b,c},{e,c});
        };
        ink(-.031f,-.001f,.006f,.078f,.012f,0xf9e99b);
        ink(.003f,.032f,.052f,.014f,0,0x342d27);
        ink(-.023f,.032f,.011f,.014f,0,0x797064);
        ink(.003f,.065f,.048f,.006f,0,0xe1b84a);
        ink(-.058f,-.003f,.0025f,.083f,0,0xfffcf5);
        pocket(f.shift({0,.09f,.008f}),.014f,.016f,.004f,0x313034,0x16151a,.12f);
        pocket(f.shift({0,.083f,.014f}),.009f,.003f,.001f,0xa3a1a2,0x65616a);
    }
}
void clinicClosure(float chest,float gather){
    fieldPart("Clinic_Zip");
    float h=.272f-.14f*gather;
    auto point=[&](float x,float v,float d){
        float y=.124f-h*v;
        float t=(.13f-y)/(.295f-.15f*gather);
        return base.at({x,chest+y,.786f-.035f*t*t-.036f*(x/.075f)*(x/.075f)+d});
    };
    loft<10>(13,[&](float u,int j){
        int k=int(u*10+.5f);
        return Vertex{point((u-.5f)*.033f,j/13.f,.003f*sinWave(pi*u)),k==2||k==8?0x90c9dcU:k==4||k==6?0x234059U:0x172e40U};
    });
    for(int i=0;i<12;++i){
        auto from=point(-.008f,(i+.25f)/12,.005f);
        line(Frame{},from,point(.008f,(i+.42f)/12,.005f),.0027f,0xbbc3c9,true);
    }
    Frame f=base;f.o=point(0,.27f,.009f);
    pocket(f,.014f,.025f,.008f,0xc2c7cd,0x637589);
    line(f,{0,-.003f,.013f},{.009f,-.044f,.021f},.008f,0xb1bbc0);
}
// Rounded sling with stitched piping and enamel charms. Carry it high
// along the flank, clear of the flexing elbow and the tail hinge.
void winterSling(Frame body,const Pose& p){
    fieldPart("Varsity_Sling");
    float fold=sat(.89f*p.sit+p.lie+.75f*p.stretch+.43f*hipClearance(p));
    float assist=sat(p.left+.8f*p.greet+.6f*p.curious+.29f*p.brake);
    // Give the short front tab slack when the ear approaches the bag.
    const float shift=.19f*easeCut((std::abs(float(p.headYaw))-.16f)*3.333334f);
    float drift=.023f*sat(p.walk)*sinWave(float(p.phase))+.034f*float(p.hat);
    auto bag=body.shift({.441f,.063f+.058f*fold+.038f*assist,-.064f-.038f*assist-shift*.065f})
        .yaw(1.50f).roll(-.212f+drift-.092f*fold).pitch(.067f);
    // The rear strap runs to the seam under the hood at the spine.
    // Wrap it around the shell and tuck its end into the seam exactly
    // once, so no loose tip can reappear on the opposite shoulder.
    struct YokeStrap {
        V points[39][15];
        YokeStrap(){
            for(int j=0;j<=38;++j)for(int i=0;i<=14;++i){
                float t=j/38.f,w=i/7.f-1,v=std::clamp(1.4f*w,-1.f,1.f);
                float edge=sat((std::abs(w)-.714f)*3.5f);
                float tuck=easeCut((t-.654f)*8.45f);
                float depth=.016f+.0024f*cosWave(3*v)-(.028f-.023f*tuck)*edge*edge-.031f*tuck;
                float z=-.246f+.286f*t+.043f*v;
                points[j][i]=WinterShell::shoulder(1.27f-1.49f*t,z,depth);
            }
        }
    };
    static const YokeStrap strap;
    for(float s:{-1.f,1.f}){
        loft<14>(38,[&](float u,int j){
            float t=j/38.f,w=2*u-1;
            float v=std::clamp(1.4f*w,-1.f,1.f);
            float edge=sat((std::abs(w)-.714f)*3.5f);
            float a=1.27f-1.49f*t;
            V top=body.at(s>0?strap.points[j][int(u*14+.5f)]:
                V{.425f-.101f*t*t-.041f*edge,.146f+.131f*t-shift*.54f*t,.102f+.082f*t+.046f*v-shift});
            V start=bag.at({s*.166f,.082f,.046f*v});
            float join=easeCut(t*(s>0?7.5f:1.f));
            Ink ink=edge>0?0x201f27:std::abs(v)>.72f?0x635964:0x302c39;
            return Vertex{start*(1-join)+top*join,clothLight(ink,.08f*cosWave(6*v)+.084f*cosWave(a))};
        });
        pocket(bag.shift({s*.163f,.089f,0}),.029f,.032f,.041f,0x26202b,0x131523);
    }
    pocket(bag,.201f,.11f,.064f,0x282832,0x17151f,.64f);
    pocket(bag.shift({0,-.017f,.059f}),.179f,.077f,.026f,0x393844,0x14151d,.72f);
    for(int j=0;j<2;j++)loft<8>(36,[&](float u,int k){
        float t=k/36.f,a=u*2*pi,x=2*t-1;
        V q{.167f*x,.074f-.035f*x*x+.007f*cosWave(a)-.024f*j,.068f+.006f*sinWave(a)+.014f*j};
        return Vertex{bag.at(q),j?0x15151dU:clothLight(0x706b73,.26f*sinWave(a))};
    });
    auto tag=bag.shift({-.107f,.061f,.084f}).roll(.19f+.26f*p.hat);
    pocket(tag,.019f,.014f,.008f,0xe3d397,0x62584d);
    line(tag,{0,-.005f,.004f},{.01f,-.061f,.007f},.009f,0xf1c647);
    for(int i=0;i<3;i++){
        Frame m=bag.shift({-.063f+.066f*i,-.04f+.013f*(i==1?1:0),.09f});
        constexpr Ink colors[]={0xc9de68,0x9168c9,0x54b4b2};
        oval(m,{0,0,0},{.033f,.033f,.009f},0x191820);
        oval(m,{0,0,.007f},{.027f,.027f,.009f},colors[i],false,0x4b4251);
        if(i==0)noelCross(m.shift({0,0,.016f}),.015f,0x414632);
        else if(i==1)oval(m,{0,0,.016f},{.011f,.011f,.004f},0xf4e5f0);
        else for(float x:{-.008f,.008f})line(m,{x,-.008f,.016f},{x,.008f,.016f},.004f,0xd8f4ec,true);
    }
}
template<class Section>void swimRibbon(Section cut,float sign){
    fieldPart("Swim_Anklet");
    Frame section[9];
    for(int j=0;j<9;j++)section[j]=joinField(base,cut(.716f+.021f*j));
    loft<28>(8,[&](float u,int j){
        float a=2*pi*u;
        constexpr float radius[]={.082f,.113f,.118f,.12f,.113f,.117f,.116f,.109f,.078f};
        float r=radius[j]+.005f*cosWave(7*a+.32f*j);
        return Vertex{section[j].at({r*cosWave(a),0,r*sinWave(a)}),
            j==2||j==6?0xdcae49u:clothLight(0x302432,.236f*sinWave(a)-.16f*cosWave(7*a))};
    });
    Frame bow=section[5].yaw(sign*1.35f).shift({0,0,.117f}).roll(-.21f);
    for(float s:{-1.f,1.f}){
        loft<14>(9,[&](float u,int j){
            float a=2*pi*u,t=j/9.f;
            return Vertex{bow.at({s*(.006f+.095f*t),.026f*t+(.011f+.035f*t)*cosWave(a),.017f*sinWave(a)+.012f*sinWave(t*pi)}),
                j==8?0xefc25bu:clothLight(0x3a303f,.31f*cosWave(a))};
        });
    }
    for(float s:{-1.f,1.f})loft<8>(9,[&](float u,int j){
        float t=j/9.f, v=u*2-1;
        return Vertex{bow.at({s*(.057f*t+.015f*v),-.067f*t+.014f*v*t,.009f+.008f*sinWave(pi*t)}),
             j==8||std::abs(v)>.79f?0xe5b653U:0x2b2536U};
    });
    oval(bow,{0,0,.013f},{.026f,.028f,.02f},0xf4c15b,false,0x795325);
    fieldPart("Fox_Hindpaws");
}


// Short guard hairs follow the hindquarters, including the bit of
// undercoat exposed by an open or lifted hem. No change to the brush.
void rumpDown(const Frame& body,bool cloak,bool concert=false){
    struct Down:Form{
        explicit Down(bool longBody,bool skirt=false){
            V extent=longBody?V{.385f,.37f,.74f}:V{.28f,.258f,.291f};
            V origin=longBody?V{}:V{0,-.012f,-.432f};
            auto p=[&](float a,float b,float lift){
                V n{sinWave(a)*cosWave(b),sinWave(b),cosWave(a)*cosWave(b)};
                return origin+V{n.x*extent.x,n.y*extent.y,n.z*extent.z}+n*lift;
            };
            const int count=longBody?640:370;
            for(int i=0;i<count;i++){
                float a=pi+(random01(67*i+11)-.5f)*(longBody?1.91f:2.77f);
                float b=.613f-1.696f*random01(67*i+15);
                float t=random01(67*i+17);
                float dy=(.056f+.128f*t)*(longBody?.77f:1);
                float da=.078f*sinWave(a);
                Ink col=blend(rose,0xffe2dc,sat(.13f-.28f*sinWave(b)-.095f*sinWave(a)));
                // Comb guard hairs down against the satin lining. Retain
                // the exposed undercoat around the upper tail opening.
                float tuck=skirt?.027f*easeCut((.31f-b)*4.0f):0.f;
                fibre(p(a,b,-.003f-tuck),p(a+da,b-dy,.011f+.009f*t-tuck),col,blend(col,tip,.06f+.16f*t),
                      .006f+.006f*random01(67*i+27));
            }
        }
    };
#ifdef FOX_MESH
    if(obj)return;
#endif
    static const Down longFur(true),shortFur(false),underSkirt(false,true);
    for(const auto& h:(cloak?longFur:concert?underSkirt:shortFur).strands)
        fibre(body.at(h.a),body.at(h.b),tint(h.root),tint(h.end),h.width);
}
