// Winter tailoring. All control points are in the existing head, body,
// or bent-leg frames. The muzzle, ear pivots, legs and brush are shared.
static float easeCut(float q){q=sat(q);return q*q*(3-2*q);}
static Ink winterTone(Ink ink,float k){
    return k<0?blend(ink,0x211321,sat(-k)):blend(ink,0xffefdc,sat(k));
}
// Made in the head's local frame. Independent sample. No runtime assets.
// The opening is specified by the maximum front and minimum rear azimuth
// at each height. Both ends converge tangentially over the ear.
struct WinterCap:Form{
    struct Pattern{float k,fore,aft;};
    static constexpr Pattern pattern[]={
        {0,1.032f,2.438f},{.008f,1.089f,2.388f},{.025f,1.124f,2.361f},
        {.055f,1.142f,2.341f},{.092f,1.144f,2.329f},{.135f,1.123f,2.32f},
        {.18f,1.094f,2.315f},{.22f,1.067f,2.31f},{.26f,1.045f,2.309f},
        {.30f,1.025f,2.31f},{.34f,1.01f,2.309f},{.38f,.997f,2.308f},
        {.42f,.989f,2.308f},{.46f,.982f,2.31f},{.5f,.976f,2.316f},
        {.54f,.968f,2.321f},{.58f,.960f,2.328f},{.62f,.947f,2.331f},
        {.66f,.926f,2.332f},{.70f,.901f,2.329f},{.74f,.877f,2.324f},
        {.78f,.85f,2.31f},{.81f,.833f,2.295f},{.84f,.819f,2.272f},
        {.865f,.812f,2.242f},{.887f,.816f,2.20f},{.907f,.836f,2.149f},
        {.926f,.882f,2.079f},{.941f,.956f,1.991f},{.953f,1.052f,1.881f},
        {.962f,1.182f,1.752f},{.967f,1.319f,1.613f},
        {.969f,1.466f,1.466f},{.978f,1.466f,1.466f},{.986f,1.466f,1.466f},
        {.992f,1.466f,1.466f},{.9965f,1.466f,1.466f},{.999f,1.466f,1.466f},{1,1.466f,1.466f}
    };
    static V crown(float a,float k,float d=0){
        float x=sinWave(a),z=cosWave(a);
        float rear=easeCut((-z-.17f)*2.08f);
        float start=.071f+.176f*z*z*z+.023f*z*z+.168f*rear;
        start+=rear*(-.093f-start);
        float h=start+(.565f-start)*k;
        float r=.502f*std::sqrt(std::max(0.f,1-k*k*std::sqrt(k*std::sqrt(k))));
        float soft=sinWave(pi*k);
        float dart=soft*(.0035f*cosWave(a*6)+.0012f*cosWave(17*a+3*k));
        float lift=k*k;
        // Bias the fabric outwards locally over the two tufts by the rim.
        // Pull the front centre in, where the forehead curves away.
        float hem=easeCut(1.f-2.27f*k);
        float temple=easeCut((std::abs(x)-.49f)*3.6f);
        float dr=d*(1-.94f*lift)+dart+hem*(temple*.050f*(1-rear)+.010f*rear-.023f*easeCut((z-.68f)*3.125f));
        h-=.019f*hem*easeCut((z-.67f)*3.03f);
        // A softened turn at the upper inside corner of each cutout.
        h-=.011f*easeCut((k-.74f)*5.f)*easeCut((1.f-k)*30.f)*x*x;
        return {x*(r+dr),h+d*lift,-.021f-.049f*k+z*(.938f*r+dr)};
    }
    static V bill(float x,float t,float lift=0){
        V root=crown(.866f*x,0);
        float q=x*x;
        float width=.417f*(1.465f-.465f*q)+.027f*sinWave(pi*t);
        float end=.734f-.153f*q-.226f*q*q;
        float down=-.044f*t+.012f*sinWave(pi*t)+.046f*q*t;
        return {root.x+(width*x-root.x)*t,root.y+down+lift,root.z+(end-root.z)*t};
    }
    static Ink twill(float a,float k){
        float x=sinWave(a),z=cosWave(a),fold=cosWave(6*a);
        float grain=.024f*sinWave(12*a+5*k)+.019f*sinWave(36*a-24*k)+.022f*cosWave(31*k+6*x);
        float lobe=sat(1.f-3.6f*(x+.32f)*(x+.32f));
        float side=easeCut((std::abs(x)-.67f)*9);
        float light=.068f+.08f*k-.108f*x+.02f*z-.085f*side+.038f*fold;
        light+=(.11f*lobe+grain)*(1-.83f*k)-.19f*easeCut(1-k*10.f);
        light-=.115f*easeCut((x-.17f+.39f*k)*3.1f)*easeCut((.85f-k)*3.f)*sat(z*2.f);
        return winterTone(blend(0x35363d,0x505359,easeCut((z-.49f)*6)),light);
    }
    static float pad(V& v){
        // Padded centre saddle between the ears. Its underside follows
        // the cranial arc. It blends into the liner before the ear roll.
        float w=std::abs(v.x);
        float lane=easeCut((.126f-w)*16.5f)*easeCut((.409f-std::abs(v.z))*10.f);
        float floor=.008f+.443f*std::sqrt(std::max(0.f,1.f-v.z*v.z/(.457f*.457f)));
        float rise=std::max(0.f,v.y-floor);
        v.y-=lane*rise;
        return lane*easeCut(20*rise);
    }
    static Ink lining(float a,float k,int row){
        // Heathered lining, folded grosgrain sweatband and its topstitch.
        float rib=.018f*cosWave(37.f*a)*cosWave(19.f*k);
        float gleam=.049f+.052f*cosWave(6*a)-.044f*k+rib;
        Ink under=winterTone(0x302e38,gleam);
        constexpr Ink band[]={0x25252d,0x56555a,0x373642,0x262630,0x31303a,0x383844,
                              0x544f5a,0x201e24};
        if(row<=7)return winterTone(band[row],.033f*cosWave(53.f*a));
        return under;
    }
    struct SideFit {
        float close,up,down,snug;
        SideFit(float r,float bend,float run) {
            close=sat(1.f-.57f*std::abs(bend)*4.f-.92f*std::max(0.f,(r-1.f)/.12f)-.16f*run)
                  +.38f*sat((1-r)/.19f);
            up=.033f*sat((1.f-r)/.19f)-.023f*sat((r-1.f)/.12f);
            snug=(1.f-.67f*easeCut((bend+.02f)/.29f))*(1.f-.4f*sat(run))*(1.f-.58f*sat((1.f-r)/.19f));
            down=.116f*easeCut((bend-.055f)/.7f);
        }
    };
    SideFit fit[2];
    float edge(int back,int j,float s) const{
        float k=pattern[j].k;
        float turn=easeCut((k-.27f)*2.f)*easeCut((.968f-k)*15);
        float a=back?pattern[j].aft-.014f*turn:pattern[j].fore+.034f*turn;
        if(j<=10)a=back?2.39f:1.01f;
        else if(back)a+=.08f*easeCut(1.f-(j-10)/8.f);
        float bias=fit[s>0].close*easeCut((k-.23f)*3)*easeCut((.968f-k)*11);
        if(!back)a+=.070f*easeCut((k-.10f)*4)*easeCut((.55f-k)*5);
        return a+(back?-.068f:.069f)*bias;
    }
    float clothK(float k,float a) const{
        float x=std::abs(sinWave(a));
        float bias=fit[sinWave(a)>0].close*easeCut((x-.698f)*4.0f);
        return k-.037f*bias*easeCut((k-.741f)*4.6f)*easeCut((1.f-k)*32.f);
    }
    WinterCap(float ratio=1.f,float left=0,float right=0,float run=0)
        :fit{SideFit(ratio,left,run),SideFit(ratio,right,run)}{

        vertices.reserve(12400);
        for(int back:{0,1}){
            float center=back?pi:0;
            auto angle=[&](float u,int j){
                float radius=edge(back,j,(back?-1.f:1.f)*(2*u-1));
                return center+(2*u-1)*(back?pi-radius:radius);
            };
            auto cloth=[&](bool inner,float u,int j){
                float a=angle(u,j),k=clothK(pattern[j].k,a);
                V v=crown(a,k,inner?-.014f:0.f);
                Ink color=inner?lining(a,k,j):twill(a,k);
                if(inner){
                    float lane=pad(v);
                    float edge=.07f*easeCut(1.f-std::abs(std::abs(v.x)-.06f)*85.f);
                    color=blend(color,winterTone(0x25242c,edge+.02f*cosWave(73*v.z)),lane);
                }
                return Vertex{v,color};
            };
            loft<42>(38,[&](float u,int j){return cloth(false,u,j);});
            // Share every ear-edge knot. Inside the crown span there is no lettering.
            loft<21>(38,[&](float u,int j){return cloth(true,u,j);});
            // Rolled bottom edge, then two bound upper ear openings.
            loft<42>(6,[&](float u,int j){
                float a=angle(u,0);
                constexpr float dr[]={0,.004f,.006f,.004f,-.003f,-.013f,-.014f};
                constexpr float dy[]={.006f,.004f,0,-.007f,-.012f,-.008f,0};
                constexpr Ink col[]={0x36383f,0x57585b,0x3b3d42,0x25242a,0x1b1b21,0x222027,0x343239};
                return Vertex{crown(a,0,dr[j])+Y*dy[j],col[j]};
            });
            for(int side:{0,1})loft<7>(22,[&](float u,int row){
                int j=row+10;
                float a=angle(float(side),j),k=clothK(pattern[j].k,a);
                float s=side?1.f:-1.f;
                int i=int(u*7+.5f);
                constexpr float step[]={-.051f,-.041f,-.029f,-.014f,0,.011f,.006f,0};
                constexpr float height[]={.0005f,.003f,.0046f,.005f,.002f,-.003f,-.011f,-.014f};
                constexpr Ink binding[]={0x2a292e,0x66666a,0x585862,0x36353e,0x222127,0x1c1b23,0x211f25,0x2d2b31};
                V p=crown(a+s*step[i],k,height[i]);
                return Vertex{p,binding[i]};
            });
        }
        for(float sign:{-1.f,1.f})for(float angle:{.801f,2.54f}){
            loft<8>(37,[&](float u,int j){
                float t=pattern[j].k;
                float a=sign*(angle-.12f*t+(u-.5f)*.105f);
                constexpr Ink thread[]={0x303137,0x595b61,0x98999e,0x585b61,0x25272e,0x63656b,0xa4a4aa,0x65666a,0x35353b};
                int n=int(u*8+.5f);
                Ink c=thread[n];
                if((n==2||n==6)&&j%2==1)c=0x62636a;
                return Vertex{crown(a,t,.003f+.002f*sinWave(pi*u)),c};
            });
        }
        // Distinct front and underside, closed along the rolled lip and sides.
        for(int i:{0,1})loft<48>(11,[&](float u,int j){
            float x=2*u-1,t=j/11.f;
            float highlight=.285f*sat(1-3.16f*(x+.3f)*(x+.3f));
            float grain=.022f*sinWave(31*x+21*t)+.022f*cosWave(18*x-3*t);
            float light=.073f+highlight+grain-.037f*x+.044f*cosWave(6.5f*x-2*t);
            light-=.40f*easeCut(1.f-3.65f*t)+.20f*easeCut((t-.89f)*9);
            return Vertex{bill(x,t,i?-.029f:.001f),winterTone(i?0x26252e:0x47474b,i?-.1f+.085f*t+.025f*cosWave(6*x):light)};
        });
        for(int edge=0;edge<4;edge++){
          auto welt=[&](float u,int j){
            float x=edge<2?2*u-1:(edge==2?-1.f:1.f);
            float t=edge<2?1.f-edge:u;
            float offset=sinWave(pi*j*.25f)*.007f;
            V v=bill(x,t,-.014f+.015f*cosWave(pi*j*.25f));
            if(edge<2)v.z+=(1-edge*2)*offset;else v.x+=x*offset;
            constexpr Ink shades[]={0x35363a,0x59595e,0x303034,0x17171a,0x23232a};
            return Vertex{v,shades[j]};
          };
          if(edge<2)loft<48>(4,welt);
          else loft<11>(4,welt);
        }
        for(float row:{.607f,.741f,.874f})loft<80>(2,[&](float u,int j){
            float x=1.99f*u-.995f;
            float t=row+(j-1)*.022f*(1.f+.8f*x*x);
            Ink c=j==1?(int(80*u+.5f)%3==1?0x7c7d7f:0xc9c7c4):0x514f50;
            return Vertex{bill(x,t,.004f),c};
        });
        // The connected script is laid on the curved front piece. Each
        // stroke has a soft satin highlight and its own tapered end.
        struct Knot{float x,y;};
        auto satin=[&](std::initializer_list<Knot> points,float width){
            int n=int(points.size());
            const Knot* p=points.begin();
            auto path=[&](float t){
                int j=std::min(n-2,int(t));float v=t-j;
                Knot a=p[std::max(0,j-1)],b=p[j],c=p[j+1],d=p[std::min(n-1,j+2)];
                auto interp=[&](float a,float b,float c,float d){
                    return b+.5f*v*((c-a)+v*((2*a-5*b+4*c-d)+v*(3*(b-c)+d-a)));
                };
                return Knot{interp(a.x,b.x,c.x,d.x),interp(a.y,b.y,c.y,d.y)};
            };
            loft<4>((n-1)*3,[&](float u,int j){
                float t=j/3.f;
                Knot m=path(t),a=path(std::max(t-.10f,0.f)),b=path(std::min(t+.10f,float(n-1)));
                float x=b.x-a.x,y=b.y-a.y;
                float d=(2*u-1)*width/std::sqrt(.00001f+x*x+y*y);
                float fade=.36f+.64f*easeCut(2.45f*std::min(t,n-1-t));
                float arc=(m.x+.875f*y*d*fade-41.f)*.01645f;
                float height=.144f+(m.y-x*d*fade)*.020f;
                float depth=sinWave(pi*u);
                return Vertex{crown(arc,height,.006f+.004f*depth),
                    blend(0xd0ccc8,0xfffff9,.28f+.72f*depth)};
            });
        };
        satin({{1,1},{3,4},{8,15},{12,18.5f},{16,19},{19,17},{18,14},{14,11},{7,10}},2.52f);
        satin({{10,10},{12,8},{15,3},{19,3},{23,7},{25,11},{23,5},{24,3},{28,4},{32,8}},2.05f);
        satin({{25,14.9f},{26,17.9f}},2.58f);
        satin({{38,9},{36,11},{33,10},{30,6},{31,3},{35,3},{39,5},{42,10},{45.5f,11},{47.5f,9},{46,4},{43,3},{40.5f,5},{42,9},{45,10},{48,9},{51,10},{54,12},{52,6},{51,3},{55,9},{58,11},{60,9}},1.79f);
        satin({{69,9},{66,11},{63,10},{60,6},{60,3},{64,3},{68,6},{73,17},{68,5},{69,3},{72,4},{75,9},{78,10.4f},{80.2f,9},{80,6},{78,3.5f},{75,3.1f},{73.5f,5},{74,8},{77,10},{79,10},{82,8}},1.83f);
        // Inside tapes cover the joins of the four front and rear panels.
        for(float sign:{-1.f,1.f})for(float angle:{.801f,2.54f}){
            loft<4>(37,[&](float u,int j){
                float t=pattern[j].k;
                float a=sign*(angle-.12f*t+(u-.5f)*.155f);
                constexpr Ink tape[]={0x23202a,0x5a565e,0x39373f,0x5a565e,0x23202a};
                float pressed=easeCut((t-.17f)*6.f);
                V v=crown(a,t,-.0149f-.0024f*pressed);
                float contact=pad(v); v.y-=.004f*contact;
                return Vertex{v,tape[int(u*4+.5f)]};
            });
        }
        // A pair of small stitched vents on the rear gores.
        for(float side:{-1.f,1.f}){
            loft<16>(6,[&](float u,int j){
                float r=j/6.f;
                float a=side*(2.765f+.076f*r*cosWave(2*pi*u));
                float t=.647f+.036f*r*sinWave(2*pi*u);
                constexpr Ink lip[]={0x16141a,0x141319,0x17161e,0x252330,0x77767c,0x4f515a,0x22212a};
                return Vertex{crown(a,t,.003f+.006f*easeCut(1-std::abs(r-.66f)*3)),lip[j]};
            });
        }
        for(float row:{.63f,.79f})loft<44>(2,[&](float u,int j){
            float x=1.96f*u-.98f;
            Ink c=j==1?(int(44*u+.5f)%3?0x686771:0x363540):0x1b1921;
            return Vertex{bill(x,row+.023f*(j-1),-.032f),c};
        });
        // Continue the fore and rear panels under the ear with a curved
        // double-layer gusset. The inner contour yields as the ears fold.
        for(float side:{-1.f,1.f}){
            const auto& f=fit[side>0];
            auto panel=[&](float u,int j,float off){
                float k=pattern[j].k;
                float lo=edge(0,j,side);
                float a=lo+(2.39f-lo)*u;
                float t=k/.34f;
                float q0=easeCut((u-.085f)/.36f);
                V base=crown(side*a,k,off);
                float x=sinWave(a),z=cosWave(a);
                float press=easeCut(u*5)*easeCut((1-u)*10);
                float cushion=easeCut((u-.60f)*11)*easeCut((1-u)*6);
                float radius=.543f+.031f*easeCut(1-std::abs(u-.54f)*5.f)-.028f*easeCut((u-.59f)*4)
                            +.003f*sinWave(t*pi)+off;
                // Soft turn-back behind the lower ear, following the cranium.
                radius-=sat(-off/.014f)*cushion*std::min(.026f,std::max(0.f,radius-.500f));
                // Let the backing settle into the hollow behind the cheek.
                float tuck=easeCut((u-.573f)*10.f)*easeCut((.925f-u)*9.f);
                float returnEdge=.481f+.009f*easeCut((.72f-u)*10.f);
                radius-=sat(-off/.014f)*tuck*std::max(0.f,radius-returnEdge);
                float move=f.up-1.08f*f.down;
                float top=.221f-.25f*q0+.052f*easeCut((u-.485f)/.245f)+.127f*easeCut((u-.83f)/.17f)
                        +move*press-.046f*easeCut(1-std::abs(u-.238f)*4.8f)-.09f*easeCut(f.down/.09f)*easeCut((.50f-u)/.26f)*press;
                // The lower helix rises on either side of the small lock of fur.
                constexpr float clothRise[27]={0,0,0,0,0,.016f,.041f,.056f,.060f,.058f,.039f,
                    .016f,.014f,.034f,.054f,.055f,.049f,.041f,.041f,.045f,.053f,.071f,.078f,.061f,.036f,.008f,0};
                top+=clothRise[int(u*26+.5f)]*f.snug;
                float bottom=.104f-.184f*easeCut((u+.15f)/.82f)-.013f*easeCut((u-.66f)/.34f)
                        +move*press*.88f;
                float y=bottom+(top-bottom)*t;
                // Turn the lower welt towards the cheek rather than leaving a flared skirt.
                float lip=easeCut(1-t*1.9f)*easeCut(u*5)*easeCut((1-u)*6);
                radius-=lip*std::max(0.f,radius-.515f)*easeCut((std::abs(u-.535f)-.055f)*9.f);
                float weight=easeCut(u*16)*easeCut((1-u)*12);
                float span=easeCut(u*4.6f)*easeCut((1-u)*6);
                V v{side*x*radius,y,-.027f+z*(radius*.94f)};
                return V{base.x+(v.x-base.x)*span,base.y+(v.y-base.y)*weight,base.z+(v.z-base.z)*span};
            };
            loft<26>(10,[&](float u,int j){
                constexpr Ink tones[]={0x28252c,0x202027,0x48464c,0x37373e,0x41424b,0x454650,
                    0x3e4049,0x383942,0x4f5057,0x35343a,0x212028};
                float shine=.01f+.049f*sinWave(3*pi*u)-.07f*easeCut((u-.53f)*5.f);
                Ink c=blend(twill(side*(1.01f+1.38f*u),pattern[j].k),winterTone(tones[j],shine),j==0?1.f:easeCut(u*5)*easeCut((1-u)*6));
                float d=(j==9||j==2?.004f:0.f)*sinWave(pi*u);
                return Vertex{panel(u,j,d),c};
            });
            loft<26>(4,[&](float u,int j){
                constexpr int levels[]={0,3,6,8,10};
                return Vertex{panel(u,levels[j],-.014f),j==1?0x403d48u:0x2b2932u};
            });
            for(int end:{0,10})loft<26>(2,[&](float u,int j){
                V p=panel(u,end,-.007f*j);
                if(j==1)p.y+=(end?.003f:-.003f)*sinWave(pi*u);
                return Vertex{p,j==1?0x24232au:0x302e37u};
            });
        }
    }
};
void fittedCap(const Pose& p,float left,float right,float run){
    fieldPart("Varsity_Cap");
    auto cap=head.roll(.014f*p.hat).pitch(.012f*p.hat);
    WinterCap mesh(look.ratio(FoxStyle::Ears),left,right,run);
    mesh.drawGrid(*this,cap);
    oval(cap,{0,.566f,-.070f},{.053f,.017f,.053f},0x202124);
    oval(cap,{0,.575f,-.070f},{.044f,.022f,.044f},0x646468,false,0x25252a);
}
void baseballCap(const Pose& p){
    auto bend=[&](float s){
        float listen=sat(2.18f*s*p.headYaw)*sat(1-p.walk-p.sleep);
        return float(s*.115f*p.ear+.23f*p.sleep-.058f*listen-.14f*p.sit-.104f*p.curious+.139f*p.nest*(1-p.sleep)+.107f*p.rock+.681f*p.hiss+.30f*p.remorse);
    };
    fittedCap(p,bend(-1),bend(1),p.run+.79f*p.hiss);
}

