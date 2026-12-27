#pragma once
#include "../../Source/RPG/UI/Hud.h"
#include <windows.h>
#include <wrl/client.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <DirectXMath.h>
#include <map>
#include <filesystem>
#include <stdexcept>
#include <cstdio>
#pragma comment(lib,"d3d11")
#pragma comment(lib,"d3dcompiler")
#pragma comment(lib,"d2d1")
#pragma comment(lib,"dwrite")
#pragma comment(lib,"windowscodecs")

namespace preview {
using namespace DirectX;
using namespace tide;
using Microsoft::WRL::ComPtr;
inline void check(HRESULT hr){if(FAILED(hr)){char s[80];sprintf_s(s,"Graphics error 0x%08X",unsigned(hr));throw std::runtime_error(s);}}
constexpr const char* shader=R"SHADER(
cbuffer Camera : register(b0) { row_major float4x4 vp,sv; float4 center; };
struct Vertex {float3 pos:POSITION; float3 n:NORMAL; float4 tint:COLOR;};
struct Output {float4 p:SV_POSITION;float3 world:POSITION;float3 normal:NORMAL;float4 color:COLOR;};
Texture2D<float> depth : register(t0);
Texture2D<float4> color : register(t1);
SamplerState linearSampler : register(s0);
SamplerComparisonState comparison : register(s1);
float4 shadow(Vertex i):SV_POSITION {return mul(float4(i.pos,1),sv);}
Output scene(Vertex i){
    Output o;o.p=mul(float4(i.pos,1),vp);o.world=i.pos;o.normal=i.n;o.color=i.tint;return o;
}
float4 lighting(Output i):SV_TARGET{
    float3 l=normalize(float3(-.59,1,-.44));
    float3 n=i.normal;
    float3 p=i.world;
    float3 base=i.color.rgb;
    float4 q=mul(float4(p+n*.009,1),sv);
    float2 uv=q.xy*float2(.5,-.5)+.5;
    float visibility=1;
    if(all(uv>.003)&&all(uv<.997)){
        visibility=0;
        [unroll]for(int x=-1;x<=1;x++)
        [unroll]for(int y=-1;y<=1;y++)
            visibility+=depth.SampleCmpLevelZero(comparison,uv+float2(x,y)/2048,q.z-.00072)/9;
    }
    float lit=max(dot(n,l),0);
    float3 ambient=float3(.54,.65,.75)*(.9+.13*n.y);
    float3 rgb=base*(ambient+float3(.60,.58,.49)*lit*visibility);
    float rim=pow(1-saturate(abs(dot(n,normalize(float3(0,14,15))))),3);
    rgb+=rim*visibility*float3(.085,.115,.125)*(.24+lit);
    float2 ground=p.xz-center.xz;
    float fog=smoothstep(2,22,-ground.y)*.50+smoothstep(6,16,length(ground))*.15;
    if(p.y<-.24){
        rgb+=.03*sin(dot(p.xz,float2(.56,3.3))+center.w*.86);
        fog+=.075;
    }
    rgb=lerp(rgb,float3(.23,.39,.435),fog);
    if(i.color.a>.5)rgb=base*(1.72-fog);
    return float4(rgb,1);
}
struct Quad {float4 p:SV_POSITION;float2 uv:TEXCOORD;};
Quad fullscreen(uint id:SV_VertexID){
    Quad o;o.uv=float2((id<<1)&2,id&2);o.p=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);return o;
}
float3 glow(float2 uv,float scale){
    float3 v=0;
    [unroll]for(int x=-1;x<=1;x++)
    [unroll]for(int y=-1;y<=1;y++){
        float3 s=color.SampleLevel(linearSampler,uv+exp2(scale)*float2(x/1600.,y/900.),scale).rgb;
        v+=max(0,s-.53);
    }
    return v/9;
}
float4 post(Quad i):SV_TARGET{
    float2 uv=i.uv;
    float2 px=1.0/float2(1600,900);
    float3 s=.4*color.SampleLevel(linearSampler,uv,0).rgb;
    [unroll]for(int j=-1;j<=1;j+=2)
    [unroll]for(int k=-1;k<=1;k+=2)
        s+=.15*color.SampleLevel(linearSampler,uv+px*float2(k,j)*.32,0).rgb;
    float2 dir=uv-.5;
    s=(s-.25)*1.14+.227;
    s+=glow(uv,2.5)*.62+glow(uv,4)*.74+glow(uv,5)*1.03;
    s*=1.06-.9*dot(dir,dir);
    s+=(frac(52.982*frac(dot(i.p.xy,float2(.06711,.005837))))-.5)*.012;
    return float4(s,1);
}
)SHADER";
struct Renderer:Canvas {
    ComPtr<ID3D11Device> dev;ComPtr<ID3D11DeviceContext> ctx;ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11RenderTargetView> target,hdr;
    ComPtr<ID3D11DepthStencilView> z,shadeZ;
    ComPtr<ID3D11ShaderResourceView> shadow,lit;
    ComPtr<ID3D11VertexShader> vs,svs,screen;
    ComPtr<ID3D11PixelShader> ps,post;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11Buffer> cb,level,dyn;
    ComPtr<ID3D11SamplerState> smooth,pcf;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID2D1Factory> factory;ComPtr<ID2D1RenderTarget> canvas;ComPtr<ID2D1SolidColorBrush> brush;
    ComPtr<IWICImagingFactory> wic;ComPtr<IDWriteFactory> write;
    std::array<ComPtr<ID2D1Bitmap>,int(Plate::Count)> plates;
    std::map<int,ComPtr<IDWriteTextFormat>> fonts;
    UINT w=0,h=0,rw=0,rh=0,total=0,used=0,capacity=0;
    int currentSea=-1;
    HWND window=nullptr;std::wstring background;
    struct Vertex {V3 p,n;UINT c;};
    struct Uniform {XMMATRIX vp,sv;XMFLOAT4 center;};
    Mesh models,foreground;
    ComPtr<ID3DBlob> compile(const char* entry,const char* profile){
        ComPtr<ID3DBlob> binary,error;
        if(FAILED(D3DCompile(shader,strlen(shader),"Tide",nullptr,nullptr,entry,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&binary,&error)))
            throw std::runtime_error(error?static_cast<const char*>(error->GetBufferPointer()):"Shader compilation failed.");
        return binary;
    }
    void init(HWND wnd,UINT width,UINT height,const std::wstring& file){
        window=wnd;background=file;
        DXGI_SWAP_CHAIN_DESC sd={};sd.BufferCount=2;sd.BufferDesc.Width=width;sd.BufferDesc.Height=height;
        sd.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow=wnd;sd.Windowed=TRUE;sd.SampleDesc.Count=1;sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        check(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,
            D3D11_SDK_VERSION,&sd,&swap,&dev,nullptr,&ctx));
        check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()));
        check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(write.GetAddressOf())));
        check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(wic.GetAddressOf())));
        auto vertex=[&](const char* name,ID3D11VertexShader** dst){
            auto b=compile(name,"vs_5_0");check(dev->CreateVertexShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,dst));return b;
        };
        auto pixel=[&](const char* name,ID3D11PixelShader** dst){
            auto b=compile(name,"ps_5_0");check(dev->CreatePixelShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,dst));
        };
        auto b=vertex("scene",vs.GetAddressOf());vertex("shadow",svs.GetAddressOf());vertex("fullscreen",screen.GetAddressOf());
        pixel("lighting",ps.GetAddressOf());pixel("post",post.GetAddressOf());
        D3D11_INPUT_ELEMENT_DESC elems[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,24,D3D11_INPUT_PER_VERTEX_DATA,0}};
        check(dev->CreateInputLayout(elems,3,b->GetBufferPointer(),b->GetBufferSize(),&layout));
        D3D11_BUFFER_DESC cd={};cd.ByteWidth=sizeof(Uniform);cd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        check(dev->CreateBuffer(&cd,nullptr,&cb));
        D3D11_SAMPLER_DESC sm={};sm.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sm.AddressU=sm.AddressV=sm.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sm.MaxLOD=12;
        sm.ComparisonFunc=D3D11_COMPARISON_NEVER;check(dev->CreateSamplerState(&sm,&smooth));
        sm.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;sm.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
        check(dev->CreateSamplerState(&sm,&pcf));
        D3D11_RASTERIZER_DESC rd={};rd.CullMode=D3D11_CULL_NONE;rd.FillMode=D3D11_FILL_SOLID;rd.DepthClipEnable=TRUE;
        check(dev->CreateRasterizerState(&rd,&raster));
        resize(width,height);
    }
    void resize(UINT width,UINT height){
        if(!width||!height||(w==width&&h==height))return;
        if(w){ctx->ClearState();canvas.Reset();brush.Reset();for(auto& page:plates)page.Reset();target.Reset();
            check(swap->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,0));}
        w=width;h=height;
        ComPtr<ID3D11Texture2D> bb;
        check(swap->GetBuffer(0,IID_PPV_ARGS(bb.GetAddressOf())));check(dev->CreateRenderTargetView(bb.Get(),nullptr,&target));
        ComPtr<IDXGISurface> surface;check(bb.As(&surface));
        auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE),96,96);
        check(factory->CreateDxgiSurfaceRenderTarget(surface.Get(),props,&canvas));
        check(canvas->CreateSolidColorBrush(D2D1::ColorF(0u),&brush));
        canvas->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        for(size_t i=0;i<plates.size();++i){
            auto file=std::filesystem::path(background).parent_path()/folio[i];
            ComPtr<IWICBitmapDecoder> decoder;ComPtr<IWICBitmapFrameDecode> frame;ComPtr<IWICFormatConverter> convert;
            check(wic->CreateDecoderFromFilename(file.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder));
            check(decoder->GetFrame(0,&frame));check(wic->CreateFormatConverter(&convert));
            check(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
            check(canvas->CreateBitmapFromWicBitmap(convert.Get(),&plates[i]));
        }
        const float quality=std::clamp(2220.f/w,1.f,1.6f);
        rw=UINT(w*quality);rh=UINT(h*quality);
        D3D11_TEXTURE2D_DESC t={};t.Width=rw;t.Height=rh;t.ArraySize=1;t.MipLevels=1;t.SampleDesc.Count=1;
        t.Format=DXGI_FORMAT_D32_FLOAT;t.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        ComPtr<ID3D11Texture2D> tex;check(dev->CreateTexture2D(&t,nullptr,&tex));check(dev->CreateDepthStencilView(tex.Get(),nullptr,&z));
        t.Format=DXGI_FORMAT_R16G16B16A16_FLOAT;t.MipLevels=0;t.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;t.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        check(dev->CreateTexture2D(&t,nullptr,&tex));check(dev->CreateRenderTargetView(tex.Get(),nullptr,&hdr));check(dev->CreateShaderResourceView(tex.Get(),nullptr,&lit));
        t.Width=t.Height=2048;t.MipLevels=1;t.MiscFlags=0;t.Format=DXGI_FORMAT_R32_TYPELESS;t.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
        check(dev->CreateTexture2D(&t,nullptr,&tex));
        D3D11_DEPTH_STENCIL_VIEW_DESC dz={};dz.Format=DXGI_FORMAT_D32_FLOAT;dz.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
        check(dev->CreateDepthStencilView(tex.Get(),&dz,&shadeZ));
        D3D11_SHADER_RESOURCE_VIEW_DESC rv={};rv.Format=DXGI_FORMAT_R32_FLOAT;rv.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;rv.Texture2D.MipLevels=1;
        check(dev->CreateShaderResourceView(tex.Get(),&rv,&shadow));
    }
    UINT upload(const Mesh& mesh,ComPtr<ID3D11Buffer>& buf,bool fixed){
        UINT count=UINT(mesh.faces.size()*3);
        if(fixed||capacity<count){
            UINT reserved=fixed?count:std::max(120000u,count+30000);
            if(!fixed)capacity=reserved;
            D3D11_BUFFER_DESC desc={};desc.ByteWidth=UINT(reserved*sizeof(Vertex));desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;
            desc.Usage=D3D11_USAGE_DYNAMIC;desc.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
            check(dev->CreateBuffer(&desc,nullptr,&buf));
        }
        D3D11_MAPPED_SUBRESOURCE map={};check(ctx->Map(buf.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map));
        auto out=static_cast<Vertex*>(map.pData);
        for(const auto& f:mesh.faces){
            auto n=unit(cross(f.b-f.a,f.c-f.a));UINT c=f.color;c=(c&0xff00ff00)|((c>>16)&255)|((c&255)<<16);
            *out++={f.a,n,c};*out++={f.b,n,c};*out++={f.c,n,c};
        }
        ctx->Unmap(buf.Get(),0);return count;
    }
    void paint(const Game& live){
        const Game& g=live.visible();
        bool scene=g.film.active||(g.mode!=Mode::Title&&g.mode!=Mode::Confirm&&!(g.mode==Mode::Guide&&g.previous==Mode::Title));
        const float clear[]={.11f,.19f,.21f,1};
        if(scene){
            if(currentSea!=g.scenery()){
                Mesh m;buildStatic(g.scenery(),m);
                level.Reset();total=upload(m,level,true);currentSea=g.scenery();
            }
            buildFrame(g,models,&foreground);
            UINT casters=UINT(models.faces.size()*3);
            models.faces.insert(models.faces.end(),foreground.faces.begin(),foreground.faces.end());
            used=upload(models,dyn,false);
            V3 p=cameraTarget(g),delta=cameraOffset(g);
            auto at=XMVectorSet(p.x,p.y,p.z,1),y=XMVectorSet(0,1,0,0);
            auto view=XMMatrixLookAtRH(at+XMVectorSet(delta.x,delta.y,delta.z,0),at,y);
            auto sun=XMMatrixLookAtRH(at+XMVectorSet(-18,30,-13,0),at,y);
            const HudViewport viewport{float(w),float(h)};
            Uniform u={view*XMMatrixPerspectiveFovRH(viewport.verticalFov(),float(w)/float(h),.5f,110),sun*XMMatrixOrthographicRH(38,38,1,78),{p.x,p.y,p.z,g.worldTime}};
            ctx->UpdateSubresource(cb.Get(),0,nullptr,&u,0,0);
            ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());
            ctx->IASetInputLayout(layout.Get());ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);ctx->RSSetState(raster.Get());
            ctx->PSSetSamplers(0,1,smooth.GetAddressOf());ctx->PSSetSamplers(1,1,pcf.GetAddressOf());
            auto draw=[&](float x,float ysize,UINT count){
                D3D11_VIEWPORT vp={0,0,x,ysize,0,1};ctx->RSSetViewports(1,&vp);
                UINT stride=sizeof(Vertex),offset=0;
                ctx->IASetVertexBuffers(0,1,level.GetAddressOf(),&stride,&offset);ctx->Draw(total,0);
                ctx->IASetVertexBuffers(0,1,dyn.GetAddressOf(),&stride,&offset);ctx->Draw(count,0);
            };
            ID3D11ShaderResourceView* none[2]={};ctx->PSSetShaderResources(0,2,none);
            ctx->ClearDepthStencilView(shadeZ.Get(),D3D11_CLEAR_DEPTH,1,0);
            ctx->OMSetRenderTargets(0,nullptr,shadeZ.Get());ctx->VSSetShader(svs.Get(),nullptr,0);ctx->PSSetShader(nullptr,nullptr,0);draw(2048,2048,casters);
            ctx->ClearDepthStencilView(z.Get(),D3D11_CLEAR_DEPTH,1,0);ctx->ClearRenderTargetView(hdr.Get(),clear);
            ctx->OMSetRenderTargets(1,hdr.GetAddressOf(),z.Get());ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
            ctx->PSSetShaderResources(0,1,shadow.GetAddressOf());draw(float(rw),float(rh),used);
            D3D11_VIEWPORT bounds={0,0,float(w),float(h),0,1};ctx->RSSetViewports(1,&bounds);
            ctx->OMSetRenderTargets(1,target.GetAddressOf(),nullptr);ctx->GenerateMips(lit.Get());
            ctx->PSSetShaderResources(1,1,lit.GetAddressOf());ctx->VSSetShader(screen.Get(),nullptr,0);ctx->PSSetShader(post.Get(),nullptr,0);
            ctx->IASetInputLayout(nullptr);ctx->Draw(3,0);ctx->OMSetRenderTargets(0,nullptr,nullptr);
        }else ctx->ClearRenderTargetView(target.Get(),clear);
        paper=HudViewport(float(w),float(h));
        canvas->BeginDraw();
        canvas->SetTransform(D2D1::Matrix3x2F::Scale(paper.scale,paper.scale)*
                             D2D1::Matrix3x2F::Translation(paper.left,paper.top));
        drawHud(*this,live);check(canvas->EndDraw());
    }
    HudViewport paper;
    HudViewport viewport()const override{return paper;}
    void rect(float x,float y,float a,float b,Color c,float alpha)override{
        paper.bleed(x,y,a,b);
        brush->SetColor(D2D1::ColorF(c,alpha));canvas->FillRectangle(D2D1::RectF(x,y,x+a,y+b),brush.Get());
    }
    void line(float x,float y,float xx,float yy,Color c,float width,float alpha)override{
        brush->SetColor(D2D1::ColorF(c,alpha));canvas->DrawLine({x,y},{xx,yy},brush.Get(),width);
    }
    void text(float x,float y,const std::wstring& str,float size,Color c,int align,bool serif,float alpha)override{
        int key=int(size*10)+(serif?10000:0);auto& font=fonts[key];
        if(!font){
            check(write->CreateTextFormat(serif?L"SimSun":L"Microsoft YaHei UI",nullptr,
                size>42?DWRITE_FONT_WEIGHT_BOLD:DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"zh-cn",&font));
            font->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);font->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        font->SetTextAlignment(align==0?DWRITE_TEXT_ALIGNMENT_CENTER:align<0?DWRITE_TEXT_ALIGNMENT_LEADING:DWRITE_TEXT_ALIGNMENT_TRAILING);
        brush->SetColor(D2D1::ColorF(c,alpha));float left=x-(align+1)*800.f;
        canvas->DrawText(str.c_str(),UINT(str.size()),font.Get(),D2D1::RectF(left,y-size,left+1600,y+size),brush.Get());
    }
    void picture(Plate id,float x,float y,float width,float height)override{
        auto* page=plates[int(id)].Get();
        D2D1_SIZE_F source=page->GetSize();
        paper.bleed(x,y,width,height);
        auto b=fitPlate(id,x,y,width,height,source.width,source.height);
        canvas->DrawBitmap(page,D2D1::RectF(b.x,b.y,b.x+b.w,b.y+b.h));
    }
    void capture(const std::wstring& path){
        ComPtr<ID3D11Texture2D> bb,tmp;check(swap->GetBuffer(0,IID_PPV_ARGS(bb.GetAddressOf())));
        D3D11_TEXTURE2D_DESC t;bb->GetDesc(&t);t.BindFlags=0;t.MiscFlags=0;t.Usage=D3D11_USAGE_STAGING;t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        check(dev->CreateTexture2D(&t,nullptr,&tmp));ctx->CopyResource(tmp.Get(),bb.Get());
        D3D11_MAPPED_SUBRESOURCE map;check(ctx->Map(tmp.Get(),0,D3D11_MAP_READ,0,&map));
        ComPtr<IWICStream> output;check(wic->CreateStream(&output));check(output->InitializeFromFilename(path.c_str(),GENERIC_WRITE));
        ComPtr<IWICBitmapEncoder> png;check(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,&png));
        check(png->Initialize(output.Get(),WICBitmapEncoderNoCache));ComPtr<IWICBitmapFrameEncode> frame;check(png->CreateNewFrame(&frame,nullptr));
        check(frame->Initialize(nullptr));check(frame->SetSize(w,h));auto fmt=GUID_WICPixelFormat32bppBGRA;check(frame->SetPixelFormat(&fmt));
        check(frame->WritePixels(h,map.RowPitch,map.RowPitch*h,static_cast<BYTE*>(map.pData)));check(frame->Commit());check(png->Commit());
        ctx->Unmap(tmp.Get(),0);
    }
};
}
