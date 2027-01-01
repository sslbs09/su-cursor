// Both shoes are made on the hind-paw last. Coordinates are thousandths
// of a model unit. The boot and high-top share a ground plane, not a sole.
// +X is the outside of the shoe, +Z faces the toe. All cutting, shaping
// and lighting happens once, in the same local space as the foot.
struct Footwear:Form {
    static constexpr Ink leather=0x272630, tread=0x201f28, groove=0x15151d,
        piping=0xb7b3b8, milk=0xf5f3ef, stitch=0xdedbd6, wine=0xb63240;
    const bool trainer;
    static float ease(float t){t=sat(t);return t*t*(3-2*t);}
    static Ink tone(Ink c,float k){
        return k<0?blend(c,0x101322,sat(-k)):blend(c,0xfff7e8,sat(k));
    }
    struct Row {float y,half,front,rear;};
    // A short raised toe box, a curved break over the metatarsals,
    // a recessed waist and a separate padded ankle opening.
    Row section(float h)const{
        constexpr Row last[]={
            {-33,114,169,-140},{-11,116,170,-141},{10,114,165,-139},
            {28,111,150,-137},{42,106,119,-136},{54,103,85,-136},
            {74,100,57,-137},{103,101,46,-139},{135,103,40,-142},
            {163,105,39,-141},{184,102,35,-136},{196,99,32,-130}
        };
        h=std::clamp(h,0.f,10.99f);
        int i=int(h);
        auto a=last[std::max(i-1,0)],b=last[i],c=last[i+1],d=last[std::min(i+2,11)];
        auto interp=[&](float Row::*m){
            float t=h-i,f=b.*m,g=c.*m,s=(g-a.*m)*.5f,e=(d.*m-f)*.5f;
            return f+t*(s+t*(3*(g-f)-2*s-e+t*(s+e-2*(g-f))));
        };
        Row r{interp(&Row::y),interp(&Row::half),interp(&Row::front),interp(&Row::rear)};
        if(!trainer){
            r.half-=5;r.front-=9-.6f*h;r.rear+=4;
            r.y+=ease((h-3)*.26f)*6;
        }
        return r;
    }
    static V shape(float a,Row r){
        float c=cosWave(a),s=sinWave(a);
        return {s*r.half*(1+.27f*c*c+.073f*c),r.y,(r.front+r.rear+(r.front-r.rear)*c)*.5f};
    }
    V surface(float a,float h)const{
        auto r=section(h);
        V p=shape(a,r);
        float c=cosWave(a),s=sinWave(a);
        float crown=ease((h-1)*.4f)*(1-ease((h-5)*.5f));
        p.y+=crown*(6*c-7*s*s);
        p.y-=ease((h-6)*.25f)*s*s*(trainer?16:6);
        return p;
    }
    V normal(float a,float h)const{
        V across=surface(a+.012f,h)-surface(a-.012f,h);
        V up=surface(a,h+.016f)-surface(a,h-.016f);
        return across.cross(up).unit();
    }
    V skin(float a,float h,float thickness=0)const{
        return surface(a,h)+normal(a,h)*thickness;
    }
    // Baked light follows each panel, even where it turns under a binding.
    static float soft(V n){
        return .56f*n.y+.27f*n.z-.19f*n.x+.12f*n.x*n.x;
    }
    Vertex leatherAt(float a,float h,float pad,Ink color,float edge=0)const{
        auto n=normal(a,h);
        float light=soft(n);
        float k=edge+.23f*light-.064f*(1-ease(h*.49f));
        if(color==leather){
            float catchlight=ease(1-std::abs(n.z+.21f)*1.27f);
            k+=.112f*catchlight*ease((h-1.f)*.39f)-.103f*ease((h-7)*.89f);
        }
        return {surface(a,h)+n*pad,tone(color,k)};
    }
    // Round the cross-section of a real length of piping or thread. The
    // tighter inner edge is hidden inside its host, including at both ends.
    template<int Steps,class Path>void cord(Path point,float radius,Ink c){
        loft<Steps>(4,[&](float t,int j){
            V mid=point(t),tangent=(point(t+.002f)-point(t-.002f)).unit();
            V out={mid.x*.82f,std::max(0.f,mid.y)*.12f,mid.z+45};
            V axis=tangent.cross(out).unit();
            V up=axis.cross(tangent);
            float a=(j-2)*.91f;
            return Vertex{mid+(axis*sinWave(a)+up*cosWave(a))*radius,tone(c,.13f*cosWave(a)-.15f*std::abs(j-2))};
        });
    }
    void upper(){
        loft<36>(20,[&](float u,int j){
            float a=u*pi*2,h=j*.5f;
            return leatherAt(a,h,0,leather,.027f*cosWave(3*a+.2f*h)-.12f*ease((h-8)*.55f));
        });
        // Soft rolled opening with a dark recess behind the facing.
        loft<32>(7,[&](float t,int j){
            constexpr float h[]={9.28f,9.45f,9.94f,10.21f,10.35f,10.1f,9.7f,8.2f};
            constexpr float pad[]={-1,3,5,3,-3,-11,-15,-21};
            constexpr float lit[]={-.19f,.04f,.11f,.16f,.055f,-.21f,-.38f,-.6f};
            float a=t*2*pi;
            auto v=surface(a,h[j]);
            v=v+V{sinWave(a),0,cosWave(a)}*pad[j];
            return Vertex{v,tone(j>=5?groove:leather,lit[j]+.04f*cosWave(2*a))};
        });
        // Inner ribbed lining turns in toward the trouser cuff.
        loft<28>(4,[&](float t,int j){
            float a=t*pi*2;
            constexpr float r[]={73,78,82,83,78};
            constexpr float h[]={146,174,179,177,172};
            constexpr Ink color[]={0x10101a,0x222029,0x34303c,0x191821,0x12131b};
            return Vertex{{r[j]*sinWave(a),h[j]-14*sinWave(a)*sinWave(a),.86f*r[j]*cosWave(a)-50},color[j]};
        });
    }

