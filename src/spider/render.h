#pragma once
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
#include "motion.h"
using Microsoft::WRL::ComPtr;
using Pixel=uint32_t;
inline void ok(HRESULT hr){
    if(FAILED(hr)){char msg[48];sprintf(msg,"Render error 0x%08lX",(unsigned long)hr);throw std::runtime_error(msg);}
}
constexpr char shader[]=R"(
cbuffer Skin:register(b0){ float4 rows[177]; float4 viewPose; float4 abCenter,abRight,abUp,abOut,abMove,abGrip; };
)"
#include "../belly.h"
R"(
struct Vin{float3 p:POSITION;float3 n:NORMAL;float2 uv:TEXCOORD;uint4 id:BLENDINDICES;float4 w:BLENDWEIGHT;};
struct Vout{float4 p:SV_POSITION; float3 n:NORMAL; float2 uv:TEXCOORD; float3 contact:TEXCOORD3;float3 world:TEXCOORD1;};
Vout vertex(Vin e){
    Vout o;
    float4 a=0,b=0,c=0;
    [unroll]for(uint i=0;i<4;i++){
        uint k=3*e.id[i];
        a+=rows[k]*e.w[i];b+=rows[k+1]*e.w[i];c+=rows[k+2]*e.w[i];
    }
    if(e.uv.x>17.9){
        float q=e.uv.y;
        e.p.z+=q*q*(.35*sin(6*viewPose.z+4*q)+1.65*viewPose.w);
        e.p.x+=q*.19*sin(5*viewPose.z+e.uv.x);
    }
    float4 v=float4(e.p,1);
    float3 p=float3(dot(v,a),dot(v,b),dot(v,c));
    o.n=float3(dot(e.n,a.xyz),dot(e.n,b.xyz),dot(e.n,c.xyz));
    float body=0,palm=0;
    [unroll]for(int j=0;j<4;j++){
        body+=e.id[j]<=6?e.w[j]:0;
        palm+=((e.id[j]>=12&&e.id[j]<=27)||(e.id[j]>=31&&e.id[j]<=46))?e.w[j]:0;
    }
    bellyPulse(p,o.n,body,palm,o.contact);
    o.uv=e.uv; o.world=p;
    o.p=float4(p.x/viewPose.y,(p.y-viewPose.x+.196*p.z)/viewPose.y,.5+p.z/46,1);
    return o;
}
)"
#include "trim.h"
R"(
Texture2D cloth:register(t0);
SamplerState weave:register(s0);
float4 surfaceColor(Vout i){
    float3 c=cloth.Sample(weave,i.uv).rgb;
    float3 n=normalize(i.n);
    if(i.uv.x < -1.5)c=trim[clamp(int(-i.uv.x-1.5),0,14)];
    if(i.uv.x>9.5){
        float sh=.81+.19*abs(dot(n,normalize(float3(-.44,.71,-.79))));
        float tone=1;
        if(i.uv.x<11.5)tone=.92+.073*saturate(n.y);
        else if(i.uv.x<13.5)return float4(float3(.24,.128,.058)*(.66+.64*abs(n.y)),1);
        else if(i.uv.x<15.5)return float4(.72,.49,.31,1);
        else if(i.uv.x<17.5)tone=.985-.04*pow(abs(cos(i.uv.x*32)),8);
        else tone=.93-.04*cos(i.uv.y*17);
        return float4(float3(1,.988,.955)*tone*sh,1);
    }
    float3 key=normalize(float3(-.5,.83,-.87));
    float3 view=float3(0,.033,-1);
    float3 fill=normalize(float3(.76,.17,-.7));
    float3 rim=normalize(float3(.77,.73,.49));
    float k=saturate(dot(n,key));
    float spec=pow(saturate(dot(n,normalize(key+view))),24);
    float edge=pow(1-saturate(dot(n,view)),3);
    float shine=pow(saturate(dot(n,rim)),3);
    float3 light=.54+.51*k*float3(1.03,.98,.935)+.17*saturate(dot(n,fill))*float3(.77,.9,1);
    c=c*light+.092*spec+.21*shine*float3(.6,.81,1)+.055*edge;
    return float4(c,1);
}
float4 fragment(Vout i):SV_TARGET{
    float4 col=surfaceColor(i);
    if(i.contact.z>0)col.rgb*=palmShade(i.contact);
    return col;
}
)";
struct Renderer{
    ComPtr<ID3D11Device> d;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<ID3D11Texture2D> target,resolved,stage,depth;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11DepthStencilView> dsv;
    ComPtr<ID3D11Buffer> vb[3],ib[3],cb;
    ComPtr<ID3D11ShaderResourceView> map[3];
    ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11RasterizerState> rs;
    UINT counts[3]={},samples=1;
    int size=0;
    Rig rig;
    bool warp=false;

