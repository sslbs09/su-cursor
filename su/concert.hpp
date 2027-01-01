// Concert wardrobe. The bell, tuning bows and valve block share a rigid
// instrument frame. Local +Z faces the viewer at the fox's left flank.
static constexpr Ink jet=0x17141e, noir=0x28232e, satin=0x39303b, damask=0x594958,
    rimGold=0xe5ac5c, lightGold=0xffe8b2, shadeGold=0x895032, pearl=0xfff4e1;
static Ink gleam(float a,float h,float ambient=0){
    // Long bright and dark reflections around a spun brass surface.
    float u=cosWave(a+.44f+.17f*h),v=sinWave(a+.1f*h);
    float l=.44f-.19f*u+.1f*h+.064f*sinWave(3*a+h);
    l+=.71f*sat(1-4.2f*std::abs(u+.32f))+.37f*sat(1-7.f*std::abs(v+.19f));
    l-=.30f*sat(1-5.3f*std::abs(u-.36f));
    l=sat(l+ambient-.075f);
    return l<.25f?blend(0x482124,0xb7662b,l*4):
           l<.60f?blend(0xb7662b,0xffc65e,(l-.25f)/.35f):
           blend(0xffc65e,0xfffbe4,(l-.60f)/.36f);
}
struct Brass:Form{
    // Revolve a radius profile around local Y. The flare returns all the
    // way down the bore, with a rolled edge instead of a disk across it.
    struct Row{float h,r,shine;};
    template<int N> void spin(Frame f,std::initializer_list<Row> rows){
        loft<N>(int(rows.size())-1,[&](float t,int j){
            auto p=rows.begin()[j];float a=t*2*pi;
            return Vertex{f.at({p.r*cosWave(a),p.h,p.r*sinWave(a)}),gleam(a,p.h*2,p.shine)};
        });
    }
    // C1 cubic centreline in the instrument plane, swept circularly. The
    // same normal is shared at the junctions, even where the bore narrows.
    struct Path{V a,b,c,d;float r0,r1;};
    void sweep(std::initializer_list<Path> path,float depth,float tone=0){
        constexpr int steps=8;
        loft<16>(steps*int(path.size()),[&](float u,int j){
            int k=std::min(j/steps,int(path.size())-1);
            float t=float(j-k*steps)/steps,s=1-t;
            auto q=path.begin()[k];
            V pos=q.a*(s*s*s)+q.b*(3*t*s*s)+q.c*(3*s*t*t)+q.d*(t*t*t);
            V tangent=((q.b-q.a)*(s*s)+(q.c-q.b)*(2*t*s)+(q.d-q.c)*(t*t)).unit();
            V normal={tangent.y,-tangent.x,0};
            float a=u*2*pi,r=q.r0+(q.r1-q.r0)*t;
            return Vertex{pos+Z*depth+(normal*cosWave(a)+Z*sinWave(a))*r,
                gleam(a,.57f*tangent.x+pos.y,.063f*normal.y+tone)};
        });
    }
    void ferrule(Frame f,float w,float h){
        spin<16>(f,{{-h,w,-.28f},{-h*.8f,w*1.2f,.14f},{-h*.4f,w*1.12f,-.15f},
            {h*.48f,w*1.12f,-.035f},{h*.78f,w*1.2f,.21f},{h,w,-.27f}});
    }
    explicit Brass(int part){
        if(!part){
            spin<48>(Frame{{.138f,0,0}},{
              {-.168f,.048f,-.12f},{-.115f,.051f,-.05f},{.025f,.054f,0},
              {.135f,.059f,.035f},{.196f,.064f,.057f},{.246f,.073f,.09f},
              {.294f,.087f,.11f},{.336f,.109f,.18f},{.367f,.138f,.25f},
              {.389f,.17f,.24f},{.406f,.21f,.12f},{.411f,.234f,-.17f},
              {.413f,.239f,-.03f},{.418f,.242f,.24f},{.425f,.24f,.38f},
              {.428f,.235f,.13f},{.427f,.229f,-.25f},{.422f,.223f,-.23f},
              {.416f,.203f,.025f},{.4f,.165f,.08f},{.379f,.134f,.02f},
              {.346f,.102f,-.11f},{.309f,.081f,-.27f},{.252f,.064f,-.41f},
              {.184f,.052f,-.66f},{.106f,.045f,-.87f},{.06f,0,-1.3f}});
            ferrule(Frame{{.138f,-.106f,0}},.052f,.012f);
            ferrule(Frame{{.138f,.185f,0}},.064f,.006f);
        }else if(part==1){
            // Main bow, upper return and inset tuning loop.
            sweep({{{.138f,-.15f,0},{.138f,-.303f,0},{.071f,-.337f,0},{-.04f,-.337f,0},.048f,.039f},
                   {{-.04f,-.337f,0},{-.181f,-.337f,0},{-.228f,-.289f,0},{-.228f,-.169f,0},.039f,.032f},
                   {{-.228f,-.169f,0},{-.228f,-.051f,0},{-.228f,.087f,0},{-.228f,.191f,0},.032f,.025f},
                   {{-.228f,.191f,0},{-.228f,.319f,0},{-.192f,.352f,0},{-.088f,.352f,0},.025f,.020f},
                   {{-.088f,.352f,0},{.029f,.352f,0},{.05f,.31f,0},{.05f,.227f,0},.020f,.018f},
                   {{.05f,.227f,0},{.05f,.116f,0},{.05f,.029f,0},{.05f,-.155f,0},.018f,.020f},
                   {{.05f,-.155f,0},{.05f,-.251f,0},{.023f,-.268f,0},{-.058f,-.268f,0},.020f,.023f},
                   {{-.058f,-.268f,0},{-.152f,-.268f,0},{-.159f,-.23f,0},{-.159f,-.129f,0},.023f,.021f},
                   {{-.159f,-.129f,0},{-.159f,-.081f,0},{-.159f,.003f,0},{-.159f,.08f,0},.021f,.019f}},0);
            ferrule(Frame{{-.228f,-.119f,0}},.032f,.013f);
            ferrule(Frame{{-.228f,.141f,0}},.026f,.01f);
            ferrule(Frame{{.05f,-.171f,0}},.021f,.01f);
            ferrule(Frame{{-.159f,-.185f,0}},.023f,.009f);
            sweep({{{-.105f,.069f,0},{-.105f,-.016f,0},{-.105f,-.086f,0},{-.105f,-.144f,0},.014f,.014f},
                   {{-.105f,-.144f,0},{-.105f,-.21f,0},{-.009f,-.211f,0},{-.009f,-.144f,0},.014f,.014f},
                   {{-.009f,-.144f,0},{-.009f,-.072f,0},{-.009f,.025f,0},{-.009f,.069f,0},.014f,.014f}},.024f,-.04f);
        }else{
            for(int k=0;k<3;k++){
                float x=-.153f+.062f*k;
                Frame tube{{x,0,.052f}};
                spin<16>(tube,{{-.047f,0,-.28f},{-.045f,.022f,-.16f},{-.032f,.022f,.15f},
                    {-.026f,.019f,-.115f},{.111f,.019f,0},{.121f,.023f,.12f},
                    {.132f,.022f,-.09f},{.134f,.014f,-.15f},{.174f,.014f,0},
                    {.181f,.018f,.17f},{.19f,.018f,0},{.195f,.009f,-.2f},
                    {.224f,.007f,.06f},{.228f,.028f,-.12f},{.237f,.028f,.27f},{.239f,0,.33f}});
            }
            sweep({{{-.195f,.071f,0},{-.195f,.118f,0},{-.188f,.13f,0},{-.152f,.13f,0},.014f,.014f},
                   {{-.152f,.13f,0},{-.104f,.13f,0},{-.082f,.13f,0},{-.032f,.13f,0},.014f,.014f},
                   {{-.032f,.13f,0},{.008f,.13f,0},{.018f,.115f,0},{.018f,.072f,0},.014f,.014f}},.077f);
            for(int k=0;k<2;k++){
                float y=.057f-.057f*k;
                sweep({{{-.044f,y+.026f,0},{-.011f,y+.026f,0},{.045f,y+.02f,0},{.045f,y,0},.011f,.011f},
                       {{.045f,y,0},{.045f,y-.025f,0},{-.014f,y-.026f,0},{-.091f,y-.026f,0},.011f,.011f}},.08f);
            }
            // Receiver and mouthpiece, directed forward over the shoulder.
            sweep({{{-.159f,.055f,0},{-.225f,.055f,0},{-.225f,.151f,0},{-.28f,.151f,0},.014f,.013f}},.042f);
            spin<20>(Frame{{-.272f,.151f,.042f}}.roll(-pi*.5f),
                {{0,.016f,-.21f},{.024f,.017f,.12f},{.039f,.024f,0},{.047f,.036f,.14f},
                {.056f,.038f,-.07f},{.062f,.033f,.33f},{.061f,.025f,-.31f},{.04f,0,-.82f}});
        }
    }
};

