// Fifth wardrobe entry. All pieces are bound in body coordinates: +Z is
// forward, +X is the wearer's left. No screen-space artwork or decals.
static constexpr Ink sage=0x899483, paleSage=0xbac1aa, storm=0x505d55,
    lining=0x303935, seatbelt=0x282729, carbon=0x191a1f, alloy=0x9a9991,
    sandWeb=0xb9aa83, chalk=0xf0ede6, laceRed=0xb63d47;
static Ink linen(Ink c,float light){
    return light>0?blend(c,0xfffaec,light*.74f):blend(c,0x16151e,-light*.87f);
}
// Narrow sewn strips, edge pipings and shoe laces have actual width even
// in profile. Each row evaluates the surface that supports the stitches.
void flatTape(Frame f,V start,V finish,float width,float lift,Ink color){
    V d=finish-start,axis={-d.y,d.x,0};axis=axis.unit();
    loft<4>(1,[&](float t,int j){
        float u=2*t-1;
        return Vertex{f.at(start+d*float(j)+axis*(width*u)+Z*(lift*(1-u*u))),
            linen(color,.14f-.35f*u*u-.055f*u)};
    });
}
template<class Bend>void rescueSleeve(float side,Bend section,float reach){
    fieldPart(side>0?"Rescue_LeftSleeve":"Rescue_RightSleeve");
    constexpr float pos[]={-.33f,-.29f,-.19f,-.077f,.04f,.18f,.275f,.366f,.424f,.51f,.583f,.645f,.68f,.70f,.731f,.81f,.821f,.84f};
    constexpr float radii[]={.02f,.099f,.147f,.175f,.18f,.184f,.18f,.173f,.181f,.177f,.185f,.178f,.162f,.137f,.15f,.141f,.14f,.111f};
    constexpr float pleat[]={0,0,.02f,.04f,0,.046f,.082f,-.087f,.10f,-.053f,.091f,-.082f,.048f,-.18f,.033f,.018f,-.079f,-.14f};
    Frame axis[18];
    for(int k=0;k<18;k++)axis[k]=joinField(base,section(pos[k]*(1-.072f*reach)));
    auto localSleeve=[&](float a,int k,float pad){
        float f=sinWave(a*6+.27f*k)+.44f*cosWave(9*a+k*.52f);
        float crinkle=k>5&&k<13?.008f:.0035f;
        float r=radii[k]+pad+crinkle*f;
        return V{side*r*cosWave(a),crinkle*1.8f*sinWave(3*a+k*.65f),r*.96f*sinWave(a)};
    };
    auto sleeve=[&](float a,int k,float pad){return axis[k].at(localSleeve(a,k,pad));};
    tailored<32,17>(side>0,[&](float t,int k){
        float a=t*pi*2;
        float light=.21f*sinWave(a)-.088f*cosWave(a)*side+.09f*sinWave(a*6+.27f*k)
                    +pleat[k]+.047f*cosWave(9*a+k*.52f);
        Ink c=k>=16?lining:k>=13?0x69776a:k<=2?storm:sage;
        return Vertex{localSleeve(a,k,0),linen(c,light)};
    },[&](Vertex v,int k){return Vertex{axis[k].at(v.r),v.c};});
    // Cuff binding, side placket and an enamel unit badge on the left arm.
    for(int k:{13,15})loft<32>(3,[&](float t,int j){
        constexpr Ink colors[]={lining,0xb1b498,0x747b67,storm};
        V q=sleeve(t*pi*2,k,.003f)+axis[k].y*(.004f*(j-1));
        return Vertex{q,colors[j]};
    });
    loft<3>(10,[&](float u,int j){
        return Vertex{sleeve(-.55f+.13f*u,2+j,.006f),u<.3f?storm:u>.7f?0xabb39cu:0x798674u};
    });
    Frame tab=axis[14].yaw(side*1.34f).shift({0,-.011f,.148f});
    pocket(tab,.066f,.021f,.008f,0x687666,storm,.4f);
    oval(tab,{.042f,0,.012f},{.012f,.012f,.006f},0x383f39);
    if(side>0){
        Frame patch=axis[6].yaw(1.29f).shift({0,.014f,.198f}).roll(-.135f);
        pocket(patch,.108f,.071f,.012f,lining,0x222822,.21f);
        pocket(patch.shift({0,.001f,.012f}),.096f,.057f,.006f,0x697169,storm);
        pocket(patch.shift({0,.002f,.018f}),.085f,.049f,.004f,chalk,alloy);
        for(int j=0;j<4;j++){
            Frame r=patch.roll(pi*.5f*j);
            oval(r,{.017f,.018f,.024f},{.016f,.017f,.004f},0xc55357,true);
            flatTape(r,{-.022f,.023f,.027f},{.022f,.023f,.027f},.008f,.001f,0xbe454e);
            flatTape(r,{0,0,.032f},{0,.019f,.032f},.006f,.001f,chalk);
        }
        for(int j=0;j<3;j++)line(patch,{.051f,-.02f+.016f*j,.024f},{.068f,-.02f+.016f*j,.024f},.003f,storm,true);
    }
}
template<class Bend>void rescueShoe(float side,Bend section,Frame foot,float width,float load){
    fieldPart(side>0?"Rescue_LeftGaiter":"Rescue_RightGaiter");
    constexpr float pos[]={-.226f,-.14f,.01f,.19f,.42f,.56f};
    constexpr float rs[]={.051f,.113f,.151f,.148f,.137f,.126f};
    Frame axis[6];
    for(int j=0;j<6;j++)axis[j]=section(pos[j]);
    tailored<22,8>(false,[&](float t,int j){
        float a=t*2*pi;
        return Vertex{{cosWave(a),0,sinWave(a)},
            linen(0x322e32,.15f*sinWave(a)-.12f*cosWave(a)+.038f*sinWave(6*a+j))};
    },[&](Vertex v,int j){
        V leg=j<6?axis[j].at(v.r*rs[j]):V{};
        return Vertex{base.at(bootCuff(leg,foot,v.r.x,v.r.z,j-6)),v.c};
    });
    fieldPart(side>0?"Rescue_LeftTrainer":"Rescue_RightTrainer");
    drawShoe(joinField(base,foot),side,width,load,true);
}