    // Toe spring and the raised waist continue down through the sidewall.
    float spring(float c)const{
        return 14*ease((c-.56f)*2.28f)+4*ease((-c-.71f)*3.45f)
              +8*ease(1-std::abs(c+.20f)*3.1f);
    }
    void outsole(){
        // The first ledge meets the upper. Each narrow step has its own
        // colour stop so the welt stays legible at desktop scale.
        constexpr float wall[]={-23,-23,-24,-26,-29,-32,-44,-48,-49,-53,-56,-58,-63,-69,-71,-71};
        constexpr float add[]={-2,5,10,12,13,13,13,13,14,14,14,14,15,14,10,-2};
        constexpr Ink highTop[]={0x35333c,0x6f6c74,0xe3ded3,0xfff9eb,0xf7f5f0,0xd7d3ce,0xeeeae1,
            0xe0ddd5,0xb7aaa4,0xb43443,0xac2e3d,0x531e29,0x34343b,0x24232a,0x171820,0x12131b};
        constexpr Ink fieldSole[]={0x19171d,0x211f25,0x4b4953,0x67666c,0x38373f,0x28272e,0x35343b,
            0x302f37,0x1c1b20,0x1d1d22,0x45434a,0x313137,0x272730,0x24232a,0x171820,0x12131b};
        auto edge=[&](float a,int j){
            float c=cosWave(a),d=add[j];
            auto r=section(0);r.half+=d;r.front+=d;r.rear-=d;
            r.y=wall[j]+spring(c)*(.6f-.006f*wall[j]);
            if(!trainer){
                // Rubber lip grows continuously out of the toe end of the sole.
                float toe=ease((c-.73f)*3.8f)*9+ease((c-.89f)*14.f)*18;
                r.y+=toe*(1-ease(j/6.f));
            }
            auto v=shape(a,r);
            float k=.042f*c-.062f*sinWave(a)+.018f*cosWave(4*a);
            if(!trainer && j>=10)k-=.084f*ease((std::abs(sinWave(15*a))-.64f)*2.9f);
            return Vertex{v,tone(trainer?highTop[j]:fieldSole[j],k)};
        };
        loft<40>(15,[&](float t,int j){return edge(t*pi*2,j);});
        loft<40>(1,[&](float t,int j){
            return j?Vertex{{0,-60,9},groove}:edge(t*pi*2,15);
        });
        // Split chevron lugs. The tread sits into a continuous base, so
        // there is no hole through the toe or heel when the foot lifts.
        for(int k=0;k<7;k++)for(float side:{-1.f,1.f}){
            constexpr float z[]={-118,-78,-37,4,46,87,129};
            constexpr float reach[]={83,106,111,112,118,112,97};
            float l=reach[k]-(trainer?0:5);
            float rake=k<3?1.f:-1.f;
            loft<8>(4,[&](float t,int j){
                constexpr float profile[]={1,1,.935f,.82f,0};
                constexpr float heights[]={-55,-78,-82,-83,-83};
                constexpr Ink color[]={0x1a1a23,0x2e2e38,0x53515b,0x3b3943,0x302f36};
                constexpr float xs[]={-1,-.83f,.78f,1,1,.85f,-.83f,-1,-1};
                constexpr float zs[]={-.56f,-1,-1,-.54f,.49f,1,1,.49f,-.56f};
                int i=int(t*8+.5f);
                float x=(l+4+xs[i]*(l-4)*profile[j])*.5f;
                float z0=z[k]+zs[i]*(trainer?13.f:15.f)*profile[j]+rake*(x/l-.5f)*(trainer?24:29);
                float lift=spring((z0-14)/169.f);
                return Vertex{{side*x,heights[j]+lift,z0},k==3&&trainer?tone(wine,-.05f*j):color[j]};
            });
        }
    }

