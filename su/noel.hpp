// Sussurro / Night rounds. Coordinates are rig units. The cap shares the
// skull transform, the cuffs use the same bending sections as the foreleg.
static constexpr Ink cranberry=0xb32b4b,morello=0x742039,velour=0xd94357,
    snow=0xfffaf0,shadedSnow=0xe6d7dc,inkBlue=0x20334d,aqua=0x4ba3b5,
    spruce=0x24605d,metal=0xe9aa50;
void noelCross(Frame f,float r,Ink c){
    pocket(f,r,r*.338f,.003f,c,c,.31f);
    pocket(f.shift({0,0,.0015f}),r*.338f,r,.003f,c,c,.31f);
}
void noelSprig(Frame f,float u){
    for(int i=0;i<3;++i){
        const auto leaf=f.roll((i-1)*1.17f-.28f);
        patch<6>(4,[&](float x,float t){
            float w=(.48f+.11f*cosWave(6*pi*t))*sinWave(pi*t);
            float a=2*x-1;
            V p{a*w*u,t*u*1.68f,(.24f*sinWave(t*pi)-.14f*std::abs(a))*u};
            return Vertex{leaf.at(p),clothLight(i==1?0x338574:spruce,.41f*t-.21f*a-.16f)};
        });
    }
    for(int j=0;j<3;j++){
        V p{u*.39f*sinWave(2.0944f*j),u*.39f*cosWave(2.0944f*j),u*.4f};
        oval(f,p,V{.39f,.39f,.37f}*u,0xff5461,false,morello);
        oval(f,p+V{-.09f,.131f,.335f}*u,V{.092f,.096f,.045f}*u,snow,true);
    }
}
void noelHat(const Pose& p){
    fieldPart("Noel_Snowcap");
    Frame f=head.shift({.009f,.358f,-.005f}).roll(-.105f+.042f*p.hat).pitch(.08f);
    // The roll rises over the inner folds of the ears. Keep the forehead
    // and the back edge seated while bending both sides independently.
    Frame panel=Frame{}.shift({.009f,.358f,-.005f}).roll(-.105f+.042f*p.hat).pitch(.08f);
    panel.x=panel.x*(1.f-.58f*std::max(0.f,1.f-look.ratio(FoxStyle::Ears)));
    Frame ears[2];
    for(int j=0;j<2;++j){
        float s=j?1.f:-1.f;
        float listen=sat(2.18f*s*p.headYaw)*sat(1-p.walk-p.sleep);
        float twitch=s*.115f*p.ear+.23f*p.sleep-.058f*listen-.14f*p.sit-.104f*p.curious+.139f*p.nest*(1-p.sleep)+.107f*p.rock+.681f*p.hiss+.30f*p.remorse;
        ears[j]=Frame{}.shift({.287f*s,.219f,-.049f}).roll(s*(1.002f+twitch))
                          .pitch(.265f+.14f*(p.run+.79f*p.hiss)).yaw(s*.373f);
    }
    // Calculate one saddle per meridian, shared by every row of the knit
    // roll and the red crown. Projecting each vertex individually flattens
    // the white trim where the ear pushes it up.
    const float inside=.293f*(.53f+.47f*look.ratio(FoxStyle::Ears));
    auto rise=[&](float x,float z){
        const int j=x>0;
        const float sign=j?1.f:-1.f;
        const Frame& ear=ears[j];
        V delta=panel.at({.248f*x,-.059f,.333f*z})-ear.o;
        float overlap=inside+sign*delta.dot(ear.x);
        float zone=easeCut((.328f-std::abs(.333f*z+.052f))*7.5f);
        return std::max(0.f,overlap+.017f)*zone/std::max(.59f,-sign*ear.x.y);
    };
    auto crown=[&](V v,float x,float z,float travel){
        float width=.746f+.13f*easeCut(std::abs(z));
        v.x*=width+(.83f-width)*travel;
        v.y+=.019f+(1-travel)*rise(x,z)+travel*.132f;
        return head.at(panel.at(v));
    };
    // The short-ear preset moves the exposed inner edges toward the brim.
    // Fit the hat band to that space without changing the ears or head.
    f.x=f.x*(1.f-.58f*std::max(0.f,1.f-look.ratio(FoxStyle::Ears)));
    const float sway=.044f*p.hat+.018f*p.walk*sinWave(float(p.phase));
    // The last four sections bend back down to the little pom, clear of the ear.
    struct Knot{float x,y,z,w,h,a;};
    constexpr Knot k[]={
        {0,-.063f,0,.298f,.31f,0},{0,.02f,0,.321f,.327f,0},
        {0,.096f,0,.298f,.293f,0},{.002f,.182f,-.028f,.252f,.248f,.08f},
        {.025f,.272f,-.035f,.201f,.193f,.19f},{.059f,.342f,-.026f,.151f,.15f,.44f},
        {.121f,.407f,-.012f,.116f,.119f,.89f},{.191f,.433f,.005f,.088f,.097f,1.4f},
        {.253f,.433f,.034f,.065f,.072f,1.86f},{.316f,.397f,.074f,.054f,.055f,2.23f},
        {.378f,.327f,.114f,.021f,.031f,2.63f}};
    loft<32>(10,[&](float t,int j){
        Knot a=k[j];float x=sinWave(t*2*pi),z=cosWave(t*2*pi);
        float crease=sinWave(10*t*pi+.7f*j)+.6f*sinWave(18*t*pi+.3f*j);
        float r=a.w*x*(1+.034f*crease), swing=sat((j-5)*.2f)*sway;
        return Vertex{crown({a.x+r*cosWave(a.a)+swing,a.y-r*sinWave(a.a),a.z+a.h*z},x,z,sat((j-2)*.25f)),
            clothLight(blend(0x98203f,velour,.49f-.28f*x+.13f*z+.12f*crease),.18f*z-.16f*x+.02f*j-.16f)};
    });
    // Rolled merino band with a fine double edge.
    loft<48>(10,[&](float t,int j){
        float a=t*2*pi,b=j*pi*.2f,fluff=.004f*sinWave(a*15)+.004f*cosWave(9*a);
        float r=.305f+(.052f+fluff)*cosWave(b);
        return Vertex{crown({r*sinWave(a),.017f+(.076f+fluff)*sinWave(b)-.016f*cosWave(a),1.057f*r*cosWave(a)},sinWave(a),cosWave(a),0),
          clothLight(snow,.18f*sinWave(b)+.065f*cosWave(a)-.114f*sinWave(a)-.062f+4*fluff)};
    });
    auto puff=f.shift({.324f+.83f*sway,.456f,.189f});
    oval(puff,{0,0,0},{.114f,.117f,.109f},snow,false,shadedSnow);
    for(int j=0;j<10;++j){
        float a=j*.628319f;
        oval(puff,{.08f*cosWave(a),.078f*sinWave(a),.026f*sinWave(a*3)},
            {.042f,.046f,.048f},snow,false,0xf0dce0);
    }
    auto badge=f.shift({-.102f,.037f,.353f}).yaw(-.365f).roll(.094f);
    pocket(badge,.085f,.079f,.009f,inkBlue,0x342639,.44f);
    pocket(badge.shift({0,0,.008f}),.074f,.069f,.008f,snow,0xe7bb8c,.38f);
    noelCross(badge.shift({0,0,.018f}),.05f,0xd63b54);
    noelSprig(f.shift({.176f,.088f,.29f}).yaw(.62f).roll(.65f),.083f);
}
template <class Bend> void noelSleeve(float side,Bend section,float reach){
    fieldPart(side>0?"Noel_Sleeve_L":"Noel_Sleeve_R");
    constexpr float t[]={-.29f,-.23f,-.08f,.06f,.22f,.34f,.48f,.55f,.568f,.59f,.605f,.66f,.69f,.713f,.735f,.771f,.844f,.876f,.887f};
    constexpr float r[]={0,.105f,.16f,.172f,.175f,.169f,.156f,.149f,.15f,.15f,.146f,.144f,.141f,.143f,.152f,.155f,.154f,.141f,.106f};
    constexpr Ink c[]={morello,morello,cranberry,cranberry,velour,cranberry,cranberry,morello,metal,metal,inkBlue,inkBlue,aqua,inkBlue,shadedSnow,snow,snow,shadedSnow,shadedSnow};
    Frame cuts[19];for(int j=0;j<19;j++)cuts[j]=joinField(base,section(t[j]));
    tailored<24,18>(side>0,[&](float u,int j){
        float a=u*2*pi,x=sinWave(a),z=cosWave(a),fold=cosWave(7*a+j*.44f);
        float w=r[j]*(1+.032f*fold);
        return Vertex{{w*x,0,w*z},clothLight(c[j],-.16f*x+.16f*z+.075f*fold-.065f)};
    },[&](Vertex v,int j){
        v.r.x*=1-.127f*reach*sat(-side*v.r.x*7);
        v.r=cuts[j].at(v.r);return v;
    });
    auto trim=cuts[11].shift({side*.12f,0,.077f}).yaw(side*.99f);
    oval(trim,{0,0,.005f},{.022f,.023f,.013f},0xffdb80,false,0x9a622e);
}
void noelCoat(Frame body,float chest,const Pose& p){
    fieldPart("Noel_Ink_Doublet");
    constexpr int sections=28;
    struct Doublet:Form{
        Doublet(){
            constexpr float z[]={-.532f,-.502f,-.46f,-.415f,-.32f,-.09f,.084f,.244f,.39f,.477f,.552f,.673f,.711f};
            constexpr float r[]={.20f,.32f,.343f,.366f,.39f,.397f,.389f,.375f,.349f,.316f,.29f,.155f,0};
            loft<sections>(12,[&](float u,int j){
                float a=2*pi*u,x=sinWave(a),y=cosWave(a),lift=sat(-y)*sat(-3*z[j]);
                Ink c=j==1||j==2?0xc79555:j==4||j==5?0x273452:inkBlue;
                return Vertex{{r[j]*x,.026f+r[j]*y*(.905f-.37f*lift),z[j]+.204f*lift},
                    clothLight(c,.14f*y-.086f*x+.038f*sinWave(11*a))};
            });
        }
    };
    static const Doublet doublet;
    undercoat<sections>(doublet,body,p);
    fieldPart("Noel_Velvet_Mantle");
    const float flutter=.059f*p.cape+.016f*p.walk*sinWave(float(p.phase))+.039f*p.sit;
    const float tuck=sat(p.sit+.8f*p.lie+.5f*p.stretch+.33f*hipClearance(p));
    // Open at the forelegs. A crescent cut across the back clears the brush.
    auto mantle=[&](float a,float v,float lift){
        float x=sinWave(a),y=cosWave(a),s=std::abs(x),rear=sat(v);
        float pleat=.016f*cosWave(10*a+.166f)*v+.007f*sinWave(17*a)*v;
        float r=.347f+.105f*sinWave(v*1.67f)+pleat+lift;
        float back=.55f-.179f*sat((y-.25f)*1.34f)-.14f*tuck;
        return V{x*r,.067f+.07f*(1-v)+y*r*.917f+flutter*v*v+.038f*tuck*s*v,
            .388f-.1f*s-v*(.39f-.102f*s+back)+.041f*y*rear+.028f*pleat};
    };
    constexpr float v[]={0,.048f,.116f,.20f,.26f,.43f,.58f,.734f,.766f,.8f,.83f,.85f,.861f,.895f,.94f,.977f,1,1.01f};
    constexpr float lift[]={-.034f,.009f,.03f,.034f,.008f,0,0,0,.003f,.003f,0,0,.012f,.026f,.032f,.024f,0,-.045f};
    constexpr Ink fabric[]={inkBlue,shadedSnow,snow,snow,morello,cranberry,velour,cranberry,metal,0xffdb8e,morello,morello,shadedSnow,snow,snow,snow,shadedSnow,inkBlue};
    loft<60>(17,[&](float u,int j){
        float a=(u-.5f)*4.21f;
        return Vertex{body.at(shoulderFold(mantle(a,v[j],lift[j]),float(p.rollFold))),clothLight(fabric[j],.17f*cosWave(a)-.14f*sinWave(a)+.11f*cosWave(10*a)-.105f)};
    });
    for(int j=-7;j<=7;++j){
        float a=.266f*j;
        patch<2>(2,[&](float u,float t){
            return Vertex{body.at(shoulderFold(mantle(a+.047f*(u-t),.657f+.062f*(u+t-1),.009f),float(p.rollFold))),(j%2?0xffd080u:0xfff1d4u)};
        });
    }
    fieldPart("Noel_Stole");
    float compress=sat(.91f*p.lie+.85f*p.stretch+.33f*p.walk+.44f*p.rock);
    auto front=base.shift({0,chest+.055f,.462f});
    loft<30>(9,[&](float u,int j){
        float a=(u-.5f)*3.81f;
        constexpr float radii[]={.265f,.333f,.354f,.348f,.343f,.329f,.312f,.283f,.21f,.113f};
        constexpr float y[]={.206f,.119f,.062f,.041f,.007f,-.01f,-.079f,-.152f,-.242f,-.271f};
        constexpr Ink colors[]={morello,morello,inkBlue,inkBlue,inkBlue,metal,0x267a90,0x275771,inkBlue,inkBlue};
        float r=radii[j];
        return Vertex{front.at({sinWave(a)*r,y[j]*(y[j]<0?1-.42f*compress:1.f),r*cosWave(a)}),clothLight(colors[j],.14f*cosWave(a)-.16f*sinWave(a))};
    });
    fieldPart("Noel_Ribbon_Chime");
    auto knot=front.shift({0,-.027f+.033f*compress,.351f});
    for(float s:{-1.f,1.f}){
        auto wing=knot.roll(-s*.21f);
        patch<5>(5,[&](float u,float t){
            float h=.052f*t+.092f*t*(1-std::abs(u-.5f)*.52f);
            return Vertex{wing.at({s*(.038f+.089f*t+.058f*u),-.004f-h*(1-.26f*compress),-.061f*t+.007f*u}),
                clothLight(t>.86f?0xf4d8a5:0x398fae,.08f-.24f*u)};
        });
        loft<14>(6,[&](float u,int j){
            float a=2*pi*u,t=j/6.f,w=(.031f+.059f*t)*(j==6?.71f:1);
            return Vertex{wing.at({s*(.027f+.17f*t),w*cosWave(a),.59f*w*sinWave(a)-.028f*t*t}),
             clothLight(j==6?inkBlue:0x65c8d1,.29f*sinWave(a)-.125f+.21f*cosWave(a))};
        });
    }
    auto bell=knot.shift({0,-.074f,.024f}).roll(.18f*p.hat+.126f*p.cape);
    oval(knot,{0,0,.022f},{.042f,.042f,.032f},0xffdf80,false,0xcd7945);
    oval(bell,{0,0,.009f},{.078f,.075f,.073f},0xffdf80,false,0xb56436);
    oval(bell,{-.024f,.032f,.069f},{.021f,.014f,.008f},snow,true);
    oval(bell,{0,-.022f,.079f},{.013f,.016f,.006f},morello,true);
    line(bell,{0,-.025f,.078f},{0,-.062f,.048f},.006f,morello,true);
    fieldPart("Noel_FirstAid");
    // The bag rides high behind the shoulder so the paw can still reach.
    for(float s:{-1.f,1.f}){
        Frame pack=body.shift({s*.45f,.068f+.04f*tuck,-.154f+.048f*tuck}).yaw(s*pi*.5f).roll(s*(.116f+.055f*p.cape));
        pocket(pack,.18f,.139f,.049f,inkBlue,0x17263c,.39f);
        pocket(pack.shift({0,-.013f,.041f}),.164f,.118f,.031f,0x418b9e,0x306476,.34f);
        pocket(pack.shift({0,.038f,.074f}),.171f,.091f,.021f,snow,shadedSnow,.39f);
        for(float d:{-1.f,1.f}){
            pocket(pack.shift({.118f*d,.03f,.096f}),.019f,.068f,.006f,inkBlue,inkBlue);
            oval(pack,{.118f*d,-.016f,.105f},{.013f,.013f,.007f},metal,true);
        }
        noelCross(pack.shift({0,.034f,.1f}),.061f,0xd74459);
    }
}
