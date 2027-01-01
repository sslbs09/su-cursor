// Included inside EarForm. The base grid is also the attachment surface.
// All tufts are model-space triangles, including the finer exterior guard hairs.
std::vector<Vertex> fur;
size_t smallFur=0;
void dress(float side,Ink body,Ink lining){
    fur.reserve(3*560);
    auto rand=[&](unsigned i){return random01(i+(side<0?71429u:15641u));};
    auto tuft=[&](Vertex a,Vertex b,Vertex c){
        fur.push_back(a);
        fur.push_back(b);
        fur.push_back(c);
    };
    // Parameter space follows the original 31 x 22 cross sections. Interpolate
    // on the same diagonal as the renderer so the bases stay inside the skin.
    auto anchor=[&](float j,float i){
        int y=std::min(int(j),20),x=std::min(int(i),29);
        const Vertex* q=vertices.data()+y*31+x;
        float a=i-x,b=j-y;
        return q[0].r*(1-std::max(a,b))+q[32].r*std::min(a,b)
            +(a>b?q[1].r:q[31].r)*std::abs(a-b);
    };
    auto backColor=[&](float row,float col){
        const int j=int(row),i=int(col);
        const Vertex* v=vertices.data()+j*31+i;
        return blend(blend(v[0].c,v[1].c,col-i),blend(v[31].c,v[32].c,col-i),row-j);
    };
    Ink ivory=blend(lining,0xfffaf1,.56f),milk=blend(lining,0xfff9eb,.84f);
    Ink ash=blend(lining,0x875964,.46f);
    Ink peach=blend(body,lining,.50f);
    auto line=[&](V a,V b,V cross,float width,Ink c,Ink tip){
        V w=cross*width;
        tuft({a-w,c},{a+w,c},{b,tip});
    };
    // Comb the lining down from both folds. Vary the direction, length and
    // depth continuously over the length of the ear, with a much shorter
    // nap near the tip. Leave a visible stretch of the concha below it.
    auto comb=[&](int j,int count,bool top,bool fine,unsigned seed){
        unsigned k=seed+j*19;
        float u=(j+rand(k))/count, bow=sinWave(pi*u);
        float row=(top?6.36f:6.52f)+u*(top?9.41f:8.65f);
        float band=rand(k+1);
        V root=anchor(row,top?2.98f+2.47f*band:13.96f+.93f*band);
        float cluster=.55f*sinWave(21.f*u+.4f)+.38f*sinWave(38.f*u)+.18f*sinWave(71.f*u);
        float reach=(.71f+.13f*bow+.116f*cluster+.205f*rand(k+2))*(1-.37f*easeCut((u-.78f)*4.54f));
        float x=top?.101f+.018f*bow+.054f*rand(k+3)-.040f*band+.017f*cluster:-.027f-.018f*bow-.023f*rand(k+3);
        float y=top?.126f+.089f*u+.059f*rand(k+4):.071f+.089f*u+.042f*rand(k+4);
        float z=(top?.032f:.021f)+(.014f+.015f*bow)*rand(k+5);
        float tilt=rand(k+6)-.5f;
        if(fine){reach*=.74f+.38f*rand(k+7);x+=tilt*.046f;z+=.013f;}
        V v={side*x,-y,z};
        V a=root-Z*.0035f,b=root+v*reach;
        b.y=std::max(b.y,.147f+.017f*tilt);
        V m=root+v*(reach*(.47f+.11f*tilt))+V{-side*.015f,top?-.010f:.002f,.020f}*reach;
        V normal=V{side*y,x,0}.unit();
        float w=(fine?.0044f+.0043f*band:.010f+.011f*band)*(.81f+.22f*bow);
        Ink core=blend(milk,ash,.04f+.215f*rand(k+8)+.27f*u*u);
        Ink end=blend(ivory,ash,.07f+.39f*rand(k+9)+.14f*u);
        if(top){
            float tipShade=easeCut((u-.76f)/.24f);
            core=blend(core,ash,.44f*tipShade);
            end=blend(end,ash,.76f*tipShade);
        }
        if(!top){core=blend(core,peach,.16f);end=blend(end,peach,.13f);}
        Ink base=blend(milk,ash,.09f*u+.49f*u*u);
        if(fine){line(m-Z*.009f,b+Z*.004f,normal,w,core,end);return;}
        Vertex l={a-normal*w,base},r={a+normal*w,base};
        Vertex p={m-normal*(w*.75f),blend(core,ash,.075f)},q={m+normal*(w*.69f),core};
        tuft(l,r,p);tuft(p,r,q);tuft(p,q,{b,end});
    };
    for(int i=0;i<51;i++)comb(i,51,true,false,1500);
    for(int i=0;i<29;i++)comb(i,29,false,false,2700);
    // Restore the little skirt of pale fur where the lower fold joins the
    // cheek. Its ends point into the cheek as in the 36 fitting. Keep these
    // in the small mesh too, otherwise a gap opens under the ear in a turn.
    for(int j=0;j<47;j++){
        float u=random01(j*16+83),v=random01(j*16+85),t=.16f+.575f*u;
        if(t>.410f)continue;
        float r=.265f-.232f*std::pow(std::abs(t-.19f),1.19f);
        float x=r*(.65f+.18f*v);
        V a={side*x,t*.6712f,.432f*r-.024f*t*t};
        V b={side*(x-r*(.082f+.245f*v)),t*.6712f-.083f-.068f*u,r*.521f+.028f*(1-t)};
        Ink c=blend(lining,0xa97976,.5f*random01(j*7+5)+.22f*u);
        line(a,b,V{side,-.43f,0}.unit(),j<9?.022f:.011f,c,blend(c,ivory,.54f));
    }
    for(int i=0;i<77;i++){
        float t=.23f+.589f*random01(i*5+14),q=random01(i*5+15);
        if(t>.398f)continue;
        float r=.265f-.232f*std::pow(t-.19f,1.19f);
        V a={side*(r*.887f-.017f),t*.6712f,r*.38f-.024f*t*t};
        V b={side*(r+.039f*q),t*.6712f-.058f-.043f*q,r*.428f};
        Ink c=blend(peach,0x432833,sat(t-.323f)*1.55f);
        line(a,b,V{side,.81f,0}.unit(),i<9?.019f:.007f,c,blend(c,ivory,.11f+.25f*q));
    }
    smallFur=fur.size();
    for(int i=0;i<68;i++)comb(i,68,true,true,3600);
    for(int i=0;i<40;i++)comb(i,40,false,true,5600);
    // Short, flat nap runs along the rolled margin. Only a few tips rise
    // above the dark outline. Leave the root free inside the cap binding.
    for(int j=0;j<68;j++){
        bool top=j%2==0;
        unsigned k=501+7*j;
        float row=7.34f+11.15f*((j+rand(k))/68);
        float along=.64f+.95f*rand(k+1);
        V a=anchor(row,top?.07f:17.91f),b=anchor(row+along,top?0:18);
        V d=b-a;
        V n=V{-side*d.y,side*d.x,0}.unit()*(top?1.f:-1.f);
        Ink base=blend(0x705566,0x241526,.62f+.38f*sat((row-7)/9));
        Ink tip=blend(base,top?0x997477:0xc9999c,.13f+.24f*rand(k+2));
        float l=.004f+.016f*rand(k+3);
        line(a-n*.002f,b+n*l,n,.004f+.003f*rand(k+4),base,tip);
    }
    for(int j=0;j<49;++j){
        unsigned k=7100+j*11;
        float row=7.00f+7.44f*(j+rand(k))/49.f;
        float h=rand(k+1);
        V a=anchor(row,15.10f+1.45f*h), b=anchor(row-1.12f-.63f*rand(k+2),15.86f+.63f*h);
        b=b+V{side*(.006f+.017f*rand(k+3)),0,.014f+.023f*rand(k+4)};
        float u=sat((row-7.63f)*.151f);
        Ink c=blend(lining,0x654556,.10f+.72f*u);
        line(a,b,V{side,.13f,0},.006f+.008f*h,c,blend(c,ivory,.22f+.28f*rand(k+5)));
    }
    // The short pile on the reverse follows the pink-to-charcoal gradient.
    for(int j=0;j<35;j++){
        unsigned k=8700+13*j;
        float row=5.30f+8.6f*rand(k);
        float col=18.38f+10.96f*rand(k+1);
        float v=.68f+.90f*rand(k+2);
        float next=col+.56f*(rand(k+3)-.5f);
        V a=anchor(row,col), b=anchor(row+v,next);
        V n=V{a.x,0,a.z*1.65f}.unit();
        Ink c=backColor(row,col), end=backColor(row+v,next);
        line(a-n*.002f,b+n*(.004f+.008f*rand(k+4)),n.cross(Y),.004f+.006f*rand(k+5),
             c,blend(end,rand(k+6)<.36f?0x592e48:peach,.065f+.12f*rand(k+7)));
    }
}
void drawFur(Paint& dst,const Frame& f,bool small)const{
    size_t end=small?smallFur:fur.size();
    for(size_t i=0;i<end;i+=3){
        auto at=[&](size_t j){auto& v=fur[i+j];return Vertex{f.at(v.r),v.c};};
        dst.tri(at(0),at(1),at(2));
    }
}
