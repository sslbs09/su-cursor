// Included within pet3d after Vertex. All transforms stay in the shared model.
struct Batch {
    // Mesh RGB and an oval index are mutually exclusive. Keep all 24
    // colour bits and reserve bit 24 for the full 1..256 oval range.
    static constexpr Ink ovalTag=0x01000000u;
    struct Point {
        V r; Ink payload;
        uint32_t id() const {return payload&ovalTag?payload&0x00ffffffu:0;}
    };
    struct Oval {
        V origin;float invRx;
        V i;float invRy;
        V j;float lean;
        V k;Ink col;
        V dz;Ink gradient;
    };
    static_assert(sizeof(Oval)==80 && sizeof(Point)==16);
    Point* points=nullptr;Oval* shapes=nullptr;
    static constexpr unsigned maxPoints=65536, maxShapes=256;
    static constexpr unsigned maxIndices=217088; // High-tops with full fur, hat and animated tongue. Vertex IDs stay 16-bit.
    uint16_t* indices=nullptr;
    // A loft's topology depends only on N, its row count and base vertex.
    // Reuse just that range in the same CPU index storage. A missed match
    // always regenerates it. No position, normal or colour is cached.
    struct GridHistory {
        struct Span {unsigned offset,base,cols,rows;};
        static constexpr unsigned limit=384;
        Span spans[limit];
        unsigned size=0;
        uint16_t* owner=nullptr;
    };
    GridHistory* history=nullptr;
    unsigned previous=0;
    void reuse(GridHistory& h){
        previous=h.owner==indices?h.size:0;
        history=&h;h.owner=indices;h.size=0;
    }
    uint32_t used=0,count=0,indexCount=0;
    // A regular loft has a known point/index count. Check both buffers
    // before writing, then translate the same two-triangle row each time.
    // The duplicated seam and primitive order preserve depth ties.
    template<int N>Point* grid(int bands){
        static_assert(N>0 && 2*(N+1)<=maxPoints);
        if(overflow || bands<0 || unsigned(bands)>=(maxPoints-used)/(N+1)
            || unsigned(bands)>(maxIndices-indexCount)/(6*N)){
            overflow=true;return nullptr;
        }
        struct Row{
            uint16_t idx[6*N]{};
            constexpr Row(){
                for(int i=0;i<N;i++){
                    idx[i*6]=idx[i*6+3]=i;
                    idx[i*6+1]=i+1;
                    idx[i*6+2]=idx[i*6+4]=i+N+2;
                    idx[i*6+5]=i+N+1;
                }
            }
        };
        static constexpr Row row;
        bool same=false;
        if(history&&history->size<GridHistory::limit){
            const unsigned k=history->size++;
            auto& s=history->spans[k];
            same=k<previous&&s.offset==indexCount&&s.base==used&&s.cols==N&&s.rows==unsigned(bands);
            if(!same)s={indexCount,used,N,unsigned(bands)};
        }
        auto* out=indices+indexCount;
        if(!same)for(int j=0;j<bands;j++,out+=6*N){
            const uint16_t first=uint16_t(used+j*(N+1));
            for(int i=0;i<6*N;i++)out[i]=first+row.idx[i];
        }
        Point* p=points+used;
        indexCount+=6*N*bands;used+=(N+1)*(bands+1);
        return p;
    }
    uint16_t point(Vertex a){
        if(used>=maxPoints){overflow=true;return 0;}
        points[used]={a.r,a.c&0x00ffffffu};
        return uint16_t(used++);
    }
    void face(uint16_t a,uint16_t b,uint16_t c){
        if(indexCount+3>maxIndices){overflow=true;return;}
        indices[indexCount++]=a;indices[indexCount++]=b;indices[indexCount++]=c;
    }
    bool overflow=false;
    void triangle(Vertex a, Vertex b, Vertex c){
        if(used+3>maxPoints){overflow=true;return;}
        face(used,used+1,used+2);
        points[used++]={a.r,a.c&0x00ffffffu};
        points[used++]={b.r,b.c&0x00ffffffu};
        points[used++]={c.r,c.c&0x00ffffffu};
    }
    void oval(Oval shape,float dx,float dy) {
        if(used+4>maxPoints||count>=maxShapes){overflow=true;return;}
        shapes[count++]=shape;

        float x=shape.origin.x,y=shape.origin.y;
        Point l{{x-dx,y-dy,0},ovalTag|count},r{{x+dx,y-dy,0},ovalTag|count};
        Point t{{x-dx,y+dy,0},ovalTag|count},b{{x+dx,y+dy,0},ovalTag|count};
        face(used,used+1,used+2);face(used+2,used+1,used+3);
        points[used++]=l;points[used++]=r;points[used++]=t;points[used++]=b;
    }
};