static Ink velvet(float v){
    return v<0?blend(noir,0x0d0c16,-v):v<.55f?blend(noir,0x554655,v*1.82f):
        blend(0x554655,0xa28a89,(v-.55f)*1.55f);
}
void concertFloret(Frame f,float r){
    // Overlapping ivory petals and a raised honey-coloured stone.
    for(int i=0;i<6;i++){
        Frame petal=f.roll(i*pi/3);
        oval(petal,{0,.49f*r,0},{r*.235f,r*.445f,r*.156f},pearl,false,0xc08b56);
    }
    oval(f,{0,0,.103f*r},{r*.399f,r*.399f,r*.248f},0x985723);
    oval(f,{0,0,.225f*r},{r*.279f,r*.279f,r*.193f},lightGold,false,0xba641d);
    oval(f,{-.08f*r,.089f*r,.388f*r},{r*.084f,r*.07f,r*.044f},0xfffcef,true);
}
template<class Bend>void concertSleeve(float s,Bend section,float reach){
    fieldPart(s>0?"Concert_LeftSleeve":"Concert_RightSleeve");
    constexpr float at[]={-.135f,-.077f,.012f,.076f,.155f,.24f,.328f,.376f,.41f,.448f,.476f,.492f,.513f,.53f,.536f};
    constexpr float width[]={.042f,.115f,.165f,.197f,.216f,.22f,.201f,.178f,.164f,.151f,.161f,.16f,.159f,.153f,.130f};
    Frame ring[15];
    for(int k=0;k<15;k++)ring[k]=joinField(base,section(at[k]*(1-.021f*reach)));
    tailored<40,14>(s>0,[&](float u,int j){
        float a=u*2*pi,b=a*8+.186f*j;
        float fold=sinWave(b)+.35f*cosWave(11*a+.4f*j);
        float gleam=.26f*cosWave(b)+.142f*sinWave(a)+.19f*sat(1-std::abs(j-4)*.52f);
        float lace=.5f*(cosWave(10*a+j*1.46f)+cosWave(10*a-j*1.46f));
        float r=width[j]+(j<10?.007f*fold:.0004f);
        Ink c=j==10?0x89716a:j==11?satin:j>=12?jet:
            velvet(.134f+gleam+.09f*fold+.245f*sat(lace*2.64f-1.28f));
        return Vertex{{s*r*cosWave(a),0,r*sinWave(a)},c};
    },[&](Vertex v,int j){return Vertex{ring[j].at(v.r),v.c};});
    fieldPart(s>0?"Concert_LeftCuff":"Concert_RightCuff");
    Frame band[7];
    for(int j=0;j<7;j++)band[j]=joinField(base,section(.683f+.029f*j));
    tailored<32,6>(false,[](float t,int j){
        float a=t*2*pi;
        constexpr float r[]={.123f,.145f,.146f,.14f,.136f,.139f,.114f};
        Ink c=j==1||j==5?0x856553:j==2?jet:velvet(-.17f+.28f*sinWave(a));
        return Vertex{{r[j]*cosWave(a),0,r[j]*sinWave(a)},c};
    },[&](Vertex v,int j){return Vertex{band[j].at(v.r),v.c};});
    Frame embroidery=band[3].yaw(s*.96f).shift({0,0,.143f});
    for(int i=0;i<6;i++){
        Frame r=embroidery.roll(i*pi/3);
        float length=(i==0||i==3)?.031f:.048f;
        flatTape(r,{0,.005f,.006f},{0,length,.002f},.004f,.001f,lightGold);
    }
    oval(embroidery,{0,0,.009f},{.011f,.011f,.006f},pearl);
}
void concertSkirt(const Pose& p,Frame body){
    fieldPart("Concert_Skirt");
    float wind=sat(.57f*p.cape+.36f*p.run+.06f*p.hat+.042f*p.breath);
    float foldUp=hemFold(p);
    // A double layer of fluted satin, parted on the spine for the tail.
    for(float side:{1.f,-1.f}){
        struct Pleat{float x,y,r,t,crown,ruffle,inset,lining;Ink color;};
        auto point=[side](float u,float t,float extra,float lining,Ink color){
            float a=.048f+.43f*t*t+u*(2.29f-.309f*t*t);
            float b=2*pi*6*u+.57f*t-.37f*side;
            float fold=sinWave(b)+.22f*sinWave(b*2);
            float r=.393f+.08f*t+.019f*t*t+(.008f+.022f*t)*fold+extra-.039f*t*sat(1-u*3);
            float y=cosWave(a);
            float crown=sat((y-.15f)*1.84f);
            float ruffle=(.015f*sinWave(b)+.007f*sinWave(2*b+1.4f))*t;
            return Pleat{side*sinWave(a),y,r,t,crown,ruffle,sat(1-u*3),lining,color};
        };
        auto drape=[&](const Pleat& pleat,int){
            auto [x,y,r,t,crown,ruffle,inset,lining,color]=pleat;
            float z=-.098f-t*(.58f-.332f*crown-.145f*sat(-y)-.323f*foldUp*(1-crown));
            z+=ruffle+.028f*wind*t+.024f*float(p.sit)*t;
            float h=.014f+y*r*.89f-.028f*t+.047f*wind*t*t-.08f*t*inset;
            h+=t*sat(-y)*(.087f+.143f*float(p.sit+p.lie));
            // When the pleats gather, the sling and the bow hold the
            // side panels close to the waist. Keep the scallop detail.
            float dart=foldUp*sat(1.27f-std::abs(y)*1.57f);
            r-=dart*(side<0?.102f:.055f)*t;
            return Vertex{body.at({x*r,h+lining,z}),color};
        };
        tailored<60,12>(side>0,[=](float u,int j){
            float t=j/12.f,b=12*pi*u+.57f*t-.37f*side;
            float shine=.39f*cosWave(b)+.164f*sinWave(b)+.214f*cosWave(2*b-.3f);
            float sweep=.265f*sat(1-std::abs(t-.53f-.065f*cosWave(11*u))*7.0f);
            return point(u,t,0,0,velvet(.033f+shine+sweep-.29f*u+.107f*t));
        },drape);
        tailored<60,6>(side>0,[=](float u,int j){
            constexpr float t[]={.79f,.883f,.976f,1.026f,1.057f,1.069f,1.083f};
            float b=12*pi*u+.55f-.37f*side;
            Ink c=j==4?0x99736b:j==5?damask:velvet(-.32f+.35f*cosWave(2*b));
            return point(u,t[j],-.029f+.011f*cosWave(2*b),-.008f,c);
        },drape);
        tailored<60,3>(side>0,[=](float u,int j){
            constexpr float t[]={.927f,.944f,.962f,.979f};
            return point(u,t[j],.005f,0,j==1?0xcda673u:j==2?0x745156u:jet);
        },drape);
        for(float edge:{0.f,1.f})loft<3>(12,[&](float u,int j){
            return drape(point(edge,j/12.f,-.055f*u,.001f,u<.11f?damask:jet),j);
        });
    }
}
void concertBow(const Pose& p,Frame f){
    fieldPart("Concert_Bow");
    for(float s:{-1.f,1.f}){
        // Two hollow loops of satin and their tapered, notched ribbon ends.
        loft<24>(11,[&](float u,int j){
            float t=j/11.f,a=u*2*pi,k=sinWave(a);
            float x=s*(.017f+.124f*t+.021f*k*t);
            float y=.017f+.043f*t+(.026f+.056f*t)*cosWave(a);
            float z=.025f+(.012f+.04f*t)*k+.016f*sinWave(t*pi)+.009f*sinWave(3*a+.6f*t);
            float l=.28f*cosWave(a)+.19f*sinWave(3*a)+.25f*cosWave(13*t+.53f*k);
            return Vertex{f.at({x,y,z}),k<-.15f?jet:velvet(l+.07f)};
        });
        loft<12>(12,[&](float u,int j){
            float t=j/12.f,v=u*2-1;
            float x=s*(.022f+.081f*t+(.031f+.02f*t)*v+.024f*float(p.cape)*t);
            float y=-t*(.205f-.04f*s-.041f*(1-std::abs(v)));
            float z=.014f+.03f*sinWave(4.8f*t)+.01f*cosWave(v*pi)-.025f*t;
            return Vertex{f.at({x,y,z}),u==0||u==1?0x93726bu:velvet(.17f+.17f*cosWave(4*v)+.23f*sinWave(7*t))};
        });
    }
    pocket(f.shift({0,.009f,.05f}),.045f,.058f,.027f,noir,jet,.72f);
    concertFloret(f.shift({0,.012f,.086f}),.05f);
}

