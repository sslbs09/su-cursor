#pragma once
#include <d3d11.h>
#include <dxgi1_6.h>
#include <dcomp.h>
#include <wrl/client.h>
#include "../model.hpp"
namespace composition {
using Microsoft::WRL::ComPtr;
using pet3d::Batch;
namespace code {
#include "shaders.hpp"
}
inline void check(HRESULT hr){if(FAILED(hr))throw hr;}
// Keep the default adapter on single-GPU machines and on older DXGI.
// Only try a distinct OS-recommended low-power device on hybrid systems.
inline ComPtr<IDXGIAdapter1> lowPowerAdapter(){
    ComPtr<IDXGIFactory6> factory;
    ComPtr<IDXGIAdapter1> first,low;
    DXGI_ADAPTER_DESC1 a{},b{};
    if(FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))||
       FAILED(factory->EnumAdapters1(0,&first))||
       FAILED(factory->EnumAdapterByGpuPreference(0,DXGI_GPU_PREFERENCE_MINIMUM_POWER,IID_PPV_ARGS(&low)))||
       FAILED(first->GetDesc1(&a))||FAILED(low->GetDesc1(&b))||
       (b.Flags&(DXGI_ADAPTER_FLAG_SOFTWARE|DXGI_ADAPTER_FLAG_REMOTE))||
       (a.AdapterLuid.HighPart==b.AdapterLuid.HighPart&&a.AdapterLuid.LowPart==b.AdapterLuid.LowPart))return {};
    return low;
}
struct Compositor {
    struct View {float span,alpha,side;unsigned border,margin,fx,pad0,pad1;};
    HWND window=nullptr;
    int size=0;
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDCompositionDevice> dcomp;
    ComPtr<IDCompositionTarget> output;
    ComPtr<IDCompositionVisual> root;
    ComPtr<IDCompositionSurface> canvas;
    ComPtr<IDXGISwapChain1> chain;
    bool hybrid=false,contentChanged=false;
    ComPtr<ID3D11Texture2D> resolved;
    ComPtr<ID3D11Buffer> extra;
    ComPtr<ID3D11ShaderResourceView> overlay;
    RECT bounds{};
    int lastX=0,lastY=0;
    unsigned draws=0;
    DXGI_ADAPTER_DESC adapter{};
    View lastView{};
    static constexpr unsigned vertexCapacity=20480, indexCapacity=61440;
    unsigned vSize=vertexCapacity,iSize=indexCapacity;
    void stream(unsigned count,unsigned stride,UINT binding,ComPtr<ID3D11Buffer>& buffer){
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth=count*stride;desc.BindFlags=binding;
        desc.Usage=D3D11_USAGE_DYNAMIC;desc.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        buffer.Reset();
        check(dev->CreateBuffer(&desc,nullptr,&buffer));
    }
    ComPtr<ID3D11Texture2D> color,depth;
    ComPtr<ID3D11ShaderResourceView> pigment,heights,shapes;
    ComPtr<ID3D11DepthStencilView> depthView;
    ComPtr<ID3D11RenderTargetView> target,display;
    ComPtr<ID3D11Buffer> vertices,indices,params,ovals;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11VertexShader> geometry,quad;
    ComPtr<ID3D11PixelShader> surface,resolve;
    pet3d::Cub cub;
    std::unique_ptr<Batch::Point[]> data{new Batch::Point[Batch::maxPoints]};
    Batch::GridHistory grids;
    uint16_t order[Batch::maxIndices];
    uint16_t lastOrder[Batch::maxIndices];
    unsigned lastCount=0;
    Batch::Oval objects[Batch::maxShapes]{};
    // The worker creates unattached resources. It hands them off once
    // through join(); the window target stays on its creator's UI thread.
    void prepare(int side,int outfit,IDXGIAdapter* low=nullptr,bool flip=false){
        hybrid=low!=nullptr;
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        // A single small draw list does not amortize a separate driver
        // submission thread. Leave D3D's thread safety intact. The worker
        // creates the device, then transfers exclusive use to the UI thread.
        auto make=[&](UINT flags){
            return D3D11CreateDevice(low,low?D3D_DRIVER_TYPE_UNKNOWN:D3D_DRIVER_TYPE_HARDWARE,nullptr,
                D3D11_CREATE_DEVICE_BGRA_SUPPORT|flags,&level,1,D3D11_SDK_VERSION,
                dev.ReleaseAndGetAddressOf(),nullptr,ctx.ReleaseAndGetAddressOf());
        };
        if(FAILED(make(D3D11_CREATE_DEVICE_PREVENT_INTERNAL_THREADING_OPTIMIZATIONS)))
            check(make(0));
        ComPtr<IDXGIDevice> dxgi;
        ComPtr<IDXGIAdapter> deviceAdapter;
        check(dev.As(&dxgi));check(dxgi->GetAdapter(&deviceAdapter));
        check(deviceAdapter->GetDesc(&adapter));
        check(dev->CreateVertexShader(code::geometry,sizeof code::geometry,nullptr,&geometry));
        check(dev->CreateVertexShader(code::quad,sizeof code::quad,nullptr,&quad));
        check(dev->CreatePixelShader(code::surface,sizeof code::surface,nullptr,&surface));
        check(dev->CreatePixelShader(code::resolve,sizeof code::resolve,nullptr,&resolve));
        D3D11_INPUT_ELEMENT_DESC attrs[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32_UINT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0}
        };
        check(dev->CreateInputLayout(attrs,2,code::geometry,sizeof code::geometry,&layout));
        D3D11_BUFFER_DESC desc{};
        stream(vSize,sizeof(Batch::Point),D3D11_BIND_VERTEX_BUFFER,vertices);
        stream(iSize,sizeof(uint16_t),D3D11_BIND_INDEX_BUFFER,indices);
        desc={};desc.ByteWidth=sizeof(View);desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        check(dev->CreateBuffer(&desc,nullptr,&params));
        desc.ByteWidth=sizeof(objects);desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        desc.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;desc.StructureByteStride=sizeof(Batch::Oval);
        check(dev->CreateBuffer(&desc,nullptr,&ovals));check(dev->CreateShaderResourceView(ovals.Get(),nullptr,&shapes));
        D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;
        rd.DepthClipEnable=TRUE;
        check(dev->CreateRasterizerState(&rd,&raster));
        ComPtr<IDXGIDevice> dx;
        check(dev.As(&dx));
        check(DCompositionCreateDevice(dx.Get(),IID_PPV_ARGS(&dcomp)));
        check(dcomp->CreateVisual(&root));
        // Force the first texture allocations and driver pipeline creation
        // before the handoff. No target is attached and nothing is shown.
        // Exercise both shader bindings on the preparation thread. An empty
        // overlay uses the same upload/resolve path as the first visible spark.
        // No extra texture or CPU staging buffer is retained after startup.
        {
            std::vector<uint32_t> clear(size_t(side)*side);
            draw(side,Pose{},outfit,100,clear.data(),flip);
            upload();
        }
        draw(side,Pose{},outfit,100,nullptr,flip);
        upload();
        check(dcomp->Commit());
    }
    void attach(HWND win){
        window=win;
        check(dcomp->CreateTargetForHwnd(win,TRUE,&output));
        check(output->SetRoot(root.Get()));
        if(!SetLayeredWindowAttributes(win,0,255,LWA_ALPHA))throw HRESULT(E_FAIL);
    }
    void flipTarget(int n){
        ComPtr<IDXGIDevice> dx;
        check(dev.As(&dx));
        ComPtr<IDXGIAdapter> deviceAdapter;
        check(dx->GetAdapter(&deviceAdapter));
        ComPtr<IDXGIFactory2> factory;
        check(deviceAdapter->GetParent(IID_PPV_ARGS(&factory)));
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width=desc.Height=n;
        desc.SampleDesc.Count=1;
        desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount=2;
        desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.Scaling=DXGI_SCALING_STRETCH;
        desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.AlphaMode=DXGI_ALPHA_MODE_PREMULTIPLIED;
        check(factory->CreateSwapChainForComposition(dev.Get(),&desc,nullptr,&chain));
        check(chain->GetBuffer(0,IID_PPV_ARGS(&resolved)));
        check(root->SetContent(chain.Get()));
    }
    void resize(int n,bool flip){
        ctx->ClearState();
        display.Reset();color.Reset();depth.Reset();
        depthView.Reset();target.Reset();pigment.Reset();heights.Reset();
        canvas.Reset();resolved.Reset();overlay.Reset();extra.Reset();
        chain.Reset();
        contentChanged=true;
        D3D11_TEXTURE2D_DESC picture{};
        picture.Width=picture.Height=n;picture.ArraySize=picture.MipLevels=picture.SampleDesc.Count=1;
        picture.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        picture.BindFlags=D3D11_BIND_RENDER_TARGET;
        if(flip)flipTarget(n);
        else{
            check(dcomp->CreateSurface(n,n,DXGI_FORMAT_B8G8R8A8_UNORM,DXGI_ALPHA_MODE_PREMULTIPLIED,&canvas));
            check(root->SetContent(canvas.Get()));
            check(dev->CreateTexture2D(&picture,nullptr,&resolved));
        }
        check(dev->CreateRenderTargetView(resolved.Get(),nullptr,&display));
        // Effect pixels are already packed in row order. A typed linear
        // buffer avoids texture upload staging on integrated adapters.
        stream(n*n,4,D3D11_BIND_SHADER_RESOURCE,extra);
        D3D11_SHADER_RESOURCE_VIEW_DESC fxView{};
        fxView.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        fxView.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;
        fxView.Buffer.NumElements=n*n;
        check(dev->CreateShaderResourceView(extra.Get(),&fxView,&overlay));
        D3D11_TEXTURE2D_DESC d{};
        d.Width=d.Height=n*2;d.ArraySize=d.MipLevels=d.SampleDesc.Count=1;
        d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        check(dev->CreateTexture2D(&d,nullptr,&color));
        check(dev->CreateRenderTargetView(color.Get(),nullptr,&target));check(dev->CreateShaderResourceView(color.Get(),nullptr,&pigment));
        d.Format=DXGI_FORMAT_R32_TYPELESS;d.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
        check(dev->CreateTexture2D(&d,nullptr,&depth));
        D3D11_DEPTH_STENCIL_VIEW_DESC ds{};ds.Format=DXGI_FORMAT_D32_FLOAT;ds.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
        check(dev->CreateDepthStencilView(depth.Get(),&ds,&depthView));
        D3D11_SHADER_RESOURCE_VIEW_DESC srv{};srv.Format=DXGI_FORMAT_R32_FLOAT;
        srv.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;srv.Texture2D.MipLevels=1;
        check(dev->CreateShaderResourceView(depth.Get(),&srv,&heights));
        ctx->RSSetState(raster.Get());ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetConstantBuffers(0,1,params.GetAddressOf());ctx->PSSetConstantBuffers(0,1,params.GetAddressOf());
        ctx->PSSetShaderResources(0,1,shapes.GetAddressOf());
        UINT stride=sizeof(Batch::Point),offset=0;
        ctx->IASetVertexBuffers(0,1,vertices.GetAddressOf(),&stride,&offset);
        ctx->IASetIndexBuffer(indices.Get(),DXGI_FORMAT_R16_UINT,0);
        size=n;
    }
    void draw(int n, const Pose& pose,int outfit,int alpha,const uint32_t* ink,bool flip=false){
        flip=flip&&hybrid;
        if(size!=n || bool(chain)!=flip)resize(n,flip);
        Batch b;b.points=data.get();b.shapes=objects;b.indices=order;b.reuse(grids);
        float span=pose.projectionSpan(n);
        cub.batch=&b;cub.w=n*2;cub.scale=2*n/span;
        cub.build(pose,outfit);cub.batch=nullptr;
        if(b.overflow || !b.used)throw HRESULT(E_FAIL);
        unsigned margin=(2*n<420?1:std::min(5,2*n/210))+cub.borderExtra;
        View view{span,alpha*.01f,n*2.f,cub.borderColor,margin,unsigned(ink!=nullptr),0,0};
        if(ink){
            D3D11_MAPPED_SUBRESOURCE layer{};
            check(ctx->Map(extra.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&layer));
            memcpy(layer.pData,ink,size_t(n)*n*4);
            ctx->Unmap(extra.Get(),0);
        }
        // Match the usual rig, grow once for denser meshes. Renaming a
        // discarded dynamic buffer should not allocate for three unused rigs.
        if(b.used>vSize){
            stream(vSize=Batch::maxPoints,sizeof(Batch::Point),D3D11_BIND_VERTEX_BUFFER,vertices);
            UINT stride=sizeof(Batch::Point),offset=0;
            ctx->IASetVertexBuffers(0,1,vertices.GetAddressOf(),&stride,&offset);
        }
        if(b.indexCount>iSize){
            stream(iSize=Batch::maxIndices,sizeof(uint16_t),D3D11_BIND_INDEX_BUFFER,indices);
            ctx->IASetIndexBuffer(indices.Get(),DXGI_FORMAT_R16_UINT,0);
            lastCount=0;
        }
        D3D11_MAPPED_SUBRESOURCE map{};
        check(ctx->Map(vertices.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map));
        memcpy(map.pData,data.get(),sizeof(Batch::Point)*b.used);
        ctx->Unmap(vertices.Get(),0);
        const auto bytes=b.indexCount*sizeof(*order);
        if(b.indexCount!=lastCount||memcmp(order,lastOrder,bytes)){
            check(ctx->Map(indices.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map));
            memcpy(map.pData,order,bytes);
            ctx->Unmap(indices.Get(),0);
            memcpy(lastOrder,order,bytes);lastCount=b.indexCount;
        }
        if(memcmp(&view,&lastView,sizeof view)){
            ctx->UpdateSubresource(params.Get(),0,nullptr,&view,0,0);
            lastView=view;
        }
        if(b.count){
            D3D11_BOX box{0,0,0,UINT(b.count*sizeof(Batch::Oval)),1,1};
            ctx->UpdateSubresource(ovals.Get(),0,&box,objects,0,0);
        }
        D3D11_VIEWPORT viewport{0,0,n*2.f,n*2.f,0,1};
        ctx->RSSetViewports(1,&viewport);
        ctx->IASetInputLayout(layout.Get());ctx->VSSetShader(geometry.Get(),nullptr,0);ctx->PSSetShader(surface.Get(),nullptr,0);
        float clear[4]={};
        ctx->ClearRenderTargetView(target.Get(),clear);ctx->ClearDepthStencilView(depthView.Get(),D3D11_CLEAR_DEPTH,1,0);
        ctx->OMSetRenderTargets(1,target.GetAddressOf(),depthView.Get());
        ctx->DrawIndexed(b.indexCount,0,0);
        viewport.Width=viewport.Height=float(n);ctx->RSSetViewports(1,&viewport);
        ctx->OMSetRenderTargets(1,display.GetAddressOf(),nullptr);
        ctx->IASetInputLayout(nullptr);ctx->VSSetShader(quad.Get(),nullptr,0);ctx->PSSetShader(resolve.Get(),nullptr,0);
        ID3D11ShaderResourceView* textures[3]={pigment.Get(),heights.Get(),ink?overlay.Get():nullptr};
        ctx->PSSetShaderResources(1,3,textures);
        ctx->Draw(3,0);
        ID3D11ShaderResourceView* empty[3]={};
        ctx->PSSetShaderResources(1,3,empty);
    }
    void upload(){
        if(chain){
            ctx->OMSetRenderTargets(0,nullptr,nullptr);
            check(chain->Present(0,0));
            if(!(++draws%120))check(dev->GetDeviceRemovedReason());
            return;
        }
        ComPtr<IDXGISurface> dest;POINT origin{};
        check(canvas->BeginDraw(nullptr,__uuidof(IDXGISurface),reinterpret_cast<void**>(dest.GetAddressOf()),&origin));
        ComPtr<ID3D11Texture2D> buffer;
        HRESULT hr=dest.As(&buffer);
        if(SUCCEEDED(hr)){
            ctx->OMSetRenderTargets(0,nullptr,nullptr);
            ctx->CopySubresourceRegion(buffer.Get(),0,origin.x,origin.y,0,resolved.Get(),0,nullptr);
        }
        buffer.Reset();dest.Reset();
        check(canvas->EndDraw());check(hr);
        if(!(++draws%120))check(dev->GetDeviceRemovedReason());
    }
    // A flip presents a new texture independently. Commit visual changes
    // even when size or monitor changes leave the integer offset unchanged.
    void present(int x,int y,const RECT& work,bool paint){
        bool change=!EqualRect(&work,&bounds)||!IsWindowVisible(window);
        int u=x-size/2-work.left,v=y-size/2-work.top;
        if(paint)upload();
        if(change||u!=lastX||v!=lastY){
            check(root->SetOffsetX(float(u)));check(root->SetOffsetY(float(v)));
            lastX=u;lastY=v;
        } else if(!contentChanged&&(!paint||chain))return;
        check(dcomp->Commit());
        contentChanged=false;
        if(change){
            UINT flags=SWP_NOACTIVATE|SWP_SHOWWINDOW;
            if(!SetWindowPos(window,HWND_TOPMOST,work.left,work.top,work.right-work.left,
                              work.bottom-work.top,flags))throw HRESULT(E_FAIL);
            bounds=work;
        }
    }
    ~Compositor(){
        if(ctx)ctx->ClearState();
        if(output){output->SetRoot(nullptr);dcomp->Commit();}
        if(ctx)ctx->Flush();
    }
};
}