    void texture(int skin){
        ComPtr<IWICImagingFactory> wic;
        ok(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(wic.GetAddressOf())));
        ComPtr<IWICBitmapDecoder> decoder;
        Asset png(skin?108+2*skin-1:105);
        ComPtr<IWICStream> source;
        ok(wic->CreateStream(&source));
        ok(source->InitializeFromMemory(png.data,png.size));
        ok(wic->CreateDecoderFromStream(source.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder));
        ComPtr<IWICBitmapFrameDecode> frame;
        ok(decoder->GetFrame(0,&frame));
        ComPtr<IWICFormatConverter> conv;
        ok(wic->CreateFormatConverter(&conv));
        ok(conv->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        UINT w=0,h=0;ok(conv->GetSize(&w,&h));
        if((w!=2048&&w!=4096)||h!=w)throw std::runtime_error("Unexpected suit size");
        std::vector<Pixel> data(w*h);
        ok(conv->CopyPixels(nullptr,w*4,w*h*4,(BYTE*)data.data()));
        D3D11_TEXTURE2D_DESC t={};t.Width=w;t.Height=h;t.ArraySize=1;t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        t.SampleDesc.Count=1;t.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;t.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ComPtr<ID3D11Texture2D> tex;ok(d->CreateTexture2D(&t,nullptr,&tex));
        ctx->UpdateSubresource(tex.Get(),0,nullptr,data.data(),4*w,0);
        ok(d->CreateShaderResourceView(tex.Get(),nullptr,&map[skin]));ctx->GenerateMips(map[skin].Get());
        if(sampler)return;
        D3D11_SAMPLER_DESC s={};s.Filter=D3D11_FILTER_ANISOTROPIC;s.MaxAnisotropy=8;s.MaxLOD=D3D11_FLOAT32_MAX;
        s.MipLODBias=-.35f;s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
        s.ComparisonFunc=D3D11_COMPARISON_NEVER;ok(d->CreateSamplerState(&s,&sampler));
        ctx->PSSetSamplers(0,1,sampler.GetAddressOf());
    }
    void loadSuit(int skin){
        if(skin<0||skin>=3)throw std::runtime_error("Unknown outfit");
        if(vb[skin])return;
        for(int i=0;i<3;i++){vb[i].Reset();ib[i].Reset();map[i].Reset();}
        D3D11_BUFFER_DESC b{};
        Asset read(skin?106+2*skin:103);
        UINT& count=counts[skin];
        UINT n=0;read(&n,4);read(&count,4);
        if(!n||n>280000||!count||count>1700000||count%3)throw std::runtime_error("Invalid mesh");
        std::vector<unsigned char> bytes(52*n+(skin?4:2)*count);read(bytes.data(),bytes.size());
        b={};b.BindFlags=D3D11_BIND_VERTEX_BUFFER;b.ByteWidth=52*n;b.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA src={bytes.data(),0,0};
        ok(d->CreateBuffer(&b,&src,&vb[skin]));b.BindFlags=D3D11_BIND_INDEX_BUFFER;b.ByteWidth=(skin?4:2)*count;
        src.pSysMem=bytes.data()+52*n;ok(d->CreateBuffer(&b,&src,&ib[skin]));texture(skin);
    }
    void load(){
        auto create=[&](D3D_DRIVER_TYPE type){
            return D3D11CreateDevice(nullptr,type,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&d,nullptr,&ctx);
        };
        if(FAILED(create(D3D_DRIVER_TYPE_HARDWARE))){warp=true;ok(create(D3D_DRIVER_TYPE_WARP));}
        Asset v(117),p(118);
        ok(d->CreateVertexShader(v.data,v.size,nullptr,&vs));
        ok(d->CreatePixelShader(p.data,p.size,nullptr,&ps));
        D3D11_INPUT_ELEMENT_DESC e[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",0,DXGI_FORMAT_R8G8B8A8_UINT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,36,D3D11_INPUT_PER_VERTEX_DATA,0}};
        ok(d->CreateInputLayout(e,5,v.data,v.size,&layout));
        ctx->IASetInputLayout(layout.Get());
        ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        D3D11_BUFFER_DESC b={};
        b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;b.ByteWidth=N*48+16+sizeof(BellyPulse);b.Usage=D3D11_USAGE_DEFAULT;
        ok(d->CreateBuffer(&b,nullptr,&cb));
        ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());
        D3D11_RASTERIZER_DESC rd={};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;rd.MultisampleEnable=TRUE;
        ok(d->CreateRasterizerState(&rd,&rs));ctx->RSSetState(rs.Get());

        UINT a=0,bits=0;
        if(SUCCEEDED(d->CheckMultisampleQualityLevels(DXGI_FORMAT_B8G8R8A8_UNORM,4,&a))&&
           SUCCEEDED(d->CheckMultisampleQualityLevels(DXGI_FORMAT_D24_UNORM_S8_UINT,4,&bits))&&a&&bits)samples=4;
    }
    void fit(int n){
        if(size==n)return;
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        D3D11_TEXTURE2D_DESC t={};t.Width=t.Height=n;t.MipLevels=t.ArraySize=1;t.SampleDesc.Count=samples;
        t.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;t.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        ok(d->CreateTexture2D(&t,nullptr,&depth));ok(d->CreateDepthStencilView(depth.Get(),nullptr,&dsv));
        t.Format=DXGI_FORMAT_B8G8R8A8_UNORM;t.BindFlags=D3D11_BIND_RENDER_TARGET;
        ok(d->CreateTexture2D(&t,nullptr,&target));ok(d->CreateRenderTargetView(target.Get(),nullptr,&rtv));
        t.SampleDesc.Count=1;t.BindFlags=0;
        ok(d->CreateTexture2D(&t,nullptr,&resolved));
        t.Usage=D3D11_USAGE_STAGING;t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ok(d->CreateTexture2D(&t,nullptr,&stage));
        D3D11_VIEWPORT vp={0,0,float(n),float(n),0,1};
        ctx->RSSetViewports(1,&vp);ctx->OMSetRenderTargets(1,rtv.GetAddressOf(),dsv.Get());
        size=n;
    }
    void paint(Pose pose,int n,Pixel* dest);
};

