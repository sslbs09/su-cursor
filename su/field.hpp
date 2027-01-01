// Forestry field coat. Included by Cub. +Z faces the nose, +X is the
// animal's left. The shell, cuff patches and equipment share the gait rig.
static constexpr Ink canvas=0xdac895,reed=0xa6b267,bark=0x776a4c,khaki=0xbaae7c,
                     nylon=0x43442f,web=0x666442,seal=0x22241f,tape=0xe8e1bd,
                     hardware=0x9c9f92,rubber=0x23252a,medRed=0xbd3f39;
static Frame joinField(const Frame& a,const Frame& b){
    auto v=[&](V q){return a.x*q.x+a.y*q.y+a.z*q.z;};
    return {a.at(b.o),v(b.x),v(b.y),v(b.z)};
}
static Ink clothLight(Ink c,float v){
    // Local creases absorb light without turning the shadows magenta.
    return v>=0?blend(c,0xfff3d7,.70f*v):blend(c,0x191723,-.84f*v);
}
// Only the local cut, weave and light are invariant. Each Make lambda has
// its own table per side. Never capture pose, body size or a world transform
// in the bake stage. Render::loft consumes rows in order on all backends.
template<class Build> static const auto& cutTable(bool left,Build build){
    if(left){static const auto a=build();return a;}
    static const auto b=build();return b;
}
template<int N,int Rows,class Make,class Fit>
void tailored(bool left,Make make,Fit fit){
    const auto& table=cutTable(left,[&]{
        std::vector<decltype(make(0.f,0))> points;
        points.reserve((N+1)*(Rows+1));
        for(int j=0;j<=Rows;++j)for(int i=0;i<=N;++i)points.push_back(make(i*1.f/N,j));
        return points;
    });
    auto q=table.data();
    loft<N>(Rows,[&](float,int j){return fit(*q++,j);});
}
// Rounded rectangular pouch. Front is local +Z. Two sewn ridges and a
// rolled perimeter keep the silhouette distinct when reduced to tray size.
struct Pouch{float x,y,z,round;Ink face,sides;Vertex vertices[78];};
// The preview and desktop each own a Cub. Keep the cache in its lifetime,
// avoiding a second thread-local destructor on preview shutdown.
std::vector<Pouch> patterns;
void pocket(Frame f,float x,float y,float z,Ink face,Ink sides,float round=.23f){
    // Dimensions and fabric colours can differ even within the same outfit.
    auto draw=[&](const Pouch& cut){
        auto v=cut.vertices;
        loft<12>(5,[&](float,int){auto q=*v++;return Vertex{f.at(q.r),q.c};});
    };
    for(const auto& p:patterns)if(p.x==x && p.y==y && p.z==z && p.round==round && p.face==face && p.sides==sides)
        return draw(p);
    if(patterns.empty())patterns.reserve(96);
    if(patterns.size()==96)patterns.clear();
    patterns.push_back({x,y,z,round,face,sides,{}});
    auto& cut=patterns.back();
    float b=std::min(x,y)*round;
    for(int row=0;row<=5;++row)for(int i=0;i<=12;++i){
        int quadrant=(i%12)/3;
        float a=quadrant*pi*.5f+(i%3)*pi*.25f;
        float sn=sinWave(a),cs=cosWave(a);
        float u=(quadrant==0||quadrant==3?1:-1)*(x-b)+cs*b;
        float v=(i%12<6?1:-1)*(y-b)+sn*b;
        constexpr float radius[]={0,.88f,1,1,.915f,0},depth[]={-1,-1,-.63f,.58f,.96f,1.08f};
        Ink c=row<4?sides:face;
        float light=(row==5?.06f:.21f*sn-.099f*cs)+(row==4?.12f:row<3?-.21f:0.f);
        cut.vertices[row*13+i]={{u*radius[row],v*radius[row],z*depth[row]},clothLight(c,light)};
    }
    draw(cut);
}
// Soft gusseted canvas: rounded bottom slung under two loops, ripples at
// both sides and tension under the buckle. Only the rigid pose changes at
// runtime. The shaped flap, welting, folds and stitches are baked in local 3D.
struct FieldBag:Form {
    explicit FieldBag(bool stone, bool pearl=false){
        Ink cloth=stone?0x969a9d:0xc3b88b,edge=stone?0x424045:0x645536;
        if(pearl){cloth=0xbdbab9;edge=0x474347;}
        auto curve=[&](float u,float t,float rise){
            float v=2*u-1,k=v*v,corner=k*k;
            float y=.178f-.245f*t+.043f*corner*t*t+.014f*v*(.5f-t);
            float x=.205f*v*(.913f+.086f*sinWave(t*pi)-.026f*t);
            float pleat=.009f*sinWave(12*v-3*t)*corner-.019f*std::exp(-21.f*k)*t*t;
            return V{x,y,.081f+.040f*(1-k)+.015f*sinWave(t*pi)+pleat+rise};
        };
        loft<32>(14,[&](float u,int j){
            float a=u*pi*2,s=sinWave(a),c=cosWave(a);
            float x=std::copysign(std::sqrt(std::abs(s)),s);
            float z=std::copysign(std::sqrt(std::abs(c)),c);
            constexpr float h[]={.164f,.175f,.163f,.142f,.119f,.073f,.011f,-.043f,-.074f,-.10f,-.14f,-.163f,-.183f,-.191f,-.193f};
            constexpr float r[]={0,.76f,.94f,.964f,.98f,.994f,1.f,.99f,1.f,1.03f,1.086f,1.046f,.96f,.82f,0};
            float y=h[j],fold=cosWave(a*9-y*25)*.007f+sinWave(a*12+y*33)*.004f;
            float crease=sat(1-std::abs(y+.108f-x*x*.045f)*33.f)*.016f;
            float w=r[j]*(.202f+fold-.007f*std::abs(x*c));
            float depth=r[j]*(.090f+fold-crease+.014f*sat(-y*8));
            float light=.46f*y-.1f*x+.11f*z+fold*16-crease*19-.24f*sat(1-std::abs(y+.051f)*23);
            V q{x*w,y+.021f*x*x+.007f*z,.002f+depth*z};
            return Vertex{q,clothLight(cloth,light-.11f)};
        });
        // Flap lip and shadow. Side seam rolls inwards under the lining.
        loft<22>(10,[&](float u,int j){
            float v=2*u-1,t=std::min(j/8.f,1.f);
            V q=curve(u,t,j>8?-.017f*(j-8):0.f);
            if(j>8)q.y-=.007f*(j-8);
            float relief=.17f+.072f*sinWave(11*v-3*t)-.23f*v*v-.22f*t*t-.105f*v;
            if(j==0)q.z-=.028f;
            if(j==10)q.z-=.028f;
            return Vertex{q,j>8?edge:clothLight(cloth,relief)};
        });
        loft<24>(3,[&](float u,int j){
            constexpr float t[]={.954f,.973f,1.f,1.022f};
            return Vertex{curve(u,t[j],.005f),j==1?clothLight(cloth,.36f):j==2?cloth:edge};
        });
        for(int j=0;j<19;j++){
            float start=(j+.22f)/19;
            loft<1>(1,[&](float t,int k){
                return Vertex{curve(start+.031f*t,.904f+.011f*k,.0045f),stone?0xe1d5bfu:0xf5e1a6u};
            });
        }
        for(float s:{-1.f,1.f}){
            loft<10>(3,[&](float t,int j){
                auto q=curve(s<0?0:1,t,.004f);
                q.x+=s*.005f*(j-1);
                q.z-=.009f*std::abs(j-1);
                return Vertex{q,j==0?edge:j==1?clothLight(cloth,.28f):clothLight(cloth,-.36f)};
            });
        }
    }
};
void satchel(const Frame& f,bool gray){
    static const FieldBag slate(true),sand(false);
    (gray?slate:sand).drawGrid(*this,f);
    auto fasten=[&](float u){
        Frame b=f.shift({u,-.052f,.123f-.63f*u*u}).yaw(1.89f*u);
        pocket(b,.032f,.078f,.01f,0x6c674d,0x3a392b,.17f);
        // A metal frame with the olive tab threaded through it.
        for(float s:{-1.f,1.f}){
            line(b,{s*.038f,-.014f,.016f},{s*.038f,.034f,.016f},.006f,seal);
            line(b,{-.038f,s*.023f+.011f,.015f},{.038f,s*.023f+.011f,.015f},.007f,seal);
        }
        line(b,{-.032f,.028f,.02f},{.032f,.028f,.02f},.0036f,0xe2d5ac,true);
        line(b,{-.035f,-.009f,.02f},{.035f,-.009f,.02f},.004f,0xb1ab94,true);
        oval(b,{0,-.045f,.014f},{.009f,.009f,.005f},seal);
    };
    if(gray){
        fasten(.018f);
        Frame loop=f.shift({-.068f,.17f,.017f}).roll(.14f);
        pocket(loop,.045f,.078f,.018f,web,nylon);
        pocket(loop.shift({0,.013f,.018f}),.052f,.021f,.009f,hardware,seal);
        pocket(loop.shift({0,.01f,.027f}),.04f,.01f,.005f,web,seal);
        for(float s:{-1.f,1.f})
            line(f,{s*.17f,-.12f,.075f},{s*.128f,-.156f,.095f},.006f,0x535251);
    }else for(float s:{-1.f,1.f})fasten(.103f*s);
}
void fieldPart(const char* name){
#ifdef FOX_MESH
    if(obj)std::fprintf(obj,"g %s\n",name);
#else
    (void)name;
#endif
}
void fieldClip(Frame f){
    fieldPart("Field_EarClip");
    Frame clip=f.shift({-.056f,.328f,.161f}).roll(-.84f);
    pocket(clip,.091f,.034f,.029f,0x27282b,0x141419);
    for(float x:{-.03f,.02f})line(clip,{x,-.013f,.034f},{x+.013f,.016f,.034f},.006f,0x77bbcc,true);
    fieldPart("Fox_Head");
}
// Tiny pattern islands with irregular edges. The same parametric surface
// supplies the woven base and each stain so it bends with the garment.
template<class Eval>static auto printCut(int cols,int rows,int seed,Eval at){
    std::vector<decltype(at(0.f,0.f,0.f,Ink{}))> marks;
    marks.reserve(16*cols*rows);
    constexpr Ink colors[]={bark,0xb4bf6e,0xf7e4bb,0x91a160,0x6f6348,0xcbb27e};
    for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
        int id=seed+(i+cols*j)*27;
        float u=(i+.26f+.5f*random01(id))/cols,v=(j+.32f+.36f*random01(id+1))/rows;
        float sx=(.38f+.39f*random01(id+2))/cols,sy=(.16f+.21f*random01(id+3))/rows;
        float shear=(random01(id+4)-.5f)*.96f/rows;
        Ink col=colors[int(random01(id+5)*5.999f)];
        auto pt=[&](float x,float y){
            return at(u+sx*x,std::clamp(v+sy*y+shear*x,.036f,.964f),.005f+(id%4)*.0011f,col);
        };
        // Staggered contour samples keep the mottles flush on curved fabric.
        float phase=6.f*random01(id+24);
        auto edgeAt=[&](int k){
            int i=k%14;
            float a=i*pi/7,r=.84f+.17f*sinWave(3*a+phase)+.14f*sinWave(5*a-2*phase)+.27f*(random01(id+6+i)-.5f);
            return pt(cosWave(a)*r,(sinWave(a)*r+.24f*sinWave(2.6f*cosWave(a)+phase)));
        };
        marks.push_back(pt(0,0));
        for(int k=0;k<=14;k++)marks.push_back(edgeAt(k));
    }
    return marks;
}
template<int Cols,int Rows,int Seed,int LeftSeed=Seed,class Make,class Fit>
void mottles(bool left,Make make,Fit fit){
    const auto& marks=cutTable(left,[&]{return printCut(Cols,Rows,left?LeftSeed:Seed,make);});
    auto p=marks.data();
    for(int i=0;i<Cols*Rows;i++){
        Vertex middle=fit(*p++,0),prev=fit(*p++,0);
        for(int k=1;k<=14;k++){
            Vertex edge=fit(*p++,0);
            tri(middle,prev,edge);prev=edge;
        }
    }
}
static Ink weave(float t,float h,float salt){
    float a=sinWave(6*t+salt+sinWave(9*h))+cosWave(11*t-9*h+salt)+.52f*sinWave(17*t+16*h);
    return a>.93f?reed:a<-.93f?0xa59b6c:a<-.12f?khaki:canvas;
}
void medic(Frame f){
    pocket(f,.084f,.077f,.012f,0xfffbee,0x484736,.15f);
    // Scalloped medical patch with a white cross in negative space.
    for(int j=0;j<4;j++){
        Frame arm=f.roll(j*pi*.5f);
        oval(arm,{.026f,.026f,.017f},{.024f,.024f,.005f},medRed,true);
        line(arm,{-.026f,.033f,.019f},{.026f,.033f,.019f},.0115f,medRed,true);
        line(arm,{0,.006f,.029f},{0,.025f,.029f},.0085f,0xfffbef,true);
    }
    oval(f,{0,0,.028f},{.014f,.014f,.006f},0xfffbef,true);

    for(int j=-1;j<=1;++j)line(f,{j*.036f-.008f,-.060f,.017f},{j*.036f+.008f,-.060f,.017f},.005f,medRed,true);
}
#include "footwear.hpp"

