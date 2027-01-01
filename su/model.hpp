#pragma once
#include <initializer_list>
#include <optional>
#include "pose.hpp"
#include "render.hpp"
#include "stride.hpp"
namespace pet3d {
constexpr Ink rose=0xffb2c3, silk=0xffdbda, petal=0xe88fa7, tip=0xfff5ea, dusk=0x674558,
    ink=0x3d2e40, irisTop=0x335a5f, irisBase=0x56acbe,
    irisLight=0x65c7df, coat=0xb33e42, cuff=0xffe7cd,
    graphite=0x464653, white=0xfbf9ff, ocean=0x678aa7, stripe=0xe54054;
struct Cub:Paint{
    Frame base,head;
    FoxStyle look;
    Ink lowFur=0,highFur=0;
    bool ramp=false,lastRamp=false;
    bool dye=false,swimPin=false,field=false,rescue=false,concert=false,noel=false,qipao=false;
#ifdef FOX_MESH
    float cameraPitch=-.59f; // Orthographic study and object export only.
#endif
    // Recolour in the animal's own frame, before lighting. Keep the warm
    // cream muzzle, the white brush tip and the original fine hairs.
    // The original green byte is the entire input to the fur gradient.
    // Material changes rebuild it once, even during the live colour preview.
    Ink dyeRamp[256]{},lastFur=0xffffffffu,lastLow=0,lastHigh=0;
    Ink tint(Ink original)const{
        return dye?dyeRamp[(original>>8)&255]:original;
    }
    Ink sampleDye(float green)const{
        Ink fur=look.rgb[FoxStyle::Fur];
        if(ramp){
            if(green<178.f)return blend(fur,lowFur,(178.f-green)/56.f);
            if(green<216.f)return blend(fur,highFur,(green-178.f)/38.f);
            return blend(highFur,0xfff6ec,(green-216.f)/29.f);
        }
        return green>178.f ? blend(fur,0xfff7e8,(green-178.f)/69.f) :
            blend(fur,0x381e37,(178.f-green)/190.f);
    }
    Ink markings(Ink original,V n)const{
        Ink c=tint(original);
        if(!look.pattern)return c;
        float x=std::abs(n.x), y=n.y, face=sat((n.z-.25f)*2.f);
        float region=0;
        auto spot=[](float x,float y,float r){return sat((r*r-x*x-y*y)*52.f);};
        switch(look.pattern){
        case 1: // White blaze and cheek sweep.
            region=sat((.20f+.09f*y-x)*10.f)*sat((.86f-y)*8.f)*face;break;
        case 2: // Three tapered fur stripes.
            region=sat((.43f-x)*9.f)*sat((y-.10f-.58f*x)*10.f)*sat(1.f+1.7f*cosWave(20.f*n.x+2.f*n.x*y));break;
        case 3: // Asymmetric eye patch.
            region=spot(n.x+.45f,y-.09f,.45f)*face;break;
        case 4: // Dusky eye mask.
            region=sat((.25f-std::abs(y+.16f-.19f*x))*9.f)*sat((x-.12f)*8.f)*face;break;
        case 5: // Paired freckles.
            region=(spot(x-.64f,y-.18f,.16f)+spot(x-.49f,y-.43f,.14f)+spot(x-.80f,y+.04f,.12f))*face;break;
        }
        return blend(c,look.rgb[FoxStyle::Mark],.82f*region);
    }
    // Optional ornaments share the ear's actual moving frame.
    void clip(const Frame& ear){
        Frame f=ear.shift({.085f,.204f,.147f}).roll(-.79f);
        Ink a=look.rgb[FoxStyle::Trim], b=blend(a,0xfff5dd,.41f);
        if(look.decoration==1){
            for(float s:{-1.f,1.f}){
                Frame wing=f.shift({.084f*s,.022f,0}).roll(.27f*s);
                oval(wing,{},{.087f,.072f,.045f},a,false,b);
                oval(wing,{s*.008f,.017f,.036f},{.045f,.013f,.009f},b);
                line(f,{.018f*s,0,-.006f},{.071f*s,-.108f,0},.028f,a);
            }
            oval(f,{0,0,.013f},{.050f,.059f,.055f},b);
        }else if(look.decoration==2){
            for(int i=0;i<5;++i)oval(f.roll(i*2*pi/5),{0,.073f,0},{.052f,.081f,.044f},a,false,b);
            oval(f,{0,0,.034f},{.059f,.061f,.041f},0xffcd79);
        }else{
            for(int i=0;i<6;++i){
                auto ray=f.roll(i*pi/3);
                line(ray,{},{0,.156f,0},.018f,a);
                for(float s:{-1.f,1.f})line(ray,{0,.081f,0},{s*.042f,.121f,0},.014f,b);
            }
            oval(f,{0,0,.012f},{.046f,.046f,.038f},0xfffeee);
        }
    }
    // A curved lock with a rounded root and a fine, swept point. Its cross
    // section is a flattened ellipse in the parent bone's local frame.
    struct Tuft {
        Vertex shape[5][8];
        Tuft(V root,V end,float radius,float depth,Ink c,Ink light,V curve={}){
            V axis=(end-root).unit(),side=axis.cross(Z).unit(),out=side.cross(axis);
            for(int j=0;j<=4;++j)for(int i=0;i<=7;++i){
                float t=j*.25f,u=2*pi*(i*1.f/7);
                constexpr float profile[]={.42f,1,.83f,.46f,.012f};
                V p=root+(end-root)*t+curve*(4*t*(1-t))
                    +(side*(cosWave(u)*radius)+out*(sinWave(u)*depth))*profile[j];
                shape[j][i]={p,shade(blend(c,light,t),.22f*sinWave(u)+.13f*side.y*cosWave(u)-.14f)};
            }
        }
    };
    void tuft(const Tuft& shape){
        loft<7>(4,[&](float u,int j){
            auto v=shape.shape[j][int(u*7+.5f)];
            return Vertex{head.at(v.r),tint(v.c)};
        });
    }
    // Fixed seeds in bone space keep the guard hairs attached during turns.
    // The editable meshes carry the undercoat; these tapered fibres are a
    // runtime surface treatment with a screen-size-dependent density.
    static float random01(uint32_t n){
        n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; n^=n>>16;
        return (n>>8)*(1.f/16777216.f);
    }
    void fibre(V a,V b,Ink root,Ink end,float width){
        V d=b-a;
        float l=d.x*d.x+d.y*d.y;
        if(l*scale*scale<.26f)return;
        V q=V{-d.y,d.x,0}*(width/std::sqrt(l));
        tri({a-q,root},{a+q,root},{b,end});
    }
    // The cheekbone is widest at eye level. Below it the jaw tapers and
    // the midline flows out along the bridge into the muzzle in one surface.
    static V skull(V n){
        float down=std::max(0.f,-n.y);
        float x=std::abs(n.x);
        float bridge=sat((.08f-n.y)*2.21f)*sat((n.z-.28f)*2.27f);
        bridge/=1.f+8.6f*x*x;
        float socket=sat(1-11.4f*(x-.381f)*(x-.381f)-9.7f*(n.y+.129f)*(n.y+.129f))*sat(2*n.z);
        float whisker=sat(1-28.f*(x-.18f)*(x-.18f)-15.f*(n.y+.55f)*(n.y+.55f))*sat(2*n.z);
        float flare=1-.139f*down-.153f*n.y*n.y+.012f*sat(1-12.f*(n.y+.18f)*(n.y+.18f));
        return {.49f*n.x*flare,
                .443f*n.y+.049f*down*down-.008f*bridge,
                .457f*n.z+.124f*down*down+.132f*bridge-.034f*socket+.039f*whisker};
    }
    static Ink furColor(V n){
        Ink c=albedo(0xffc4d4,0xef88a6,n.x,n.y,n.z);
        float bib=sat((-n.y+.19f*std::abs(n.x)-.081f)*3.2f)*sat(n.z*3);
        float x=std::abs(n.x);
        float brow=sat(1-16.f*(x-.398f)*(x-.398f)-72.f*(n.y-.155f)*(n.y-.155f));
        float face=sat((n.z-.21f)*1.9f);
        float eyeDist=(x-.38f)*(x-.38f)+(n.y+.091f)*(n.y+.091f);
        c=blend(c,0xe18889,sat(1-14.f*eyeDist)*face*.47f);
        c=blend(c,0xffead6,brow*face*.72f);
        c=blend(c,0xfff0da,face*sat(.69f+.14f*n.y-.79f*x*x-.59f*n.y*n.y)*.61f);
        // Diffuse colour below the lower lid belongs to the undercoat and
        // follows its fibres. Keep the mouth and the bridge cream.
        float cheek=sat(1-15.f*(x-.582f)*(x-.582f)-29.f*(n.y+.342f)*(n.y+.342f))*face;
        float edge=sat((x-.38f)*2.69f)*sat(1-std::abs(n.y+.365f)*2.6f);
        c=blend(c,0xffead7,.68f*bib);
        float plume=sinWave(47*n.y+21*x-12*n.z)+.5f*sinWave(73*n.y+55*x);
        c=blend(c,0xfff1e0,edge*sat(.58f+.23f*plume));
        float orbit=sat(1-18.f*eyeDist)*face;
        c=blend(c,0xd27177,.36f*orbit);
        float bridge=sat(1-16*x*x-6*(n.y+.33f)*(n.y+.33f));
        c=blend(c,0xfff1d9,bridge*face*.53f);
        return blend(c,0xff8296,cheek*(.60f+.08f*plume));
    }
    void skullModel(){
        // Sample the undercoat once. The head frame then carries all vertices,
        // lighting normals and fibre roots through the same pose.
        struct Point{V p,n; Ink c;};
        struct Form{
            Point row[25][41];
            Form(){
                for(int j=0;j<=24;j++)for(int i=0;i<=40;i++){
                    float a=(i%40)*pi/20.f,h=(j-12)*pi/24.f;
                    float r=j==0||j==24?0.f:cosWave(h);
                    V n{sinWave(a)*r,sinWave(h),cosWave(a)*r};
                    row[j][i]={skull(n),n,furColor(n)};
                }
            }
        };
        static const Form form;
        loft<40,-1>(24,[&](float t,int j){
            auto q=form.row[j][int(t*40+.5f)];
            V n=(head.at(q.n)-head.o).unit();
            Ink c=shade((dye||look.pattern)?markings(q.c,q.n):q.c,.596f*n.y-.345f*n.x+.73f*n.z-.51f);
            c=blend(c,0xffeedb,sat((.454f-std::abs(n.z))*1.62f));
            return Vertex{head.at(q.p),c};
        });
    }
    // Each strand belongs to the skull. Only visibility, incident light
    // and projected width depend on the camera or the current pose.
    struct Hair {
        V n,root,end;
        Ink coat,tip;
        float mix,width;
        float underCap,underBand,underRadio;
    };
    static std::vector<Hair> coatLayer(int first,int last){
        std::vector<Hair> layer;
        layer.reserve(last-first);
        for(int i=first;i<last;++i){
            // Spread from the bridge to the ears and cheek ruff, with a
            // second layer all round the back of the skull.
            float turn=pi*2*random01(4*i),v=2*random01(4*i+1)-1;
            float u=std::sqrt(1-v*v);
            V n{u*cosWave(turn),v,u*sinWave(turn)};
            float cheek=sat((std::abs(n.x)-.48f)*4)*sat((.48f-std::abs(n.y+.314f))*3.55f);
            if(n.z>.57f && std::abs(n.x)<.58f && n.y<.25f)continue;
            V root=skull(n);
            float fore=sat((n.z-.36f)*2.6f)*sat(n.y*6);
            float lift=.13f*sinWave(n.y*29.f+3.7f*n.z)+.08f*sinWave(n.x*37.f);
            V dir{n.x*(.47f+.148f*cheek)+.58f*fore,
                  .33f*n.y+.084f+(.034f+lift)*cheek-.63f*fore,
                  -.60f+.19f*n.z+.70f*fore};
            float jitter=random01(4*i+2),light=random01(4*i+3);
            float length=(.039f+.077f*cheek+.07f*fore)*(.55f+.72f*jitter);
            V end=root+(dir+n*(.044f+light*.115f))*length;
            // Local contact masks are anchored to the skull, not the view.
            // Comb the undercoat flat where the crown or the headband rests.
            const float top=std::max(root.y,end.y);
            const float underCap=sat((.082f-top-.112f*sat((-root.z-.28f)*7.5f))/.069f+sat((std::abs(root.x)-.294f)*8.f)*1.53f);
            // Test the full custom-length envelope against the headphone
            // centreline once, when the immutable coat layer is created.
            float gap=1.f;
            if(top>-.22f && root.z<.21f){
                static const auto yoke=[](){
                    std::vector<V> points;
                    for(int j=0;j<=32;j++){
                        float a=(j/32.f-.5f)*3.36f,y=cosWave(a);
                        float arch=sat((y+.08f)*4.5f);
                        points.push_back({(.52f-.145f*arch)*sinWave(a),.404f*y-.079f,-.069f-.358f*arch});
                    }
                    return points;
                }();
                V stem=(end-root*.985f)*1.56f;
                float inv=1.f/std::max(stem.dot(stem),1.e-9f);
                for(V c:yoke){
                    V d=c-root*.985f;
                    d=d-stem*sat(d.dot(stem)*inv);
                    gap=std::min(gap,d.dot(d));
                }
                // The drivers are broader than the yoke.
                if(std::abs(root.x)>.31f&&std::abs(root.z)<.27f&&std::abs(root.y+.092f)<.183f)
                    gap=0;
            }
            const float band=sat((gap-.0062f)*295.f);
            layer.push_back({n,root*.985f,end,furColor(n),light>.18f?0xffeddeu:0xb95770u,
                            (.164f+.31f*jitter)*(.83f+.57f*cheek),
                            (i<183?.018f:i<582?.012f:.0052f)*(.66f+light),underCap,sat(band),
                            sat(std::max({(root.x+.34f)*13.f,(root.y-.036f)*8.f,
                                         (-root.y-.215f)*12.f,(root.z-.102f)*10.f}))});
        }
        return layer;
    }
    // Only the loose winter guard hairs that reach the cap turn under the
    // cloth. Leave skull, ear skin, ear locks, expression and brush untouched.
    static float capComb(V root,V end,float mult,float fold){
        if(root.y<-.304f||root.z>.348f)return mult;
        V tip=root+(end-root)*mult;
        float a=std::atan2(std::abs(tip.x),(tip.z+.026f)/.94f);
        if(a<.68f)return mult;
        float u=sat((a-1.01f)/1.38f);
        float y=.105f-.244f*easeCut((u+.09f)/.71f)+.046f*easeCut((u-.64f)/.36f)
                 -.092f*fold*easeCut(u*5)*easeCut((1-u)*10);
        if(std::max(tip.y,root.y)<y-.090f)return mult;
        float limit=.487f-.049f*easeCut((u-.53f)*2.3f);
        float x=tip.x, z=(tip.z+.026f)/.94f;
        if(x*x+z*z<=limit*limit)return mult;
        float lo=0,hi=mult;
        for(int i=0;i<6;i++){
            float mid=.5f*(lo+hi);
            V q=root+(end-root)*mid;
            float w=(q.z+.026f)/.94f;
            if(q.x*q.x+w*w<limit*limit)lo=mid;else hi=mid;
        }
        return lo;
    }