    // All the overlay cuts are made on the last. The sidewalls roll back
    // into the base instead of ending in a free rectangular edge.
    static float bevel(float u,float v){
        return ease(14*std::min(1-std::abs(u),1-std::abs(v)));
    }
    void panels(){
        auto width=[&](float h){
            float top=trainer?.70f:.625f;
            return top+(trainer?1.16f:.64f)*(1-ease((h-.81f)*.272f))
                +.066f*sinWave(h*1.47f);
        };
        float height=trainer?5.72f:7.83f;
        loft<28>(18,[&](float t,int j){
            float u=2*t-1,v=j/18.f;
            float h=.24f+(height-.24f)*v;
            float b=bevel(u,2*v-1);
            return leatherAt(width(h)*u,h,5*b-.7f,milk,-.23f*(1-b)-.042f*std::abs(u));
        });
        // Doubled seam where the toe guard turns over the instep.
        loft<28>(6,[&](float t,int j){
            float u=2*t-1;
            float h=3.64f-1.04f*u*u+(trainer?.16f:-.175f);
            constexpr float d[]={-.89f,-.51f,-.25f,-.11f,-.052f,0,.04f};
            constexpr float p[]={4,7,7.7f,8,7.2f,5,3};
            constexpr Ink colors[]={0xe3dfdf,0xf4f1eb,0xeae6e2,0xfcfaf5,0xcbc6bf,0x999699,0x867f80};
            h+=d[j];
            return leatherAt(.978f*u*width(h),h,p[j]*ease(15*(1-std::abs(u))),colors[j]);
        });
        for(float side:{-1.f,1.f}){
            cord<18>([&](float t){
                float h=.64f+(height-1.14f)*t;
                return skin(side*(width(h)+.027f),h,1.2f);
            },1.5f,trainer?0x77747a:0xbfb8af);
        }
        if(!trainer){
            // Broad white heel counter cut into the black quarters.
            loft<18>(13,[&](float t,int j){
                float u=2*t-1,v=j/13.f;
                float h=.23f+v*(4.13f-1.67f*u*u);
                float b=bevel(u,v*2-1);
                return leatherAt(pi+.758f*u,h,5*b-.4f,milk,-.16f*(1-b));
            });
        }else{
            for(float side:{-1.f,1.f}){
                // A single swept leather quarter follows the toe/heel transition.
                auto top=[](float t){return 1.38f+2.96f*ease(t)-.36f*sinWave(2*pi*t);};
                auto along=[](float t){return 1.29f+t*1.84f;};
                loft<19>(8,[&](float t,int j){
                    float v=j/8.f,b=bevel(2*t-1,2*v-1);
                    float a=side*along(t);
                    float h=.24f+v*(top(t)-.24f);
                    return leatherAt(a,h,b*4.5f-.5f,0xe4e0dd,-.26f*(1-b));
                });
                cord<18>([&](float t){
                    return skin(side*along(t),top(t)+.037f,1.f);
                },1.4f,0x8e8990);
                cord<18>([&](float t){
                    return skin(side*along(t),top(t)-.275f,4.2f);
                },1.2f,milk);
            }
            // Moulded heel stay with red piping, flush at the edges.
            loft<12>(10,[&](float t,int j){
                float u=t*2-1,v=j*.1f;
                float h=.3f+(8.7f-.7f*u*u)*v;
                float a=pi+.38f*u*(1-.29f*sinWave(pi*v));
                float b=bevel(u,v*2-1);
                return leatherAt(a,h,8*b-.35f,0x37353e,-.32f*(1-b));
            });
        }
    }