// A fitted shell with a folded waistband. The rib rows turn under the body,
// and the cut goes over the thigh rather than straight across the knee.
struct WinterShell:Form{
    static V shell(float a,float z,float r,float bump=0){
        float c=cosWave(a),s=sinWave(a),underside=easeCut(-c);
        float hip=easeCut((-z-.025f)*2.27f);
        float arch=hip*easeCut((.435f-c)*.972f);
        float flare=easeCut((-z-.295f)*7);
        float sew=(.006f*cosWave(8*a+7*z)+.0037f*sinWave(14*a-4*z))*(1-.8f*flare);
        float fold=hip*(1-.74f*flare)*(.016f*sinWave(11*a+.6f)+.008f*cosWave(17*a+.61f));
        float radius=r+sew+fold+.032f*arch+bump;
        float y=.028f+radius*c*(.939f+.05f*underside-.134f*arch*underside)
                +.023f*arch-.028f*hip*easeCut(c+.24f);
        return {s*radius,y,z+arch*.254f+.034f*hip*easeCut(-c+.23f)};
    }
    struct Band{float z,r;Ink dye;};
    inline static constexpr Band band[]={
            {-.399f,.247f,0x6d1f31},{-.461f,.286f,0x632437},{-.511f,.309f,0x6c1c2a},
            {-.526f,.339f,0x8a2836},{-.523f,.352f,0xa72b3b},{-.512f,.36f,0xb33d47},
            {-.502f,.363f,0x9d2736},{-.498f,.364f,0xf4c7a9},{-.49f,.365f,0xffefd6},
            {-.477f,.367f,0xffe7c8},{-.473f,.367f,0xa8313a},{-.452f,.371f,0xa42b38},
            {-.448f,.372f,0xffd8b3},{-.437f,.373f,0xffefd2},{-.428f,.374f,0xf6d8bc},
            {-.424f,.374f,0x992735},{-.408f,.376f,0xaa3841},{-.392f,.377f,0xb93940},
            {-.384f,.375f,0x832335},{-.379f,.381f,0x962733},{-.367f,.392f,0xb3373e},
            {-.348f,.401f,0xc2474c},{-.315f,.405f,0xba3b40},{-.267f,.401f,0xb4363d},
            {-.201f,.402f,0xb43640},{-.127f,.415f,0xb33840},{-.029f,.426f,0xb43742},
            {.066f,.423f,0xb53943},{.131f,.418f,0xb03741},{.198f,.408f,0xa73038},
            {.254f,.395f,0xa4313b},{.318f,.378f,0xa3333b},{.393f,.354f,0xa8313c},
            {.478f,.318f,0xa82d38},{.537f,.298f,0xab343a},{.606f,.237f,0x902637},
            {.66f,.171f,0x862a35},{.69f,.095f,0x842736},{.696f,0,0x812233}};
    // The sling uses the same graded shoulder profile as the jacket.
    static V shoulder(float a,float z,float depth){
        int j=23;
        while(j<30&&band[j].z<z)++j;
        auto l=band[j-1],r=band[j];
        return shell(a,z,l.r+(r.r-l.r)*sat((z-l.z)/(r.z-l.z)),depth);
    }
    WinterShell(){
        vertices.reserve(2900);
        // Return the waistband into the lining. With a raised thigh and
        // the belly facing the camera, a hollow tube exposes the reverse
        // side of the shoulder strap through the rear leg opening.
        loft<72>(39,[&](float u,int j){
            if(!j)return Vertex{{0,.018f,-.31f},0x541e2c};
            --j;
            const auto row=band[j];
            float a=2*pi*u,z=row.z,c=cosWave(a),s=sinWave(a);
            float seam=std::abs(c+.12f);
            float glow=.168f*c-.037f*s+.041f*cosWave(3*a+z*5)-.052f;
            glow-=.276f*easeCut((-c+.11f)*1.66f)+.101f*easeCut((z+.082f)*4);
            float light=j<19?.057f*cosWave(36*a):.033f*cosWave(11*a+z*9)+.014f*sinWave(19*a-6*z);
            float rib=j>2&&j<18?.0022f*cosWave(36*a):0;
            float gather=sat(1-std::abs(z+.316f)*9.f);
            light+=.073f*cosWave(a*11+.6f)*gather;
            light+=.009f*sinWave(23*a+12*z)+.011f*cosWave(17*a-29*z);
            if(j>=19)light-=.14f*sat(1-16*seam)+.075f*easeCut((z-.03f)*9);
            Ink textile=winterTone(row.dye,glow+light);
            // Integral rib-knit facing under the open hood. Use the jacket
            // grid itself, so the red shell cannot poke through a second layer.
            if(j>=27&&c>.23f){
                float edge=.045f+.30f*easeCut((.94f-c)*1.39f);
                float side=easeCut((c-.23f)*9)*easeCut((z-edge+.029f)*19);
                float ridge=.5f+.5f*cosWave(27*a);
                float seam=j==27?.15f:j==28?-.12f:0.f;
                rib+=side*(.0015f+.0026f*ridge+(j==27?.004f:0.f));
                Ink facing=winterTone(0x372e3d,seam+.113f*ridge-.144f*s-.094f*sat((z-.198f)*5));
                textile=blend(textile,facing,side);
            }
            return Vertex{shell(a,z,row.r,rib),textile};
        });
    }
};
struct WinterHood:Form{
    WinterHood(){
        vertices.reserve(1560);
        // Fold the hood down the back. Its outer edge, tucked-in lining and
        // small rolled return are a continuous cross section, not a flat band.
        loft<64>(23,[&](float u,int j){
            struct Fold {float z,r;Ink ink;};
            constexpr Fold curve[]={
                {.055f,-.046f,0x25202a},{.004f,-.02f,0x271f2d},
                {-.036f,.004f,0x251d29},{-.049f,.023f,0x382d3c},
                {-.047f,.042f,0x534550},{-.033f,.059f,0x5c515f},
                {-.016f,.069f,0x4d4253},{.01f,.073f,0x403744},
                {.042f,.068f,0x38313d},{.051f,.063f,0x302737},
                {.064f,.064f,0x413746},{.083f,.072f,0x544855},
                {.108f,.094f,0x5c5262},{.133f,.104f,0x695d68},
                {.147f,.107f,0x514553},{.156f,.11f,0x393340},
                {.161f,.116f,0x756471},{.168f,.115f,0x8d7b80},
                {.178f,.109f,0x443745},{.184f,.092f,0x28222f},
                {.168f,.061f,0x19161f},{.122f,.027f,0x201d28},
                {.104f,-.027f,0x332a36},{.055f,-.046f,0x25202a}};
            float a=(2*u-1)*1.79f,c=cosWave(a),s=sinWave(a);
            float wrap=easeCut(1.23f-c),taper=easeCut((.5f-std::abs(u-.5f))*6.2f);
            float back=easeCut(c);
            float pinch=.011f*cosWave(7*a)+.008f*cosWave(11*a);
            float open=easeCut((j-7)*.08f)*(1-easeCut((j-19)*.25f));
            float fold=(.6f*pinch+.012f*cosWave(5*a+.19f*(j==23?0:j)))*taper;
            // Seam in the folded hood, caught into the same edge at both ends.
            float dart=easeCut(1-std::abs(a)*10)*back;
            fold-=dart*.009f;
            float r=.38f-.047f*(1-taper)+.022f*back+curve[j].r*taper+fold;
            float z=.099f+.218f*wrap+curve[j].z*taper
                    -.18f*back*back*taper*(1-open)-.054f*wrap*taper
                    +.021f*cosWave(4*a)*taper+.055f*(1-taper);
            V v{r*s,.034f+.949f*r*c+.056f*(1-taper),z};
            float light=.052f*c-.079f*s+.027f*cosWave(7*a)-.12f*wrap-.33f*dart;
            light+=.14f*easeCut(1-std::abs(a-.115f)*23.f);
            return Vertex{v,winterTone(curve[j].ink,light)};
        });
    }
};
void jacket(Frame body,float chest,const Pose& p){
    fieldPart("Varsity_Shell_Hood");
    static const WinterShell shell;
    undercoat<72>(shell,body,p);
    // Make room at the cheek for a larger head or longer guard hairs.
    // The hood moves along the shoulder, leaving the skull and ears untouched.
    static const WinterHood hood;
    // Fold each meridian down the shoulder, with the near side folding
    // farther when the fox glances back. The inner and outer edge of the
    // same pleat always travel together. No vertex changes on the head.
    const V axis=body.z;
    const float hs=.821f*look.ratio(FoxStyle::Head);
    const float plush=(p.snowcap?.068f:0.f)*std::max(0.f,(look.ratio(FoxStyle::Fluff)-1)*1.8f);
    float fit[65];
    V earL=head.at({.47f,.29f,-.056f}),earR=head.at({-.47f,.29f,-.056f});
    V sideL=head.at({.658f,.391f,-.043f}),sideR=head.at({-.658f,.391f,-.043f});
    // The back of the white roll lies outside the skull when looking up.
    const V snowRim=head.at({0,.446f,-.135f});
    for(int col=0;col<=64;++col){
        V rim=body.at(hood.vertices[18*65+col].r);
        auto contact=[&](V center,float radius){
            V v=center-rim;
            float dz=v.dot(axis);
            float rest=radius*radius-(v.dot(v)-dz*dz);
            return std::sqrt(std::max(.000001f,rest))-dz;
        };
        float dist=std::max({0.f,contact(head.o,(.607f+plush)*hs),
                            contact(earL,.379f*hs),contact(earR,.379f*hs),
                            contact(sideL,.349f*hs),contact(sideR,.349f*hs)});
        if(p.snowcap)dist=std::max(dist,contact(snowRim,.337f*hs));
        fit[col]=.029f+.984f*dist+.034f*float(p.stretch)+.39f*plush;
    }
    int column=0;
    loft<64>(23,[&](float,int){
        const Vertex& v=hood.vertices[column];
        int i=(column++)%65;
        float away=(fit[std::max(0,i-1)]+2*fit[i]+fit[std::min(64,i+1)])*.25f;
        return Vertex{body.at({v.r.x,v.r.y,v.r.z*.92f-away}),v.c};
    });
    // Short double welt on each flank. The opening, shadowed lip and
    // bar tacks have their own depth and follow the same cloth coordinates.
    fieldPart("Varsity_Welts");
    for(float s:{-1.f,1.f}){
        tailored<16,10>(s>0,[&](float u,int j){
            constexpr float widths[]={-.033f,-.031f,-.025f,-.016f,-.005f,0,.007f,.018f,.023f,.029f,.032f};
            constexpr float height[]={.001f,.009f,.017f,.018f,.015f,.007f,.008f,.016f,.016f,.008f,.001f};
            constexpr Ink color[]={0x852535,0x772533,0xffe9c6,0xffe6cc,0xd89b82,0x592233,
                                   0x622232,0xe9a88c,0xfff2d5,0xffdfbe,0x922b38};
            float t=std::min(u,1-u);
            float pad=.003f+height[j]*easeCut(19*t);
            float side=widths[j]*(.76f+.24f*easeCut(17*t));
            float z=-.255f+.179f*u+.58f*side;
            float a=1.342f+.397f*u-side*1.88f;
            float r=z<-.197f?.402f:.402f+.024f*easeCut((z+.205f)*5.28f);
            return Vertex{WinterShell::shell(a*s,z,r,pad),t<.035f?0x8c2934u:t<.069f?0xe28173u:color[j]};
        },[&](Vertex v,int){
            float tuck=std::min(.87f,.83f*float(p.lie)+.61f*float(p.sit)+.27f*float(p.stretch)+
                    .17f*float(p.walk)+.21f*float(p.run)+.21f*float(p.brake)+.25f*float(p.pounce)+
                    .27f*float(p.rock)+.62f*float(p.curious));
            v.r.y-=tuck*std::min(v.r.y,0.f)*(.42f+std::min(.58f,1.98f*std::abs(v.r.z)));
            float rise=.084f*(.38f+.62f*sat(float(p.sleep+p.lie+p.nest)));
            v.r.y+=rise*sat((-v.r.z-.082f)*5.9f)*sat((.273f-v.r.y)*4.6f);
            v.r=body.at(v.r);return v;
        });
    }
    // Shape both fly panels around the real shoulder joints. Their low
    // corners come up with the wrist instead of burying the sleeve cuff.
    fieldPart("Varsity_Placket");
    const float gather=sat(1.08f*p.stretch+p.lie+.37f*p.walk+.48f*p.rock);
    for(float s:{-1.f,1.f}){
        const float moving=sat((s*p.side>0?p.greet+.56f*p.curious:0)+.75f*(s>0?p.left:p.right));
        auto front=[&](float u,float v,float lift){
            float a=(1.773f-.504f*v-.327f*moving)*u;
            float r=.334f+.019f*u-.11f*easeCut((v-.52f)*2.08f)+.013f*sinWave(v*pi);
            float y=chest+.185f-(.425f-.159f*gather)*v+.092f*u*v+.095f*moving*u-.049f*u*u*(1-v);
            V q=shoulderFold({s*(r+lift)*sinWave(a),y,.444f+(r+lift)*cosWave(a)-.103f*moving*u},float(p.rollFold),chest);
            return base.at(q);
        };
        // Side-specific colour and the relaxed cuff section are constant.
        // Keep chest travel and every wrist-driven displacement live.
        struct Placket {float x,z,u,v;Ink ink;};
        tailored<24,20>(s>0,[&](float u,int j){
            float v=j/20.f,a=(1.773f-.504f*v)*u;
            float r=.334f+.019f*u-.11f*easeCut((v-.52f)*2.08f)+.013f*sinWave(v*pi);
            Ink ink=winterTone(0xb73741,.021f*cosWave(10*u+v*3)-.14f*v-.21f*easeCut(1-5*v)-.21f*u*u-.024f*s);
            return Placket{s*r*sinWave(a),.444f+r*cosWave(a),u,v,ink};
        },[&](const Placket& q,int){
            if(moving>0||p.rollFold||lean>0)return Vertex{front(q.u,q.v,0),q.ink};
            float y=chest+.185f-(.425f-.159f*gather)*q.v+.092f*q.u*q.v-.049f*q.u*q.u*(1-q.v);
            return Vertex{base.at({q.x,y,q.z}),q.ink};
        });
        // Curved binding across the lower edge of the bib with a dark return.
        patch<24>(5,[&](float u,float v){
            constexpr Ink edge[]={0x8c2433,0xc74c4b,0x9e333e,0x822336,0x732236,0x6c1f2f};
            return Vertex{front(u,.94f+.06f*v,.004f*sinWave(v*pi)-.043f*easeCut((v-.6f)*2.5f)),edge[int(v*5+.5f)]};
        });
        // Continue the folded lower hem into a shaped gusset between
        // the sleeves. No separate chest ellipsoid under the fly.
        auto inside=[&](float u,float v){
            float t=easeCut(v);
            V corner=front(u,1,-.043f);
            V waist=body.at({s*.27f*u,-.166f+.15f*u*u,.22f});
            V bow=base.y*(-.018f*(1-gather*.77f)-.013f*u)+base.z*.022f;
            return corner*(1-t)+waist*t+bow*sinWave(pi*v);
        };
        patch<24>(12,[&](float u,float v){
            const float stitch=.044f*cosWave(10*u)-.15f*easeCut(v*4);
            return Vertex{inside(u,v),winterTone(0x581e2e,stitch-.11f*u)};
        });
        patch<14>(10,[&](float u,float v){
            V rim=front(1,u,-.043f*easeCut((u-.976f)*42));
            V seam=inside(1,v)+(front(1,u,0)-front(1,1,0))*(1-v);
            return Vertex{rim*(1-v)+seam*v,0x832531u};
        });
        patch<6>(14,[&](float u,float v){
            constexpr Ink bias[]={0x291f2b,0x932331,0xc45352,0xb83b42,0x9b2b37,0x892935,0xaf343c};
            return Vertex{front(u*.145f,v,.004f+.007f*sinWave(pi*u)),bias[int(u*6+.5f)]};
        });
        if(s<0)for(float v:{.442f,.68f,.899f}){
            Frame f=base;f.o=front(.073f,v,.013f);
            oval(f,{0,0,0},{.024f,.024f,.009f},0x652332);
            oval(f,{0,.002f,.006f},{.019f,.019f,.011f},0xffedcc,false,0xb2886a);
            oval(f,{-.005f,.007f,.015f},{.007f,.007f,.003f},0xfffae2,true);
        }
        if(s>0){
            for(int k=0;k<6;k++){
                float a=k*pi/3,x=cosWave(a),y=sinWave(a);
                auto embroider=[&](float ax,float ay,float bx,float by,float width){
                    float d=width/std::max(.0001f,std::hypot(bx-ax,by-ay));
                    patch<2>(5,[&](float u,float v){
                        float b=(u*2-1)*d;
                        return Vertex{front(.459f+ax+(bx-ax)*v+(ay-by)*b,
                            .615f+ay+(by-ay)*v+(bx-ax)*b,.006f),
                            u==.5f?0xfff2d9u:0xffc9a3u};
                    });
                };
                embroider(0,0,.115f*x,.131f*y,.012f);
                for(float side:{-1.f,1.f})embroider(.071f*x,.078f*y,.093f*x+.032f*y*side,.108f*y-.036f*x*side,.009f);
            }
        }
    }
}

