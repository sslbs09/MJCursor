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
cbuffer Skin:register(b0){ float4 rows[45]; float4 viewPose; float4 abCenter,abRight,abUp,abOut,abMove,abGrip; };
)"
#include "../belly.h"
R"(
cbuffer Surface:register(b1){float4 tint;};
)"
#include "../laugh_face.h"
R"(
struct Vin{float3 p:POSITION;float3 n:NORMAL;float2 uv:TEXCOORD;float4 id:BLENDINDICES;float4 w:BLENDWEIGHT;};
struct Vout{float4 p:SV_POSITION;float3 n:NORMAL;float2 uv:TEXCOORD;float3 contact:TEXCOORD3;float3 world:TEXCOORD1;float3 rest:TEXCOORD2;};
Vout vertex(Vin e){
    Vout o;
    float4 a=0,b=0,c=0;
    [unroll]for(uint i=0;i<4;i++){
        uint k=3*(uint)e.id[i];
        a+=rows[k]*e.w[i];b+=rows[k+1]*e.w[i];c+=rows[k+2]*e.w[i];
    }
    o.rest=e.p;
    float4 v=float4(smilePose(e.p),1);
    float3 p=float3(dot(v,a),dot(v,b),dot(v,c));
    o.n=float3(dot(e.n,a.xyz),dot(e.n,b.xyz),dot(e.n,c.xyz));
    float body=0,palm=0;
    [unroll]for(int j=0;j<4;j++){
        body+=e.id[j]<=1?e.w[j]:0;
        palm+=e.id[j]>=13?e.w[j]:0;
    }
    if(abCenter.w>0 && palm>0){
        float thumb=smoothstep(-.018,.029,dot(p-abCenter.xyz,abUp.xyz));
        p+=abOut.xyz*(palm*smoothstep(.63,.99,abCenter.w)*(.024*thumb-.005));
    }
    bellyPulse(p,o.n,body,palm,o.contact);
    o.uv=e.uv; o.world=p;
    o.p=float4(p.x/viewPose.y,(p.z-viewPose.x+.079*p.y)/viewPose.y,.5+p.y*.48,1);
    return o;
}
Texture2D cloth:register(t0);
SamplerState weave:register(s0);
float4 surfaceColor(Vout i){
    float4 tex=cloth.Sample(weave,i.uv);
    int kind=(int)tint.w;
    float3 c=tex.rgb*tint.rgb;
    float3 n=normalize(i.n);
    float3 key=normalize(float3(-.44,-.86,.66));
    float3 view=normalize(float3(0,-1,.08));
    float3 fill=normalize(float3(.82,-.55,.25));
    float3 rim=normalize(float3(.70,.39,.78));
    if(kind==1){clip(tex.a-.32); if(dot(view,n)<0)n=-n;c*=1.42;}
    if(kind==0)c=pow(c,.83)*1.14;
    if(kind==5)c*=1.53;
    float k=saturate(dot(n,key));
    float spec=pow(saturate(dot(n,normalize(key+view))),kind==4?56:29);
    float fresnel=pow(1-saturate(dot(n,view)),3);
    float shine=pow(saturate(dot(n,rim)),3);
    float3 light=.52+.55*k*float3(1,.97,.92)+.28*saturate(dot(n,fill))*float3(.74,.9,1);
    float material=kind==3?.47:kind==4?.49:kind==5?.19:kind==1?.093:.035;
    c=c*light+material*spec+(.19*shine+.055*fresnel)*float3(.81,.91,1);
    return float4(laughColor(i.rest,c),1);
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
    ComPtr<ID3D11Buffer> vb,ib,cb;
    struct Surface{
        int image,kind;
        float col[3];
        UINT vertices,indices;
        UINT first=0,start=0;
        ComPtr<ID3D11Buffer> params;
    };
    std::vector<Surface> surfaces;
    std::vector<ComPtr<ID3D11ShaderResourceView>> maps;
    ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11RasterizerState> rs;
    UINT count=0,samples=1;
    int size=0;
    Rig rig;
    bool warp=false;

    void texture(std::vector<BYTE> &png){
        ComPtr<ID3D11ShaderResourceView> map;
        ComPtr<ID3D11Texture2D> tex;
        UINT w=1,h=1;
        std::vector<Pixel> data(1,0xffffffff);
        if(!png.empty()){
        ComPtr<IWICImagingFactory> wic;
        ok(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(wic.GetAddressOf())));
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICStream> stream;
        ok(wic->CreateStream(&stream));
        ok(stream->InitializeFromMemory(png.data(),UINT(png.size())));
        ok(wic->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder));
        ComPtr<IWICBitmapFrameDecode> frame;
        ok(decoder->GetFrame(0,&frame));
        ComPtr<IWICFormatConverter> conv;
        ok(wic->CreateFormatConverter(&conv));
        ok(conv->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        ok(conv->GetSize(&w,&h));
        if(!w||!h||w>4096||h>4096)throw std::runtime_error("Unexpected image size");
        data.resize(w*h);
        ok(conv->CopyPixels(nullptr,w*4,w*h*4,(BYTE*)data.data()));
        }
        D3D11_TEXTURE2D_DESC t={};t.Width=w;t.Height=h;t.ArraySize=1;t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        t.SampleDesc.Count=1;t.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;t.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ok(d->CreateTexture2D(&t,nullptr,&tex));
        ctx->UpdateSubresource(tex.Get(),0,nullptr,data.data(),4*w,0);
        ok(d->CreateShaderResourceView(tex.Get(),nullptr,&map));ctx->GenerateMips(map.Get());
        maps.push_back(map);
    }
    void sampling(){
        D3D11_SAMPLER_DESC s={};s.Filter=D3D11_FILTER_ANISOTROPIC;s.MaxAnisotropy=8;s.MaxLOD=D3D11_FLOAT32_MAX;
        s.MipLODBias=-.35f;s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
        s.ComparisonFunc=D3D11_COMPARISON_NEVER;ok(d->CreateSamplerState(&s,&sampler));
        ctx->PSSetSamplers(0,1,sampler.GetAddressOf());
    }
    void load(){
        auto create=[&](D3D_DRIVER_TYPE type){
            return D3D11CreateDevice(nullptr,type,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&d,nullptr,&ctx);
        };
        if(FAILED(create(D3D_DRIVER_TYPE_HARDWARE))){warp=true;ok(create(D3D_DRIVER_TYPE_WARP));}
        Asset vert(119),p(120);
        ok(d->CreateVertexShader(vert.data,vert.size,nullptr,&vs));
        ok(d->CreatePixelShader(p.data,p.size,nullptr,&ps));
        D3D11_INPUT_ELEMENT_DESC e[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,48,D3D11_INPUT_PER_VERTEX_DATA,0}};
        ok(d->CreateInputLayout(e,5,vert.data,vert.size,&layout));
        ctx->IASetInputLayout(layout.Get());
        ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        Asset read(104);
        UINT signature,images,parts;
        read(&signature,4);read(&images,4);read(&parts,4);
        if(signature!=0x3330434a||images!=7||parts!=25)throw std::runtime_error("Wrong asset version");
        std::vector<BYTE> png;
        texture(png); // slot zero for solid colors
        for(UINT i=0;i<images;i++){
            UINT len;read(&len,4);
            if(!len||len>16000000)throw std::runtime_error("Texture length");
            png.resize(len);read(png.data(),len);texture(png);
        }
        std::vector<float> v;
        std::vector<UINT> ix;
        for(UINT i=0;i<parts;i++){
            Surface s;
            read(&s.image,4);read(&s.kind,4);read(s.col,12);read(&s.vertices,4);read(&s.indices,4);
            if(s.image< -1||s.image>=int(images)||s.vertices>160000||s.indices>800000)
                throw std::runtime_error("Invalid geometry");
            float col[4]={s.col[0],s.col[1],s.col[2],float(s.kind)};
            D3D11_BUFFER_DESC desc={};desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
            desc.ByteWidth=16;desc.Usage=D3D11_USAGE_IMMUTABLE;
            D3D11_SUBRESOURCE_DATA params={col,0,0};ok(d->CreateBuffer(&desc,&params,&s.params));
            s.start=UINT(v.size()/16);s.first=UINT(ix.size());
            v.resize(v.size()+s.vertices*16);ix.resize(ix.size()+s.indices);
            read(v.data()+s.start*16,s.vertices*64);read(ix.data()+s.first,s.indices*4);
            surfaces.push_back(s);
        }
        count=UINT(ix.size());
        D3D11_BUFFER_DESC b={};b.BindFlags=D3D11_BIND_VERTEX_BUFFER;b.ByteWidth=UINT(4*v.size());b.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA src={v.data(),0,0};
        ok(d->CreateBuffer(&b,&src,&vb));b.BindFlags=D3D11_BIND_INDEX_BUFFER;b.ByteWidth=4*count;
        src.pSysMem=ix.data();ok(d->CreateBuffer(&b,&src,&ib));
        b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;b.ByteWidth=N*48+16+sizeof(BellyPulse);b.Usage=D3D11_USAGE_DEFAULT;
        ok(d->CreateBuffer(&b,nullptr,&cb));
        UINT step=64,off=0;ctx->IASetVertexBuffers(0,1,vb.GetAddressOf(),&step,&off);
        ctx->IASetIndexBuffer(ib.Get(),DXGI_FORMAT_R32_UINT,0);ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());
        ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());
        D3D11_RASTERIZER_DESC rd={};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;rd.MultisampleEnable=TRUE;
        ok(d->CreateRasterizerState(&rd,&rs));ctx->RSSetState(rs.Get());
        sampling();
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
    fit(n);rig.setup(pose);
    struct Rows{float vals[12];};
    struct {Rows rows[N];float centre,half,face,smile;BellyPulse belly;} uniforms{};
    for(int i=0;i<N;i++){
        auto& m=rig.bones[i];
        uniforms.rows[i]={{m.x.x,m.y.x,m.z.x,m.o.x,m.x.y,m.y.y,m.z.y,m.o.y,m.x.z,m.y.z,m.z.z,m.o.z}};
    }
    uniforms.centre=rig.centre; uniforms.half=rig.half; uniforms.face=4.f;
    uniforms.smile=pose.act==Laugh?LaughBeat(pose.age).open:0.f;
    if(pose.act==Laugh){
        const auto& t=rig.bones[1];
        uniforms.belly.set(LaughBeat(pose.age),t.at({0,-.347f,1.058f}),t.x,t.z,t.y*(-1),.351f,.352f,.342f,1.f,.336f,-.168f,.317f,.216f,.032f);
    }
    ctx->UpdateSubresource(cb.Get(),0,nullptr,&uniforms,0,0);
    const float clear[4]={0,0,0,0};
    ctx->ClearRenderTargetView(rtv.Get(),clear);ctx->ClearDepthStencilView(dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
    for(auto& s:surfaces){
        ctx->PSSetShaderResources(0,1,maps[s.image+1].GetAddressOf());
        ctx->PSSetConstantBuffers(1,1,s.params.GetAddressOf());
        ctx->DrawIndexed(s.indices,s.first,s.start);
    }
    if(samples>1)ctx->ResolveSubresource(resolved.Get(),0,target.Get(),0,DXGI_FORMAT_B8G8R8A8_UNORM);
    ctx->CopyResource(stage.Get(),samples>1?resolved.Get():target.Get());
    D3D11_MAPPED_SUBRESOURCE sub={};ok(ctx->Map(stage.Get(),0,D3D11_MAP_READ,0,&sub));
    for(int j=0;j<n;j++)memcpy(dest+j*n,(BYTE*)sub.pData+j*sub.RowPitch,n*4);
    ctx->Unmap(stage.Get(),0);

}
