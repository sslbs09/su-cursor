#include <windows.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <initializer_list>
struct Stage {const char *name,*profile;};
int main(){
    for(Stage s: {Stage{"geometry","vs_5_0"},Stage{"surface","ps_5_0"},Stage{"quad","vs_5_0"},Stage{"resolve","ps_5_0"}}) {
        ID3DBlob *binary=nullptr,*errors=nullptr;
        auto hr=D3DCompileFromFile(L"su.hlsl",nullptr,nullptr,s.name,s.profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&binary,&errors);
        if(errors){fwrite(errors->GetBufferPointer(),1,errors->GetBufferSize(),stderr);errors->Release();}
        if(FAILED(hr))return 1;
        printf("inline constexpr unsigned char %s[]={",s.name);
        auto bytes=(unsigned char*)binary->GetBufferPointer();
        for(size_t i=0;i<binary->GetBufferSize();i++)printf("%s%u,",i%24?"":"\n",bytes[i]);
        puts("};");binary->Release();
    }
}