// Sleeve and inset diamonds are one continuous surface. The knit chart
// contracts on the inside of the elbow as the wrist reaches forwards.
template<class Bend>
void varsitySleeve(float s,Bend section,float reach){
    fieldPart(s>0?"Varsity_Sleeve_L":"Varsity_Sleeve_R");
    struct Course{float t,r;Ink ink;};
    constexpr Course course[]={
        {-.31f,0,0x8d2c39},{-.28f,.086f,0xa7333b},{-.21f,.15f,0xb93944},
        {-.13f,.175f,0xb33a42},{-.058f,.186f,0xb33a42},{.014f,.19f,0xb23b42},
        {.037f,.193f,0x942935},{.049f,.192f,0x722131},{.057f,.19f,0xefc5b7},
        {.069f,.194f,0xfff2dd},{.078f,.196f,0xffefd8},{.086f,.196f,0xf7dec8},
        {.103f,.197f,0xffecd6},{.148f,.2f,0xffeedb},{.196f,.198f,0xfff0dc},
        {.242f,.194f,0xffecd5},{.288f,.19f,0xffebd4},{.334f,.188f,0xfff1df},
        {.38f,.185f,0xffeedb},{.426f,.182f,0xffebd4},{.472f,.178f,0xffebd7},
        {.518f,.175f,0xfff0df},{.564f,.171f,0xffe9d6},{.61f,.166f,0xf4d5bf},
        {.648f,.166f,0xffe7d1},{.667f,.161f,0xf6d3be},{.68f,.151f,0xba6661},
        {.69f,.15f,0x902938},{.706f,.153f,0xb93340},{.727f,.152f,0xc24649},
        {.748f,.148f,0xb5333d},{.755f,.147f,0xffead1},{.78f,.144f,0xffe6c9},
        {.787f,.144f,0xa42936},{.807f,.141f,0xb33941},{.828f,.138f,0xa12f3f},
        {.841f,.135f,0x812737},{.848f,.124f,0x682439},{.842f,.101f,0x612031},
        {.811f,.08f,0x581c2b}};
    Frame frame[40];
    for(int j=0;j<40;j++)frame[j]=joinField(base,section(course[j].t*(1-.054f*reach)));
    tailored<40,39>(s>0,[&](float u,int j){
        float angle=(u-.5f)*2*pi;
        int col=int(u*40+.5f)-20;
        float distance=float(std::abs(col));
        Course row=course[j];
        bool inlay=j>=12&&j<=24;
        int k=(j-12)%4;
        float w=inlay?.013f+.321f*(k==2?1.f:k==0?0.f:.5f):.276f;
        if(distance<=4){
            float dx=distance<2?.54f*distance:distance==2?.715f:distance==3?.915f:1;
            angle=(col<0?-1:1)*dx*w;
        }else angle=(col<0?-1:1)*(w+(pi-w)*(distance-4)/16);
        angle+=.205f-.085f*row.t;
        float x=s*cosWave(angle),z=sinWave(angle);
        float wrinkle=.5f*cosWave(7*angle+.45f*j)+.5f*cosWave(5*angle-.4f*j);
        float light=-.04f*x+.084f*z-.15f-.105f*easeCut((.18f-row.t)*5.2f);
        float r=row.r;
        if(j<26){
            light+=.076f*wrinkle+.055f*cosWave(3*angle);
            r*=1+.027f*wrinkle+.017f*sinWave(9*angle-2*row.t);
        }else{
            r*=1+.008f*cosWave(15*angle);
            light+=.05f*cosWave(15*angle);
        }
        Ink c=row.ink;
        if(inlay&&distance<4&&j!=12&&j!=24){
            if(distance<2)c=0xc23842;
            if(distance==2)c=0xffebd7;
            if(distance==3)c=0xb53141;
            if(!k)c=0xffe3c6;
            r+=.0012f*(4-distance);
        }
        return Vertex{{x*r,0,z*.961f*r},winterTone(c,light)};
    },[&](Vertex v,int j){
        float damp=1-.238f*reach*sat(-s*v.r.x*7)*easeCut((.8f-course[j].t)*4);
        v.r.x*=damp;
        return Vertex{frame[j].at(v.r),v.c};
    });
    fieldPart("Fox_Forepaws");
}