template<class Bend>
void fieldLimb(float sign,Bend section,Frame foot,bool front,float width,float load,float reach,float press,float settle){
    fieldPart(front?(sign>0?"Field_LeftSleeve":"Field_RightSleeve"):(sign>0?"Field_LeftLeg":"Field_RightLeg"));
    if(front){
        // The sleeve's colour and shape follow a local bent centreline.
        struct Row{float t,r;};
        static constexpr Row cut[]={{-.30f,0},{-.24f,.109f},{-.12f,.167f},{.01f,.181f},{.13f,.186f},
            {.245f,.181f},{.37f,.167f},{.50f,.18f},{.588f,.174f},{.652f,.183f},{.738f,.161f},
            {.754f,.156f},{.77f,.15f},{.786f,.159f},{.92f,.146f},{.938f,.122f},{.919f,.101f}};
        Frame axes[17];
        for(int j=0;j<=16;j++)axes[j]=joinField(base,section(cut[j].t*(1-.054f*reach)));
        auto local=[sign](int j,float a,float bias){
            float r=cut[j].r+bias+(.006f+.004f*sinWave(j*1.4f))*sinWave(7*a+j*.45f);
            return V{sign*r*cosWave(a),0,.96f*r*sinWave(a)};
        };
        auto sample=[&](int j,float a,float b){return axes[j].at(local(j,a,b));};
        auto light=[sign](float a,float v){return .29f*sinWave(a)-.16f*sign*cosWave(a)+.12f*sinWave(7*a+v*6);};
        tailored<24,16>(sign>0,[=](float t,int j){
            float a=2*pi*t;
            Ink c=j==12?bark:j==16?nylon:weave(a,j*.09f,sign*1.31f);
            return Vertex{local(j,a,0),shade(c,light(a,j*.09f)-.12f*(j==10))};
        },[&](Vertex q,int j){return Vertex{axes[j].at(q.r),q.c};});
        struct Stitch {V a,b;float f;int j;Ink c;};
        mottles<7,4,87,488>(sign>0,[=](float u,float v,float b,Ink c){
            float a=2*pi*u,t=2+v*12;int j=int(t);float f=t-j;
            return Stitch{local(j,a,b),local(j+1,a,b),f,j,shade(c,light(a,v))};
        },[&](const Stitch& q,int){
            return Vertex{axes[q.j].at(q.a)*(1-q.f)+axes[q.j+1].at(q.b)*q.f,q.c};
        });
        Frame badge=axes[5].yaw(sign*1.26f).shift({0,.001f,.178f});
        pocket(badge.shift({0,.084f,.003f}),.115f,.023f,.012f,seal,nylon,.1f);
        line(badge,{-.102f,.112f,.012f},{.102f,.112f,.012f},.005f,tape,true);
        for(int j=0;j<5;j++)
            line(badge,{.007f+j*.019f,.084f,.017f},{.013f+j*.019f,.084f,.017f},.0027f,0xa0997a,true);
        for(float s:{-1.f,1.f})line(badge,{-.072f,.084f+s*.019f,.018f},{-.037f,.084f-s*.019f,.018f},.005f,tape,true);
        if(sign>0)medic(badge.shift({0,-.037f,.008f}));
        else pocket(badge.shift({0,-.036f,.004f}),.076f,.045f,.009f,0xfaf6df,bark);
        // The blue glove cuff is crimped inside the coat hem.
        for(int seam:{11,14}){
            loft<24>(2,[&](float u,int j){
                V q=sample(seam,u*2*pi,.006f);
                return Vertex{q+axes[seam].y*(.006f*(j-1)),j==1?0xd6c18cu:0x5d553cu};
            });
        }
        Frame cuff=axes[13].yaw(sign*1.31f).shift({0,-.036f,.141f});
        pocket(cuff,.066f,.025f,.009f,bark,khaki,.1f);
        oval(cuff,{.037f,0,.012f},{.012f,.012f,.007f},hardware);
    }else{
        loft<18>(9,[&](float t,int j){
            constexpr float heights[]={-.21f,-.08f,.04f,.26f,.45f};
            constexpr float radii[]={.03f,.124f,.156f,.151f,.139f};
            float a=t*2*pi,r=j<5?radii[j]:0;
            Ink col=j>=6?seal:0x544840;
            float x=cosWave(a),z=sinWave(a);
            V leg=j<5?section(heights[j]).at({r*x,0,r*z}):foot.at({.088f*x,.242f,.073f*z-.05f});
            return Vertex{base.at(bootCuff(leg,foot,x,z,j-6)),
                          shade(col,.4f*z-.26f*x+.12f*sinWave(6*a))};
        });
    }
    fieldPart(front?(sign>0?"Field_LeftGlove":"Field_RightGlove"):(sign>0?"Field_LeftBoot":"Field_RightBoot"));
    Frame boot=joinField(base,foot);
    if(!front){
        drawShoe(boot,sign,width,load,false);
        return;
    }
    // The three small knuckle ridges use the anatomical paw compression.
    loft<28>(10,[&](float t,int j){
        constexpr float ys[]={.194f,.152f,.118f,.084f,.049f,.018f,-.018f,-.045f,-.056f,-.074f,-.076f};
        constexpr float xs[]={.075f,.104f,.109f,.113f,.124f,.13f,.13f,.123f,.123f,.11f,0};
        constexpr float zs[]={.075f,.091f,.104f,.114f,.13f,.14f,.147f,.136f,.137f,.12f,0};
        float a=t*pi*2,s=sinWave(a),c=cosWave(a),d=xs[j];
        float knuckle=j>=4&&j<9?sat(c)*cosWave(10*a):0.f;
        V q{d*width*s,ys[j]*(1+.11f*(1-load)-.08f*press)+.004f*knuckle,
            zs[j]*c-.043f+.063f*sat((j-2)*.22f)+.007f*knuckle};
        // Fold the hidden gauntlet inside the sleeve as the wrist rests.
        // The visible knuckles and the ground contact are left intact.
        if(j<4){
            constexpr float inside[]={.075f,.047f,.027f,.009f};
            q.y-=settle*inside[j];
        }
        Ink col=j<3?0x4381a0:j>=9?0x35627a:0x68a8c1;
        return Vertex{boot.at(q),shade(col,-.22f*s+.28f*c+.24f*knuckle-.20f*sat((6-j)*.33f))};
    });
    if(front){
        for(int i=-1;i<=1;i++)oval(boot,{i*.074f*width,-.029f,.119f-.018f*std::abs(i)},{.046f,.045f,.046f},0x73b0c5,false,0x4689a4);
        for(float x:{-.046f,.046f})line(boot,{x,.02f,.143f},{x*.96f,-.035f,.151f},.005f,0x437b95);
        loft<24>(3,[&](float u,int j){
            float a=u*2*pi,r=j==0?.105f:j==3?.106f:.116f;
            return Vertex{boot.at({r*cosWave(a),.135f-.009f*j-.034f*std::max(settle*lapelLift,ankleFold),-.04f+r*sinWave(a)}),
                j==1?0x8fcad9u:0x395a68u};
        });
    }
}

