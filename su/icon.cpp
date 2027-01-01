#include "model.hpp"
#include <cstdio>
#include <vector>
// ICO DIB is bottom-up and stores straight alpha.
#pragma pack(push,1)
struct Entry {
    uint8_t w,h,colors,reserved; uint16_t planes,bpp; uint32_t len,pos;
};
struct Info {
    uint32_t size,width,height;uint16_t planes,bpp;uint32_t compression,bytes,aux[4];
};
#pragma pack(pop)
int main(int argc,char** argv){
    if(argc!=2)return 1;
    FILE* file=fopen(argv[1],"wb");if(!file)return 2;
    unsigned short header[]={0,1,4};fwrite(header,6,1,file);
    uint32_t sizes[]={16,32,48,128},offset=6+sizeof(Entry)*4;
    for(uint32_t n:sizes){
        uint32_t bytes=40+n*n*4+((n+31)/32)*4*n;
        Entry e{(uint8_t)n,(uint8_t)n,0,0,1,32,bytes,offset};
        fwrite(&e,sizeof e,1,file);offset+=bytes;
    }
    for(uint32_t n:sizes){
        Info h{40,n,n*2,1,32,0,n*n*4,{}};
        fwrite(&h,sizeof h,1,file);
        std::vector<uint32_t> pixels(n*n);
        Pose pose;pose.yaw=.58;pose.headYaw=-.32;
        renderFox(pixels.data(),n,pose,false);
        std::vector<uint8_t> mask(((n+31)/32)*4*n);
        for(unsigned y=0;y<n;y++)for(unsigned x=0;x<n;x++){
            auto v=pixels[(n-1-y)*n+x],a=v>>24;
            if(a&&a!=255)for(int s:{0,8,16}){
                auto c=((v>>s)&255)*255/a;
                v=(v&~(255u<<s))|(c<<s);
            }
            if(!a)mask[y*((n+31)/32)*4+x/8]|=128>>(x%8);
            fwrite(&v,4,1,file);
        }
        fwrite(mask.data(),mask.size(),1,file);
    }
    return fclose(file);
}