// The base of the coat previously ended on a bare ellipsoid. Carry the
// colour of the thigh over the pelvis and comb short fibres over the joint.
// The articulated tail is still built independently and has no new weights.
void winterHaunch(const Frame& body){
    struct Pelvis:Form{
        static V point(float a,float b){
            float c=cosWave(b),y=sinWave(b),x=sinWave(a),z=cosWave(a);
            float r=.294f+.01f*easeCut(-y+.26f);
            return {r*x*c,-.009f+.252f*y,-.406f+.306f*z*c+.054f*sat(-y)*x*x*c};
        }
        static Ink baseTone(float a,float b){
            float side=sinWave(a),c=cosWave(b),y=sinWave(b);
            float f=sat(-.78f*y+.045f*cosWave(14*a+4*b)-.2f);
            return blend(rose,0xffd6d0,sat(.042f-.065f*side*c+.31f*f+.055f*cosWave(a)*c));
        }
        Pelvis(){
            loft<44>(20,[&](float u,int j){
                float a=u*2*pi,b=(j-10)*pi/20;
                return Vertex{point(a,b),baseTone(a,b)};
            });
            for(int i=0;i<500;i++){
                float a=1.02f+random01(77*i+113)*4.24f;
                float b=.49f-1.62f*random01(77*i+127);
                float t=random01(77*i+133),k=random01(77*i+151);
                V v=point(a,b),end=point(a+.095f*sinWave(a),b-.136f-.136f*t);
                V normal=(v-V{0,-.009f,-.406f}).unit();
                Ink ink=baseTone(a,b);
                fibre(v-normal*.002f,end+normal*(.011f+.008f*t),ink,
                    blend(ink,0xffe9df,.063f+k*.161f),.008f+.005f*k);
            }
        }
    };
    static const Pelvis fur;
    const auto* pt=fur.vertices.data();
    loft<44>(20,[&](float,int){const Vertex& v=*pt++;return Vertex{body.at(v.r),tint(v.c)};});
#ifdef FOX_MESH
    if(obj)return;
#endif
    for(const auto& h:fur.strands)
        fibre(body.at(h.a),body.at(h.b),tint(h.root),tint(h.end),h.width);
}