// Same curved shoulder line for the fitted plate carrier and raised webbing.
static V flak(float a,float z,float d=0){
    float r=.411f-.037f*z*z+.012f*cosWave(z*6)+d;
    return {r*sinWave(a),.016f+r*.965f*cosWave(a),z};
}
// The bottom of each raised pouch sits on two folded webbing keepers.
// End their hidden tabs inside the harness so no daylight shows below the pack.
void kitMount(const Frame& kit){
    for(float sign:{-1.f,1.f}){
        loft<4>(1,[&](float u,int j){
            constexpr float x[]={-.032f,.032f,.032f,-.032f,-.032f};
            constexpr float y[]={-.047f,-.047f,.047f,.047f,-.047f};
            int i=int(4*u+.5f);
            return Vertex{kit.at({.111f*sign+x[i],-.055f+y[i],j?-.058f:-.215f}),j?web:seal};
        });
    }
}
void equipment(const Pose& p,Frame body){
    fieldPart("Field_Vest");
    struct Webbing:Form{
        Webbing(){
            // Five rows of stitched ladder webbing over the olive vest.
            // Broad recessed fabric panels with stitched channels.
            loft<44>(13,[&](float u,int j){
                float a=(u-.5f)*4.51f;
                float cut=sat((std::abs(a)-1.08f)*1.25f);
                float t=j/13.f,z=-.336f+.631f*t+.119f*cut*(1-2*t);
                float rib=sinWave(33*a+z*3);
                float shadow=sat(1-std::abs(z+.06f+.229f*a)*9);
                float d=.004f+.003f*rib;
                Ink c=clothLight(0x454632,.12f*cosWave(a)-.106f*sinWave(a)-.47f*shadow+.057f*rib-.11f*cut);
                return Vertex{flak(a,z,d),j==0||j==13?seal:c};
            });
            for(int k=0;k<5;k++){
                loft<64>(4,[&](float u,int j){
                    float a=(u-.5f)*3.33f,z=-.271f+.113f*k+(j-2)*.014f;
                    int v=int(u*64+.5f)%8;
                    float crease=cosWave(pi*.25f*v);
                    float sag=.006f*sinWave(6*a+k)*(.62f-.38f*crease);
                    float d=(j==0||j==4?.009f:.021f)-.006f*crease;
                    z+=sag;
                    float shadow=sat(1-std::abs(z+.06f+.229f*a)*13);
                    float light=.075f*cosWave(a)-.108f*sinWave(a)-.115f*crease-.31f*shadow;
                    Ink c=j==0?0x22231b:j==4?0x908b62:j==3?0x777854:0x636242;
                    return Vertex{flak(a,z,d),clothLight(c,light)};
                });
                // The periodic stitches sit on pressed-down webbing, not over air.
                for(int stitch=1;stitch<8;stitch++){
                    float a=(stitch-4)*3.33f/8.f,z=-.271f+.113f*k;
                    for(float s:{-1.f,1.f}){
                        float x=a+s*.012f;
                        loft<1>(2,[&](float u,int j){
                            V v=flak(x+.009f*u,z+.021f*(j-1),.018f);
                            return Vertex{v,j==1?0xb1a277u:0x878159u};
                        });
                    }
                }
            }
        }
    };
    static const Webbing webbing;
    webbing.drawGrid(*this,body);
    for(float s:{-1.f,1.f}){
        for(int k=0;k<2;k++){
            float a=s*(.89f+.47f*k);
            loft<5>(9,[&](float u,int j){
                float x=a+(u-.5f)*.207f,z=-.285f+j*.068f;
                return Vertex{body.at(flak(x,z,.023f)),u<.1f||u>.9f?seal:0x555438u};
            });
        }
        Frame pin=body.roll(s*.885f).shift({0,.455f,.184f}).pitch(pi*.5f);
        oval(pin,{},{.037f,.039f,.012f},seal);oval(pin,{0,0,.011f},{.026f,.026f,.008f},hardware);
        oval(pin,{0,0,.019f},{.014f,.014f,.004f},nylon);
    }
    // The two webbing keepers are sewn onto the shoulder mounts.
    for(float s:{-1.f,1.f}){
        Frame stop=body.roll(1.21f*s).shift({0,.450f,.119f}).pitch(1.57f);
        pocket(stop,.048f,.075f,.009f,0x6a6945,0x29291e);
        for(float d:{-1.f,1.f}){
            line(stop,{d*.042f,-.043f,.016f},{d*.042f,.039f,.016f},.006f,seal);
            line(stop,{-.043f,d*.043f,.016f},{.043f,d*.043f,.016f},.007f,hardware);
        }
        line(stop,{-.043f,.004f,.017f},{.043f,.004f,.017f},.007f,nylon);
    }
    // Lower panel runs beneath the harness, above the leg cutouts.
    for(float s:{-1.f,1.f}){
        loft<18>(4,[&](float u,int j){
            float z=u*.51f-.29f,a=s*(1.85f+.05f*j);
            return Vertex{body.at(flak(a,z,.009f)),j==0||j==4?0x313226u:0x676448u};
        });
    }
    fieldPart("Field_Sling");
    struct Sling:Form{
        Sling(){
            // Cross-body sling goes from the right shoulder to the left hip.
            loft<12>(40,[&](float u,int j){
                float t=j/40.f,a=-1.38f+2.92f*t+(u-.5f)*.096f;
                float z=.307f-.678f*t+.109f*(u-.5f);
                Ink c=u<.04f||u>.96f?seal:u<.11f||u>.89f?0xa19c75u:u<.2f||u>.8f?0x5e5f40u:0x777452u;
                return Vertex{flak(a,z,.03f+.016f*sinWave(pi*u)),clothLight(c,.14f*cosWave(a)-.16f*sinWave(a)+.028f*cosWave(69*t))};
            });
            for(int k=0;k<28;++k)for(float edge:{-1.f,1.f}){
                loft<1>(1,[&](float s,int i){
                    float u=edge*(.365f+.029f*i)+.5f,t=(k+.59f*s)/28.f;
                    float a=-1.38f+2.92f*t+(u-.5f)*.096f,z=.307f-.678f*t+.109f*(u-.5f);
                    return Vertex{flak(a,z,.044f),0xccc197};
                });
            }
        }
    };
    static const Sling sling;
    sling.drawGrid(*this,body);
    Frame buckle=body.roll(.288f).shift({0,.481f,-.077f}).pitch(pi*.5f).roll(-.48f);
    pocket(buckle,.054f,.074f,.01f,0xb6ad8c,seal,.24f);
    pocket(buckle.shift({0,0,.012f}),.034f,.057f,.005f,web,seal,.12f);
    line(buckle,{-.045f,.002f,.018f},{.045f,.002f,.018f},.007f,seal);
    pocket(buckle.shift({0,0,-.028f}),.047f,.067f,.020f,web,nylon);
    fieldPart("Field_Kit");
    // Low rectangular rear pouch, sitting clear of the tail hinge.
    Frame kit=body.roll(.43f).shift({0,.516f,-.325f}).pitch(1.89f);
    kit.x=kit.x*.897f;kit.y=kit.y*.545f;kit.z=kit.z*.713f;
    kitMount(kit);
    satchel(kit,false);
    fieldPart("Field_Satchel");
    // Soft slate satchel and flap on the same side as the medical patch.
    Frame bag=body.shift({.534f,-.011f+.07f*sat(p.lie+.5f*p.sit),-.251f+.061f*float(p.holding)}).yaw(1.51f).roll(-.225f+.115f*p.hat).pitch(.125f+.08f*p.cape);
    satchel(bag,true);
    fieldPart("Field_Radio");
    // Radio, PTT, helical cable. All carried above the active elbow.
    Frame radio=body.shift({-.505f,.026f-.08f*float(p.stretch),-.108f-.096f*float(p.stretch)}).yaw(-1.46f).roll(-.15f).pitch(.175f);
    pocket(radio.shift({0,.008f,-.066f}),.086f,.129f,.037f,seal,nylon);
    portableRadio(radio);
}
void portableRadio(Frame radio,bool rescueMount=false){
    pocket(radio,.093f,.141f,.051f,0x252725,0x121419,.21f);
    line(radio,{-.063f,.12f,.015f},{-.128f,.286f,.014f},.011f,seal);
    for(float x:{.006f,.049f})pocket(radio.shift({x,.155f,.013f}),.015f,.024f,.023f,0x333433,seal);
    pocket(radio.shift({0,.068f,.056f}),.064f,.031f,.009f,0x8ab0ae,0x434a46);
    for(int j=0;j<5;j++)line(radio,{-.063f,.008f-.019f*j,.056f},{.055f,.008f-.019f*j,.056f},.005f,0x525352);
    for(int j=0;j<4;j++)line(radio,{-.051f+j*.014f,.055f,.066f},{-.051f+j*.014f,.06f+.006f*j,.066f},.003f,seal,true);
    line(radio,{.013f,.064f,.066f},{.044f,.064f,.066f},.004f,0xe6ecdc,true);
    line(radio,{-.064f,-.103f,.057f},{-.014f,-.103f,.057f},.005f,0x9b9d8a,true);
    oval(radio,{.054f,-.106f,.053f},{.01f,.01f,.007f},0xf4b858,true);
    Frame mic=radio.shift({.171f,.147f,rescueMount?.062f:.056f}).roll(.38f);
    pocket(mic,.054f,.067f,.041f,0x272724,0x141518,.65f);
    for(int i=-1;i<=1;i++)line(mic,{-.029f,.019f*i,.044f},{.033f,.019f*i,.044f},.005f,0x67685b);
    loft<5>(45,[&](float t,int j){
        float u=j/45.f,h=pi*u*17,a=2*pi*t;
        return Vertex{radio.at({.079f+.099f*u+.022f*sinWave(h)+.009f*cosWave(a),
            .101f+.05f*u-.235f*sinWave(pi*u)+.008f*sinWave(a),.067f+.013f*cosWave(h)+.009f*sinWave(a)+(rescueMount?.032f:.022f)*u*u}),shade(0x161718,.22f*cosWave(h))};
    });
}
// Continue the hitch across the underside of a folded jacket. A cutoff
// near y = -.8 previously left a pointed last row below either boot.
static float gatheredHem(float y,float crown,float fold){
    return fold*(1-crown)*(1-.195f*sat(-y*1.32f));
}
// Tail width is independent of body width. A thin torso with a large brush
// needs extra room before the hindquarters settle. Taper it out on normal rigs.
float hemFold(const Pose& p)const{
    float brush=sat((look.ratio(FoxStyle::Tail)-look.ratio(FoxStyle::Width)-.04f)*4.f);
    return sat(2.9f*float(p.sit+p.lie)+brush*(.425f+.19f*float(p.stretch))
               +.31f*hipClearance(p));
}
float hipClearance(const Pose& p)const{
    // Follow the gait envelope, not individual foot strikes. Cyclic offsets
    // here made the lining pump visibly when turning on a short stride.
    float narrow=sat((1.f-look.ratio(FoxStyle::Width))*8.f);
    return easeCut(sat(.52f*p.run*p.walk+.32f*p.brake+.33f*p.rock+.41f*p.pounce
                      +.19f*p.stretch+.22f*narrow*(p.run+p.stretch)));
}
void fieldCoat(const Pose& p,Frame body){
    fieldPart("Field_Parka");
    // Closed underlayer and front darts. Exposed camouflage is concentrated
    // on the sleeves, folded collar and split skirt like the reference.
    struct Shell:Form{
        Shell(){
            struct Row{float z,r;};
            constexpr Row row[]={{-.681f,.048f},{-.582f,.266f},{-.43f,.356f},{-.294f,.396f},
                {0,.4f},{.232f,.388f},{.332f,.368f},{.436f,.341f},{.546f,.318f},
                {.62f,.295f},{.679f,.24f},{.723f,.181f},{.74f,.068f},{.741f,0}};
            loft<36>(13,[&](float t,int j){
                float a=2*pi*t,r=row[j].r;
                return Vertex{{r*sinWave(a),.012f+.97f*r*cosWave(a),row[j].z},shade(j>6?nylon:weave(a,j*.11f,.48f),.42f*cosWave(a)-.15f*sinWave(a))};
            });
        }
    };
    static const Shell shell;ventLining<36>(shell,body,p);
    float air=sat(.77f*p.cape+.23f*p.walk+.23f*p.hat);
    float foldUp=hemFold(p);
    // Long back-cut jacket. The centre notch is real negative space.
    struct Panel{float x,y,v,flutter,radius,crown,flare,tuck;Ink c;};
    auto skirt=[](float a,float v,float extra,Ink c){
        float x=sinWave(a),y=cosWave(a);
        float flutter=sinWave(a*9+v*1.33f)+.52f*cosWave(a*14-1.4f*v);
        return Panel{x,y,v,flutter,.402f+extra+v*(.021f+.011f*flutter),sat((y-.129f)*2.03f),
            .124f*sat((-y-.41f)*4.1f),.049f*sat(1.63f-std::abs(y)*2.23f),
            shade(c,.30f*y-.22f*x+.12f*flutter-.17f*(v<.11f))};
    };
    auto drape=[&](const Panel& panel,int){
        auto [x,y,v,flutter,radius,crown,flare,tuck,c]=panel;
        float lift=v*v*(air*.065f+.024f*flutter);
        float r=radius+lift*.31f;
        // Cut a wide rounded channel for the tail. The side panel folds on
        // the moving hip as the fox settles instead of driving through the boot.
        float gap=.343f*crown+.106f*sat(-y)+.349f*gatheredHem(y,crown,foldUp);
        float z=-.253f-(.49f-gap)*v+lift*.37f+.057f*sat(-y)*p.sit;
        float h=.007f+y*r+lift+.06f*v*sat(.3f-y)*float(p.lie+p.sit);
        h+=.053f*foldUp*v*sat((-y-.38f)*2.6f);
        h-=crown*(lift+.063f*v);
        return Vertex{body.at({x*(r+flare-tuck),h,z}),c};
    };
    tailored<52,13>(false,[skirt](float t,int j){
        float a=(t-.5f)*4.94f,v=std::min(j*.09f,1.f);
        if(j==12)v=1;
        return skirt(a,v,j==13?-.021f:0.f,j>=12?nylon:j==11?khaki:weave(a,v,1.04f));
    },drape);
    mottles<14,5,3783>(false,[skirt](float u,float v,float b,Ink c){return skirt((std::clamp(u,.002f,.998f)-.5f)*4.94f,v,b,c);},drape);
    // Woven edging follows the moving hem and its tail notch.
    tailored<64,3>(false,[skirt](float u,int j){
        constexpr Ink fringe[]={0x716244,0xdcc68e,0x928352,0x413b27};
        return skirt((u-.5f)*4.94f,.951f+.016f*j,.007f,fringe[j]);
    },drape);
    equipment(p,body);
    fieldPart("Field_Collar");
    // Folded collar is a padded open horseshoe. Its front panels cross in
    // two different planes, leaving a band of the dark vest visible.
    struct Collar{V r;float flex;Ink c;};
    auto lapel=[](float a,float t,float d,Ink c){
        float x=sinWave(a),y=cosWave(a);
        float k=sat((std::abs(a)-1.25f)*.73f),overlap=.058f*sat(a);
        float r=.41f+.077f*sinWave(t*pi)+.025f*cosWave(t*pi)-.14f*k+d+.009f*sinWave(a*9-2*t);
        float z=.19f+.252f*t+(.343f+overlap)*k+.037f*std::abs(x);
        return Collar{{x*r,.057f+y*r*.898f,z},1-t,
            shade(c,.31f*y-.18f*x+.118f*sinWave(a*7)-.18f*(t<.15f))};
    };
    auto bend=[&](Collar q,int){q.r.y+=.02f*air*q.flex;return Vertex{body.at(shoulderFold(q.r,float(p.rollFold))),q.c};};
    tailored<52,9>(false,[lapel](float t,int j){
        float a=(t-.5f)*6.14f,v=j/9.f;
        return lapel(a,v,0,j==0?seal:j==9?nylon:weave(a,v,.23f));
    },bend);
    mottles<14,3,84>(false,[lapel](float u,float v,float b,Ink c){return lapel((std::clamp(u,.002f,.998f)-.5f)*6.14f,v,b,c);},bend);
    tailored<60,3>(false,[lapel](float u,int j){
        constexpr Ink piping[]={0x2f3021,0x6e6745,0xe6d097,0x675e37};
        return lapel((u-.5f)*6.14f,.025f+.017f*j,.008f,piping[j]);
    },bend);
    // The broad lapels cross at the chest, not at the throat. All insignia
    // use the same curved chart, so they stay sewn down at the shoulder.
    auto localFold=[](float s,float t,float w,float h){
        float a=t*1.75f;
        float r=.407f+.011f*cosWave(w*3.f)+h;
        float x=s*(r*cosWave(a)-.067f*w*sinWave(a));
        float y=.175f-.328f*t-.011f*s+.113f*w+.014f*sinWave(4*t);
        float z=.432f+(.335f+.030f*s+h)*sinWave(a)+.044f*w*cosWave(a)+.013f*cosWave(w*3.14f)-.025f*sat((t-.85f)*6.67f);
        return V{x,y,z};
    };
    auto fold=[&](float s,float t,float w,float h){return body.at(shoulderFold(localFold(s,t,w,h),float(p.rollFold)));};
    auto sew=[&](Vertex q,int){return Vertex{body.at(shoulderFold(q.r,float(p.rollFold))),q.c};};
    for(float s:{-1.f,1.f}){
        tailored<12,20>(s>0,[=](float u,int j){
            float v=j*.05f,w=u*2-1;
            Ink c=j>=19||u==0||u==1?bark:weave(1.55f*v+.52f*s,u*.66f,.33f*s);
            return Vertex{localFold(s,v,w,0),shade(c,.19f*std::abs(w)+.16f*cosWave(5*w)+.16f*v)};
        },sew);
        mottles<5,2,844,445>(s>0,[=](float u,float v,float h,Ink c){
            return Vertex{localFold(s,sat(u)*.94f,(v-.5f)*1.8f,h+.006f),c};
        },sew);
        for(float edge:{-1.f,1.f}){
            loft<18>(2,[&](float u,int j){
                V v=fold(s,u,edge,j==0?0.f:j==1?-.01f:-.051f);
                return Vertex{v+body.x*(-s*.014f*j*cosWave(1.75f*u)),j==0?khaki:j==1?bark:nylon};
            });
        }
        loft<10>(2,[&](float u,int j){return Vertex{fold(s,1,u*2-1,-.024f*j),j?nylon:bark};});
        auto stitch=[&](float t,float w){return fold(s,t,w,.024f);};
        const float t=s>0?.89f:.51f;
        loft<12>(4,[&](float u,int j){
            return Vertex{fold(s,t+.032f*(j-2),u*2-1,.018f),j==0||j==4?0x88825du:0x23251eu};
        });
        for(float k:{-.67f,.64f})for(float dir:{-1.f,1.f})
            line(Frame{},stitch(t-.036f,k-.14f*dir),stitch(t+.036f,k+.14f*dir),.0075f,tape,true);
    }
    auto badge=[&](float u,float v,float h){return fold(1,.66f+.135f*v,.685f*u,h);};
    auto triangle=[&](float width,float h,Ink color){
        tri({badge(-width,-width,h),color},{badge(width,-width,h),color},{badge(0,width,h),color});
    };
    triangle(1,.038f,tape);triangle(.9f,.042f,seal);
    for(float s:{-1.f,1.f}){
        line(Frame{},badge(.55f*s,-.46f,.049f),badge(0,.01f,.049f),.006f,white,true);
        line(Frame{},badge(.21f*s,-.46f,.049f),badge(0,.01f,.049f),.005f,white,true);
    }
    line(Frame{},badge(0,-.52f,.049f),badge(0,.368f,.049f),.006f,white,true);
    fieldPart("Field_ID");
    Frame breast=body.shift({.203f,-.172f+.12f*lapelLift,.771f-.067f*lapelLift}).yaw(.61f).pitch(-.14f).roll(-.132f);
    pocket(breast,.094f,.051f,.019f,0x7394a5,seal,.11f);
    line(breast,{-.069f,.001f,.023f},{.047f,.001f,.023f},.009f,0xd7e2db,true);
    line(breast,{.098f,.139f,.031f},{.10f,-.051f,.04f},.013f,rubber);
    oval(breast,{.092f,-.042f,.051f},{.065f,.066f,.017f},seal);
    oval(breast,{.092f,-.042f,.066f},{.052f,.052f,.016f},0xc4c2b9);
    oval(breast,{.092f,-.042f,.08f},{.032f,.032f,.008f},0x616465);
    oval(breast,{.092f,-.042f,.089f},{.020f,.021f,.007f},0xc7d1d6);
    line(breast,{-.059f,.028f,.023f},{-.031f,.028f,.023f},.005f,0x323c46,true);
    Frame clasp=body.shift({-.169f,-.164f,.723f}).yaw(-.38f).roll(.36f);
    pocket(clasp,.051f,.067f,.033f,0x272824,0x141518,.57f);
    for(int j=-2;j<=2;j++)
        line(clasp,{-.029f,.015f*j,.036f},{.029f,.015f*j,.036f},.004f,0x68695d);
    for(int j=0;j<7;j++){
        auto wire=[](float i){return V{-.166f-i*.026f,-.204f-.038f*sinWave(i*.57f),.715f-.046f*i};};
        line(body,wire(j),wire(j+1),.009f,rubber);
    }
}
