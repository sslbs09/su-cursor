// Original SU-PET forward pass. Vertex positions are in camera space.
// The model submits triangles and oriented ellipsoids into the same depth buffer.
struct Oval {
    float3 origin; float invRx;
    float3 i; float invRy;
    float3 j; float lean;
    float3 k; uint color;
    float3 dz; uint gradient;
};
StructuredBuffer<Oval> shapes : register(t0);
Texture2D<float4> pigment : register(t1);
Texture2D<float> heights : register(t2);
Buffer<float4> effectLayer : register(t3);
cbuffer View : register(b0) { float span; float opacity; float side; uint border; uint radius; uint fx; uint2 unused; };
float3 rgb(uint value){
    return float3((value>>16)&255,(value>>8)&255,value&255)/255.;
}
struct Sample {
    float4 position : SV_Position;
    float3 world : TEXCOORD0;
    float3 colour : COLOR0;
    nointerpolation uint shape : TEXCOORD1;
};
Sample geometry(float3 r:POSITION, uint col:COLOR) {
    Sample o;
    o.position=float4(r.xy*(2/span),.5-r.z*.2,1);
    o.world=r;
    o.colour=rgb(col);
    o.shape=(col & 0x01000000u) ? (col & 0x00ffffffu) : 0;
    return o;
}
float3 tint(float3 c,float light) {
    return lerp(c,light>0?rgb(0xfff9e9):rgb(0x7b3e60),
        abs(light)*(light>0?.34375:.40234375));
}
float3 localCoords(Oval s,float2 p,out float d) {
    float v=(p.y-s.origin.y)*s.invRy;
    float u=(p.x-s.origin.x-s.lean*v)*s.invRx;
    d=1-u*u-v*v;
    return float3(u,v,sqrt(saturate(d)));
}
float4 surface(Sample frag,out float depth:SV_Depth):SV_Target {
    if(!frag.shape) {
        depth=frag.position.z;
        return float4(frag.colour,1);
    }
    Oval s=shapes[frag.shape-1];
    float d;
    float3 p=localCoords(s,frag.world.xy,d);
    clip(d);
    float z=s.origin.z+dot(p,s.dz);
    depth=.5-.2*z;

    float3 c=rgb(s.color);
    if(s.gradient){
        float localY=dot(p,float3(s.i.y,s.j.y,s.k.y));
        c=lerp(c,rgb(s.gradient),saturate(.5-.5*localY));
    }
    if(!(s.color&0x1000000)) {
        c=tint(c,dot(p,float3(-.32,.70,.50))-.48);
        c=lerp(c,rgb(0xffeee5),saturate((.36-p.z)*1.65));
    }
    return float4(c,1);
}
// Resolve 2x2 subpixels with the same fine silhouette and crease rules as the CPU.
float4 quad(uint id:SV_VertexID):SV_Position {
    return float4(id==1?3:-1,id==2?3:-1,0,1);
}
float at(int2 uv) {return heights.Load(int3(uv,0));}
float4 subpixel(int2 q) {
    float4 col=pigment.Load(int3(q,0));
    if(any(q<2)||any(q>=side-2))return col;
    int2 u=int2(1,0),v=int2(0,1);
    float closest=min(min(at(q-u),at(q+u)),min(at(q-v),at(q+v)));
    if(col.a==0){
        closest=min(closest,min(min(at(q-u-v),at(q+u-v)),min(at(q-u+v),at(q+u+v))));
        if(radius>1) {
            int k=radius,j=(radius*7u+5u)/10u;
            if(all(q>=k*2)&&all(q<side-k*2)){
                closest=min(closest,min(min(at(q-k*u),at(q+k*u)),min(at(q-k*v),at(q+k*v))));
                closest=min(closest,min(min(at(q-j*u-j*v),at(q+j*u-j*v)),min(at(q-j*u+j*v),at(q+j*u+j*v))));
            }
        }
        if(closest<1 && border!=0)return float4(rgb(border),1);
    }else if(at(q)-closest>.03)col.rgb=lerp(col.rgb,rgb(0x71354a),.203125);
    return col;
}
float4 resolve(float4 pos:SV_Position):SV_Target {
    int2 q=int2(pos.xy)*2;
    float4 pet=(subpixel(q)+subpixel(q+int2(1,0))+subpixel(q+int2(0,1))+subpixel(q+int2(1,1)))*.25;
    if(fx!=0){
        float4 pixel=effectLayer.Load(int(pos.y)*int(side*.5)+int(pos.x)).bgra;
        pet=pixel+(1-pixel.a)*pet;
    }
    return pet*opacity;
}
