// The hood binding and the last cervical ring share the same skull anchor.
V neckAnchor()const{return head.at({0,-.115f,-.115f});}

// A Hermite spine follows the two frames through the roll. The cross section
// goes from shoulder width to head scale independently of the camera.
void rolledNeck(float chest,float roll){
    const float width=look.ratio(FoxStyle::Width);
    const float hScale=look.ratio(FoxStyle::Head);
    const float blendIn=easeCut(roll*3.6f);
    const V by=base.y, bz=base.z;
    const V hy=head.y.unit(), hz=head.z.unit();
    // Root inside upper thorax (sternum-to-scapula); tip inside skull base
    // behind the jaw and below the occiput (scales with head frame).
    const V a=base.at({0,chest+.112f,.395f});
    const V b=neckAnchor();
    const V chord=b-a;
    const float len=std::sqrt(std::max(1e-6f,chord.dot(chord)));
    const V dir=chord*(1.f/len);
    const V t0=(bz*.78f+by*.20f+dir*.48f).unit();
    const V t1=(hy*.52f+hz*.34f+dir*.68f).unit();
    const V headDorsal=(hy*.78f-hz*.62f).unit();
    const float handle=.82f*len;

    constexpr int rings=11, sides=24;
    // Organic silhouette: flares gently into thorax root & skull base with
    // a natural cervical waist in the middle (never a uniform thick cylinder).
    static constexpr float section[rings+1]={
        .120f,.174f,.194f,.198f,.186f,.178f,.180f,.191f,.209f,.220f,.188f,.075f
    };
    struct Section {
        V radial[rings+1][sides];
        float bib[sides];
        Section(){
            for(int i=0;i<sides;++i){
                float a=i*(2*pi/sides);
                float c=cosWave(a),s=sinWave(a);
                bib[i]=easeCut((.18f-s)*1.12f);
                for(int j=0;j<=rings;++j){
                    float t=float(j)/rings;
                    float arch=sinWave(pi*t);
                    float jaw=easeCut((t-.48f)*2.6f)*(1-.7f*easeCut((t-.86f)*7.f));
                    float inset=s<0?.009f*arch+.012f*jaw:.012f*arch;
                    radial[j][i]={c*section[j],s*(section[j]-s*inset),0};
                }
            }
        }
    };
    static const Section ring;
    V pos[rings+1][sides], center[rings+1];
    for(int j=0;j<=rings;++j){
        float t=float(j)/rings, st=easeCut(t);
        float t2=t*t, t3=t2*t;
        V cPos=a*(2*t3-3*t2+1)+t0*(handle*(t3-2*t2+t))+b*(-2*t3+3*t2)+t1*(handle*(t3-t2));
        V tan=(chord*(6*t*(1-t))+t0*(handle*(3*t2-4*t+1))+t1*(handle*(3*t2-2*t))).unit();
        V upHint=(by*(1-st)+headDorsal*st).unit();
        V across=upHint.cross(tan).unit();
        V up=tan.cross(across).unit();
        center[j]=cPos;
        across=across*((width*(1-st)+hScale*st)*blendIn);
        up=up*((1-st+hScale*st)*blendIn);
        for(int i=0;i<sides;++i){
            V offset=ring.radial[j][i];
            pos[j][i]=cPos+across*offset.x+up*offset.y;
        }
    }
    const Ink fur=look.rgb[FoxStyle::Fur], cream=tint(0xffeee3);
    Vertex grid[rings+1][sides];
    V norms[rings+1][sides];
    for(int j=0;j<=rings;++j){
        float t=float(j)/rings, st=easeCut(t);
        int j0=std::max(0,j-1), j1=std::min(rings,j+1);
        for(int i=0;i<sides;++i){
            int im=(i+sides-1)%sides, ip=(i+1)%sides;
            V dpdu=pos[j][ip]-pos[j][im];
            V dpdt=pos[j1][i]-pos[j0][i];
            V n=dpdt.cross(dpdu).unit();
            if(n.dot(pos[j][i]-center[j])<0)n=n*(-1.f);
            norms[j][i]=n;
            // Match clinicBelly at root (t=0) and skullModel at head (t=1).
            float bib=ring.bib[i];
            Ink baseCol=blend(fur,cream,bib*(.72f+.14f*st));
            float bellyLit=.66f*n.y-.31f*n.x+.50f*n.z-.46f;
            float skullLit=.596f*n.y-.345f*n.x+.73f*n.z-.51f;
            float light=bellyLit*(1-st)+skullLit*st;
            Ink col=shade(baseCol,light);
            // Soft warm rim matching skullModel to eliminate dark silhouette step.
            float rim=sat((.44f-std::abs(n.z))*1.55f)*(.38f+.62f*st);
            col=blend(col,0xffeedb,rim);
            grid[j][i]={pos[j][i],col};
        }
    }
    loft<sides>(rings,[&](float u,int j){return grid[j][int(u*sides+.5f)%sides];});
#ifdef FOX_MESH
    if(obj)return;
#endif
    // Short directional guard hairs along the exposed neck-to-shoulder flow.
    const float lengthScale=blendIn*(.75f+.25f*look.ratio(FoxStyle::Fluff));
    int hairs=w>=450?132:w>=260?52:18;
    for(int k=0;k<hairs;++k){
        unsigned id=73*k+19;
        float ft=.20f+.66f*random01(id+3);
        float fu=random01(id+7);
        int j=int(ft*rings); // .20 to .86 stays inside the final ring
        int i=int(fu*sides);
        float jf=ft*rings-j;
        V p0=pos[j][i]+(pos[j+1][i]-pos[j][i])*jf;
        V n=(norms[j][i]+(norms[j+1][i]-norms[j][i])*jf).unit();
        V flow=(pos[j][i]-pos[j+1][i]).unit();
        float flen=(.017f+.020f*random01(id+11))*lengthScale;
        V p1=p0+flow*flen+n*((.004f+.005f*random01(id+17))*blendIn);
        Ink c=grid[j][i].c;
        fibre(p0,p1,c,blend(c,tip,.16f+.28f*random01(id+23)),(w>=450?.0055f:.0095f)*blendIn);
    }
}