    // The tongue is centred on the front. Eyelets sit on the curled
    // dark facings. Each ribbon dips into the eye and passes over its mate.
    void lacing(){
        auto eyeAngle=[](float v){return .521f+.053f*cosWave(pi*v);};
        auto eyeRow=[](float v){return 5.07f+3.86f*v;};
        loft<18>(15,[&](float t,int j){
            float u=t*2-1,v=j/15.f;
            float h=4.21f+(6.42f-.51f*u*u)*v;
            float pad=7+7*(1-u*u)+4*ease((v-.68f)*4.1f);
            float b=bevel(u,v*2-1);
            Ink c=j>=13?milk:j==12?0xc5c0ba:0xede8df;
            auto q=leatherAt(.64f*u,h,pad*b-.5f,c,-.23f*(1-b)-.06f*u*u);
            q.r.y+=11*ease((v-.73f)*3.72f)*(1-u*u*.7f);
            return q;
        });
        for(float s:{-1.f,1.f}){
            loft<7>(12,[&](float t,int j){
                float u=t*2-1,v=j/12.f;
                float h=4.04f+(5.67f-.26f*u*u)*v;
                float b=bevel(u,2*v-1);
                return leatherAt(s*(eyeAngle((h-5.07f)/3.86f)+u*.208f),h,14*b,0x39363e,-.27f*(1-b));
            });
            cord<14>([&](float v){
                return skin(s*(eyeAngle(v)+.133f),eyeRow(v),14.f);
            },1.27f,0x9e9690);
            for(int k=0;k<=4;k++){
                float v=k*.25f,a=s*eyeAngle(v),h=eyeRow(v);
                V o=skin(a,h,13.5f),n=normal(a,h);
                V x=Y.cross(n).unit(),y=n.cross(x);
                loft<10>(5,[&](float t,int j){
                    constexpr float radius[]={10,9,7,5.4f,4,0};
                    constexpr float pad[]={-1,2,3,2,.7f,.5f};
                    constexpr Ink color[]={0x58575b,0x938a84,0xe0d4c3,0x696263,0x151620,0x100f17};
                    V radial=x*cosWave(t*pi*2)+y*sinWave(t*pi*2);
                    return Vertex{o+radial*radius[j]+n*pad[j],tone(color[j],.2f*radial.y)};
                });
            }
        }
        for(int k=0;k<4;k++)for(float s:{-1.f,1.f}){
            loft<12>(5,[&](float t,int j){
                constexpr float widths[]={-1,-.87f,-.49f,.45f,.86f,1};
                constexpr float curve[]={-2,1,1.9f,1.9f,1,-2};
                constexpr Ink textile[]={0x661d2c,0x942d39,0xd33e4b,0xd8424c,0xf47973,0x6d2630};
                float edge=sinWave(pi*t),v=(k+t)*.25f,up=widths[j];
                float a=s*eyeAngle(v)*(1-2*t);
                float h=eyeRow(v)+up*(.14f+.093f*edge);
                float lift=14+(s>0?12.5f:5.5f)*edge+curve[j];
                return leatherAt(a,h,lift,textile[j],-.09f*(1-edge));
            });
        }
    }