inline void Renderer::paint(Pose pose,int n,Pixel* dest){
    if(!d)load();
    loadSuit(pose.outfit);
    fit(n);rig.setup(pose);
    struct Rows{float vals[12];};
    struct {Rows rows[N];float centre,half,t,air;BellyPulse belly;} uniforms{};
    for(int i=0;i<N;i++){
        auto& m=rig.bones[i];
        uniforms.rows[i]={{m.x.x,m.y.x,m.z.x,m.o.x,m.x.y,m.y.y,m.z.y,m.o.y,m.x.z,m.y.z,m.z.z,m.o.z}};
    }
    uniforms.centre=rig.centre; uniforms.half=rig.half; uniforms.t=pose.time; uniforms.air=pose.air;
    if(pose.act==Laugh){
        const auto& t=rig.bones[3];
        float r=pose.outfit?6.47f:4.91f;
        V center=pose.outfit?V{0,10.93f,-6.24f}:V{0,11.56f,-4.19f};
        uniforms.belly.set(LaughBeat(pose.age),t.at(center),t.x,t.y,t.z*(-1),r,5.1f,r,pose.outfit?.82f:1.015f,
                          pose.outfit?.351f:.392f,pose.outfit?-.008f:-.065f,.328f,.268f,.024f);
    }
    ctx->UpdateSubresource(cb.Get(),0,nullptr,&uniforms,0,0);
    const float clear[4]={0,0,0,0};
    ctx->ClearRenderTargetView(rtv.Get(),clear);ctx->ClearDepthStencilView(dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
    UINT step=52,off=0,skin=pose.outfit;
    ctx->PSSetShaderResources(0,1,map[skin].GetAddressOf());
    ctx->IASetVertexBuffers(0,1,vb[skin].GetAddressOf(),&step,&off);
    ctx->IASetIndexBuffer(ib[skin].Get(),skin?DXGI_FORMAT_R32_UINT:DXGI_FORMAT_R16_UINT,0);
    ctx->DrawIndexed(counts[skin],0,0);
    if(samples>1)ctx->ResolveSubresource(resolved.Get(),0,target.Get(),0,DXGI_FORMAT_B8G8R8A8_UNORM);
    ctx->CopyResource(stage.Get(),samples>1?resolved.Get():target.Get());
    D3D11_MAPPED_SUBRESOURCE sub={};ok(ctx->Map(stage.Get(),0,D3D11_MAP_READ,0,&sub));
    for(int j=0;j<n;j++)memcpy(dest+j*n,(BYTE*)sub.pData+j*sub.RowPitch,n*4);
    ctx->Unmap(stage.Get(),0);

    if(rig.web>.01f){
        V wrist=rig.bones[31].at(rig.joint[31]);
        V hand=rig.bones[37].at(rig.joint[37]);
        auto pixel=[&](V pt){return rig.project(pt,float(n));};
        V start=pixel(wrist),end=pixel(hand);
        V ray=end-start;
        float dir=ray.x>0?1:-1;
        end=start+V{dir*.25f*n,-.16f*n,0}*rig.web;
        for(int j=-1;j<=1;j++)for(int i=0;i<n;i++){
            float u=float(i)/n;
            V pt=start+(end-start)*u;
            pt.y+=j*n*.017f*sinf(pi*u)+.006f*n*sinf(tau*u);
            int x=int(pt.x),y=int(pt.y);
            if(x>=1&&x<n-1&&y>=1&&y<n-1)dest[y*n+x]=0xffe2f5ff;
        }
    }
}