    void fluff(bool winter, float capFold){
#ifdef FOX_MESH
        if(obj)return;
#endif
        auto draw=[&](const std::vector<Hair>& layer){
            for(const auto& hair:layer){
                float comb=winter?hair.underCap:swimPin?hair.underBand:rescue?hair.underRadio:1.f;
                if(comb==0)continue;
                if(capFold>=0){
                    float scale=look.ratio(FoxStyle::Fluff);
                    comb=capComb(hair.root,hair.end,comb*scale,capFold)/scale;
                    if(!comb)continue;
                }
                V normal=(head.at(hair.n)-head.o).unit();
                if(normal.z<-.4f)continue;
                Ink c=shade((dye||look.pattern)?markings(hair.coat,hair.n):hair.coat,.59f*normal.y-.29f*normal.x+.5f*normal.z-.42f);
                V end=hair.end;
                if(look.value[FoxStyle::Fluff]!=100||comb<1.f)
                    end=hair.root+(end-hair.root)*(look.ratio(FoxStyle::Fluff)*comb);
                fibre(head.at(hair.root),head.at(end),c,blend(c,dye?tint(hair.tip):hair.tip,hair.mix),hair.width);
            }
        };
        static const auto fine=coatLayer(0,183);
        draw(fine);
        if(w>=260){
            static const auto medium=coatLayer(183,582);
            draw(medium);
        }
        if(w>=450){
            static const auto detail=coatLayer(582,4100);
            draw(detail);
        }
    }
    // Rigid details share local, read-only vertices across instances. The
    // renderer still receives the original grids, order and per-frame transforms.
    struct Form {
        struct Strand {V a,b; Ink root,end; float width;};
        std::vector<Vertex> vertices;
        std::vector<Strand> strands;
        // Store the replay operation beside each grid. Geometry edits can
        // change grid resolution without a second set of topology constants.
        struct Grid {
            int rows;
            void (*emit)(Paint&,const Frame&,const Vertex*&,int);
        };
        std::vector<Grid> grids;
        template<int N,class F>void loft(int rows,F eval){
            grids.push_back({rows,[](Paint& dst,const Frame& f,const Vertex*& v,int count){
                dst.loft<N>(count,[&](float,int){
                    auto q=*v++;
                    return Vertex{f.at(q.r),q.c};
                });
            }});
            for(int j=0;j<=rows;j++)for(int i=0;i<=N;i++)
                vertices.push_back(eval(i*1.f/N,j));
        }
        void drawGrid(Paint& dst,const Frame& f)const{
            const Vertex* v=vertices.data();
            for(auto g:grids)g.emit(dst,f,v,g.rows);
        }
        void fibre(V a,V b,Ink root,Ink end,float width){
            strands.push_back({a,b,root,end,width});
        }
    };
    struct EarForm:Form{
        #include "ear_plush.hpp"
        explicit EarForm(float s,Ink baseColor=rose,Ink lining=0xffe9df){
            vertices.reserve(31*22);
            // A continuous rim and a recessed concha. The lock tips zigzag along
            // the boundary, so that the lining stays attached when seen edge-on.
            // End the ear with an elliptical roll over a finite outer edge.
            // Rows 13..21 follow the arc. The reverse folds into the same edge,
            // so there is no spike when viewed in profile or from behind.
            loft<30>(21,[&](float i,int j){
                constexpr float width[]={.195f,.223f,.248f,.264f,.268f,.267f,.26f,.249f,
                                         .237f,.225f,.212f,.193f,.175f,.155f};
                constexpr float serration[]={.1f,.4f,.8f,-.3f,.79f,-.2f,.49f,.06f,.92f,
                                              -.24f,.38f,.14f,.52f,.09f,.23f,.18f,.17f};
                int row=std::min(j,16);
                float phi=std::max(j-13,0)*pi/16;
                float span=sinWave(phi),radius=j==21?0.f:cosWave(phi);
                float y=j<=13?.0404f*j:.5252f+.146f*span;
                float w=j<=13?width[j]:.015f+(.14f-.05f*span)*radius;
                const float t=y/.6712f,e=serration[row];
                const int k=int(i*30+.5f);
                float x,z;
                Ink color;
                if(k>18){
                    const float a=(k-18)*pi/12;
                    x=cosWave(a);z=-.665f*sinWave(a);
                    color=blend(baseColor==rose?0xffbfcb:baseColor,0x533241,t*t*1.15f);
                }else{
                    // Inward edge to outer edge. The upper fold is dark all the
                    // way to the scalp, with pale guard hairs below both folds.
                    float tooth=-.246f+.329f*e+.079f*(1-t);
                    float lower=.442f+.106f*serration[16-row];
                    float section[]={-1,-.974f,-.901f,-.816f,-.733f,-.62f,-.46f,
                        tooth-.075f,tooth,tooth+.033f,lower-.075f,lower,lower+.036f,
                        .578f,.702f,.825f,.9f,.966f,1};
                    constexpr float relief[]={0,.232f,.402f,.49f,.56f,.62f,.61f,.56f,.531f,.43f,
                        .29f,.374f,.45f,.582f,.552f,.45f,.353f,.232f,0};
                    x=section[k];z=relief[k];
                    Ink rim=blend(0x674955,0x1e1424,.14f+t*.94f);
                    Ink warm=blend(0xcca8a4,0x583c49,t*.83f);
                    Ink cream=blend(0xffe9df,0xe2b8b5,.21f*t+.54f*e);
                    Ink hollow=blend(0x947578,0x543643,.1f+t*.72f);
                    Ink bands[]={rim,rim,warm,cream,cream,0xffe9e1,cream,cream,0xffe0d5,hollow,
                        hollow,hollow,0xf0d3ca,cream,cream,warm,warm,rim,rim};
                    color=bands[k];
                    if(k>=3&&k<=16)color=blend(color,0xf5d7ce,(.26f-t)*3.7f);
                    if(lining!=0xffe9df&&k>=3&&k<=16)
                        color=blend(color,lining,(k>=9&&k<=11)?.46f:.84f);
                }
                float cap=sat((t-.782f)/.19f);
                float depth=(j<=13?w:(.155f-.036f*span)*radius)*z-.024f*t*t;
                // Keep a long, gently sloping upper rim and let the lower fold
                // keep the volume. Both feed the same rounded cap as before.
                float u=sat(j/13.f);
                float upper=j<13?.301f-.146f*u+.011f*sinWave(pi*u):w;
                if(j<3)upper-=.102f*(1-j/3.f)*(1-j/3.f); // tuck the root beneath the crown
                float edge=x*(x<0?upper:w)-.026f*sat(x)*sinWave(2*pi*t)*sat(1-1.4f*t);
                float lock=k>=6&&k<=8?.079f+.064f*e:k>=11&&k<=13?.048f:0;
                color=blend(color,0x241523,cap*cap*(3-2*cap));
                return Vertex{{s*edge,y-lock*sinWave(t*pi)*(1-cap),depth},
                              shade(color,.21f*z*(1-span)-.062f*x)};
            });
            dress(s,baseColor,lining);
        }
    };
    // A dyed pair lives exactly as long as its renderer, like the pouch cache.
    // A separately destructed thread_local here can outlive its storage
    // on preview worker shutdown with the Windows MinGW runtime.
    struct DyedEars {
        Ink body,lining;
        EarForm left,right;
        DyedEars(Ink fur,Ink ear):body(fur),lining(ear),
            left(-1.f,fur,ear),right(1.f,fur,ear){}
    };
    std::optional<DyedEars> dyedEars;
    void ear(float s,float twitch,float run){
        // In the neutral view the ears open sideways, with a nearly straight
        // upper helix, a soft fold along the lower lip, and a broad rounded cap.
        Frame f=head.shift({.287f*s,.219f,-.049f})
                    .roll(s*(1.002f+twitch)).pitch(.265f+.14f*run).yaw(s*.373f);
        if(look.value[FoxStyle::Ears]!=100){
            float ratio=look.ratio(FoxStyle::Ears);
            f.x=f.x*(.53f+.47f*ratio);f.y=f.y*ratio;
        }
        if(dye||look.rgb[FoxStyle::Ear]!=0xffe9df){
            const Ink fur=look.rgb[FoxStyle::Fur], lining=look.rgb[FoxStyle::Ear];
            if(!dyedEars || dyedEars->body!=fur || dyedEars->lining!=lining)
                dyedEars.emplace(fur,lining);
            const auto& form=s<0?dyedEars->left:dyedEars->right;
            form.drawGrid(*this,f);
            form.drawFur(*this,f,w<256);
        }else{
            static const EarForm left(-1.f),right(1.f);
            const auto& form=s<0?left:right;
            form.drawGrid(*this,f);
            form.drawFur(*this,f,w<256);
        }
        if(s>0&&swimPin)summerPin(f);
        else if(s>0&&field&&!look.decoration)fieldClip(f);
        else if(s>0&&look.decoration)clip(f);
    }
    // A conservative software-only bound for the eye, including both lids
    // and the glints. The largest local radius is < .18; the head scale is
    // .821. Keep .20 plus a full sample margin to account for rounding.
#if defined(FOX_TEST_EYE_DEPTH) && !defined(FOX_MESH) && !defined(FOX_GPU)
    bool eyeHidden(const Frame& eye)const{
        if(eye.z.z>-.25f)return false;
        V center=project(eye.o);
        float r=.20f*scale+1;
        int x0=std::max(0,int(center.x-r)),x1=std::min(w,int(center.x+r)+1);
        int y0=std::max(0,int(center.y-r)),y1=std::min(w,int(center.y+r)+1);
        for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++)
            if(zmap[j*w+i]<=center.z+.20f)return false;
        return true;
    }
#endif
    // The surface of an open eye is fixed in head space. The iris tint
    // and reflections still follow gaze and blinks at full resolution.
    struct IrisPoint {
        float x,y,z,shadow,edge,lower;
        IrisPoint()=default;
        IrisPoint(float x,float y,float s):x(x),y(y){
            z=.044f-.023f*(x*x+y*y)+.006f*sat(-x*s-y*.75f);
            float r=x*x+y*y;
            shadow=sat((y-.585f)*2.56f)*.91f;
            edge=sat((r-.753f)*5.34f)*(.828f+.136f*y);
            lower=sat((r-.55f)*4.84f);
        }
    };
    static float lidHeight(float x,float t,float s,float blink){
        float a=std::sqrt(std::max(0.f,1-x*x));
        float close=-.221f*(1-x*x);
        return (.975f*t-(.932f+.057f*x*s)*(1-t))*a*(1-blink)+close*blink+.021f*x*s;
    }
    struct Iris {
        IrisPoint points[15][17];
        explicit Iris(float s){
            for(int j=0;j<=14;++j)for(int i=0;i<=16;++i){
                float x=sinWave((i/16.f-.5f)*pi);
                points[j][i]=IrisPoint(x,lidHeight(x,j/14.f,s,0),s);
            }
        }
    };
    // The two lids delimit one convex corneal surface. They close over the
    // pupil instead of scaling the pupil into a horizontal stripe.
    void eye(float s,const Pose& p){
        Frame f=head.shift({.188f*s,-.051f,.408f}).yaw(.36f*s).pitch(.08f).roll((-.055f-.29f*float(p.hiss))*s);
#if defined(FOX_TEST_EYE_DEPTH) && !defined(FOX_MESH) && !defined(FOX_GPU)
        if(eyeHidden(f))return;
#endif
        if(p.dizzy>.5f){
            for(float i:{1.f,-1.f})line(f,{-.053f*s,0,.044f},{.056f*s,.058f*i,.044f},.016f,ink,true);
            return;
        }
        float blink=sat(std::max(p.blink,p.sleep)+.25*p.nest*(1-p.sleep)),h=1-blink;
        // Both irises share a target; compensate a little for the curved
        // sockets. The detail cycle has the same period as Motion::restFrame.
        float k=2*pi*float(std::fmod(p.time,6.))/6;
        float focus=sat(1-.89f*p.walk-.95f*p.sleep);
        float glance=.345f*sinWave(1.87f*p.headYaw)+.115f*float(p.left-p.right);
        // A brief refocus follows the blink, then holds instead of circling.
        float direction=sat((cosWave(k-1.09f)-.361f)*7.f)-sat((cosWave(k-3.64f)-.19f)*7.f);
        float track=glance+focus*(.094f*direction-.038f*sinWave(p.yaw+p.headYaw));
        float notice=sat(1.8f*std::abs(float(p.headYaw))+.58f*std::abs(float(p.ear))+.57f*p.pounce);
        float halfWidth=.090f;
        float halfHeight=.085f+.004f*focus+.007f*p.wheel-.007f*p.lie+.006f*notice;
        if(p.hiss>0){
            halfHeight*=1-.22f*p.hiss;
            float alert=p.hiss;
            line(f, {s*-.080f,.114f,.032f},{s*.067f,.119f,.010f},.016f*alert,0x9d4b60,true);
        }
        if(look.value[FoxStyle::Eyes]!=100){
            halfWidth*=look.ratio(FoxStyle::Eyes);halfHeight*=look.ratio(FoxStyle::Eyes);
        }
        Ink middle=look.rgb[FoxStyle::Iris];
        Ink upper=middle==irisBase?irisTop:blend(middle,0x0d1128,.48f);
        Ink lower=middle==irisBase?irisLight:blend(middle,0xf5ffff,.37f);
        float lightX=-.323f-.082f*sinWave(p.yaw+p.headYaw)+.27f*track;
        float lightY=.44f-.32f*p.pitch+.085f*s*sinWave(p.roll);
        float dx=track-s*.099f,dy=.044f+.66f*p.pitch+.048f*focus*cosWave(k-.2f)+.085f*p.wheel;
        // Follow the contact with the eyes instead of looking over the cursor.
        if(p.contact>0){
            float attention=float(p.contact);
            dx+=attention*(.055f*sinWave(p.yaw)-s*.142f-dx);
            dy+=attention*(-.225f+.096f*float(p.remorse)-dy);
        }
        static const Iris left(-1.f),right(1.f);
        const Iris& iris=s<0?left:right;
        if(h>.025f)loft<16>(14,[&](float u,int j){
            const auto& sample=iris.points[j][int(u*16+.5f)];
            float x=sample.x;
            IrisPoint point=blink==0?sample:IrisPoint(x,lidHeight(x,j/14.f,s,blink),s);
            float y=point.y;
            float rx=x-dx,ry=y-dy;
            // Sampled from the default 1.1.0 F_L_Eye and checked against
            // F_R_Eye. Its lower blue-green field curves up into the iris.
            float split=.058f-.185f*rx*rx;
            float light=sat((split-ry+.205f)/.41f);
            Ink c=blend(upper,middle,light*light*(3-2*light));
            // The lower cornea catches a broad reflection. Retain the
            // source iris hues instead of lifting the pupil or its dark rim.
            float bowl=sat((-.10f-ry)*1.76f);
            c=blend(c,lower,light*std::max(point.lower,.78f*bowl));
            c=blend(c,0x0c2024,point.edge);
            float width=(.445f+.069f*notice)*look.ratio(FoxStyle::Pupils);
            float pupil=(rx*rx)/(width*width)+(ry-.136f)*(ry-.136f)*2.96f;
            c=blend(c,look.rgb[FoxStyle::Pupil],sat((1.18f-pupil)*1.79f)*sat(1.09f+.93f*ry));
            c=blend(c,0x071217,point.shadow);
            float sheen=(x+.18f*dx-.356f)*(x+.18f*dx-.356f)+(y+.484f)*(y+.484f);
            c=blend(c,0xcbf5ff,sat((.080f-sheen)*18.f)*.84f);
            float glint=(x-lightX)*(x-lightX)+(y-lightY)*(y-lightY);
            c=blend(c,0xb7e3ed,sat(1-glint*5.05f)*.69f);
            c=blend(c,0xfffeff,sat((.109f-glint)*24.f));
            return Vertex{f.at({halfWidth*x,halfHeight*y,point.z}),c};
        });
        patch<16>(1,[&](float u,float v){
            float x=sinWave((u-.5f)*pi);
            float thickness=(.013f+.159f*sinWave(pi*u))*(1+.12f*s*x+.19f*blink);
            float y=lidHeight(x,1,s,blink)+(v-.41f)*thickness;
            float z=.044f-.023f*(x*x+y*y)+.006f*sat(-x*s-y*.75f)+.006f;
            Ink lid=blend(0x10161c,0x634349,v*.67f);
            return Vertex{f.at({halfWidth*x,halfHeight*y,z}),lid};
        });
    }
    // A rounded, tapered tongue with a shallow groove. The swept section
    // is attached inside the lower lip and curls up at the end of each lick.
    static V tonguePoint(float t,float a,float q){
        const float tip=sat((t-.664f)/.336f);
        float width=.079f*(.84f+.16f*sinWave(pi*t))*std::sqrt(std::max(0.f,1-tip*tip));
        float x=cosWave(a),y=sinWave(a);
        float lift=-.054f*sinWave(pi*t)-.031f*t+.006f*tip;
        float line=(1-x*x)*(1-x*x)*sat(y);
        return {q*width*x,-.283f+q*(lift-.009f*t+width*(.35f*y-.093f*line)),
                .502f+q*(.049f+.238f*t)};
    }
    void lickModel(float q){
        loft<16>(12,[&](float u,int j){
            float t=j/12.f,a=2*pi*u;
            float light=sat(.60f+.38f*sinWave(a)-.14f*cosWave(a));
            Ink c=blend(0x9d374d,0xff8492,.25f+.75f*light);
            c=blend(c,0xffbbc0,t*t*.65f);
            c=blend(c,0xac4359,sat(1-std::abs(cosWave(a))*4)*sat(sinWave(a))*(1-t)*.55f);
            return Vertex{head.at(tonguePoint(t,a,q)),c};
        });
    }
    void faceModel(const Pose& p,bool winter){
        for(float s:{-1.f,1.f}){
            // The ear nearer a new focus pricks first. Return to the base
            // silhouette at rest; use the same ear mesh in both outfits.
            float listen=sat(2.18f*s*p.headYaw)*sat(1-p.walk-p.sleep);
            ear(s,s*.115f*p.ear+.23f*p.sleep-.058f*listen-.14f*p.sit-.104f*p.curious+.139f*p.nest*(1-p.sleep)+.107f*p.rock+.681f*p.hiss+.30f*p.remorse,p.run+.79f*p.hiss);
        }
        skullModel();
        fluff(winter||p.snowcap||noel,winter?float(p.hiss):-1.f);
        struct Cheek {
            Tuft top,bottom;
            explicit Cheek(float s):
                top({s*.402f,-.091f,.018f},{s*.535f,-.056f,-.115f},.060f,.047f,
                    0xffc7cc,0xffe6d8,{.003f*s,-.014f,.018f}),
                bottom({s*.354f,-.144f,.038f},{s*.502f,-.147f,-.108f},.048f,.042f,
                    0xffdacb,0xffefdf,{.01f*s,-.015f,.018f}){}
        };
        static const Cheek left(-1.f),right(1.f);
        for(float s:{-1.f,1.f}){
            const auto& cheek=s<0?left:right;
            tuft(cheek.top);
            tuft(cheek.bottom);
            eye(s,p);
        }
        // Trace a tapered lip on the curved muzzle. The corners only
        // rise a little in response, anchored to the same moving jaw.
        float lift=.034f+.026f*sat(p.greet+p.curious+.48f*p.rock)-.018f*p.sleep;
        if(p.jaw>.001){
            // Fit the opening and both canines to the actual muzzle. They
            // remain in head space through the recoil and either camera turn.
            float q=p.jaw;
            auto mouth=[&](float x,float y,float bias,Ink c){
                V v=skull({x,y,std::sqrt(std::max(0.f,1-x*x-y*y))});
                v.z+=bias;
                return Vertex{head.at(v),c};
            };
            auto top=[&](float t){
                return -.603f-.202f*t*(1-t)+lift*t*t+q*(.044f-.11f*t*t);
            };
            float spread=.213f+.058f*q;
            patch<24>(9,[&](float u,float v){
                float s=2*u-1,t=std::abs(s);
                float opening=(.032f+.244f*q)*(1-.91f*t*t);
                float y=top(t)+.014f*(1-t*t)-v*opening;
                Ink color=blend(0x5b2435,0x321824,sat(v*1.6f));
                if(v>.61f+.33f*t*t)color=blend(0xd75468,0xffb2ad,v*.88f);
                return mouth(spread*s,y,.012f,color);
            });
            if(p.lick>.001)lickModel(float(p.lick));
            else for(float side:{-1.f,1.f})patch<5>(4,[&](float u,float v){
                float t=.55f+.245f*q*(2*u-1)*(1-.92f*v)-.089f*q*v;
                return mouth(side*spread*t,top(t)-(.008f+.151f*v)*q,.022f,
                             blend(0xffdfcd,0xfffcf4,v));
            });
        }else patch<12>(1,[&](float u,float v){
            float s=u*2-1,t=std::abs(s);
            float x=.213f*s;
            float y=-.603f-.202f*t*(1-t)+lift*t*t+(v-.5f)*.032f*(1-.84f*t*t);
            V lip=skull({x,y,std::sqrt(1-x*x-y*y)});
            lip.z+=.008f;
            return Vertex{head.at(lip),blend(0x864653,0xc58784,t*t*.66f)};
        });
        // Round, short nose with a single soft catchlight.
        Ink nose=look.rgb[FoxStyle::Nose];
        oval(head,{0,-.199f,.571f},{.052f,.041f,.042f},nose,false,nose==0x34202a?0x21151f:blend(nose,0x24101f,.32f));
        oval(head,{0,-.212f,.571f},{.043f,.035f,.038f},nose==0x34202a?0x231822:blend(nose,0x24101f,.18f));
        oval(head,{-.011f,-.183f,.61f},{.017f,.008f,.0045f},0xb28e89,true);
        if(!winter&&!p.snowcap&&!noel){
            // Sweep short peach-pink fur back into the forehead.
            static const Tuft fringe[]={
                {{-.166f,.355f,.121f},{.077f,.237f,.359f},.064f,.036f,rose,silk,{.012f,.014f,.012f}},
                {{-.051f,.35f,.17f},{.187f,.218f,.344f},.051f,.030f,silk,rose,{.025f,.019f,.02f}},
                {{-.034f,.38f,.09f},{.112f,.46f,.023f},.048f,.026f,rose,0xffdfd8,{.037f,-.005f,.031f}}
            };
            for(const auto& lock:fringe)tuft(lock);
        }
        if(winter)baseballCap(p);
    }
    // Fold the near shoulder as the head comes to rest on it. All seam
    // layers share this body-space map, including the facing and braid.
    // Both shoulders settle under the ear roots when leaning in.
    float lean=0,lapelLift=0,ankleFold=0;
    V shoulderFold(V q,float fold,float level=0)const{
        if(lean>0 && q.z>.06f && q.y>level-.084f){
            float k=lean*easeCut((q.z-.06f)*3.6f)*easeCut((q.y-level+.084f)*3.1f);
            q.z-=.122f*k;q.y-=.085f*k;q.x*=1-.105f*k;
        }
        if(lapelLift>0 && q.z>.51f){
            float k=lapelLift*easeCut((q.z-.51f)*3.5f)*easeCut((level+.03f-q.y)*5.1f);
            q.y+=.128f*k;q.z-=.074f*k;
        }
        if(fold==0)return q;
        float near=easeCut(.64f-(fold<0?-q.x:q.x)*1.72f);
        float bend=std::abs(fold)*near*easeCut((q.z-.04f)*3.4f)*easeCut((q.y-level+.061f)*3.68f);
        q.y-=bend*.136f;
        q.z-=bend*.104f;
        q.x*=1-.082f*bend;
        return q;
    }
    // Bring the satin or parka lining forward around the root of the
    // brush, with a soft return before the belt. Never scale the tail.
    template<int N>
    void ventLining(const Form& form,Frame body,const Pose& p){
        // The lowered haunch opens the back lining before the tail
        // starts to curl. Release the fold as the tip comes round.
        float rest=easeCut((float(p.lie)-.91f)*11.12f)*(1-easeCut(float(p.sleep)*2.2f));
        // Allow the swept volume of the lifted toe and the cuff.
        // Fit once to the gait weight so cloth does not pulse per stride.
        float strideRoom=(field||rescue)?easeCut(float(p.walk)*1.22f):0;
        if(!p.rollFold&&!p.holding&&!lapelLift&&!rest&&!strideRoom){form.drawGrid(*this,body);return;}
        float give=.136f*rest+(.102f+.13f*std::max(0.f,look.ratio(FoxStyle::Tail)-1.f))*
                   std::max(std::abs(float(p.rollFold)),easeCut(float(p.holding)*3.3f))*easeCut(float(p.lie)*(p.holding?3.4f:2.25f));
        const Vertex* v=form.vertices.data();
        loft<N>(form.grids[0].rows,[&](float,int){
            auto q=*v++;
            if(strideRoom && q.r.y<0){
                float room=field?.072f:.036f;
                float bias=easeCut((q.r.z-.14f)*3.1f);
                q.r.y+=strideRoom*easeCut(-q.r.y*4.2f)*(room+(.042f-room)*bias);
            }
            if((field||rescue) && ankleFold && q.r.z<-.07f && q.r.y<0){
                // Take up the lining above the shoe collar during a roll.
                q.r.y+=.065f*ankleFold*easeCut((-.07f-q.r.z)*4.5f)*easeCut(-q.r.y*4.f);
            }
            if(lapelLift && q.r.z>.29f && q.r.y<0){
                float u=lapelLift*easeCut((q.r.z-.29f)*2.7f)*easeCut(-q.r.y*5.1f);
                q.r.y+=.093f*u;q.r.z-=.061f*u;
            }
            if(concert && q.r.z<-.432f){
                // Roll the bias binding along the haunch, preserving its
                // clearance even while the tail vent opens on a turn.
                float dz=q.r.z+.432f;
                float arc=give*2.32f*easeCut((q.r.y+.07f)*4.f)*easeCut(-dz*4.1f);
                float h=q.r.y+.012f;
                float sn=sinWave(arc),cs=cosWave(arc);
                q.r.y=h*cs-.90f*dz*sn-.012f;
                q.r.z=dz*cs+h*sn/.90f-.432f;
            }else if(!concert){
                q.r.z+=give*easeCut((-.303f-q.r.z)*4.5f)*easeCut((q.r.y+.18f)*5.f);
            }
            return Vertex{body.at(q.r),q.c};
        });
        for(size_t i=1;i<form.grids.size();i++){
            auto& g=form.grids[i];g.emit(*this,body,v,g.rows);
        }
    }
    #include "winter29.hpp"
    // The brush deforms, so keep its radial profile, rest curves and
    // longitudinal sampling independent from the posed spine and lighting.
    struct TailKnot {
        float t,arch,y,z,snugX,parkedX,bypass,back;
        float rise,bend,square,vent,harness;
        explicit TailKnot(float t):t(t),arch(sinWave(pi*t)){
            y=1.037f*t-.10f*arch;
            z=-.591f*t-.175f*arch;
            snugX=sinWave(t*2.32f);
            parkedX=.752f*sinWave(t*2.58f)+.105f*t;
            // Leave through the rear vent before turning alongside the kit.
            bypass=sinWave(t*1.87f);
            back=arch*(1.57f-1.04f*t);
            square=t*t;rise=square*(.29f+.71f*t);bend=.114f*arch*arch;
            vent=.235f*back*sat((.624f-t)*4.4f);
            harness=.079f*back*sat((.5f-t)*4.f);
        }
    };
    struct TailPoint {
        TailKnot center,front,back;
        float power,taper,crease,wave,cosine,sine;
        Ink color;
        TailPoint(float i,float t,float band):center(t),front(t+.01f),back(t-.01f){
            float a=i*pi*2;
            wave=sinWave(13*a+1.4f)+.5f*sinWave(7*a);
            power=std::pow(std::max(0.f,sinWave(t*pi)),.77f-.27f*t);
            taper=.093f*(1-t)*(1-t);
            crease=1+.026f*sinWave(a*9+2*t)+.012f*sinWave(a*7-7*t);
            cosine=cosWave(a);sine=sinWave(a);
            color=blend(0xcd738e,0xffb5c1,t*1.64f);
            color=blend(color,tip,sat((band-11)*.373f));
        }
    };
    struct TailHair {
        TailPoint start,end;
        float len,val,width;
        explicit TailHair(int i):TailHair(i,random01(7*i+51),random01(7*i+52)*.80f+.058f,
                random01(7*i+53),random01(7*i+54)){}
        TailHair(int i,float a,float t,float length,float value):
            start(a,t,18*t),
            end(a+.012f*(value-.5f),t+.056f+.070f*length,
                18*(t+.056f+.070f*length)+(length-.52f)*2.4f),
            len(length),val(value),width(i<75?.031f:i<276?.014f:.0072f){}
    };
    static std::vector<TailHair> tailLayer(int first,int last){
        std::vector<TailHair> hairs;
        hairs.reserve(last-first);
        for(int i=first;i<last;++i)hairs.emplace_back(i);
        return hairs;
    }
    void tail(const Pose& p,float hip,bool winter){
        Frame f=base.shift({0,hip+.036f,-.473f});
        float bed=p.lie,seat=p.sit,wag=p.tail,side=p.side;
        // Concert always nests on the free side. Do not switch the paw or
        // the standing wag when the user approaches the instrument side.
        const float restSide=concert?-1.f:side;
        float curl=std::min(bed,float(p.sleep+p.nest*(1-p.sleep)));
        float sweep=sinWave(pi*sat(seat+curl));
        float listen=p.curious,play=p.rock;
        // A wide harness needs a longer rear sweep. Work in body units
        // because the brush is not scaled by the torso-width control.
        const float width=look.ratio(FoxStyle::Width),brush=look.ratio(FoxStyle::Tail);
        const float extra=.36f*(width-1)+.22f*(brush-1);
        const float cheek=.754f+std::max(.48f*(look.ratio(FoxStyle::Head)-1),.35f*(width-1))+.19f*(brush-1);
        const float kit=rescue?1.04f:field?.978f:concert?.977f:0.f;
        // The cuff comes forward before the paw rises. Clear the entire
        // sleeve on the way up and on the way down, even with a wide brush.
        const float salute=float(p.greet);
        const float wrist=.152f*sweep+.271f*salute*(1-.32f*float(p.wave))
                         +.71f*salute*(1-salute)*seat;
        const float fold=sat((seat+bed)*4.f);
        const bool standing=bed==0 && seat==0 && curl==0;
        // As the fox opens its stride the brush trails the hips. Suppress
        // the vertical hip impulse near the tip and let the wave arrive late.
        float drive=sat(p.run*p.walk)*(1-bed)*(1-seat);
        float follow=drive*(.054f*sinWave(p.phase-.9f)-.79f*(hip-.574f));
        // Evaluate pose weights once, not six times per moving strand.
        // The same curve drives the skin, both hair ends and their normals.
        const float rise=.79f+.19f*wag, sweepX=1-.73f*drive;
        const float bendX=side*(.14f*listen-.195f*play);
        const float slopeY=follow-.375f*drive-.36f*float(p.run)+.049f*listen-.16f*play;
        const float slopeZ=-.107f*float(p.run)-.209f*drive;
        const float vent=kit?0.f:1-.75f*drive, harness=kit&&!concert?1.f:0.f;
        auto lift=[&](const TailKnot& sample){
            return V{(rise*sample.rise-sample.bend)*sweepX+bendX*sample.square,
                     sample.y+(.105f*drive)*sample.arch+slopeY*sample.t,
                     sample.z+slopeZ*sample.t-vent*sample.vent-harness*sample.harness};
        };
        auto restPath=[&](const TailKnot& sample){
            float t=sample.t,arch=sample.arch;
            V up=lift(sample);
            if(standing)return up;
            V low{restSide*.732f*t,-.062f*arch+.207f*t,-.766f*t};
            float progress=t*t*(3-2*t);
            V snug{restSide*cheek*sample.snugX,-.034f-.096f*t+.041f*t*t*t,1.345f*progress};
            V parked{restSide*(sample.parkedX+extra*arch+wrist*t*t),-.107f*arch+(.055f*wag-.037f)*t,1.355f*progress};
            float clearance=.67f-.24f*restSide*(1-bed)+.21f*arch;
            V arc{restSide*clearance*t*sweep,.064f*arch*sweep,-.228f*t*sweep};
            if(kit){
                float pouch=restSide>0&&!concert?.069f:0.f;
                float x=restSide*(kit+extra+pouch)*sample.bypass;
                snug.x=x;parked.x=x;
                float back=.529f*sample.back;
                snug.z=.93f*t*t-back;
                parked.z=.91f*t*t-back;
                arc.x*=.55f;
                arc.z*=1.57f;
            }else{
                // Exit the back of the garment before turning alongside it.
                // Both poses keep the original nose-side resting point.
                float back=(.684f+.149f*(brush-1))*sample.back;
                float wide=restSide*(.109f+.12f*(width-1))*arch;
                snug.z-=back;parked.z-=back;low.z-=.18f*sample.back;
                snug.x+=wide;parked.x+=wide;
            }
            V q=up*(1-bed-seat)+low*(bed-curl)+snug*curl+parked*seat+arc;
            // Guide the raised sweep along a curved envelope in body space.
            // Leave the full strand length and thickness untouched.
            float z=q.z-.453f;
            float span=1.437f-(.275f-.074f*curl)*arch*brush;
            float dist=q.x*q.x+z*z;
            // Ease in at both the pose and the spatial boundary, so a
            // straightening brush cannot snap from clamped to free motion.
            if(dist>(span-.064f)*(span-.064f)){
                float radius=std::sqrt(dist),excess=radius-(span-.064f);
                float blend=excess<.128f?excess*excess/.256f:excess-.064f;
                float f=1-fold*blend/radius;q.x*=f;q.z=.453f+z*f;
            }
            return q;
        };
        // Once the brush has passed the hind legs, settle it beside the
        // rib cage. Keep the rear vent and leave room around a pannier.
        const float sleepFold=easeCut((float(p.sleep)-.57f)/.43f);
        const float snugness=sleepFold*(1-.51f*(width-1)-.21f*(brush-1));
        const bool pack=field||rescue;
        const float drawIn=pack?.084f:concert?.183f:noel?.129f:.17f;
        // Settle into the space beside the foreleg only after passing the
        // pack. The far side of the brush is free to fan out as it rests.
        const float nestRoom=sat(1.f-2.8f*std::max(0.f,width-1)-2.6f*std::max(0.f,brush-1)
                                    -1.8f*std::max(0.f,look.ratio(FoxStyle::Head)-1));
        const float restCoat=easeCut(float(p.sleep)*3.f);
        const float headRoom=sat((look.ratio(FoxStyle::Head)-1)*11.12f);
        auto tuck=[&](V q,float t,float reach){
            float sideFold=pack?easeCut((t-.47f)*3.6f):easeCut((t-.29f)*2.65f);
            float tipFold=pack?easeCut((t-.74f)*3.846f):easeCut((t-.68f)*3.125f);
            q.x-=restSide*snugness*(drawIn*sideFold+(pack?(rescue&&restSide<0?.228f:.303f):concert?.16f:.014f)*tipFold);
            q.y-=sleepFold*(.06f*sideFold+.013f*tipFold);
            if(winter && restSide<0){
                // The sling is on the opposite flank.
                float flank=sideFold*(1-tipFold);
                q.x-=restSide*.059f*snugness*flank;
                q.y+=.049f*sleepFold*flank;
            }
            float wrap=pack?easeCut((t-.725f)*3.65f):easeCut((t-.405f)*2.36f);
            const float close=pack?(restSide>0?.129f:.068f):concert?.052f:.021f;
            q.x-=restSide*sleepFold*nestRoom*close*wrap;
            q.y+=sleepFold*(pack?.01f:.004f)*wrap;
            if(pack){
                float middle=easeCut((t-.245f)*4.f)*(1-easeCut((t-.6f)*5.f));
                q.y-=sleepFold*(restSide>0?.087f:.042f)*middle;
                if(restSide>0)q.x-=sleepFold*.033f*middle;
            }else{
                float cushion=headRoom*sleepFold*easeCut((t-.47f)*2.98f);
                q.x+=restSide*.079f*cushion;
                q.y-=.042f*cushion;
                // Lay the bend down behind the ear before the tip settles.
                q.y-=sleepFold*.061f*easeCut((t-.18f)*5.f)*(1-easeCut((t-.46f)*4.f));
            }
            q.z+=reach*easeCut((t-.34f)*1.51515f);
            return q;
        };
        float reach=0;
        if(sleepFold>0){
            // Reinvest the shorter side sweep in the curl by the front paw.
            // Solve once per pose, never once per hair.
            constexpr int n=48;
            V rest[n+1];
            float length=0;
            auto distance=[](V v){return std::sqrt(v.dot(v));};
            for(int i=0;i<=n;++i){
                rest[i]=restPath(TailKnot(float(i)/n));
                if(i)length+=distance(rest[i]-rest[i-1]);
            }
            for(int pass=0;pass<4;++pass){
                float delta=length;
                V last=rest[0];
                for(int i=1;i<=n;++i){
                    V q=tuck(rest[i],float(i)/n,reach);
                    delta-=distance(q-last);last=q;
                }
                reach+=delta;
            }
        }
        auto path=[&](const TailKnot& sample){
            V q=restPath(sample);
            return sleepFold>0?tuck(q,sample.t,reach):q;
        };
        if(p.debug){
            V previous=f.o;
            for(int i=1;i<=6;i++){
                auto q=f.at(path(TailKnot(i/6.f)));joint(p,previous,q);previous=q;
            }
        }
        // Most bands are circular. They need just one transported frame
        // at a given t. The serrated tip still evaluates each distinct t.
        struct Section { V center,l,u; };
        auto section=[&](const TailPoint& q){
            // Walking and running do not need the folded rest-arc solver.
            if(standing){
                V forward=(lift(q.front)-lift(q.back)).unit();
                V l=forward.cross(V{0,.67f,.73f}).unit();
                return Section{lift(q.center),l,forward.cross(l)};
            }
            V forward=(path(q.front)-path(q.back)).unit();
            V l=forward.cross(V{0,.67f,.73f}).unit();
            return Section{path(q.center),l,forward.cross(l)};
        };
        auto surface=[&](const TailPoint& q,const Section& ring){
            float r=((.286f-.104f*curl-.065f*seat)*q.power+q.taper)*q.crease;
            V n=ring.l*q.cosine+ring.u*q.sine;
            Ink color=tint(q.color);
            if(look.pattern==2 || look.pattern==5){
                float band=sat(1.4f*cosWave((q.center.t-.39f)*27.f));
                color=blend(color,look.rgb[FoxStyle::Mark],.69f*band*sat((.66f-q.center.t)*8.f));
            }
            r*=look.ratio(FoxStyle::Tail);
            if(sleepFold>0){
                // Keep the sleeve-facing side flatter. Give the upper and
                // outward faces a soft undercoat with a fuller white end.
                const float t=q.center.t;
                float outward=restSide*n.x-.55f*n.z*easeCut((.75f-t)*4.f);
                float open=easeCut((outward+.58f*n.y+.18f)*1.38f);
                float lay=easeCut((.12f-outward)*1.64f);
                float bloom=easeCut((t-.136f)*3.55f);
                float plume=.67f+.49f*easeCut((t-.59f)*4.4f);
                // The down at the outside of the curve spreads behind the pouch.
                if(pack && restSide>0)open=std::max(open,easeCut((-n.y+.14f)*1.7f)
                    *easeCut((ring.center.x-.84f)*8.f));
                float volume=1-.88f*std::max(0.f,brush-1);
                r*=1+sleepFold*(bloom*open*plume*volume-.25f*lay*easeCut((t-.046f)*6.f));
            }
            V local=ring.center+n*r;
            if(restCoat>0 && kit && restSide<0){
                // Shape only the coat-facing surface around the radio and
                // hard case. A smooth clearance ends beyond their front edge.
                float front=rescue?.91f:concert?.71f:.68f;
                float band=easeCut((local.z+.128f)*6.f)*(1-easeCut((local.z-front)*6.f));
                float clearance=rescue?.722f-.08f*easeCut((local.z-.52f)*5.f):concert?.63f:.638f;
                float depth=local.x+width*clearance+.02f;
                if(depth>0)local.x-=restCoat*band*easeCut((q.center.t-.36f)*6.f)*
                    (depth<.04f?depth*depth/.08f:depth-.02f);
            }
            V point=f.at(local);
            if(sleepFold>0 && std::abs(point.x)>1.356f){
                // Soften the outermost tufts on wide custom builds, leaving
                // a margin for guard hair and the stroke on a small canvas.
                float over=std::abs(point.x)-1.356f;
                point.x-=std::copysign(sleepFold*over*over/(.188f+over),point.x);
            }
            return Vertex{point,shade(color,.7f*n.y-.28f*n.x+(.074f+.048f*sleepFold)*q.wave)};
        };
        static const auto form=[](){
            std::vector<TailPoint> samples;
            samples.reserve(21*25);
            for(int j=0;j<=20;j++)for(int k=0;k<=24;k++){
                float i=k*1.f/24,a=i*2*pi;
                float wave=sinWave(13*a+1.4f)+.5f*sinWave(7*a);
                constexpr float tipBands[]={.976f,.994f,1.f};
                float t=j>17?tipBands[j-18]:j/18.f+.05f*wave*std::max(0.f,1-std::abs(j-13)/4.f);
                samples.emplace_back(i,t,float(j));
            }
            return samples;
        }();
        auto v=form.data();
        float t=-1.f;
        Section ring{};
        loft<24>(20,[&](float,int){
            const auto& point=*v++;
            if(t!=point.center.t){
                t=point.center.t;
                ring=section(point);
            }
            return surface(point,ring);
        });
#ifdef FOX_MESH
        if(obj)return;
#endif
        auto draw=[&](const std::vector<TailHair>& layer){
            for(const auto& hair:layer){
                // Keep hair below the skirt seam and route the underlayer of the
                // utility harness out of the leather loops at the tail root.
                if(swimPin&&hair.start.center.t<.124f)continue;
                auto ringEnd=section(hair.end);
                Vertex b=surface(hair.start,section(hair.start)),e=surface(hair.end,ringEnd);
                V n=e.r-f.at(ringEnd.center);
                float growth=(.055f+.148f*hair.len)*look.ratio(FoxStyle::Fluff);
                // Guard hairs lie flat on the face of the plume that bears
                // against the pouch. Leave the outer silhouette untouched.
                if((field||rescue)&&side>0&&fold>0){
                    float inward=sat(-12.f*base.x.dot(n));
                    growth*=1-fold*inward;
                }else if(!kit){
                    float inward=sat(8.f*base.z.dot(n));
                    growth*=1-inward*sat((.76f-hair.start.center.t)*8.f);
                }
                float fan=hair.width;
                if(sleepFold>0){
                    // Fan out stable, tapered locks on the exposed edge.
                    // The resting pose and all levels of detail share the
                    // same fibres, so settling cannot pop in a new layer.
                    float t=hair.end.center.t;
                    float outside=restSide*base.x.dot(n)-.58f*base.z.dot(n)+.43f*base.y.dot(n);
                    float free=sleepFold*easeCut((outside+.012f)*8.f)*easeCut((t-.18f)*3.6f);
                    float press=sleepFold*easeCut((.042f-outside)*14.f);
                    growth*=1-press;
                    fan*=1-.67f*press;
                    float guard=hair.len*hair.len;
                    growth+=free*(.015f+.072f*guard+.041f*hair.val*guard)*std::min(1.16f,look.ratio(FoxStyle::Fluff));
                    fan*=1+free*(.22f+.36f*hair.val);
                }
                V end=e.r+n*growth;
                if((field||rescue)&&side>0&&fold>0){
                    // Keep the inner edge out of the satchel latch.
                    float distance=base.x.dot(end-f.o);
                    float pressure=sat((.737f-distance)*16.f)*sat((distance-.46f)*7.f);
                    float along=base.z.dot(end-f.o);
                    end=end+base.x*(.074f*pressure*fold*sat((along+.19f)*6.f));
                }
                if((field||rescue)&&hair.start.center.t<.287f){
                    float ease=sat((.287f-hair.start.center.t)*16.f);
                    end=end-base.z*(ease*.088f);
                }
                if(restCoat>0){
                    // The first centimetres leave the coat through a vent.
                    // Comb the roots back rather than through the hem.
                    float collar=easeCut((.245f-hair.start.center.t)*9.f)*restCoat;
                    if(collar>0){
                        b.r=b.r-base.z*(.067f*collar);
                        fan*=1-.68f*collar;
                    }
                    float cheek=easeCut((hair.end.center.t-.78f)*7.f)*restCoat;
                    if(cheek>0){
                        float inside=easeCut((.63f-restSide*base.x.dot(end-f.o))*9.f);
                        end=end+base.x*(restSide*.029f*cheek*inside);
                    }
                }
                float limit=std::max(std::abs(end.x),std::abs(end.y));
                if(limit>1.488f){
                    // Ease in at the viewport margin. Preserve tangential
                    // strands instead of cropping the plume to a straight line.
                    float d=limit-1.488f;
                    float pad=d<.088f?d*d/.176f:d-.044f;
                    end=end*(1-pad/limit);
                }
                // The projected root fans into a triangle. Comb its edges
                // together near the buckles even when the tip clears them.
                if(rescue&&side>0&&fold>0){
                    float x=base.x.dot(b.r-f.o),z=base.z.dot(b.r-f.o);
                    fan*=1-.75f*fold*sat((.96f-x)*13.f)*sat((z+.11f)*9.f);
                }
                if(sleepFold>0){
                    float lock=(hair.val-.45f)*sleepFold;
                    b.c=shade(b.c,.28f*lock);
                    e.c=shade(e.c,.50f*lock);
                }
                fibre(b.r,end,b.c,
                      blend(e.c,hair.val>.28f?tip:tint(0x9e5266),.16f+.21f*hair.val),fan);
            }
        };
        static const auto fine=tailLayer(0,75);
        draw(fine);
        if(w>=260){
            static const auto medium=tailLayer(75,276);
            draw(medium);
        }
        if(w>=450){
            static const auto detail=tailLayer(276,1220);
            draw(detail);
        }
    }
    // Local cloth coordinates. Marks and seams are projected through the same
    // panel as the cloth, including during a gallop and the settling motion.
    template<int N,class F>void patch(int rows,F point){
        loft<N>(rows,[&](float t,int j){return point(t,float(j)/rows);});
    }
    // Sample a fixed patch in its local chart once, then use the normal
    // render path for its posed vertices. Geometry and draw order stay shared
    // between the software renderer, Direct3D and OBJ export.
    template<int N,int Rows,class T>struct Pattern {
        T points[(N+1)*(Rows+1)];
        template<class F>void sample(F vertex){
            auto out=points;
            for(int j=0;j<=Rows;j++)for(int i=0;i<=N;i++)
                *out++=vertex(i*1.f/N,float(j)/Rows);
        }
        template<class F>void draw(Cub& dst,F place)const{
            auto next=points;
            dst.loft<N>(Rows,[&](float,int){return place(*next++);});
        }
    };
    #include "roll-fit.hpp"
    void cape(const Pose& p,float chest,float hip,float roll){
        // Default outfit: open white field cape, slate lining, stand-up hood,
        // paired tabs, red front seams and the right-sleeve shield.
        constexpr Ink cloth=0xfffbfa, lining=0x827f94, seam=0xb7b5c4,
                      scarlet=0xd53142, bright=0xff4751;
        // As the shoulders lower, gather the bib panel above the wrist
        // rather than leaving the leading edge down across the raised paws.
        const float gather=sat(1.24f*p.stretch+p.lie+.48f*p.walk+.44f*p.rock+.37f*p.curious+.32f*p.pounce+.19f*p.brake);
        clinicClosure(chest,gather);
        fieldPart("Clinic_Cape");
        // The deep teal inset remains visible only in the opening.
        auto placket=[&](float u,float v){
            float x=(2*u-1)*(1.f-.39f*roll);
            return Vertex{base.at({x*.075f,chest+.13f-(.295f-.15f*gather)*v,.781f-.036f*x*x-.035f*v*v}),
                          std::abs(x)<.1f?0x678aa7u:0x30506au};
        };
        patch<6>(6,placket);
        // Turn each open edge of the facing over the shoulder and stitch
        // it inside the chest. Start at the exact animated edge vertices,
        // including the centre zip. The turn stays in the local cloth frame.
        auto turnIn=[&](Vertex edge,int j,int top){
            if(!j)return edge;
            float t=j*.25f;
            V seam=base.at({0,chest+(top?.046f:-.048f),.292f});
            V radial=edge.r-seam;
            float curl=sinWave(.5f*pi*t);
            edge.r=edge.r-radial*(.54f*t*t)+base.y*((top?1.f:-1.f)*.012f*curl*(1-t));
            edge.c=blend(edge.c,lining,.36f*curl+.52f*t);
            return edge;
        };
        for(int end:{0,1}){
            Vertex rim[7];
            for(int i=0;i<=6;i++)rim[i]=placket(i/6.f,float(end));
            loft<6>(4,[&](float u,int j){return turnIn(rim[int(u*6+.5f)],j,!end);});
        }
        // The inner lining, outer cloth and both sides all share the same
        // angular sample. Solve each pleat once per frame in local space,
        // applying the actual material thickness before the final transform.
        struct DrapePoint { V outer,inner; Ink left,right; float sn,weight,t; };
        auto edge=[&](float t){
            return 1.85f+.124f*cosWave(2.5f*t)-.041f*cosWave(17*t)-.082f*float(p.cape)*t;
        };
        auto drape=[&](float t,float a,bool rim){
            float c=cosWave(a),sn=sinWave(a),slope=sat(1.4f*sn);
            float corrugation=cosWave(19*t+.95f*a),pleat=cosWave(30*t-a);
            float ripple=corrugation+.45f*pleat;
            float fold=.016f*ripple*slope*slope+.014f*cosWave(8*a+.7f)*t;
            float radius=.404f+.042f*t+.041f*slope*slope+fold;
            float h=chest*(1-t)+hip*t+.026f;
            auto at=[&](float b){
                float y=h+c*b-.093f*t*t+.209f*float(p.cape)*t*t
                        -.044f*sn*sn*slope+.016f*cosWave(5*a)*t;
                float z=.448f-.887f*t-.127f*float(p.cape)*t
                        +.078f*(1-c)*t+.032f*cosWave(7*a)*t+.061f*(1-t)*sn;
                return V{b,y,z};
            };
            float crease=.47f-.38f*corrugation-.17f*pleat;
            float tone=.027f+.171f*(1-c)+.49f*crease*sn*sn;
            return DrapePoint{at(radius),at(radius-.024f),
                              rim?0xcfced9u:blend(cloth,0xadaec4,tone-.065f),
                              rim?0xcfced9u:blend(cloth,0xadaec4,tone+.065f),sn,sn*sn*(1-t)*(1-t),t};
        };
        DrapePoint shell[15][19],hem[19];
        for(int j=0;j<=14;++j){
            float t=float(j)/14,angle=edge(t);
            for(int i=0;i<=18;++i)shell[j][i]=drape(t,(i*1.f/18)*angle,i==18);
        }
        // The long edge has 18 intervals, while the cloth has 14 along its
        // length. Keep its separate samples instead of interpolating them.
        for(int i=0;i<=18;++i){
            float t=i*1.f/18;
            hem[i]=drape(t,edge(t),true);
        }
        for(float s:{-1.f,1.f}){
            float lift=(s*p.side>0?p.greet+.39*p.curious:0)+(s>0?p.left:p.right)*.44;
            auto placed=[&](const DrapePoint& q,int inner,Ink color){
                float shift=lift*q.weight;
                V v=inner?q.inner:q.outer;
                V r=shoulderFold({s*q.sn*(v.x+.052f*shift),v.y+.096f*shift,v.z},float(p.rollFold),chest);
                // Turn the front selvedge down under the hood lining.
                float tuck=roll*easeCut(1.f-q.t*5.f)*easeCut((v.y-chest-.02f)*3.6f);
                r.y-=.137f*tuck;
                r.z-=.069f*tuck;
                return Vertex{base.at(r),color};
            };
            for(int inner:{0,1}){
                loft<18>(14,[&](float u,int j){
                    auto& q=shell[j][int(u*18+.5f)];
                    return placed(q,inner,inner?lining:s<0?q.left:q.right);
                });
            }
            for(int end:{0,1,2})loft<18>(1,[&](float u,int j){
                int k=int(u*18+.5f);
                const auto& q=end==2?hem[k]:shell[end*14][k];
                return placed(q,j,j?lining:seam);
            });
            if(s<0){
                // The shoulder field follows the bending cloth, but its
                // angular samples and pleat profile stay fixed in the sleeve.
                struct Mark {
                    float sn,b,t,rise,drop,slope,ripple,back,fold,side,flare,weight;
                    Ink color;
                };
                struct Badge {
                    Pattern<10,6,Mark> border[3];
                    Pattern<4,4,Mark> cross[2];
                    Pattern<6,2,Mark> band;
                    Pattern<1,1,Mark> strokes[3];
                    Badge(){
                        auto mark=[](float u,float v,float d,Ink color){
                            float a=1.122f+.558f*v,t=.583f+.141f*u;
                            float c=cosWave(a),sn=sinWave(a),slope=sat(1.4f*sn);
                            float ripple=cosWave(19*t+.95f*a)+.45f*cosWave(30*t-a);
                            float fold=.016f*ripple*slope*slope+.014f*cosWave(8*a+.7f)*t;
                            float b=.404f+.042f*t+.041f*slope*slope+fold+(.009f+d);
                            return Mark{sn,b,t,c*b,.093f*t*t,.044f*sn*sn*slope,.016f*cosWave(5*a)*t,
                                        .448f-.887f*t,.078f*(1-c)*t,.032f*cosWave(7*a)*t,.061f*(1-t)*sn,sn*sn*(1-t)*(1-t),color};
                        };
                        for(int k=0;k<3;k++){
                            float scale=1.f-k*.086f;
                            border[k].sample([&](float u,float v){
                                u=2*u-1;
                                float y=-.50f+v*(1.06f-.223f*std::abs(u));
                                return mark(u*(1-.113f*v)*scale,y*scale,.004f*k,k==1?cloth:scarlet);
                            });
                        }
                        for(int k=0;k<2;k++)cross[k].sample([&](float u,float v){
                            return mark((2*u-1)*(k?.524f:.174f),(2*v-1)*(k?.085f:.254f)-.045f,.015f,cloth);
                        });
                        band.sample([&](float u,float v){
                            return mark((2*u-1)*.64f,-.706f+.123f*v,0,scarlet);
                        });
                        for(int k=-1;k<=1;k++)strokes[k+1].sample([&](float u,float v){
                            return mark(k*.293f+.129f*(u-.5f)+.067f*v,-.673f+.061f*v,.005f,cloth);
                        });
                    }
                };
                static const Badge badge;
                auto mount=[&](const Mark& m){
                    float h=chest*(1-m.t)+hip*m.t+.026f;
                    float y=h+m.rise-m.drop+.209f*float(p.cape)*m.t*m.t-m.slope+m.ripple;
                    float z=m.back-.127f*float(p.cape)*m.t+m.fold+m.side+m.flare;
                    float shift=lift*m.weight;
                    V cloth=shoulderFold({-m.sn*(m.b+.052f*shift),y+.096f*shift,z},float(p.rollFold),chest);
                    return Vertex{base.at(cloth),m.color};
                };
                // Turn the embroidered edge into the sleeve so there is
                // no air gap along the silhouette when viewed edge-on.
                auto stitch=[&](Mark m,int j){
                    if(j)m.b-=.023f;
                    return mount(m);
                };
                for(int end:{0,1}){
                    loft<10>(1,[&](float u,int j){
                        return stitch(badge.border[0].points[66*end+int(u*10+.5f)],j);
                    });
                    loft<6>(1,[&](float u,int j){
                        return stitch(badge.border[0].points[10*end+11*int(u*6+.5f)],j);
                    });
                }
                for(auto& a:badge.border)a.draw(*this,mount);
                for(auto& a:badge.cross)a.draw(*this,mount);
                badge.band.draw(*this,mount);
                for(auto& a:badge.strokes)a.draw(*this,mount);
            }
            // The hood, front panels and pointed tabs move with the chest.
            // Keep vertical terms separate to preserve rounding at the seams.
            struct Pin {float x,z; Ink color; float y0,y1,y2,y3=0,y4=0; V rolled{};};
            struct Collar {
                Pattern<16,6,Pin> front;
                Pattern<2,6,Pin> trim;
                Pattern<18,8,Pin> hood;
                Pattern<6,5,Pin> lapel;
                Pattern<2,2,Pin> cross[2][2];
                Collar(){
                    // The underside of the cape is exposed on a roll. Wrap the
                    // placket and piping around the chest as a single pattern.
                    auto facing=[](float u,float v,float offset){
                        float a=.096f+1.38f*u;
                        float y=.13f-.27f*v+(.089f*v+.042f)*u;
                        float rad=.417f+.018f*u-.007f*v+offset;
                        return V{rad*sinWave(a),y,.46f+(.315f+.035f*u+offset)*cosWave(a)-.035f*v*v*(1-u)};
                    };
                    auto panel=[&](float u,float v,float lift,Ink color){
                        float a=.125f+.051f*v+u*1.305f;
                        float b=.318f+.111f*u+.031f*v;
                        float x=b*sinWave(a);
                        float z=.466f+.33f*cosWave(a)+.014f*v-.033f*v*v+.015f*cosWave(10*u);
                        return Pin{x+lift*sinWave(a),z+lift*cosWave(a),color,.18f,-.354f*v,.198f*u*v,-.048f*u,0,facing(u,v,lift)};
                    };
                    front.sample([&](float u,float v){
                        Ink c=blend(cloth,seam,.125f+.093f*v-.12f*cosWave(10*u));
                        return panel(u,v,0,u==0?seam:c);
                    });
                    trim.sample([&](float u,float v){
                        return panel(.42f+.072f*u,.126f+.826f*v,.009f,u==0?scarlet:bright);
                    });
                    hood.sample([](float u,float v){
                        constexpr float r[]={.321f,.331f,.36f,.41f,.49f,.507f,.484f,.436f,.35f};
                        constexpr float h[]={-.069f,.03f,.123f,.15f,.116f,.053f,-.008f,-.089f,-.067f};
                        constexpr Ink colors[]={0x686579,lining,0xb5b6c4,seam,cloth,0xeeeef6,0xcecfde,0xb8b7c9,lining};
                        int j=int(v*8+.5f);
                        float a=2.24f*u;
                        float radius=r[j]+.014f*cosWave(8*a);
                        float z=.47f-radius*cosWave(a)*.84f;
                        return Pin{radius*sinWave(a),z,colors[j],.381f,-.215f*u*u,-.121f*u,
                                   h[j]*(1-.44f*u),.041f*cosWave(5*a+.31f)*u};
                    });
                    auto tab=[&](float u,float v,float lift,Ink col){
                        float x=.391f-.09f*v+u*(.105f-.032f*v)+.42f*lift;
                        float z=.693f+.127f*v-.059f*u+.024f*sinWave(pi*v)+lift;
                        return Pin{x,z,col,.209f,-.184f*v,.064f*std::abs(u)*v,-.021f*u,0,
                                   facing(.296f-.044f*v+u*(.119f-.019f*v),.121f+.772f*v-.044f*std::abs(u),.009f+lift)};
                    };
                    lapel.sample([&](float u,float v){
                        return tab(2*u-1,v,0,blend(cloth,seam,.01f+.15f*v+.27f*u));
                    });
                    for(int band:{0,1})for(int k:{0,1})cross[band][k].sample([&](float u,float v){
                        float dx=(k?.44f:.157f)-band*.076f,dy=(k?.069f:.201f)-band*.035f;
                        return tab((2*u-1)*dx,.55f+(2*v-1)*dy,.005f+.003f*band,band?cloth:scarlet);
                    });
                }
            };
            static const Collar collar;
            auto pin=[&](const Pin& q){
                float y=chest+q.y0+q.y1+q.y2+q.y3+q.y4;
                // Gather the lapel up and away with the same arm that
                // raises the cloth. Trim and embroidery follow the panel.
                float pull=sat(lift)*sat((q.x-.07f)*3.2f)*sat((q.z-.34f)*3.f);
                y+=gather*sat((chest+.18f-y)*2.83f)*sat((q.z-.42f)*5.f)*.213f;
                V r=shoulderFold({s*(q.x-.069f*pull),y+.133f*pull,q.z-.088f*pull},float(p.rollFold),chest);
                // The hood alone uses the zero-initialized facing point.
                if(roll>0 && q.rolled.z==0){
                    // Turn the open ends of the hood in behind the lapel,
                    // and gently relax the flared hood rim closer to the rolled neck.
                    float fold=roll*easeCut((q.z-.36f)*3.f);
                    // Tuck the hood underneath the rigid clip on the right
                    // shoulder, fading the tuck out along the back seam.
                    float under=s<0?roll*easeCut((q.x-.24f)*7.f)*easeCut((q.z-.07f)*7.f):0.f;
                    float relax=roll*(1-fold)*(1-under)*easeCut((q.y0+q.y1+q.y2+q.y3+q.y4-.12f)*3.2f)
                                    *(.11f+.10f*sat((look.ratio(FoxStyle::Width)-.9f)*4.5f));
                    r.x*=1-.23f*fold-.15f*under-relax;
                    r.z-=.13f*fold-.025f*relax;
                    r.y+=.10f*fold-.035f*relax;
                }else if(roll>0){
                    V target=shoulderFold({s*q.rolled.x,chest+q.rolled.y,q.rolled.z},float(p.rollFold)*.38f,chest);
                    r=r+(target-r)*roll;
                }
                return Vertex{base.at(r),q.color};
            };
            collar.front.draw(*this,pin);
            for(int end:{0,1}){
                Vertex rim[17];
                for(int i=0;i<=16;i++)rim[i]=pin(collar.front.points[17*6*end+i]);
                loft<16>(4,[&](float u,int j){return turnIn(rim[int(u*16+.5f)],j,!end);});
            }
            collar.trim.draw(*this,pin);
            collar.hood.draw(*this,pin);
            // Join the inner edge of the hood to a shallow rolled neck binding
            // lit with world-space normals instead of a deep unlit grey bowl.
            if(roll>.001f){
                V socket=base.at({0,chest+.142f,.425f});
                V tipPt=neckAnchor();
                V axis=(tipPt-socket).unit(),wide=base.y.cross(axis).unit(),up=axis.cross(wide);
                float neckR=.198f*(.65f*look.ratio(FoxStyle::Width)+.35f*look.ratio(FoxStyle::Head));
                struct Rim {V hem,join,normal;float light;};
                Rim rim[19];
                for(int i=0;i<=18;i++){
                    float a=2.24f*i/18.f;
                    V normal=(wide*(s*sinWave(a))+up*cosWave(a)).unit();
                    V edge=pin(collar.hood.points[38+i]).r;
                    V join=socket+(tipPt-socket)*.18f+normal*neckR;
                    V wn=(normal*.55f+axis*.83f).unit();
                    rim[i]={edge,join,normal,.48f*wn.y-.24f*wn.x+.42f*wn.z-.30f};
                }
                loft<18>(7,[&](float u,int j){
                    auto q=rim[int(18*u+.5f)];
                    float t=j/7.f;
                    float arc=sinWave(pi*t),crown=.028f*arc;
                    V r=q.hem+(q.join-q.hem)*t+(q.normal+axis*.55f)*crown;
                    Ink fabric=shade(blend(0xd4d4e0,0xefeff6,arc),q.light);
                    return Vertex{q.hem+(r-q.hem)*roll,fabric};
                });
            }
            collar.lapel.draw(*this,pin);
            for(auto& band:collar.cross)for(auto& stitch:band)stitch.draw(*this,pin);
            fieldPart(s>0?"Clinic_Card":"Clinic_YellowPass");
            // Use the local drape for both fasteners. Fit the backing to
            // a patch, not a single pleat which may turn through the card.
            // Move the clip with the fold to the flat part of the side panel.
            float at=s>0?.40f:.217f+.018f*roll;
            float angle=1.347f-(s<0?.115f*roll:0.f);
            auto mount=[&](float t,float a){return placed(drape(t,a,false),0,0).r;};
            V middle=mount(at,angle);
            V along=(mount(at+.11f,angle)-mount(at-.11f,angle))*s;
            V up=mount(at,angle-.199f)-mount(at,angle+.199f);
            V normal=along.cross(up).unit();
            V across=up.cross(normal).unit();
            Frame f{middle+normal*(s>0?.033f:.029f-.005f*roll),across,normal.cross(across),normal};
            f=f.roll((s>0?.05f:.193f)+.042f*float(p.hat));
            // Back the spring clip with a folded cloth keeper. The
            // pass remains flat even where the fabric curves beneath it.
            pocket(f.shift({0,s>0?.042f:.070f,-.026f}),.021f,.023f,.025f,0x9696a5,0x787986);
            clinicalBadge(f,s>0);
            fieldPart("Clinic_Cape");
        }
    }
    // A continuous section from the shoulder to the sole. The front half
    // samples four toe arches, the back half turns smoothly around the heel.
    void limb(V root, V knee, Frame foot, bool front, bool winter, float load, float reach, float press,float settle){
        constexpr int sides=32;
        const V wrist=foot.at({0,.109f,-.047f});
        float width=(front?1.f:.93f)*(.884f+.049f*load+.048f*press);
        // Bend through the elbow. A rounded corner keeps the inside of
        // the cuff from folding inside out when the fox lifts its wrist.
        V upper=root-knee,lower=knee-wrist;
        const float foreBrace=front&&lean>0?lean*easeCut((.137f-lower.y)*7.f)*easeCut((-.123f-lower.z)*4.f):0.f;
        auto section=[&](float t,bool pawJoint=false){
            float u=2*t-1,k=sat((u+.39f)/.78f);
            float corner=std::max(0.f,u-.39f)+.39f*k*k;
            V center=root-upper*(2*t)+(upper-lower)*corner;
            // The last forearm section must approach the top of the
            // planted paw from above even when the elbow is below the pad.
            float bend=pawJoint?foreBrace:0.f;
            float turn=sat((t-.74f)/.26f);
            if(bend>0){
                float knuckle=easeCut((t-.49f)*3.02f);
                center.y+=.053f*bend*knuckle*easeCut((1.f-t)*6.5f);
                turn+=bend*(easeCut((t-.58f)*2.92f)-turn);
            }
            V up=(upper*(1-k)+lower*k).unit();
            up=(up*(1-turn)+foot.y*turn).unit();
            V sideways=X*(1-turn)+foot.x*turn;
            V x=(sideways-up*sideways.dot(up)).unit();
            return Frame{center,x,up,x.cross(up)};
        };
        if(field){
            fieldLimb(root.x>0?1.f:-1.f,section,foot,front,width,load,reach,press,settle);
            return;
        }
        if(swimPin&&!front&&root.x>0)swimRibbon(section,1.f);
        if(swimPin&&front){
            // Move the short bound armhole with the forearm. The dark inset
            // replaces the hidden upper leg instead of clipping at the torso.
            Frame rings[11];
            constexpr float heights[]={-.13f,-.05f,.095f,.16f,.245f,.33f,.395f,.412f,.437f,.453f,.462f};
            for(int i=0;i<11;i++)rings[i]=joinField(base,section(heights[i]));
            loft<28>(10,[&](float t,int j){
                constexpr float w[]={.07f,.135f,.161f,.168f,.166f,.165f,.164f,.168f,.165f,.16f,.128f};
                float a=t*2*pi;
                Ink color=j==7||j==8?0xffce4cu:0x231f2b;
                return Vertex{rings[j].at({w[j]*cosWave(a),0,w[j]*sinWave(a)}),
                    shade(color,.24f*sinWave(a)-.21f*cosWave(a))};
            });
        }
        if(concert){
            if(front)concertSleeve(root.x>0?1.f:-1.f,section,reach);
            fieldPart(front?"Fox_Forepaws":"Fox_Hindpaws");
        }
        if(rescue){
            float side=root.x>0?1.f:-1.f;
            if(!front){
                rescueShoe(side,section,foot,width,load);
                return;
            }
            rescueSleeve(side,section,reach);
            fieldPart("Fox_Forepaws");
        }
        // Build each section frame once. Inner elbow folds get less fabric.
        const bool sleeved=winter&&front;
        if(sleeved&&qipao)silkSleeve(root.x>0?1.f:-1.f,section,reach);
        if(sleeved&&noel)noelSleeve(root.x>0?1.f:-1.f,section,reach);
#ifdef FOX_MESH
        if(noel||qipao)fieldPart(front?"Fox_Forepaws":"Fox_Hindpaws");
#endif
        if(sleeved&&!rescue&&!noel&&!qipao)
            varsitySleeve(root.x<0?-1.f:1.f,section,reach);
        static constexpr float where[]={-.20f,-.126f,.042f,.247f,.377f,.49f,.663f,.839f};
        // The knit replaces six rows. All its guard hairs start at row six
        // or later, so the same start applies to sections and to the mesh.
        const int first=sleeved?(qipao?4:6):front&&(swimPin||concert)?4:0;
        Frame cuts[8];
        for(int j=first;j<8;j++)cuts[j]=section(where[j],true);
        struct Paw {
            // The outside of the foreleg follows the sleeve. Keep a shared
            // local chart for all four legs, including their sampled guard hairs.
            struct Toe { float x,y,w,depth,lift,tuck,shade0,shade1; Ink c; };
            Vertex leg[8][sides];
            Toe toe[10][sides];
            explicit Paw(bool front){
                for(int h=0;h<sides;++h){
                    float a=h<20?(h-10)*pi/20:pi*.5f+(h-20)*pi/12;
                    // Five samples per toe plus the shared valley.
                    static constexpr float span[]={0,.080f,.195f,.318f,.427f,.502f,.587f,.707f,.837f,.950f,1.f};
                    float x=h<20?span[std::abs(h-10)]*(h<10?-1:1):sinWave(a);
                    float z=h<20?std::sqrt(std::max(0.f,1-x*x)):cosWave(a);
                    float edge=std::abs(x), fur=.5f*sinWave(a*7)+.5f*cosWave(a*11);
                    for(int j=0;j<8;++j){
                        constexpr float radius[]={0,.095f,.146f,.151f,.144f,.137f,.119f,.107f};
                        constexpr float rear[]={0,.099f,.134f,.144f,.143f,.131f,.103f,.085f};
                        float t=where[j],r=front?radius[j]:rear[j];
                        V q{x*r,0,z*(front?.965f:1.052f)*r};
                        Ink c=blend(petal,rose,sat((t+.14f)*1.73f));
                        c=blend(c,0xffdfd5,(t-.55f)*2.6f+.09f*fur);
                        Ink lit=shade(c,-.22f*x-.34f*edge*edge+.19f*z-.14f-.09f*fur);
                        // Match the rump's pink at the top of the haunch. Let the
                        // cooler shadow develop under the belly, away from the join.
                        if(!front)lit=blend(lit,rose,.83f*sat((.60f-t)*3.8f));
                        leg[j][h]={q,j?lit:rose};
                    }
                    for(int j=8;j<=17;++j){
                        // Height, half width, rear and forward extent, toe relief, shadow.
                        struct Section{float y,w,back,fore,lobe,ao;};
                        static constexpr Section rows[]={
                            {.109f,.109f,-.14f,.048f,0,0},
                            {.079f,.113f,-.14f,.071f,0,0},
                            {.056f,.121f,-.139f,.102f,0,0},
                            {.034f,.125f,-.134f,.131f,.09f,.02f},
                            {.012f,.128f,-.128f,.153f,.35f,.155f},
                            {-.016f,.130f,-.114f,.164f,.87f,.92f},
                            {-.043f,.123f,-.098f,.162f,.85f,.94f},
                            {-.065f,.111f,-.082f,.149f,.65f,.61f},
                            {-.078f,.087f,-.060f,.116f,.15f,.14f},
                            {-.079f,0,.020f,.020f,0,0}
                        };
                        auto r=rows[j-8];
                        constexpr float arches[]={0,.63f,.987f,.976f,.64f};
                        float hump=h<20?arches[h%5]:0.f;
                        float valley=(h>0&&h<20)?(1-hump)*(1-hump):0.f;
                        float lift=r.lobe*hump;
                        float depth=.5f*(r.back+r.fore+(r.fore-r.back)*z)+.015f*lift-.006f*valley*r.lobe
                                +.011f*r.lobe*sat(z*2)*(1-2.5f*edge*edge);
                        float tuck=sat((12-j)*.25f);
                        Ink c=blend(0xffbfc5,0xfff8e8,sat(.182f*(j-8)+.176f+.119f*fur));
                        c=blend(c,0xffcab9,sat((j-14)*.19f));
                        c=blend(c,0xbd755e,.344f*valley*r.ao);
                        toe[j-8][h]={x,r.y,r.w,depth,lift,tuck,.41f*edge*edge+.17f*x,.134f*(j-11),c};
                    }
                }
            }
        };
        static const Paw fore(true),hind(false);
        const auto& paw=front?fore:hind;
        auto ring=[&](int h,int j){
            if(j<8){
                const auto& sample=paw.leg[j][h];
                Ink col=tint(sample.c);
                if(ankleFold>0 && first==0 && j<7){
                    // Let the shading roll off gradually at the haunch and
                    // shoulder instead of leaving a dark notch above the paw.
                    float weight=ankleFold*easeCut((.69f-where[j])*3.4f);
                    col=blend(col,tint(front?0xffc6cd:0xffb8c6),.67f*weight);
                }
                return Vertex{base.at(cuts[j].at(sample.r)),col};
            }
            const auto& a=paw.toe[j-8][h];
            float y=a.y*(1+.13f*(1-load)-.111f*press)+.006f*a.lift;
            V q=foot.at({a.w*width*a.x-.005f*a.tuck*(root.x<0?-1:1),y,a.depth});
            float shadow=a.shade0+.12f*sat(-a.x*root.x*6.f);
            return Vertex{base.at(q),j==17?0xefbbbau:shade(tint(a.c),.24f-shadow-a.shade1+.16f*a.lift)};
        };
        // The entire ring, including the seam, is shared by the loft and the
        // near-field guard hairs. Preserve both transforms and the toe shader
        // exactly. A fibre only reads the current limb's current posed mesh.
        constexpr int pitch=sides+1;
        Vertex posed[18*pitch];
        for(int j=first;j<=17;++j){
            Vertex* row=posed+j*pitch;
            for(int h=0;h<sides;++h)row[h]=ring(h,j);
            row[sides]=row[0];
        }
        const Vertex* next=posed+first*pitch;
        loft<sides,1>(17-first,[&](float,int){return *next++;});
        // Pads sit just below the sole. The two leading beans sit further
        // forward, leaving a crescent of fur around the metacarpal pad.
        Frame sole{base.at(foot.o),base.at(foot.x)-base.o,base.at(foot.y)-base.o,base.at(foot.z)-base.o};
        float under=-.064f-.010f*(1-load)-.015f*reach+.012f*press;
        // A curled paw carries no load. Its pads need to follow the outer
        // sole instead of resting inside the compressed toe mesh.
        under+=ankleFold*(-.080f*(1+.13f*(1-load)-.111f*press)-under);
        for(float s:{-1.f,1.f}){
            oval(sole.shift({s*.028f*width,under,.089f+.003f*s}).yaw(-s*.163f),{},{.022f*width,.012f,.028f},0xcd677c,false,0xffafaf);
            oval(sole.shift({s*.077f*width,under+.005f,.052f-.003f*s}).yaw(-s*.37f),{},{.020f*width,.012f,.026f},0xcd677c,false,0xffb5b3);
        }
        struct Pad {
            float radius,sine,depth;
            Ink color;
        };
        static const auto pad=[](){
            std::vector<Pad> out;
            out.reserve(25*5);
            for(int j=0;j<=4;++j)for(int k=0;k<=24;++k){
                float i=k*1.f/24, a=2*pi*i;
                constexpr float profile[]={.71f,1,.89f,.57f,0};
                float r=profile[j]*(1+.175f*cosWave(a*3)-.049f*cosWave(a*6));
                Ink c=blend(0xc06279,0xffb6ae,(j-1)*.363f);
                out.push_back({.065f*r,sinWave(a),-.012f+.048f*r*cosWave(a),shade(c,-.19f*r*sinWave(a))});
            }
            return out;
        }();
        auto point=pad.data();
        loft<24>(4,[&](float,int j){
            auto a=*point++;
            V q{a.radius*width*a.sine,under+.007f-.006f*j,a.depth};
            return Vertex{sole.at(q),a.color};
        });
#ifdef FOX_MESH
        if(obj)return;
#endif
        // Sampling topology is independent of gait, camera and style. Do the
        // original floating-point rounding separately for each neighbour, in
        // particular u + 1 - 1/sides at the wrap. Store no posed coordinates.
        struct Roots {
            struct Seed { int at,plus,minus; float fraction,along,lift,highlight; };
            Seed data[104];
            explicit Roots(int start){
                auto column=[](float i){return int(i*sides+.5f)%sides;};
                for(int i=0;i<104;++i){
                    float u=random01(131*i+11),length=random01(131*i+23);
                    int j=start+int(random01(131*i+9)*(12-start));
                    data[i]={j*pitch+column(u),j*pitch+column(u+1.f/sides),
                             j*pitch+column(u+1.f-1.f/sides),random01(131*i+53),
                             .016f+.022f*length,.002f+.005f*length,.19f+.49f*length};
                }
            }
        };
        static const Roots rear(3),bare(8),knit(9);
        const Roots& roots=front?((winter||swimPin)?knit:bare):rear;
        int hairs=w>=450?104:w>=260?34:11;
        for(int i=0;i<hairs;++i){
            const auto& h=roots.data[i];
            const Vertex& a=posed[h.at];
            const Vertex& b=posed[h.at+pitch];
            V d=(b.r-a.r).unit();
            V across=posed[h.plus].r-posed[h.minus].r;
            V normal=d.cross(across).unit();
            V point=a.r+(b.r-a.r)*h.fraction;
            fibre(point,point+d*h.along+normal*h.lift,
                  blend(a.c,b.c,h.fraction),blend(b.c,tip,h.highlight),w>=450?.0044f:.009f);
        }
    }
    static void joint(const Pose& p,V a,V b){
        if(p.debug&&p.debug->count<32)
            p.debug->lines[p.debug->count++]={a.x,a.y,b.x,b.y};
    }
    // The gap between the paws follows the width of the forequarters. It
    // stays open at full squeeze, including when the outfit has thick cuffs.
    static V embraceCenter(const Pose& p,float s){
        float squeeze=p.squeeze,clasp=p.clasp;
        float spread=.227f-.074f*clasp-.008f*squeeze;
        float width=p.style.ratio(FoxStyle::Width);
        float x=spread/std::min(1.f,width);
        return {s*x,.086f,.937f+.039f*clasp-.012f*squeeze+.042f*s*float(p.side)};
    }
    void legs(const Pose& p,float chest,float hip,bool winter,const Stride& stride){
        for(float s:{-1.f,1.f})for(int j=0;j<2;j++){
            bool front=j==0;
            float reach=front?(s>0?p.left:p.right):0;
            float gait=sat(p.walk*(1-p.lie-p.sit));
            Footfall paw=stride.paw(front,s>0);
            // A tapping forepaw switches from locomotion to a reach.
            // Adding both arcs drives it through the muzzle on a hard turn.
            float carry=1-reach;
            float fwd=gait*paw.forward*carry,up=gait*paw.lift*carry*carry;
            float height=front?chest:hip;
            bool nearSide=s*p.side>0;
            float greet=front&&nearSide?float(p.greet):0;
            float curious=front&&nearSide?float(p.curious):0;
            float wave=greet*p.wave;
            float press=front?sat(p.brake+.68f*p.rock):0.f;
            float z=(front?.384f:-.394f)+(front?-.009f:.059f)*s*(1-gait);
            V root{s*(front?(winter?.243f:concert?.255f:.198f):.167f),height,z};
            if(winter&&!field&&!rescue&&!noel&&!qipao)fieldPart(front?"Fox_Forepaws":"Fox_Hindpaws");
            if(front)root.x-=p.side*(.047f*p.greet+.026f*p.curious);
            float airborne=sat(8.5f*up+1.45f*reach+greet+curious);
            float roll=s*(.03f*airborne+.125f*reach+.274f*greet-.489f*wave-.21f*curious);
            float both=p.left*p.right;
            float fold=.303f*curious+.32f*float(p.drag)*reach;
            float angle=reach*(1.252f+.401f*reach+.104f*s*both)+gait*paw.pitch*(1-reach)
                        +1.653f*greet+.534f*wave-fold;
            // Allow for both forepaws at full load, including the glove welts.
            V center{s*((front?.139f:.151f)+.037f*float(p.brake)+reach*.132f),
                .086f+up+reach*(.350f+.042f*float(p.drag)+.029f*s*both),
                z+fwd+reach*(.451f+.039f*s*both)+(front?.148f+.175f*float(p.lie)+.338f*float(p.stretch)+.105f*float(p.brake):
                    -.085f+.261f*float(p.sit)+.14f*float(p.lie)-.113f*float(p.stretch))};
            if(front){
                center.x+=s*(.225f*curious+.039f*float(p.stretch)+.031f*press+.021f*float(p.lie));
                center.y+=.315f*curious-.009f*press;
                center.z+=.051f*curious+.046f*float(p.sit)+p.stretch*(nearSide?.102f:-.065f)
                          +p.lie*(nearSide?.116f:.004f)+.055f*press;
                V offer{s*(.681f+.133f*float(p.wave)),.936f+.119f*float(p.wave),.756f+.016f*float(p.wave)};
                center=center+(offer-center)*greet;
                // Sweep around the outside of the bib, then extend. A linear
                // interpolation to the waving pose takes the paw through it.
                float arc=4*greet*(1-greet);
                center.x+=s*(.151f*arc+.071f*reach+.033f*curious);
                center.z+=.144f*arc+.081f*reach+.051f*curious;
                // Let the padded mitts rest to either side of the jaw.
                // Preserve the soles, wrist height and every head transform.
                if(field){
                    float crowd=sat(5.f*(look.ratio(FoxStyle::Head)-look.ratio(FoxStyle::Width)));
                    center.x+=s*(.041f+.044f*crowd)*float(p.lie);
                }
                // Keep a moving paw below the cheek during weight transfer.
                center.y-=reach*(.092f*gait+.103f*float(p.lie)+.092f*float(p.stretch));
                center.y-=.038f*reach+.036f*arc;
            }
            float yaw=s*(-.036f+.109f*reach+.167f*greet+.318f*wave-.141f*curious);
            float hug=front?float(s>0?p.plantL:p.plantR):0;
            if(hug>0){
                // The toes land nearly parallel. Lift only the travelling foot
                // during the reach, never rotate a pad towards the other paw.
                center=center+(embraceCenter(p,s)-center)*hug;
                center.y+=(field||rescue||concert||qipao?.021f:.052f)*4*hug*(1-hug);
                yaw+=(-s*(.035f+.076f*float(p.clasp))-yaw)*hug;
                angle*=1-hug;roll*=1-hug;
            }
            if(p.tuck>0){
                float amount=float(p.tuck);
                float flutter=float(p.kick)*s;
                // A snoozing paw can fold into loose fur. Give the toes a
                // lower resting arc when the coat has a closed underside.
                const float hold=field||rescue?.006f:qipao?.034f:concert?.036f:.102f;
                const float boots=field||rescue?-.059f:concert?-.025f:.068f;
                V relaxed=front?V{s*.202f,hold+.027f*s,.636f}:
                                V{s*.204f,boots+.051f*flutter,-.309f+.066f*flutter};
                center=center+(relaxed-center)*amount;
                if(!front&&(field||rescue||concert)){
                    // Pass below the hem on the way into and out of the roll.
                    float arc=easeCut(amount*(field ? 10.f : 5.f))*easeCut(((rescue ? .786f : .658f)-amount)*2.18f);
                    center.y-=(rescue?.149f:field?.142f:.099f)*arc;
                }
                yaw+=(-.10f*s-yaw)*amount;
                roll+=s*.107f*amount;
                angle+=((front?.827f:.385f+.184f*flutter)-angle)*amount;
            }
            Frame foot=Frame{center}.yaw(yaw).pitch(angle).roll(roll);
            V knee=root*.54f+foot.at({0,.109f,-.047f})*.46f+
                   V{s*(((winter||concert)&&front?.047f:.002f)+.116f*greet+.094f*curious+.097f*reach),
                     -.149f*reach-.169f*greet-.106f*curious,front?-.023f-.26f*up+.132f*reach+.129f*greet+.073f*curious:.078f+.19f*up};
            if(hug>0){
                V low{root.x+s*.016f,.205f,.477f};
                knee=knee+(low-knee)*hug*float(p.holding);
            }
            if(p.debug){
                joint(p,base.at(root),base.at(knee));joint(p,base.at(knee),base.at(center));
                joint(p,base.at(root),base.at({0,height,z}));
            }
            if(p.pack){
                const auto joint=front?(s>0?FoxPack::FrontL:FoxPack::FrontR):(s>0?FoxPack::BackL:FoxPack::BackR);
                Frame anchor{base.at(foot.o),base.at(foot.x)-base.o,base.at(foot.y)-base.o,base.at(foot.z)-base.o};
                packPart(p,joint,anchor);
            }
            limb(root,knee,foot,front,winter,1-airborne,std::max(reach,greet),press,sat(float(p.lie)+.35f*float(p.stretch)));
        }
    }
    #include "swimsuit.hpp"
    #include "field.hpp"
    #include "rescue.hpp"
    #include "concert.hpp"
    #include "noel.hpp"
    #include "qipao.hpp"
    #include "tailoring30.hpp"
    // One set of transforms for the renderer and the cursor-contact solve.
    static void place(const Pose& p,const Stride& stride,Frame& base,Frame& head,
                      float& chest,float& hip,float camera=-.59f){
        float sit=p.sit,rest=p.lie,stretch=p.stretch;
        float offer=p.greet,peek=p.curious,nest=p.nest*(1-p.sleep),rock=p.rock;
        float side=p.side;
        float drive=sat(p.run*p.walk)*(1-rest)*(1-sit);
        float bow=drive*(.064f*stride.shoulder()+.013f);
        float push=drive*(.058f*stride.haunch()+.043f);
        float hop=.046f*(1-stride.run)*p.bob+.016f*p.breath;
        chest=.597f+hop+bow-.24f*rest-.221f*stretch+.108f*sit-.073f*p.brake-.062f*p.pounce
                    -.065f*rock+.028f*peek+.023f*offer;
        hip=.574f+hop+push-.25f*rest-.268f*sit+.126f*stretch+.057f*p.brake+.041f*rock;
        base=Frame{{0,-.702f,0}}.pitch(camera).yaw(p.yaw);
        if(p.turn!=0||p.hop!=0){
            auto rotate=Frame{}.roll(float(p.turn));
            base={rotate.at(base.o)+V{0,float(p.hop),0},rotate.at(base.x),rotate.at(base.y),rotate.at(base.z)};
        }
        base.o=base.o+base.z*.02f;
        if(p.bank!=0){
            // Roll around the spine in body space with the shoulder as pivot.
            base=base.shift({0,.472f,0}).roll(float(p.bank)).shift({0,-.472f,0});
            // Centre the rolled silhouette inside the desktop canvas, keeping
            // the same camera scale and the same contact in world space.
            base.o.x-=.231f*float(p.bank);
        }
        head=base.shift({-side*(.074f*offer+.043f*peek-.066f*nest),
                  chest+.351f-.46f*bow-.076f*drive+.07f*float(p.hiss)-.144f*rest-.077f*stretch+.028f*sit+.041f*peek-.037f*nest,
                  .639f+.051f*float(p.hiss)+.060f*drive+.19f*(bow-push)+.097f*rest+.117f*stretch+.116f*float(p.pounce)-.078f*sit+.06f*rock+.04f*peek})
            .yaw(p.headYaw+side*(.077f*peek+.043f*offer-.061f*nest)).pitch(.442f-.066f*drive+peek*.07f+offer*.064f+.09f*stretch-.281f*std::abs(sinWave(p.yaw+p.headYaw))+p.pitch-.088f*rest)
            .roll(p.roll-.117f*(1-p.walk)*(1-rest)*(1-p.dizzy)*(1-sit)
                  +side*(.21f*peek-.245f*offer-.109f*sit+.239f*nest));
        if(p.bank!=0){
            // As the shoulder rolls away, lift the neck off the lower paw.
            // Move the entire head, including both ears and the hat.
            float turn=float(p.bank)/1.56f;
            head.o=head.o+base.x*(-.299f*turn)+(base.y*.026f+base.z*.233f)*std::abs(turn);
        }
        float scaleHead=.821f*p.style.ratio(FoxStyle::Head);
        head.x=head.x*scaleHead;head.y=head.y*scaleHead;head.z=head.z*scaleHead;
    }
    static V mouthTarget(const Pose& p){
        Frame base,head;float chest,hip;
        Stride stride{float(p.phase)/(2*pi),sat(p.run)};
        place(p,stride,base,head,chest,hip);
        V bite{0,-.276f,.556f};
        // Use the maximum reach, so the window does not chase every tongue stroke.
        V tip=tonguePoint(1,0,1);
        V point=head.at(bite+(tip-bite)*float(p.lickReach));
        if(p.cheek!=0){
            float side=p.cheek<0?-1.f:1.f;
            float x=side*(.752f-.152f*float(p.rub)),y=-.309f-.096f*float(p.rub);
            V skin=skull({x,y,std::sqrt(std::max(0.f,1-x*x-y*y))});
            point=point+(head.at(skin)-point)*std::abs(float(p.cheek));
        }
        if(p.noseTouch>0){
            V nose=head.at({0,-.199f,.613f});
            point=point+(nose-point)*float(p.noseTouch);
        }
        if(p.holding>0){
            base.x=base.x*p.style.ratio(FoxStyle::Width);
            V between=(embraceCenter(p,-1)+embraceCenter(p,1))*.5f;
            point=point+(base.at(between)-point)*float(p.holding);
        }
        if(p.bank!=0){
            V underside=base.at({0,.157f,.018f});
            point=point+(underside-point)*sat(std::abs(float(p.bank))*1.18f);
        }
        return point;
    }
    #include "pack-render.hpp"
    void build(const Pose& p,int outfit){
        if(p.pack)outfit=0;
        const bool winter=outfit==1,summer=outfit==2;
        swimPin=summer;field=outfit==3;rescue=outfit==4;concert=outfit==5;noel=outfit==6;qipao=outfit==7;
        look=p.style;
        if(p.pack){
            if(p.pack->fur<=0xffffff){look.rgb[FoxStyle::Fur]=p.pack->fur;look.shadeRGB=look.lightRGB=FoxStyle::Automatic;}
            if(p.pack->ear<=0xffffff)look.rgb[FoxStyle::Ear]=p.pack->ear;
            if(p.pack->iris<=0xffffff)look.rgb[FoxStyle::Iris]=p.pack->iris;
        }
        ankleFold=easeCut(float(p.tuck)*(rescue?9.8f:5.6f));
        lean=p.rollFold?0.f:easeCut(float(p.contact)*6.f);
        lapelLift=(rescue||field)?easeCut(float(p.plantL+p.plantR)*1.55f):0.f;
        if(field)lapelLift=std::max(lapelLift,.36f*easeCut(float(p.walk*p.run)));
        dye=look.rgb[FoxStyle::Fur]!=rose;
        // Source hair shadows and lit locks. Preserve the existing neutral
        // and custom gallery colours, including the original pink face.
        lowFur=highFur=0;
        const auto tone=FoxStyle::outfitTone(outfit);
        ramp=look.shadeRGB<=0xffffff && look.lightRGB<=0xffffff;
        if(ramp){
            lowFur=look.shadeRGB;highFur=look.lightRGB;
            dye=true;
        }else if(look.shadeRGB==FoxStyle::ByOutfit && dye && look.rgb[FoxStyle::Fur]==tone.fur){
            lowFur=tone.shadow;highFur=tone.light;
            ramp=true;
        }
        if(dye && (lastRamp!=ramp || lastFur!=look.rgb[FoxStyle::Fur] || lastLow!=lowFur || lastHigh!=highFur)){
            lastRamp=ramp;lastFur=look.rgb[FoxStyle::Fur];lastLow=lowFur;lastHigh=highFur;
            for(int i=0;i<256;i++)dyeRamp[i]=sampleDye(float(i));
        }
        borderColor=look.value[FoxStyle::Stroke]?(0xff000000u|look.rgb[FoxStyle::Edge]):0;
        borderExtra=look.value[FoxStyle::Stroke]==2?1:0;
        Stride stride{float(p.phase)/(2*pi),sat(p.run)};
        float chest,hip;
#ifdef FOX_MESH
        place(p,stride,base,head,chest,hip,cameraPitch);
#else
        place(p,stride,base,head,chest,hip);
#endif
        // Once the pointer rests on the belly, settle the whole head rig
        // back toward the shoulder. The earlier paw clearance stays intact.
        if(std::abs(p.bank)>.86 && !(p.pack && p.pack->fox)){
            float turn=float(p.bank)/1.56f;
            float tuck=easeCut((std::abs(float(p.bank))-.86f)*1.48f);
            head.o=head.o+(base.x*(.044f*turn)-base.z*.075f-base.y*.011f)*tuck;
        }
        if(p.debug){
            V a=base.at({0,hip,-.394f}),b=base.at({0,chest,.384f});
            joint(p,a,b);joint(p,b,head.o);joint(p,head.o,head.at({0,-.16f,.57f}));
            for(float s:{-1.f,1.f})joint(p,head.o,head.at({.42f*s,.63f,0}));
        }
        tail(p,hip,winter);
        fieldPart("Fox_Body");
        if(look.value[FoxStyle::Width]!=100)base.x=base.x*look.ratio(FoxStyle::Width);
        Frame body=base.shift({0,(chest+hip)*.5f,0}).pitch(std::atan2(chest-hip,.74f));
        const float rolled=easeCut(std::abs(float(p.bank))/1.30f);
        if(rolled>.001f && !(p.pack && p.pack->fox))rolledNeck(chest,rolled);
        if(p.pack){dressPack(p,body,chest,hip,stride,rolled);return;}
        if(winter){
            fieldPart("Fox_Winter_Body");
            winterHaunch(body);
        }else if(field||summer||rescue||concert||noel||qipao)oval(body,{0,-.012f,-.432f},{.28f,.258f,.291f},look.rgb[FoxStyle::Fur]);
        else if(rolled>.001f)clinicBelly(body,rolled);
        else oval(body,{0,0,0},{.385f,.37f,.74f},look.rgb[FoxStyle::Fur]);
        if(!winter)rumpDown(body,outfit==0,concert);
        legs(p,chest,hip,winter||field||rescue||noel||qipao,stride);
        if(qipao)silkDress(body,chest,p);
        else if(noel)noelCoat(body,chest,p);
        else if(winter){jacket(body,chest,p);winterSling(body,p);}
        else if(summer)summerSuit(p,body);
        else if(field)fieldCoat(p,body);
        else if(rescue)rescueCoat(p,body);
        else if(concert)concertDress(p,body);
        else{
            cape(p,chest,hip,rolled);
        }
        fieldPart("Fox_Head");
        faceModel(p,winter&&!p.snowcap);
        if(summer)summerHead(rolled);
        if(noel||p.snowcap)noelHat(p);
        else if(qipao)blossomPin(p);
    }
};
}
inline void renderFox(pet3d::Cub& model,uint32_t* bgra,int n,const Pose& p,int outfit){
    if(!bgra||n<=0)return;
    model.begin(n*2,p.projectionSpan(n));
    model.build(p,outfit);
    model.finish(bgra,n);
}
// UI thread only. Preview workers supply their own rasterizer above.
inline void renderFox(uint32_t* bgra,int n,const Pose& p,int outfit){
    static pet3d::Cub model;
    renderFox(model,bgra,n,p,outfit);
}