    void fieldWrap(){
        // A folded ivory gaiter. Its bottom edge sweeps down from the
        // outer ankle into the instep, with the return on the inside.
        auto low=[](float a){return 6.31f+.79f*sinWave(a-.87f)+.24f*cosWave(2*a+.6f);};
        auto high=[](float a){return 10.40f-.54f*sinWave(a+.92f)+.14f*cosWave(3*a);};
        auto cuff=[&](float a,float t){return low(a)+(high(a)-low(a))*t;};
        loft<36>(12,[&](float t,int j){
            float a=pi*2*t;
            constexpr float h[]={0,.02f,.055f,.085f,.16f,.37f,.48f,.57f,.74f,.91f,.95f,.99f,1};
            constexpr float lift[]={-2,8,12,12,10,8,7,8,11,14,15,11,-5};
            constexpr Ink cloth[]={0x211f28,0x88858b,0xe2ddd9,0xfffdf5,0xeeeae6,0xfaf8f6,0xe7e4e3,
                0xf2efed,0xfaf6ee,0xe0dcd8,0xfffdf5,0xebe7e2,0x8e8a8b};
            float crease=sinWave(3*a+2*h[j])+.4f*cosWave(7*a-3*h[j]);
            return leatherAt(a,cuff(a,h[j]),lift[j]+crease*1.4f,cloth[j],.041f*crease);
        });
        // Flap and inset black webbing wrap around the outer ankle.
        auto patch=[&](float u,float v,float pad,Ink c,float k){
            float a=.725f+.667f*u-.25f*v;
            float along=.5f+.333f*v+.101f*u;
            return leatherAt(a,cuff(a,along),pad,c,k);
        };
        loft<18>(10,[&](float t,int j){
            float u=2*t-1,v=j*.2f-1,b=bevel(u,v);
            return patch(u,v,5+12*b,milk,-.32f*(1-b));
        });
        loft<16>(8,[&](float t,int j){
            float u=2*t-1,v=j*.25f-1,b=bevel(u,v);
            return patch(.84f*u,.81f*v,16+b*4,0x1b1c23,-.3f*(1-b)+.021f*cosWave(31*u));
        });
        for(float end:{-1.f,1.f})for(float direction:{-1.f,1.f}){
            loft<6>(2,[&](float t,int j){
                float u=end*.532f+.185f*(t*2-1);
                float v=direction*(t*2-1)*.53f+(j-1)*.093f;
                return patch(u,v,22.f+.65f*direction,j==0?0xafa89d:milk,0);
            });
        }
    }
    // A row of inset short stitches. Both ends return into the leather.
    template<int Count,class Path>void thread(Path path,Ink c){
        loft<2>(Count*4-1,[&](float t,int j){
            int stitchNo=j/4,phase=j%4;
            constexpr float where[]={.06f,.13f,.66f,.77f};
            float u=(stitchNo+where[phase])/Count;
            V q=path(u),d=(path(u+.002f)-path(u-.002f)).unit();
            V n=V{q.x,.24f*std::max(0.f,q.y),q.z+48}.unit();
            V b=n.cross(d).unit();
            float side=2*t-1;
            V v=q+b*(side*1.03f)+n*(phase==0||phase==3?-2.f:1.5f-side*side);
            return Vertex{v,tone(c,-.14f*side*side)};
        });
    }
    void finishLeather(){
        // A curved leather quarter and a stitched top line break up the
        // ankle. The fall of this seam follows the collar on each style.
        for(float s:{-1.f,1.f}){
            auto cut=[&](float t,float u,float pad){
                float a=s*(.67f+(trainer?2.26f:pi-.67f)*t);
                float h=trainer?8.14f-2.92f*ease(t*2.2f)+1.41f*ease((t-.53f)*2.1f):
                                6.03f-2.23f*ease(t*1.87f)+1.39f*ease((t-.57f)*2.33f);
                return leatherAt(a,h+u,pad,0x302e37);
            };
            loft<24>(4,[&](float t,int j){
                constexpr float rise[]={-.25f,-.08f,0,.086f,.48f};
                constexpr float pad[]={-.3f,1.2f,2.4f,2.6f,-.4f};
                constexpr Ink ink[]={0x222129,0x191821,0x554e55,0x413e46,0x292832};
                auto v=cut(t,rise[j],pad[j]);
                v.c=ink[j];return v;
            });
            thread<14>([&](float u){return cut(.058f+.942f*u,.16f,2.15f).r;},0xb3a59d);
        }
        if(trainer){
            // A small reflective heel strip carries the red welt up the back.
            loft<8>(4,[&](float t,int j){
                float u=t*2-1;
                constexpr float h[]={2.53f,2.57f,2.72f,2.86f,2.91f};
                constexpr Ink colors[]={0x311e26,0x942e38,0xed6670,0xa32633,0x381d26};
                return leatherAt(pi+u*.258f,h[j],9.5f,colors[j]);
            });
            for(float s:{-1.f,1.f}){
                thread<11>([&](float u){
                    float h=1.11f+u*6.9f;
                    return skin(pi+s*(.316f-.096f*sinWave(pi*(h-.3f)/8.7f)),h,8.f);
                },0x958f91);
            }
        }else{
            thread<17>([&](float t){return skin(pi+(t-.5f)*1.29f,4.11f-4.34f*(t-.5f)*(t-.5f),4.35f);},0x918a89);
            // The outside cuff is folded over a second, narrower underlay.
            loft<24>(4,[&](float t,int j){
                float a=1.43f+t*3.92f;
                float v=6.31f+.79f*sinWave(a-.87f)+.24f*cosWave(2*a+.6f);
                float h=v+.42f+1.34f*t+.045f*j;
                constexpr Ink binding[]={0xb4aeab,0xb9b3b3,0xdcdada,0xfbf6ed,0xe7dfd6};
                return leatherAt(a,h,10.4f+1.4f*cosWave((j-2)*pi*.5f),binding[j]);
            });
        }
    }
    explicit Footwear(bool sport):trainer(sport){
        upper();
        panels();
        outsole();
        if(sport)lacing();else fieldWrap();
        finishLeather();
    }
};
// The final rings sit inside the opening and rotate with the shoe.
// Keep the upper cloth in the leg frame, tapering only near the rim.
static V bootCuff(V p,const Frame& foot,float x,float z,int ring){
    if(ring>=0){
        constexpr float height[]={.218f,.195f,.162f,.124f};
        constexpr float radius[]={.073f,.071f,.062f,.050f};
        return foot.at({x*radius[ring],height[ring],z*radius[ring]*.89f-.05f});
    }
    V d=p-foot.o;
    float y=d.dot(foot.y);
    if(y>=.322f)return p;
    float a=d.dot(foot.x),b=d.dot(foot.z)+.05f;
    float r2=a*a+b*b;
    float radius=.057f+.131f*easeCut((y-.207f)*8.7f);
    if(r2<=radius*radius)return p;
    float fold=easeCut((.322f-y)*20.f)*(1-radius/std::sqrt(r2));
    return p-(foot.x*a+foot.z*b)*fold;
}

void drawShoe(Frame f,float side,float width,float load,bool sport){
    // Keep one immutable last per style. Compression follows the ankle
    // frame and preserves sole contact through the stance phase.
    const auto& model=cutTable(sport,[&]{return Footwear(sport);});
    f.x=f.x*(side*.001f*(.85f+.173f*width));
    f.y=f.y*(.001f*(1+.032f*(1-load)));
    f.z=f.z*.001f;
    model.drawGrid(*this,f);
}
