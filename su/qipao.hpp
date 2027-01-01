// Cut to the approved front / right / back turnaround. +X is the fox's
// left. Only accessory meshes are attached to the existing head transform.
static constexpr Ink garnet=0x841731,vermilion=0xc12b42,brocade=0xa51d37,
    binding=0xd68e48,threadGold=0xffdc91,lightSilk=0xffefc9,liningRed=0x65172c;
static Ink woven(float a,float t,float light){
    // Tiny tone-on-tone diamonds with a floral heart, in cloth space.
    float i=cosWave(a*17+t*24),j=cosWave(a*17-t*24);
    float petal=sat((i*j-.31f)*1.64f);
    return clothLight(blend(brocade,vermilion,.47f+.31f*cosWave(4*a+t*3)),
        light+.054f*petal+.029f*(i+j)+.038f*sinWave(10*a+5*t));
}
void blossomPin(const Pose& p){
    fieldPart("Qipao_PlumPin");
    auto mount=head.shift({.382f,.233f,.324f}).yaw(.51f).pitch(.126f);
    auto blossom=[&](Frame f,float r){
        for(int i=0;i<5;i++){
            Frame leaf=f.roll(i*1.256637f);
            oval(leaf,{0,r*.516f,0},V{.371f,.529f,.208f}*r,0xf75758,false,0x9a1428);
            line(leaf,{0,0,.18f*r},{0,r*.36f,r*.208f},.036f*r,threadGold);
        }
        oval(f,{0,0,.185f*r},V{.225f,.226f,.165f}*r,lightSilk,false,binding);
    };
    line(mount,{0,0,-.094f},{0,0,0},.019f,0x982039);
    blossom(mount.shift({.077f,-.066f,-.009f}),.067f);
    blossom(mount,.105f);
    auto jewel=mount.shift({.09f,-.104f,.02f}).pitch(-.26f)
        .roll(.18f*p.hat+.124f*p.walk*sinWave(float(p.phase)-.75f)-.39f*p.roll);
    line(jewel,{0,0,0},{0,-.056f,0},.007f,binding);
    oval(jewel,{0,-.021f,.003f},{.016f,.018f,.016f},threadGold,false,binding);
    loft<12>(7,[&](float u,int j){
        constexpr float widths[]={0,.011f,.02f,.025f,.028f,.025f,.017f,0};
        float a=u*2*pi,r=widths[j];
        return Vertex{jewel.at({r*sinWave(a),-.042f-j*.013f,r*cosWave(a)}),
            blend(0x135657,0x8ae2be,sat(.26f+.4f*cosWave(a)-.23f*sinWave(a)+.05f*j))};
    });
    oval(jewel,{-.012f,-.083f,.024f},{.005f,.01f,.003f},0xfff7d8,true);
}
template<class Bend>void silkSleeve(float s,Bend section,float reach){
    fieldPart(s>0?"Qipao_Sleeve_L":"Qipao_Sleeve_R");
    constexpr float h[]={-.249f,-.17f,-.082f,.025f,.117f,.21f,.289f,.347f,.39f,.428f,.438f,.45f,.467f,.49f,.50f,.511f};
    constexpr float w[]={0,.114f,.158f,.176f,.186f,.184f,.178f,.166f,.158f,.158f,.16f,.162f,.161f,.158f,.152f,.108f};
    Frame rings[16];for(int i=0;i<16;i++)rings[i]=joinField(base,section(h[i]));
    tailored<32,15>(s>0,[&](float u,int j){
        float a=u*2*pi,x=sinWave(a),z=cosWave(a),b=cosWave(6*a+.62f*j);
        float r=w[j]*(1+.012f*b);
        float light=.111f*z-.068f*x+.05f*b-.067f;
        Ink trim=j==12?lightSilk:j==11||j==13?threadGold:j==10?binding:liningRed;
        return Vertex{{r*x,0,r*z},j<9?woven(a*.422f,j*.056f,light):clothLight(trim,light)};
    },[&](Vertex v,int j){
        v.r.x*=1-.174f*reach*sat(-s*v.r.x*7);
        v.r=rings[j].at(v.r);return v;
    });
    if(s<0){
        Frame disc=rings[6].shift({-.134f,0,.12f}).yaw(-.858f);
        oval(disc,{0,0,0},{.058f,.058f,.011f},threadGold,false,binding);
        oval(disc,{0,0,.009f},{.051f,.051f,.01f},0x268c89,false,0x15525b);
        noelCross(disc.shift({0,0,.021f}),.036f,lightSilk);
    }
}
// The centre fastener has one pair of oval and two pairs of folded loops.
// Each of the two lower bars is a separate straight frog with a jade core.
void knot27(Frame f){
    for(float s:{-1.f,1.f})for(int pair:{-1,0,1}){
        auto wing=f.roll(s*pair*.83f);
        float length=pair?.065f:.11f;
        loft<6>(16,[&](float u,int j){
            float a=2*pi*u,t=j*pi*.125f,y=sinWave(t),x=cosWave(t),q=.5f*(1-x);
            float dx=.011f*cosWave(a);
            V v{s*(.011f+length*q-dx*x),y*(.012f+q*.023f+dx),
                .018f+.011f*sinWave(a)-.016f*q*q};
            return Vertex{wing.at(v),blend(0xaa4d14,lightSilk,.61f+.37f*sinWave(a))};
        });
    }
    oval(f,{0,0,.025f},{.037f,.035f,.024f},threadGold,false,0x985122);
    oval(f,{0,0,.045f},{.021f,.021f,.009f},lightSilk,false,binding);
}
void silkDress(Frame body,float chest,const Pose& p){
    const float tuck=sat(.89f*p.sit+.94f*p.lie+.44f*p.stretch+.31f*p.run+.33f*p.rock);
    const float vent=.055f*hipClearance(p);
    const float flutter=.019f*p.cape+.008f*p.walk*sinWave(float(p.phase));
    auto smooth=[](float k){k=sat(k);return k*k*(3-2*k);};
    fieldPart("Qipao_Silk");
    // Rounded tail opening. For each flank, one edge doubles back above
    // the thigh, then goes down vertically and continues under the belly.
    auto edge=[&](float a){
        float y=cosWave(a);
        float low=smooth((-y-.165f)*4.05f);
        float lip=smooth((.32f-y)*2.11f);
        return -.807f+.19f*smooth((y+.128f)*.955f)+.11f*tuck
               +.177f*lip+.362f*low+.095f*tuck*low+vent*lip*(1-low)
               +(.14f*float(p.holding)+.12f*smooth((float(p.lie)-.91f)*11.12f)*
                 (1-smooth(float(p.sleep)*2.2f)))*smooth((y+.29f)*2.8f);
    };
    auto fabric=[&](float a,float z,float offset){
        float x=sinWave(a),y=cosWave(a),t=sat((.45f-z)*.851f);
        float shoulder=smooth((t-.12f)*3.47f),haunch=smooth((t-.456f)*3.39f);
        float r=.375f-.043f*shoulder+.055f*haunch+offset-.018f*smooth((t-.824f)*5.45f);
        float sag=smooth((.45f-y)*1.55f);
        float turn=smooth((-z-.453f)*3.4f);
        r-=.05f*turn;
        float h=.025f+y*r*(.96f+.081f*sag)+.009f*haunch;
        h+=tuck*sat(-h*4)*.205f+haunch*flutter;
        // Return the silk around the haunch, keeping the centre clear
        // for the unmodified brush and releasing the fold during a tuck.
        float fold=smooth((-z-.582f)*4.73f)*(1-.78f*tuck);
        float curl=turn*smooth((.45f-y)*2.48f);
        float cut=smooth((.224f-y)*2.43f);
        return V{x*r*(1-.533f*fold),h-.076f*turn+curl*(.021f+.055f*cut),z};
    };
    auto seam=[&](float a,float t,float extra=0.f){
        return body.at(shoulderFold(fabric(a,.457f+(edge(a)-.457f)*t,extra),float(p.rollFold)));
    };
    constexpr float rows[]={0,.042f,.081f,.12f,.16f,.2f,.24f,.28f,.32f,.36f,.40f,.44f,.48f,.52f,.56f,.60f,.64f,.68f,.72f,.76f,.80f,.84f,.88f,.909f,.934f,.949f,.961f,.975f,.99f,1};
    // Embroidery is expressed in material coordinates, independent of
    // the moving aperture, body transform and custom dimensions.
    struct BrocadePoint {float a,t;Ink color;};
    tailored<80,29>(false,[&](float u,int j){
        float a=u*2*pi,t=rows[j],y=cosWave(a),x=sinWave(a);
        float light=.169f*y-.066f*x+.036f*sinWave(6*a+9*t)-.076f;
        Ink trim=j==27?lightSilk:j==28?threadGold:j==26?binding:liningRed;
        return BrocadePoint{a,t,j<25?woven(a,t,light):clothLight(trim,light)};
    },[&](const BrocadePoint& q,int j){
        return Vertex{seam(q.a,q.t,j>=26?.003f:0),q.color};
    });
    loft<80>(3,[&](float u,int j){
        float a=2*pi*u;
        V v=fabric(a,edge(a)+.017f*j,.003f-.033f*j);
        return Vertex{body.at(v),j?liningRed:binding};
    });
    // Piping follows the cut itself, including the near-vertical vent
    // where a flat UV border would taper away to a hairline.
    V rim[80];
    for(int i=0;i<80;++i)rim[i]=seam(i*(2*pi/80),.985f,.005f);
    // Compute the ring frames once. The final row uses the same basis
    // as row zero so the piping closes exactly, independent of traversal.
    V radial[80],tangent[80];
    for(int j=0;j<80;j++){
        float a=j*(2*pi/80);
        V axis=(rim[(j+1)%80]-rim[(j+79)%80]).unit();
        V outward=body.x*sinWave(a)+body.y*cosWave(a);
        tangent[j]=axis.cross(outward).unit();
        radial[j]=tangent[j].cross(axis);
    }
    loft<8>(80,[&](float u,int j){
        float c=cosWave(2*pi*u);
        return Vertex{rim[j%80]+radial[j%80]*(.012f*c)+tangent[j%80]*(.013f*sinWave(2*pi*u)),
            blend(0xae5625,lightSilk,.45f+.52f*c)};
    });
    oval(body,{0,.014f,.414f},{.335f,.319f,.263f},brocade,false,garnet);
    // Embroider both flanks across the two side vents. Positions are in the same
    // coordinates as the cloth and do not drift when the hip tucks up.
    fieldPart("Qipao_PlumSpray");
    for(float side:{-1.f,1.f}){
        auto stitch=[&](float x,float y,float z){
            float a=side*(1.421f-2.58f*y);
            float radius=.82f-.921f*x;
            return seam(a,radius,z);
        };
        auto stem=[&](float x,float y,float dx,float dy,float bend,float size){
            loft<4>(12,[&](float u,int j){
                float v=j/12.f,k=(u-.5f)*size*(1-.49f*v);
                return Vertex{stitch(x+v*dx-.63f*k,y+v*dy+k+bend*sinWave(pi*v),.006f+.003f*sinWave(pi*u)),u<.51f?threadGold:binding};
            });
        };
        stem(-.022f,-.116f,.434f,.268f,.009f,.019f);
        stem(.051f,-.062f,.041f,.214f,.03f,.012f);
        stem(.261f,.071f,.092f,-.036f,-.011f,.012f);
        for(int i=0;i<5;i++){
            float a=i*1.256637f+.44f,x=cosWave(a),y=sinWave(a);
            loft<10>(10,[&](float u,int j){
                float t=j/10.f,v=2*u-1;
                float len=.111f*t*(1-.061f*sat(1-std::abs(v)*2.8f));
                float width=.045f*v*std::sqrt(sat(1-(t-.615f)*(t-.615f)*6.749f))*sat(3.7f*t);
                return Vertex{stitch(.186f+x*len-y*width,.016f+y*len+x*width,.011f+.006f*(1-v*v)+.0005f*i),
                        blend(0xe84a56,0xfff4e7,.22f+.83f*t-.23f*v*v)};
            });
        }
        auto bud=[&](float x,float y,float r,Ink c){
            V v=stitch(x,y,.019f);
            Frame f=body.yaw(side*(1.40f-2.58f*y));f.o=v;
            oval(f,{0,0,0},{r,.99f*r,.007f},c,false,0xeb6b65);
        };
        bud(.186f,.016f,.021f,threadGold);
        for(int i=0;i<7;++i)bud(.186f+.029f*cosWave(i*.898f),.016f+.029f*sinWave(i*.898f),.0064f,lightSilk);
        bud(.092f,.152f,.023f,0xffcfbe);bud(.061f,.083f,.015f,0xffdcd2);
        bud(.32f,.115f,.029f,0xffcfc8);bud(.353f,.035f,.023f,0xffbda8);bud(.412f,.152f,.012f,threadGold);
    }


    fieldPart("Qipao_MandarinCollar");
    float dip=sat(.91f*p.lie+.95f*p.stretch+.42f*p.walk+.4f*p.rock);
    // Take up the bib and its stitched trim together as a paw comes free.
    float bibDrop=.411f-.111f*dip-.041f*easeCut(float(p.plantL+p.plantR)*2.f);
    Frame front=base.shift({0,chest+.048f,.458f});
    auto bib=[&](float a,float t,float pad=0.f){
        float r=.346f+.012f*sinWave(pi*t)-.115f*smooth((t-.672f)*3.1f)+pad;
        float y=.063f-t*bibDrop;
        return V{r*sinWave(a),y,r*cosWave(a)};
    };
    tailored<40,18>(false,[&](float u,int i){
        float a=(u-.5f)*4.13f,t=i/18.f;
        float r=.346f+.012f*sinWave(pi*t)-.115f*smooth((t-.672f)*3.1f);
        return Vertex{{r*sinWave(a),t,r*cosWave(a)},i==18?binding:woven(a,t,.083f*cosWave(a)-.117f*sinWave(a)-.129f*t)};
    },[&](Vertex v,int){
        v.r.y=.063f-v.r.y*bibDrop;
        return Vertex{front.at(v.r),v.c};
    });
    for(float s:{-1.f,1.f}){
        tailored<40,11>(s>0,[&](float u,int j){
            constexpr float h[]={-.067f,-.05f,-.038f,-.016f,.011f,.037f,.057f,.072f,.092f,.104f,.115f,.113f};
            constexpr float r[]={.334f,.358f,.363f,.362f,.361f,.362f,.364f,.365f,.364f,.363f,.357f,.302f};
            float lift=smooth((u-.139f)*1.6f);
            float notch=smooth((j-3)*.143f)*(1-smooth(9*u));
            float a=s*(.007f+(pi-.007f)*u+.133f*notch);
            float y=h[j]+.313f*lift-.049f*notch-.033f;
            float z=r[j]*cosWave(a)-.018f*lift;
            Ink c=j<2||j>10?liningRed:j==9?lightSilk:j==8||j==10?binding:j==7?garnet:brocade;
            return Vertex{{r[j]*sinWave(a),y,z},clothLight(c,.056f*cosWave(a)-.117f*sinWave(a)+.068f*sinWave(j*.85f))};
        },[&](Vertex v,int){
            if(!p.rollFold&&!lean)return Vertex{front.at(v.r),v.c};
            V q=v.r;
            if(p.rollFold){
                float rf=std::abs(float(p.rollFold));
                float rim=easeCut((q.y-.02f)*3.6f);
                float hug=rf*rim*(.11f+.09f*sat((look.ratio(FoxStyle::Width)-.9f)*4.5f));
                q.x*=1-hug;
                q.z*=(1-.65f*hug);
            }
            return Vertex{base.at(shoulderFold(q+V{0,chest+.048f,.458f},float(p.rollFold),chest)),v.c};
        });
    }
    fieldPart("Qipao_Piping");
    auto piping=[&](float t){
        return -.605f*smooth((t-.25f)*1.72f)+.07f*smooth((t-.731f)*4);
    };
    loft<8>(24,[&](float u,int j){
        float t=.173f+.808f*j/24.f;
        return Vertex{front.at(bib(piping(t)+.135f*(u-.5f),t,.003f+.009f*sinWave(pi*u))),
             u<.25f||u>.76f?liningRed:u<.4f||u>.6f?binding:lightSilk};
    });
    knot27(front.shift({0,-.038f+.035f*dip,.367f}));
    for(float t:{.542f,.775f}){
        float a=piping(t)+.191f;
        Frame f=front.yaw(a);f.o=front.at(bib(a,t,.014f));
        loft<12>(14,[&](float u,int j){
            constexpr float ext[]={-.122f,-.119f,-.107f,-.098f,-.091f,-.084f,-.075f,0,.075f,.084f,.091f,.098f,.107f,.119f,.122f};
            constexpr float rad[]={0,.019f,.023f,.016f,.018f,.019f,.013f,.013f,.013f,.019f,.018f,.016f,.023f,.019f,0};
            float x=ext[j],y=rad[j]*cosWave(2*pi*u),z=rad[j]*sinWave(2*pi*u)-1.21f*x*x;
            return Vertex{f.at({x,y,z}),blend(0xa8521d,lightSilk,.52f+.4f*sinWave(2*pi*u))};
        });
        oval(f,{.022f,0,.012f},{.025f,.025f,.021f},0x6fdbc0,false,0x177568);
        oval(f,{.015f,.009f,.031f},{.006f,.006f,.002f},lightSilk,true);
    }
}