// Rings follow the shoulder, waist and haunch. Keep the back in the same
// envelope as the cape; turn the fur roots with the underside, not the camera.
void clinicBelly(const Frame& body,float roll){
    struct Sample {
        V rest,displacement,normal;
        float cream,occlusion;
    };
    struct Coat {
        Pattern<48,30,Sample> skin;
        struct Tuft { Sample root,tip;float width,tone; };
        std::vector<Tuft> fibres;
        static Sample at(float a,float b){
            float sn=sinWave(a),cs=cosWave(a),r=cosWave(b);
            V n{r*sn,-r*cs,sinWave(b)};
            V q{.385f*n.x,.37f*n.y,.74f*n.z};
            auto bell=[](float x){float t=sat(1-x*x);return t*t;};
            float front=bell((q.z-.346f)*3.34f),rear=bell((q.z+.328f)*4.1f);
            float waist=bell((q.z+.102f)*4.f);
            float underside=easeCut((cs+.12f)*1.26f);
            float socket=(front+.86f*rear)*bell((std::abs(q.x)-.202f)*7.f)*underside;
            V offset{-.021f*n.x*waist,.024f*waist*underside+.014f*socket-.017f*front*underside,0};
            float bib=.83f-.13f*waist+.115f*cosWave(17*q.z+4*sn)+.034f*sinWave(33*q.z);
            float cream=easeCut((cs-.27f)*1.52f)*bib*easeCut((q.z+.595f)*4.2f);
            return {q,offset,{n.x,n.y,n.z*.65f},sat(cream),socket};
        }
        Coat(){
            skin.sample([](float u,float v){return at((2*u-1)*pi,(v-.5f)*pi);});
            fibres.reserve(840);
            for(int i=0;i<840;++i){
                unsigned id=37*i;
                float a=(random01(id+11)-.5f)*2.88f,b=(random01(id+17)-.5f)*1.52f;
                float r=random01(id+7);
                auto start=at(a,b),end=at(a+.063f*sinWave(2*a)+.021f*(r-.5f),b-.045f-.07f*r);
                start.rest=start.rest-start.normal*.0035f;
                end.rest=end.rest+end.normal*(.006f+.006f*r);
                fibres.push_back({start,end,.004f+.005f*random01(id+41),random01(id+8)});
            }
        }
    };
    static const Coat coat;
    const Ink fur=look.rgb[FoxStyle::Fur],cream=tint(0xffeee3);
    const float invW2=1.f/(look.ratio(FoxStyle::Width)*look.ratio(FoxStyle::Width));
    auto point=[&](const Sample& q){return body.at(q.rest+q.displacement*roll);};
    auto color=[&](const Sample& q){
        V n=(body.x*(q.normal.x*invW2)+body.y*q.normal.y+body.z*q.normal.z).unit();
        float light=.66f*n.y-.31f*n.x+.50f*n.z-.46f-.22f*q.occlusion*roll;
        return shade(blend(fur,cream,q.cream*roll),light);
    };
    coat.skin.draw(*this,[&](const Sample& q){return Vertex{point(q),color(q)};});
#ifdef FOX_MESH
    if(obj)return;
#endif
    int count=w>=450?840:w>=260?340:104;
    for(int i=0;i<count;++i){
        const auto& f=coat.fibres[i];
        V a=point(f.root),b=point(f.tip);
        Ink c=color(f.root);
        fibre(a,a+(b-a)*roll,c,blend(c,tip,.13f+.28f*f.tone),f.width);
    }
}