void concertDress(const Pose& p,Frame body){
    fieldPart("Concert_Bodice");
    struct Fitted:Form{
        Fitted(){
            // Bias-cut the rear opening up towards the root of the tail.
            // Turn a smooth satin edge under the pleats before they start.
            constexpr float z[]={-.397f,-.244f,-.102f,.024f,.118f,.272f,.408f,.508f,.55f,.6f,.641f,.656f,.668f};
            constexpr float r[]={.354f,.369f,.371f,.386f,.397f,.391f,.373f,.321f,.271f,.212f,.138f,.069f,0};
            loft<56>(19,[&](float u,int j){
                float a=u*2*pi,s=sinWave(a),c=cosWave(a),k=sinWave(16*a+.31f*(j-4));
                if(j<7){
                    float t=std::max(0,j-1)/6.f;
                    float b=.54f+.424f*c+t*(1.52f-.54f-.424f*c);
                    float seam=j==0?-.019f:j==1?.005f:0.f;
                    float d=.303f+seam+(.039f*t+.007f*k)*t;
                    V q={d*s*sinWave(b),-.012f+.021f*t+d*.927f*c*sinWave(b),-.432f-(.312f+seam)*cosWave(b)};
                    return Vertex{q,j==0?jet:velvet(.09f+.18f*c+.12f*t*k+.04f*cosWave(8*a))};
                }
                float d=r[j-7]+.009f*k*sat(r[j-7]*4);
                return Vertex{{d*s,.009f+d*.927f*c,z[j-7]},velvet(.13f+.21f*c-.068f*s+.19f*k+.13f*cosWave(8*a))};
            });
            loft<48>(8,[&](float u,int j){
                float a=u*pi*2,r=.401f+.004f*sinWave(7*a)+.006f*sinWave(j*.94f);
                Ink color=j==0||j==8?jet:j==1||j==7?0x917258:velvet(-.28f+.22f*cosWave(4*a)+.17f*sinWave(2*a));
                return Vertex{{r*sinWave(a),.01f+r*.928f*cosWave(a),.059f-.021f*j+.014f*sinWave(3*a)},color};
            });
        }
    };
    static const Fitted cloth;ventLining<56>(cloth,body,p);
    concertSkirt(p,body);
    fieldPart("Concert_Pendant");
    // Scalloped pointed collar, gold links and a flower brooch over the bib.
    auto collar=[&](float a,float t,float extra){
        float x=sinWave(a),c=cosWave(a);
        float r=.396f+.055f*t-.044f*t*t+extra-.076f*sat((std::abs(a)-1.52f)*3.12f);
        float h=.166f-.299f*t-.075f*c+.067f*t*std::abs(x);
        float z=.367f+c*(.32f+.061f*t+extra)+.029f*sinWave(t*pi)-.025f*t*t*sat(1-std::abs(a));
        return V{x*r,h,z};
    };
    // Deform cached cloth and all of its attachments together. Ordinary
    // cheek/embrace poses already have their own fit and must not bend here.
    auto fitCollar=[&](V q){return p.rollFold?shoulderFold(q,float(p.rollFold)):q;};
    tailored<56,11>(false,[collar](float u,int j){
        float t=j/11.f,a=(2*u-1)*1.84f;
        return Vertex{collar(a,t,0),j==10?0x836459u:j==11?jet:
            velvet(.07f+.264f*cosWave(13*a+.52f*t)+.23f*sinWave(5*t))};
    },[&](Vertex v,int){return Vertex{body.at(fitCollar(v.r)),v.c};});
    auto ornament=[&](float a,float t,float extra){return fitCollar(collar(a,t,extra));};
    for(float s:{-1.f,1.f}){
        V last{};
        for(int i=0;i<=8;i++){
            float t=i/8.f;
            V point=ornament(s*1.225f*t,.956f-.39f*t*t-.036f*sinWave(6*t),.023f);
            if(i)line(body,last,point,.0068f,rimGold,true);
            if(i%2)oval(body,point,{.015f,.015f,.015f},pearl,false,0xbc8c59);
            else if(i)oval(body,point,{.011f,.011f,.011f},rimGold);
            last=point;
        }
    }
    for(float s:{-1.f,1.f}){
        for(int i:{2,5,8}){
            float t=i/8.f;
            Frame mount=body.shift(ornament(s*1.225f*t,.956f-.39f*t*t-.036f*sinWave(6*t),.035f)).yaw(s*t*1.20f);
            concertFloret(mount,i==8?.041f:.029f);
        }
    }
    Frame front=body.shift(ornament(0,.957f,.043f)).pitch(-.11f);
    concertFloret(front,.071f);
    oval(front,{0,-.087f,.018f},{.016f,.025f,.016f},lightGold,false,shadeGold);
    concertBow(p,body.shift({-.471f,.023f,-.079f}).yaw(-pi*.5f).roll(-.19f));
    fieldPart("Concert_Sling");
    for(float z:{-.134f,.137f}){
        // Follow the bodice crown with a turned lining down both edges.
        loft<15>(28,[&](float u,int j){
            float t=j/28.f,a=-1.57f+3.05f*t;
            int k=int(u*15+.5f);
            float w=std::clamp((k-3)/4.5f-1,-1.f,1.f);
            float turn=sat((3-std::min(k,15-k))/3.f);
            float end=sat((t-.71f)*3.45f);
            float r=.43f+.002f*cosWave(2*a)+.006f*(1-w*w)+.072f*end*end;
            // Rear band clears the first pleat and the front hugs the bodice.
            if(z<0)r+=.007f+.003f*cosWave(14*a);
            r-=.058f*turn*turn;
            w*=1-.08f*turn;
            Ink c=(turn>0||std::abs(w)>.94f)?jet:std::abs(w)>.74f?0xac8357u:velvet(-.03f-.32f*w*w);
            return Vertex{body.at({r*sinWave(a),r*.92f*cosWave(a),z+.038f*w+.021f*sinWave(3*t)}),c};
        });
        pocket(body.shift({.486f,.038f,z}).yaw(pi*.5f),.046f,.049f,.022f,jet,0x584439);
        Frame clasp=body.shift({-.424f,.013f,z}).yaw(-pi*.5f);
        pocket(clasp,.047f,.052f,.027f,noir,jet);
        pocket(clasp.shift({0,0,.024f}),.04f,.041f,.008f,0xc49b62,shadeGold);
        pocket(clasp.shift({0,0,.033f}),.024f,.03f,.004f,noir,jet);
    }
    // The bell and receiver move as one object. Tip the upper bow aft
    // when the near ear turns over the shoulder. Let the straps take up
    // the change instead of scaling the instrument on small torsos.
    float turn=sat(float(p.headYaw)*2.f);
    float room=sat((look.ratio(FoxStyle::Head)-look.ratio(FoxStyle::Width))*4.f);
    float aft=.134f+.165f*float(p.stretch)+.079f*turn+.028f*room+.107f*float(p.lie);
    Frame f=body.shift({.605f,.141f+.099f*float(p.lie),-aft})
        .yaw(pi*.5f).roll(.122f+.073f*float(p.cape)+.101f*turn+.077f*room).pitch(-.233f);
    for(float x:{-.22f,.134f}){
        line(Frame{},body.at({.486f,.041f,x<0?.137f:-.134f}),f.at({x,-.086f,-.012f}),.018f,shadeGold);
        oval(f,{x,-.086f,-.023f},{.038f,.025f,.03f},rimGold);
    }
    static const Brass bell(0),bows(1),valves(2);
    fieldPart("Concert_Bell");bell.drawGrid(*this,f);
    fieldPart("Concert_Bows");bows.drawGrid(*this,f);
    for(float y:{-.155f,.128f}){
        line(f,{.047f,y,0},{.105f,y,0},.01f,rimGold);
        line(f,{-.226f,y,0},{-.148f,y,0},.009f,shadeGold);
    }
    fieldPart("Concert_Valves");valves.drawGrid(*this,f);
    for(int i=0;i<3;i++){
        float x=-.153f+.062f*i;
        oval(f,{x,.24f,.052f},{.021f,.004f,.021f},pearl);
        line(f,{x,.071f,0},{x,.071f,.06f},.014f,rimGold);
    }
}