// A reinforced dark medical carrier on the right. The inset grille has a
// raised surround, three rounded vents, a sliding latch and two hinge feet.
void rescueCase(Frame body,const Pose& p){
    fieldPart("Rescue_HardCase");
    float swing=.087f*p.hat+.031f*sinWave(float(p.phase))*p.walk;
    // The harness slides aft on a deep bow. Keep handle, vents and
    // suspension points in case space, with the upper ends on the vest.
    float bow=float(p.stretch);
    Frame f=body.shift({-.533f,-.023f+.105f*sat(p.lie+.4f*p.sit)-.136f*bow,-.171f-.121f*bow-(p.snowcap?.044f*sat((p.style.ratio(FoxStyle::Fluff)-1)*1.85f):0)})
        .yaw(-1.554f).roll(-.075f+swing).pitch(.14f+.043f*p.cape);
    f.x=f.x*.943f;f.y=f.y*.92f;
    pocket(f,.214f,.201f,.082f,0x423e40,0x232226,.18f);
    pocket(f.shift({0,0,.066f}),.212f,.192f,.025f,0x4c4948,0x17181b,.17f);
    pocket(f.shift({0,-.01f,.093f}),.162f,.145f,.011f,0x252629,0x6f6a61,.16f);
    pocket(f.shift({0,-.01f,.106f}),.139f,.119f,.012f,0x676563,0x2e2d30,.13f);
    for(int i=-1;i<=1;i++){
        Frame recess=f.shift({i*.066f,-.007f,.119f});
        pocket(recess,.016f,.055f,.004f,0x18181d,0x8e8b7c,.95f);
    }
    flatTape(f,{-.139f,.112f,.122f},{.139f,.112f,.122f},.014f,.004f,carbon);
    for(float s:{-1.f,1.f}){
        pocket(f.shift({.095f*s,-.122f,.119f}),.029f,.032f,.009f,0x38383c,0x1d1f24);
        flatTape(f,{.095f*s-.023f,-.14f,.126f},{.095f*s+.023f,-.14f,.126f},.005f,.004f,alloy);
        pocket(f.shift({s*.181f,0,.093f}),.012f,.157f,.009f,0x4e4d4b,0x262627);
        for(float t:{-1.f,1.f})oval(f,{s*.183f,t*.158f,.099f},{.007f,.007f,.006f},alloy);
    }
    pocket(f.shift({.125f,.126f,.129f}).roll(.4f),.012f,.044f,.006f,0x867e6f,seal);
    Frame lid=f.shift({0,.202f,.002f}).pitch(pi*.5f);
    pocket(lid,.197f,.076f,.018f,0x5e5b56,0x25242a);
    for(float s:{-1.f,1.f}){
        pocket(lid.shift({.124f*s,0,.021f}),.034f,.045f,.009f,seal,carbon);
        flatTape(f,{s*.126f,.202f,.011f},{s*.113f,.263f,.009f},.013f,.005f,carbon);
    }
    flatTape(f,{-.125f,.26f,.006f},{.125f,.26f,.006f},.019f,.004f,0x202125);
    // Anchor each suspension strap to the moving lid and the fixed harness.
    for(float s:{-1.f,1.f}){
        auto anchor=f.at({.117f*s,.268f,0});
        auto hook=body.at(flak(-.76f,.079f+.088f*s,.055f));
        auto mid=body.at({-.481f,.246f,-.062f+.128f*s});
        loft<4>(14,[&](float u,int j){
            float t=j/14.f,k=1-t,v=2*u-1;
            V q=anchor*(k*k)+mid*(2*t*k)+hook*(t*t)+f.x*(v*.021f);
            return Vertex{q,linen(seatbelt,.18f-.22f*v*v)};
        });
    }
}
// Pearlescent side bag. Removable clips on both sides of the broad flap.
void rescueBag(Frame body,const Pose& p){
    fieldPart("Rescue_Satchel");
    Frame f=body.shift({.543f,.018f+.084f*sat(p.lie+.42f*p.sit),-.207f}).yaw(1.49f).roll(-.157f+.094f*p.hat).pitch(.166f+.09f*p.cape);
    f.x=f.x*1.21f;f.y=f.y*.984f;
    static const FieldBag pearl(true,true);
    pearl.drawGrid(*this,f);
    for(float s:{-1.f,1.f}){
        Frame tab=f.shift({s*.116f,.002f,.112f}).yaw(s*.235f).roll(.045f*s);
        pocket(tab,.04f,.027f,.009f,0x5c5851,0x3e3c3e,.18f);
        pocket(tab.shift({0,0,.011f}),.031f,.021f,.003f,0x98907e,0x554f48);
        for(float k:{-1.f,1.f})flatTape(tab,{k*.025f,-.019f,.017f},{k*.025f,.019f,.017f},.003f,.002f,0xe2d4b1);
        flatTape(f,{.162f*s,-.137f,.078f},{.13f*s,-.067f,.093f},.007f,.003f,0x777277);
        Frame ring=f.shift({s*.151f,.143f,.054f}).roll(.18f*s);
        pocket(ring,.033f,.052f,.011f,0x55504b,0x302e2b);
        pocket(ring.shift({0,.021f,.013f}),.038f,.015f,.007f,0x9f9473,0x4a4033);
    }
    // Folded khaki supplies pouch just in front of the tail.
    fieldPart("Rescue_Kit");
    Frame kit=body.roll(.305f).shift({0,.532f,-.334f}).pitch(1.94f);
    kit.x=kit.x*.854f;kit.y=kit.y*.622f;kit.z=kit.z*.805f;
    kitMount(kit);
    static const FieldBag supply(false);supply.drawGrid(*this,kit);
    flatTape(kit,{-.162f,-.048f,.122f},{.162f,-.048f,.122f},.017f,.005f,0x4d4939);
    pocket(kit.shift({0,-.046f,.139f}),.024f,.031f,.008f,0x8b8368,seal);
}
static Frame receiverFrame(Frame body,const Pose& p){
    const float bow=float(p.stretch);
    // The Christmas cap changes the comb direction at the cheek. Keep
    // the receiver and both cable endpoints on their common mounting frame.
    const float slide=p.snowcap?.052f*sat((p.style.ratio(FoxStyle::Fluff)-1)*1.85f):0;
    auto radio=body.shift({-.513f-slide*1.47f,.001f-.065f*float(p.lie)-.088f*bow-slide*.43f,.183f-slide-.088f*bow}).yaw(-1.216f).roll(.182f).pitch(.087f);
    radio.x=radio.x*.85f;radio.y=radio.y*.88f;
    return radio;
}
void rescueRig(Frame body,const Pose& p){
    fieldPart("Rescue_Vest");
    struct ChestPanel:Form{
        ChestPanel(){
            // Ribbed charcoal vest with a cropped, bound waist and deep armholes.
            loft<54>(16,[&](float u,int j){
                float a=(u-.5f)*4.49f,t=j/16.f,side=sat((std::abs(a)-1.2f)*1.1f);
                float z=-.344f+.649f*t+.131f*side*(1-2*t),wave=sinWave(29*a+z*.68f);
                float level=.134f*cosWave(a)-.09f*sinWave(a)+.042f*wave-.066f*cosWave(15*z);
                return Vertex{flak(a,z,.006f*wave+.012f),linen(j==0||j==16?0x16171cu:0x383739u,level)};
            });
            for(float z:{-.286f,.199f}){
                loft<50>(4,[&](float u,int j){
                    float a=3.21f*(u-.5f),v=(j-2)*.5f;
                    return Vertex{flak(a,z+.046f*v,.031f-.007f*v*v),
                            linen(0x26252a,.078f-.17f*v+.067f*cosWave(a))};
                });
            }
        }
    };
    static const ChestPanel chestpanel;
    chestpanel.drawGrid(*this,body);
    for(float s:{-1.f,1.f}){
        loft<8>(18,[&](float t,int j){
            float v=j/18.f,u=t*2-1;
            float a=s*(.957f+.173f*v+.162f*sinWave(pi*v)+.139f*u);
            return Vertex{body.at(flak(a,-.30f+.668f*v,.039f+.006f*(1-u*u))),linen(carbon,.20f-.22f*u*u)};
        });
        Frame eye=body.roll(.98f*s).shift({0,.466f,-.205f}).pitch(pi*.5f);
        pocket(eye,.057f,.042f,.013f,0x686461,carbon);
        pocket(eye.shift({0,.003f,.013f}),.049f,.023f,.006f,seatbelt,carbon);
    }
    struct Webbing:Form{
        Webbing(){
            for(float s:{-1.f,1.f}){
                // Double stitched edge and two retaining tabs.
                for(float z:{-.315f,-.223f,-.068f,.127f}){
                    loft<28>(3,[&](float u,int j){
                        Ink c=j==1?0x666461u:j==2?0x4a4745u:0x18181bu;
                        return Vertex{flak(s*(.04f+1.71f*u),z+.005f*j,.024f),c};
                    });
                }
                for(float a:{.3f,.67f,1.48f}){
                    loft<6>(10,[&](float u,int j){
                        float v=2*u-1;
                        return Vertex{flak(s*(a+.081f*v),-.077f+j*.025f,.028f+.008f*sinWave(.314f*j)),
                                linen(0x292829,.186f-.20f*v*v-.12f*sinWave(.52f*j))};
                    });
                }
            }
        }
    };
    static const Webbing webbing;
    webbing.drawGrid(*this,body);
    // Shoulder anchor follows the raised front edge of the plate.
    for(float s:{-1.f,1.f}){
        loft<8>(21,[&](float u,int j){
            float t=j/21.f,v=u*2-1;
            float a=s*(.58f+1.21f*t),z=.152f-.056f*t+.062f*v;
            return Vertex{body.at(flak(a,z,.047f+.006f*(1-v*v))),
                linen(std::abs(v)>.85f?0x121216:0x343339,.08f-.14f*v*v)};
        });
        Frame pin=body.roll(s*1.31f).shift({0,.483f,.119f}).pitch(1.57f);
        oval(pin,{},{.024f,.024f,.009f},0x171718);
        oval(pin,{0,0,.008f},{.014f,.014f,.008f},0x8d8a80);
    }
    fieldPart("Rescue_Sling");
    struct Sling:Form{
        Sling(){
            // Wide sandy webbing with a contrasting selvedge and double stitching.
            auto strap=[&](float t,float v,float pad){
                float a=-1.34f+2.92f*t+.068f*v;
                float z=.291f-.623f*t+.052f*v+.012f*sinWave(pi*t);
                return flak(a,z,.046f+.009f*(1-v*v)+pad);
            };
            loft<10>(42,[&](float u,int j){
                float v=u*2-1,t=j/42.f;
                Ink c=std::abs(v)>.9f?0x504b3au:std::abs(v)>.7f?0x948763u:sandWeb;
                return Vertex{strap(t,v,0),linen(c,.075f*cosWave(9*t)-.104f*v)};
            });
            for(float s:{-1.f,1.f})for(int i=0;i<31;i++){
                loft<1>(1,[&](float t,int j){
                    return Vertex{strap((i+.64f*t)/31,s*(.64f+.066f*j),.003f),0xe5dabc};
                });
            }
        }
    };
    static const Sling sling;
    sling.drawGrid(*this,body);
    Frame slider=body.roll(.412f).shift({0,.487f,-.082f}).pitch(pi*.5f).roll(-.42f);
    pocket(slider.shift({0,0,-.021f}),.05f,.076f,.017f,seatbelt,carbon);
    pocket(slider,.051f,.075f,.011f,0x8c8570,carbon);
    pocket(slider.shift({0,0,.014f}),.033f,.064f,.006f,sandWeb,seal);
    flatTape(slider,{-.046f,0,.021f},{.046f,0,.021f},.006f,.002f,seatbelt);
    rescueBag(body,p);rescueCase(body,p);
    fieldPart("Rescue_Radio");
    // Dark shoulder holster under the radio and the forward equipment lead.
    float bow=float(p.stretch);
    Frame holster=body.shift({-.442f,.013f-.088f*bow,.21f-.088f*bow}).yaw(-1.02f).roll(.15f);
    pocket(holster,.081f,.155f,.036f,seatbelt,carbon);
    portableRadio(receiverFrame(body,p),true);
}
void rescueCoat(const Pose& p,Frame body){
    fieldPart("Rescue_Parka");
    struct Shell:Form{
        Shell(){
            constexpr float z[]={-.69f,-.616f,-.485f,-.294f,0,.15f,.308f,.446f,.592f,.688f,.726f,.741f};
            constexpr float r[]={.06f,.211f,.33f,.388f,.394f,.393f,.355f,.34f,.321f,.261f,.18f,0};
            loft<36>(11,[&](float u,int j){
                float a=u*2*pi,x=sinWave(a),y=cosWave(a);
                return Vertex{{x*r[j],.012f+.96f*y*r[j],z[j]},linen(j<7?storm:seatbelt,.21f*y-.154f*x)};
            });
        }
    };
    static const Shell shell;ventLining<36>(shell,body,p);
    float foldUp=hemFold(p);
    // Twin cutaway panels. Slits open around the tail when the fabric lifts.
    float lift=sat(.63f*p.cape+.19f*p.walk+.12f*p.hat);
    for(float s:{-1.f,1.f}){
        struct Panel{float x,y,t,pleat,crown,flare,tuck,r;Ink color;};
        auto cutPanel=[](float u,float t,float pad,Ink color){
            float a=(.03f+.413f*t*t)+(2.362f-.294f*t)*u,x=sinWave(a),y=cosWave(a);
            float pleat=.12f*sinWave(6*a+.72f*t)+.058f*sinWave(13*a-.41f*t);
            float crown=sat((y-.163f)*1.8f);
            return Panel{x,y,t,pleat,crown,.1f*sat((-y-.42f)*4.05f),.039f*sat(1.41f-std::abs(y)*2.4f),
                .415f+pad+(.028f+.094f*pleat)*t,color};
        };
        auto drape=[&](const Panel& panel,int){
            auto [x,y,t,pleat,crown,flare,tuck,r,color]=panel;
            float cut=.324f*crown+.118f*sat(-y)+.333f*gatheredHem(y,crown,foldUp);
            r+=.013f*t*lift;
            float z=-.246f-(.493f-cut)*t+pleat*t*.118f+(.038f*lift+.038f*float(p.sit))*t*t;
            float h=.013f+y*r+.084f*t*t*lift+.047f*t*sat(.2f-y)*float(p.sit+p.lie);
            h+=.058f*foldUp*t*sat((-y-.38f)*2.6f);
            h-=crown*(.084f*t*t*lift+.07f*t);
            return Vertex{body.at({s*x*(r+flare-tuck),h,z}),color};
        };
        auto hem=[&](float u,float t,float pad){return drape(cutPanel(u,t,pad,0),0).r;};
        tailored<32,14>(s>0,[s,cutPanel](float u,int j){
            float t=j/14.f,a=.07f+2.36f*u;
            float v=.062f*cosWave(15*u+9*t)+.043f*cosWave(24*u-4*t)+.142f*cosWave(a)-.12f*s*sinWave(a)+.13f*sinWave(6*a+.72f*t)
                    +.061f*sinWave(13*a-.41f*t)-.24f*(1-t);
            return cutPanel(u,t,0,linen(j==14||u==1||u==0?storm:0x747f71u,v));
        },drape);
        tailored<32,3>(false,[cutPanel](float u,int j){
            constexpr Ink line[]={0x485145,0xa7ab94,0x596356,0x313932};
            return cutPanel(u,.937f+.021f*j,.005f,line[j]);
        },drape);
        for(float v:{.061f,.72f,.969f})loft<4>(18,[&](float u,int j){
            return Vertex{hem(v+.018f*(u-.5f),j/18.f,.006f),u>.6f?0x939d8au:0x4d5a4fu};
        });
        for(float t:{.4f,.645f})loft<12>(3,[&](float u,int j){
            return Vertex{hem(.70f+.29f*u,t+.022f*j,.009f),j==1?0x949e88u:0x566153u};
        });
    }
    // Rear yoke and dark storm flap finish the rim around the brush.
    auto sew=[&](Vertex v,int){return Vertex{body.at(v.r),v.c};};
    tailored<26,7>(false,[](float u,int j){
        float a=(u-.5f)*1.08f,t=j/7.f;
        float r=.399f-.023f*t*t+.004f*sinWave(6*a+t);
        return Vertex{{r*sinWave(a),r*cosWave(a),-.329f-.119f*t},linen(j==6?storm:sage,.11f*sinWave(5*a)-.27f*t)};
    },sew);
    rescueRig(body,p);
    fieldPart("Rescue_Collar");
    // High stand collar, dark interior fold, and broad silver-green lapels.
    struct Collar{V r;float flex;Ink c;};
    tailored<54,11>(false,[](float u,int j){
        float a=(u-.5f)*2.785f,t=j/11.f,x=sinWave(a),y=cosWave(a);
        float r=.412f+.078f*sinWave(t*pi)+.02f*cosWave(t*pi)+.008f*sinWave(7*a+t*2);
        float z=.257f+.258f*t+.037f*std::abs(x)+.133f*sat(-y);
        Ink c=j>=8?storm:j<=1?lining:0x9ca591;
        float v=.26f*y-.14f*x+.075f*sinWave(7*a+t*2)+.08f*sinWave(2*pi*t)-.16f*(j==8);
        return Collar{{x*r,.033f+y*r*.936f,z},1-t,linen(c,v)};
    },[&](Collar q,int){q.r.y+=.025f*lift*q.flex;return Vertex{body.at(shoulderFold(q.r,float(p.rollFold))),q.c};});
    // Bind the two short ends of the stand collar and turn them under.
    for(float s:{-1.f,1.f}){
        loft<12>(4,[&](float t,int j){
            float a=s*(1.325f+j*.022f),x=sinWave(a),y=cosWave(a);
            float r=.401f+.061f*sinWave(t*pi)+.019f*cosWave(t*pi)+.008f*sinWave(7*a+t*2);
            r+=j==4?-.049f:.006f;
            float z=.257f+.258f*t+.037f*std::abs(x);
            return Vertex{body.at(shoulderFold({x*r,.033f+y*r*.936f+.025f*lift*(1-t),z},float(p.rollFold))),
                j==1?0x9a9d84u:j==2?0x5b6357u:lining};
        });
    }
    auto localLapel=[](float s,float t,float w,float h){
        float a=1.855f*t,r=.431f+.01f*cosWave(4*w)+h;
        float x=s*(r*cosWave(a)-.063f*w*sinWave(a));
        float y=.184f-.348f*t-.017f*s+.108f*w+.014f*sinWave(4*t);
        float z=.415f+(.343f+.036f*s+h)*sinWave(a)+.047f*w*cosWave(a)+.01f*cosWave(w*pi);
        return V{x,y,z};
    };
    auto lapel=[&](float s,float t,float w,float h){return body.at(shoulderFold(localLapel(s,t,w,h),float(p.rollFold)));};
    for(float s:{-1.f,1.f}){
        tailored<14,24>(s>0,[=](float u,int j){
            float t=j/24.f,w=2*u-1;
            float light=.128f*cosWave(3*w)+.117f*sinWave(7*t)+.054f*sinWave(12*w-14*t)+.038f*cosWave(27*t+4*w)-.079f*s-.12f*w*w+.039f*cosWave(11*t+6*w);
            return Vertex{localLapel(s,t,w,0),linen(j==24||u==0||u==1?storm:paleSage,light)};
        },[&](Vertex v,int){return Vertex{body.at(shoulderFold(v.r,float(p.rollFold))),v.c};});
        for(float side:{-1.f,1.f}){
            loft<24>(3,[&](float u,int j){
                float bias=j==0?.002f:j==1?.006f:j==2?-.014f:-.043f;
                return Vertex{lapel(s,u,side*(.966f+.011f*j),bias),j==0?0xcdd0bcu:j==1?0x6a7568u:lining};
            });
            for(int i=0;i<18;i++)loft<1>(1,[&](float t,int j){
                return Vertex{lapel(s,(i+.53f*t)/18.f,side*(.84f+.021f*j),.008f),chalk};
            });
        }
        loft<12>(2,[&](float u,int j){return Vertex{lapel(s,1,2*u-1,-j*.021f),j?lining:storm};});
        if(s>0){
            loft<14>(5,[&](float u,int j){
                return Vertex{lapel(s,.813f+j*.021f,2*u-1,.016f),j==0||j==5?0x747c67u:0x4d524au};
            });
            for(float k:{-.667f,.65f})for(float d:{-1.f,1.f})
                line(Frame{},lapel(s,.82f,k-.157f*d,.023f),lapel(s,.914f,k+.157f*d,.023f),.0055f,chalk,true);
        }
    }
    auto mark=[&](float u,float v,float h){return lapel(1,.636f+.125f*v,.63f*u,h);};
    for(int i:{0,1}){
        float w=1.f-.13f*i,h=.041f+.004f*i;Ink c=i?0x313234:0xdfdeca;
        tri({mark(w,-w,h),c},{mark(-w,-w,h),c},{mark(0,w,h),c});
    }
    for(float s:{1.f,-1.f})line(Frame{},mark(.38f*s,-.41f,.054f),mark(0,-.046f,.054f),.006f,chalk,true);
    line(Frame{},mark(0,-.046f,.054f),mark(0,.37f,.054f),.007f,chalk,true);
    fieldPart("Rescue_Credentials");
    // Lead from the receiver to a compact push-to-talk switch at the chest.
    Frame ptt=body.shift({-.186f,-.14f+.105f*lapelLift,.727f-.07f*lapelLift}).yaw(-.47f).roll(.37f);
    pocket(ptt,.053f,.067f,.029f,0x353436,carbon,.53f);
    for(int i=-2;i<3;i++)flatTape(ptt,{-.031f,i*.015f,.032f},{.031f,i*.015f,.032f},.0032f,.002f,0x19191b);
    // Route the cable through two sewn eyelets inside the lapel.
    // Only the short ends are exposed. The sleeve can now cross the
    // chest without passing through a loose cord.
    Frame receiver=receiverFrame(body,p);
    auto lead=[&](V a,V b,V curve){
        auto at=[&](float u){return a*(1-u)+b*u+curve*sinWave(pi*u);};
        for(int i=0;i<8;i++)
            line(Frame{},at(i/8.f),at((i+1)/8.f),i==0||i==7?.013f:.008f,carbon);
    };
    V top=lapel(-1,.093f,-.55f,.029f),bottom=lapel(-1,.624f,-.74f,.021f);
    for(V v:{top,bottom}){
        Frame g=body;g.o=v;
        oval(g,{0,0,0},{.024f,.024f,.022f},0x6f7163,false,lining);
    }
    lead(receiver.at({.079f,.034f,.026f}),top,body.x*(-.028f)+body.y*.012f);
    lead(bottom,ptt.at({-.031f,-.006f,.018f}),body.z*.025f);
    Frame badge=body.shift({.188f,-.198f+.136f*lapelLift,.771f-.079f*lapelLift}).yaw(.515f).roll(-.18f);
    pocket(badge,.094f,.056f,.019f,0x5e86a0,seatbelt,.16f);
    flatTape(badge,{-.066f,.005f,.023f},{.042f,.005f,.023f},.01f,.001f,0xd1d7d2);
    flatTape(badge,{.083f,.141f,.017f},{.105f,-.051f,.039f},.013f,.004f,carbon);
    for(int i=0;i<4;i++){
        constexpr Ink metal[]={seatbelt,0xe2e3dc,0x656a6c,0xb6bec2};
        float r=.068f-.015f*i;
        oval(badge,{.095f,-.042f,.05f+.014f*i},{r,r,.015f},metal[i]);
    }
}
