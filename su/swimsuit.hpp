// Included in pet3d::Cub. All dimensions are in the same body space as
// the fox's hip, shoulder and head. Nothing here changes the skeleton.
// The jacket and swimsuit both fold under the sternum and pelvis. Preserve
// the shape above the side seam and reduce the drop below it as the body
// lowers to rest, haunches tuck or a recovering foot passes under the chest.
template<int Sections>void undercoat(const Form& garment,const Frame& body,const Pose& p){
    const float tuck=std::min(.87f,.83f*float(p.lie)+.61f*float(p.sit)+.27f*float(p.stretch)+
                              .17f*float(p.walk)+.21f*float(p.run)+.21f*float(p.brake)+.25f*float(p.pounce)+
                              .27f*float(p.rock)+.62f*float(p.curious));
    const float haunch=swimPin?.123f:.084f;
    const float rise=haunch*(.38f+.62f*sat(float(p.sleep+p.lie+p.nest)));
    // Raise the sides of the rear opening over a folded thigh. Leave the
    // waistband, spine, chest and decorative grids exactly where they were.
    // Work directly from the authored grid. Keep the crossing straps,
    // piping and hood at their original heights.
    const Vertex* v=garment.vertices.data();
    // Extra room at the shoulder on custom rigs with a large head.
    const float room=easeCut((look.ratio(FoxStyle::Head)-1.f)*11.12f+
                             .82f*std::max(0.f,(look.ratio(FoxStyle::Width)-1.f)*8.33f));
    auto neckline=[&](V q){
        if(room>0 && q.y>0 && q.z>.07f){
            const float k=room*easeCut((q.z-.07f)*3.8f)*easeCut(q.y*4.95f);
            q.y-=.046f*k;q.z-=.056f*k;q.x*=1-.086f*k;
        }
        // Narrow the top edge where it turns under the back of the head.
        // Use the same seam for the crossing straps and the shell.
        if(q.z>.15f && q.y>0){
            float dart=easeCut((q.z-.15f)*5.f)*easeCut(q.y*4.f);
            q.z-=(swimPin?.060f:.087f)*dart;
            q.y-=(swimPin?.048f:.073f)*dart;
            if(!swimPin)q.x*=1-.070f*dart;
        }
        return shoulderFold(q,float(p.rollFold));
    };
    auto compress=[&](float,int){
        auto q=*v++;
        q.r.y-=tuck*std::min(q.r.y,0.f)*(.42f+std::min(.58f,1.98f*std::abs(q.r.z)));
        float rear=sat((-q.r.z-.082f)*5.9f);
        float side=sat((std::abs(q.r.x)-.047f)*6.5f);
        q.r.y+=rise*rear*side*sat((.273f-q.r.y)*4.6f);
        return Vertex{body.at(neckline(q.r)),q.c};
    };
    auto& shell=garment.grids.front();
    loft<Sections>(shell.rows,compress);
    for(size_t i=1;i<garment.grids.size();i++){
        // Both 8-segment piping strips are attached to the summer suit.
        auto& g=garment.grids[i];
        if constexpr(Sections==48){
            loft<8>(g.rows,[&](float,int){
                auto q=*v++;return Vertex{body.at(neckline(q.r)),q.c};
            });
        }else g.emit(*this,body,v,g.rows);
    }
}
void summerSuit(const Pose& p,Frame body){
    constexpr Ink neoprene=0x24222b,pipe=0xf6bd3c,braid=0xffdc69,
                  lining=0x342835,edge=0x19171f,shine=0x585060;
    struct SwimForm:Form{
        SwimForm(){
            struct Row {float z,r;Ink c;};
            constexpr Row seams[]={
                {-.62f,.03f,edge},{-.56f,.22f,lining},{-.39f,.344f,lining},
                {-.226f,.394f,neoprene},{-.14f,.404f,neoprene},
                {-.13f,.407f,pipe},{-.110f,.412f,braid},{-.105f,.411f,edge},
                {-.077f,.411f,edge},{-.071f,.412f,pipe},{-.058f,.412f,pipe},
                {-.052f,.409f,neoprene},{.09f,.408f,neoprene},{.267f,.382f,neoprene},
                {.347f,.371f,edge},{.355f,.372f,pipe},{.37f,.367f,braid},
                {.377f,.361f,edge},{.412f,.348f,neoprene},{.508f,.308f,neoprene},
                {.596f,.233f,neoprene},{.645f,.172f,edge},{.678f,.106f,neoprene},{.692f,0,edge}
            };
            loft<48>(23,[&](float t,int j){
                auto e=seams[j];float a=2*pi*t,x=sinWave(a),y=cosWave(a);
                float side=sat((std::abs(x)-.62f)*2.8f);
                float fluting=.005f*cosWave(12*a+e.z*7);
                float r=e.r+fluting;
                float cut=.046f*side*sat((e.z-.19f)*10);
                float c= .41f*y-.19f*x+.115f*sinWave(6*a+1.3f*e.z);
                Ink ink=e.c==neoprene?blend(neoprene,shine,side*.26f):e.c;
                // A high-cut leg opening follows the hip instead of stretching
                // the dark cloth under the recovering ankle. Ease to zero at
                // the gold waistband; only the lower rear quadrant changes.
                float hip=sat((-e.z-.089f)*5.8f);
                float shape=y-.752f*std::min(y,0.f)*(hip*hip*(3-2*hip));
                return Vertex{{r*x,.014f+.965f*shape*r,e.z-cut},shade(ink,c)};
            });
            // Two piped diagonal straps cross between the shoulders.
            for(float side:{-1.f,1.f}){
                loft<8>(21,[&](float t,int j){
                    float a=j/21.f,u=t*2-1,z=-.055f+.41f*a;
                    float alpha=side*(a-.5f)*1.12f+.108f*u;
                    float r=.419f-.043f*a*a+(side>0?.008f:0);
                    Ink ink=std::abs(u)>.7f?braid:0x171721;
                    return Vertex{{r*sinWave(alpha),.023f+.966f*r*cosWave(alpha),z},ink};
                });
            }
        }
    };
    static const SwimForm suit;
    undercoat<48>(suit,body,p);
    // Flared overskirt. Elastic waist and irregular pleats, with a narrow
    // golden piping stripe. Keep the lower half clear of the rear paws.
    float air=.078f*p.cape+.023f*p.bob;
    // Cache the immutable pleats, braid and bow patterns once. Use the
    // same squared spring weight on skirt and streamers. The knot stays
    // immediately behind the waist while the lower ties clear the folds.
    struct Pleat {V pos;Ink color;float weight;};
    struct Flounce {
        Pattern<72,9,Pleat> skirt;
        Pattern<16,12,Vertex> loop[2];
        Pattern<10,9,Pleat> ribbons[2];
        Flounce(){
            skirt.sample([&](float u,float v){
                constexpr float heights[]={0,.08f,.28f,.57f,.78f,.86f,.875f,.917f,.94f,1};
                int j=int(v*9+.5f);
                float a=(2*u-1)*2.34f,x=sinWave(a),y=cosWave(a),t=heights[j];
                float wave=sinWave(18*a+.21f*t),fold=wave*(.024f*t+.004f);
                float r=.41f+.036f*t+fold;
                float z=-.145f-.347f*t+.027f*wave*t*t+.13f*t*sat(-y);
                float h=.013f+y*r+.029f*t+.009f*cosWave(11*a);
                Ink ink=(j==6||j==7)?pipe:blend(0x211f2c,0x594656,.45f+.29f*wave);
                return Pleat{{r*x,h,z},shade(ink,.35f*y-.13f*x+.13f*wave),t*t};
            });
            for(int i=0;i<2;i++){
                float s=i?1.f:-1.f;
                loop[i].sample([&](float t,float v){
                    int j=int(v*12+.5f);
                    float b=t*2*pi,h=sinWave(pi*v),arc=sinWave(.66f*pi*v);
                    float close=j==12?.025f:j==11?.84f:1.f;
                    float width=(.026f+.097f*arc)*close;
                    V point{s*(.029f+.257f*v),.04f+.048f*h+.060f*arc*close*cosWave(b),.046f*v+width*sinWave(b)};
                    return Vertex{point,shade(j==10?pipe:0x332833,.24f+.48f*cosWave(b)+.31f*sinWave(4*b))};
                });
                ribbons[i].sample([&](float u,float t){
                    float k=u*2-1;
                    float z=-.167f-.294f*t+.039f*std::abs(k)*t;
                    float x=s*(.039f+.155f*t+k*(.035f+.019f*t));
                    float h=.486f+.03f*sinWave(2*pi*t)+.035f*t*t;
                    return Pleat{{x,h,z},std::abs(k)>.84f?pipe:shade(0x392a36,k*.31f),t*t};
                });
            }
        }
    };
    static const Flounce flounce;
    auto drape=[&](const Pleat& fabric){
        auto pos=fabric.pos;pos.y+=air*fabric.weight;
        return Vertex{body.at(pos),fabric.color};
    };
    // Raise just the lateral scallops above the flexing thigh and bow.
    // The back ties still use the unmodified centre-back spring.
    float relief=.062f*hipClearance(p)+.032f*sat(float(p.lie+p.sit));
    flounce.skirt.draw(*this,[&](const Pleat& point){
        auto q=point;
        float raise=relief*point.weight*easeCut((.05f-q.pos.y)*3.55f);
        q.pos.y+=raise;q.pos.z+=.55f*raise;
        return drape(q);
    });
    // Neckline with miniature ring and gold zip pull.
    Frame front=body.shift({0,-.084f,.682f}).pitch(-.31f);
    for(float s:{-1.f,1.f}){
        line(front,{s*.141f,.115f,-.039f},{s*.04f,.03f,.018f},.015f,braid);
        line(front,{s*.04f,.03f,.018f},{0,.028f,.026f},.011f,pipe);
    }
    oval(front,{0,.013f,.024f},{.039f,.045f,.024f},pipe);
    oval(front,{0,.013f,.043f},{.021f,.024f,.008f},lining,true);
    line(front,{0,-.019f,.026f},{0,-.077f,.02f},.014f,pipe);
    // Armhole piping is built around the moving shoulder, below.

    // Ribbon tied just ahead of the tail, tilted by the cloth spring.
    Frame tie=body.shift({0,.452f,-.169f}).pitch(.12f+.092f*p.hat);
    for(int i=0;i<2;i++){
        flounce.loop[i].draw(*this,[&](const Vertex& point){return Vertex{tie.at(point.r),point.c};});
        flounce.ribbons[i].draw(*this,drape);
    }
    oval(tie,{0,.053f,.003f},{.071f,.084f,.065f},edge);
    oval(tie,{0,.121f,.003f},{.043f,.025f,.041f},braid);
}
void summerHead(float rolled){
    // Let the yoke flex around the raised shoulder, keeping both cups fixed.
    const float room=.05f*rolled*sat((look.ratio(FoxStyle::Width)-look.ratio(FoxStyle::Head))*4.55f);
    // Soft black monitoring earpieces behind the jaw and below the ears.
    // The band follows the occiput and never cuts across the eyes.
    loft<9>(32,[&](float u,int j){
        float a=(j/32.f-.5f)*3.36f,b=u*2*pi;
        float x=sinWave(a),y=cosWave(a);
        // Route the yoke behind the ear folds; return to the driver at
        // each end. The same clearance works with short and laid-back ears.
        float arch=sat((y+.08f)*4.5f);
        V v{(.52f-(.145f-room)*arch+.023f*cosWave(b))*x,(.404f+.023f*cosWave(b))*y-.079f,
             -.069f-.358f*arch-.04f*sinWave(b)};
        return Vertex{head.at(v),u>.8f&&u<.93f?0xf3bd45u:shade(0x211e26,.43f*cosWave(b))};
    });
    for(float s:{-1.f,1.f}){
        Frame f=head.shift({s*.468f,-.092f,-.006f}).yaw(1.26f*s).pitch(-.02f);
        oval(f,{0,0,0},{.159f,.169f,.079f},0x17181e,false,0x110e17);
        oval(f,{0,0,.053f},{.157f,.164f,.052f},0x565963);
        oval(f,{0,0,.078f},{.138f,.145f,.042f},0x181721);
        oval(f,{0,0,.096f},{.119f,.127f,.037f},0x444550);
        for(int j=-1;j<=1;j++)
            line(f,{.036f*j,-.022f+(j==0?-.018f:0),.134f},{.036f*j,.022f+(j==0?.018f:0),.134f},.009f,0xffd863,true);
    }
}
void summerPin(Frame ear){
    // Yellow first-aid cross on a dark inset at the outer ear.
    Frame pin=ear.shift({-.05f,.345f,.158f}).roll(-.84f);
    oval(pin,{0,0,-.045f},{.054f,.053f,.082f},0x211925);
    for(int axis=0;axis<2;axis++){
        Frame a=pin.roll(pi*.5f*axis);
        line(a,{0,-.078f,.014f},{0,.078f,.014f},.039f,0x241b28,true);
        line(a,{0,-.069f,.043f},{0,.069f,.043f},.026f,0xffd74a,true);
    }
}
