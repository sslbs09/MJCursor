#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <memory>
#include <wrl/client.h>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
#include "assets.h"
#include "motion.h"
#include "glb.h"
using Microsoft::WRL::ComPtr;
using Pixel=uint32_t;
inline void ok(HRESULT hr){
    if(FAILED(hr)){char msg[48];sprintf(msg,"Render error 0x%08lX",(unsigned long)hr);throw std::runtime_error(msg);}
}
static_assert(N*3==84);
constexpr char shader[]=R"(
cbuffer Skin:register(b0){float4 rows[84]; float4 viewPose; float4 abCenter,abRight,abUp,abOut,abMove,abGrip,stageInfo; };
)"
#include "belly.h"
R"(
)"
#include "laugh_face.h"
R"(
struct Vin{float3 p:POSITION;float3 n:NORMAL;float4 color:COLOR;float2 id:BLENDINDICES;float2 w:BLENDWEIGHT;};
struct Vout{float4 p:SV_POSITION;float3 n:NORMAL;float4 color:COLOR;float3 contact:TEXCOORD3;float3 world:TEXCOORD1;float3 rest:TEXCOORD2;};
struct GuestIn{
    float3 p:POSITION;float3 n:NORMAL;float4 color:COLOR;
    float2 uv:TEXCOORD0;float2 cut:TEXCOORD1;uint4 joints:BLENDINDICES;float4 weights:BLENDWEIGHT;
};
Vout guestVertex(GuestIn e){
    float4 a=0,b=0,c=0;
    [unroll]for(uint j=0;j<4;j++){
        uint k=3*e.joints[j];
        a+=rows[k]*e.weights[j];b+=rows[k+1]*e.weights[j];c+=rows[k+2]*e.weights[j];
    }
    float4 q=float4(e.p,1);
    float3 p=float3(dot(q,a),dot(q,b),dot(q,c));
    Vout o;
    o.n=float3(dot(e.n,a.xyz),dot(e.n,b.xyz),dot(e.n,c.xyz));
    o.color=e.color;o.world=p;o.rest=float3(e.uv,0);o.contact=float3(e.cut,0);
    o.p=float4(p.x/viewPose.y,(p.z-viewPose.x+.079*p.y)/viewPose.y,.5+p.y*.4/viewPose.y,1);
    return o;
}
Vout vertex(Vin e){
    Vout o;
    float4 a=0,b=0,c=0;
    // The imported piping is bound to the waist. Blend it to the same
    // two bones and falloff as the long scarf while it is held down.
    bool trim=abCenter.w>0 && viewPose.z==5 && e.id.x==1 && e.id.y==2
              && e.p.x>.06 && e.p.y<-.16 && e.color.x>2*e.color.y;
    [unroll]for(uint i=0;i<2;i++){
        uint k=3*(uint)e.id[i];
        a+=rows[k]*e.w[i];b+=rows[k+1]*e.w[i];c+=rows[k+2]*e.w[i];
    }
    if(trim){
        float fall=1-smoothstep(.74*2.74,1.35*2.74,e.p.z);
        a=lerp(a,lerp(rows[6],rows[60],fall),abCenter.w);
        b=lerp(b,lerp(rows[7],rows[61],fall),abCenter.w);
        c=lerp(c,lerp(rows[8],rows[62],fall),abCenter.w);
    }
    o.rest=e.p;
    int mat=(int)round(e.color.w);
    if(mat==14||mat==15){
        float hem=saturate((1.184-e.p.z)*2.56);
        float angle=atan2(e.p.x,.04-e.p.y);
        float flounce=hem*stageInfo.y;
        e.p.xy=(e.p.xy-float2(0,.04))*(1+.37*flounce)+float2(0,.04);
        e.p.z+=flounce*(.207+.079*sin(5*angle+stageInfo.x*10))+hem*.021*sin(3*angle-stageInfo.x*7);
    }
    if(mat==19)e.p.z+=smoothstep(-1.17,-1.10,e.p.z)*.543*(.53+.47*sin(11*e.p.x+stageInfo.x*16))*(.73+.24*cos(stageInfo.x*12+e.p.x*4));
    if(mat==17||mat==18){
        float u=(e.p.x-.217)/2.02,side=mat==17?1:-1;
        float phase=stageInfo.x*5.4-7.3*u+side*1.13;
        float h=e.p.z-4.71;
        e.p.x=.217+u*(1.72+.142*sin(phase*.62)+.137*side);
        e.p.y=.10+u*(.311+.29*cos(phase))+h*sin(phase);
        e.p.z=4.71+u*(.173+.164*side+.282*sin(phase)+.036*sin(phase*2.1))+h*(.72+.28*cos(phase));
    }
    float4 v=float4(smilePose(e.p),1);
    float3 p=float3(dot(v,a),dot(v,b),dot(v,c));
    if(mat==17||mat==18){
        p.z=min(p.z,viewPose.x+viewPose.y*.929-.079*p.y);
        p.x=clamp(p.x,-.923*viewPose.y,.923*viewPose.y);
    }
    // Keep the drape of the sleeves above the platter lip.
    if(stageInfo.w>1.5 && viewPose.z==1 && mat==12 && e.id.x>=4 && e.id.x<=8){
        float plane=3.132+.267*(p.y+1.237);
        float clearance=plane-p.z;
        p.z+=.5*(clearance+sqrt(clearance*clearance+.0025))*(1-smoothstep(-.73,-.44,p.y));
    }
    o.n=float3(dot(e.n,a.xyz),dot(e.n,b.xyz),dot(e.n,c.xyz));
    float id=e.w.x>e.w.y?e.id.x:e.id.y;
    float body=(id<=2 || (viewPose.z>4 && id>=18))?1:0;
    float palm=(viewPose.z==0?id>=26:id==6 || id==9)?1:0;
    // Pin the hanging scarf to the tunic beneath the right palm.
    if(abCenter.w>0 && viewPose.z==5 && (e.id.y==20 || trim)){
        float x=abs(dot(p-abCenter.xyz,abRight.xyz));
        float band=1-smoothstep(.24,.87,abs(e.p.z-2.85));
        p-=abOut.xyz*((.149+.118*smoothstep(.10,.48,x))*band*abCenter.w);
    }
    bellyPulse(p,o.n,body,palm,o.contact);
    if(stageInfo.z<0 && (id==9||id==10||id==12||id==13||id>=26) && (mat==0||mat==4))
        e.color=float4(float3(.055,.101,.235)+e.color.rgb*.21,5);
    o.color=e.color; o.world=p;
    o.p=float4(p.x/viewPose.y,(p.z-viewPose.x+.079*p.y)/viewPose.y,.5+p.y*.147,1);
    return o;
}
Texture2D portrait:register(t0);
SamplerState smoothUV:register(s0);
float4 surfaceColor(Vout i){
    float3 n=normalize(i.n);
    float3 key=normalize(float3(-.45,-.72,.82));
    float3 view=normalize(float3(0,-1,.079));
    float3 fill=normalize(float3(.78,-.77,.16));
    float3 c=i.color.rgb;
    int kind=(int)round(i.color.w);
    float glint=pow(saturate(dot(n,normalize(key+view))),48);
    float fresnel=pow(1-saturate(dot(n,view)),3);
    float rim=pow(saturate(dot(n,normalize(float3(.68,.47,.69)))),3);
    float3 cool=float3(.65,.80,1);
    float3 warm=float3(1,.928,.81);
    float hemi=saturate(dot(n,key)*.68+.32);
    float3 irradiance=float3(.388,.396,.431)+.594*hemi*warm+.182*saturate(dot(n,fill))*cool;
    if(kind>=21){
        float4 albedo=kind==22?portrait.Sample(smoothUV,i.rest.xy):float4(1,1,1,1);
        clip(albedo.a*i.contact.x-i.contact.y);
        return float4(c*albedo.rgb*(.43+.63*irradiance)+.018*glint+.046*rim*cool,1);
    }
    if(kind==12||kind==17||kind==18){
        float3 sheen=lerp(float3(.406,.514,.687),float3(.965,.973,.991),saturate(.38+.68*dot(n,key)+.09*dot(n,fill)));
        if(kind==12 && viewPose.z==1 && i.rest.y<-.242 && i.rest.z>3.858 && i.rest.z<4.38 && abs(i.rest.x)<.452*(i.rest.z-3.858))
            return float4(float3(.329,.239,.309)*(.61+.4*hemi),1);
        if(kind==12 && i.rest.z<.87){
            float u=atan2(i.rest.x,-i.rest.y);
            float wave=abs(i.rest.z-.665-.066*sin(26*u));
            sheen+=float3(.102,.074,.015)*(1-smoothstep(.01,.024,wave));
        }
        if(kind>=17)sheen=lerp(float3(.82,.78,.924),float3(1,.97,1),.5+.5*sin(i.rest.x*7-stageInfo.x*5+kind));
        return float4(c*sheen+.034*glint+.071*rim*cool,1);
    }
    if(kind>=13&&kind<=15){
        float satin=pow(saturate(dot(n,normalize(float3(.68,-.53,.72)))),9);
        return float4(c*(.46+.88*hemi)+.073*glint+.123*satin*cool+.124*rim*cool+.053*fresnel,1);
    }
    if(kind==16){
        float s=sign(i.rest.x);
        float angle=atan2(i.rest.x-.223*s,-i.rest.y+.026*s);
        float2 q=float2(angle*1.91,i.rest.z*17);
        float2 w=float2(q.x-q.y,q.x+q.y);
        float2 g=abs(frac(w)-.5);
        float strand=1-smoothstep(.032,.122,min(g.x,g.y));
        float net=lerp(strand,.43,smoothstep(.22,.83,max(fwidth(w.x),fwidth(w.y))));
        return float4(c*irradiance*(.79-.46*net)+.045*glint+.067*rim*cool,1);
    }
    if(kind==20){
        float2 d=i.rest.xy-float2(sign(i.rest.x)*1.096,0);
        float r=length(d),phase=atan2(d.y,d.x)-(i.rest.x<0?(stageInfo.w-3)*1.74:stageInfo.x*5.6);
        float stripe=smoothstep(.984,.995,cos(phase))*smoothstep(.18,.24,r);
        return float4(c+.025*cos(94*r)+.07*pow(abs(cos(phase+.68)),4)+stripe*float3(.52,.75,.92),1);
    }
    if(kind==19)return float4(c*(.73+.27*cos(i.rest.x*11+stageInfo.x*12)),1);
    if(kind==11){
        float3 base=portrait.Sample(smoothUV,i.color.xy).rgb;
        return float4(laughColor(i.rest,base*(.46+.68*irradiance)*i.color.z+.026*glint+.05*rim*cool),1);
    }
    if(kind==7)return float4(c*1.10+float3(.04,.06,.09),1);
    if(kind==5)return float4(c*(irradiance+.061)+.053*glint+.094*rim*cool,1);
    if(kind==10){
        float wrap=saturate(.5+.5*dot(n,key));
        float scatter=wrap*(1-wrap);
        return float4(c*(irradiance+.082+float3(.36,.062,.13)*scatter)+.079*glint+.164*rim*cool+.048*fresnel*cool,1);
    }
    if(kind==6||kind==8||kind==9){
        float3 r=reflect(-view,n);

        float sky=smoothstep(-.28,.64,r.z);
        float softbox=smoothstep(.57,.97,dot(r,normalize(float3(-.62,-.68,.76))));
        float strip=(1-smoothstep(.039,.241,abs(r.x+.65+.116*r.z)))*smoothstep(-.63,.14,r.z);
        float side=(1-smoothstep(.018,.179,abs(r.x-.824+.026*r.z)))*smoothstep(-.86,.37,r.z);
        float reflected=smoothstep(-.97,-.51,r.z)*(1-smoothstep(-.51,-.21,r.z));
        float3 env=.38+.48*hemi*warm+.28*sky+.15*reflected*cool+.104*saturate(dot(n,fill))*cool;
        float lacquer=kind==8?1:0;
        float3 coating=lerp(.27+.73*c,float3(.96,.93,.94),.58*lacquer);
        float gloss=.82*glint+.21*softbox+.39*strip+.34*side;
        float3 lit=c*env+coating*(gloss*(1-.46*lacquer)+.38*rim+.15*fresnel);
        lit+=cool*(.14*side+.072*reflected+.14*fresnel);
        return float4(lit,1);
    }
    if(kind==2)return float4(1,.996,.95,1);
    if(kind==1)return float4(c*(.908+irradiance*.20)+.44*glint+.058*fresnel,1);
    if(kind==3){
        float3 satin=c*(.83*irradiance+.167)+.052*glint+.11*rim*cool;
        return float4(satin,1);
    }
    float3 lit=c*(irradiance+.079)+.016*glint+(.206*rim+.034*fresnel)*cool;
    return float4(lit,1);
}
float4 fragment(Vout i):SV_TARGET{
    float4 col=surfaceColor(i);
    if(i.contact.z>0)col.rgb*=palmShade(i.contact);
    if(stageInfo.w>1.5){
        float3 edge=normalize(i.n);
        float rim=pow(saturate(dot(edge,float3(.709,.515,.478))),2);
        float warmth=pow(saturate(dot(edge,float3(-.884,.272,-.36))),3);
        col.rgb*=float3(.861,.896,.986);
        col.rgb+=float3(.25,.168,.093)*warmth+float3(.334,.373,.524)*rim;
        col.rgb+=stageInfo.z*float3(.16,.198,.354)*(.31+.69*saturate(i.n.z+i.n.x*.77));
    }
    return col;
}
)";
struct Renderer{
    ComPtr<ID3D11Device> d;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<ID3D11Texture2D> target,resolved,stage,depth;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11DepthStencilView> dsv;
    ComPtr<ID3D11Buffer> vb[6],ib[9],cb;
    ComPtr<ID3D11ShaderResourceView> faces[5];
    ComPtr<ID3D11SamplerState> smoothUV;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11RasterizerState> rs;
    UINT count[9]={},samples=1;
    int size=0;
    Rig rig;
    bool warp=false;

    void costume(Asset& read,UINT id,std::vector<float>& v,D3D11_BUFFER_DESC& b,UINT shared=0){
        UINT n;read(&n,4);read(&count[id],4);
        if(n>60000||count[id]>1800000||count[id]%3)throw std::runtime_error("Terrace mesh header");
        size_t pos=v.size();
        v.resize(pos+n*14);
        read(v.data()+pos,56*n);
        std::vector<UINT> index(count[id]);read(index.data(),index.size()*4);
        if(shared)for(auto& i:index)if(i>=shared)i+=UINT(pos/14)-shared;
        for(UINT i:index)if(i>=v.size()/14)throw std::runtime_error("Terrace indices");
        b={};b.BindFlags=D3D11_BIND_INDEX_BUFFER;b.ByteWidth=UINT(index.size()*4);b.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA src={index.data(),0,0};
        ok(d->CreateBuffer(&b,&src,&ib[id]));
    }
    void skipCostume(Asset& data){
        UINT n,m;data(&n,4);data(&m,4);
        size_t bytes=size_t(n)*56+size_t(m)*4;
        if(bytes>data.size)throw std::runtime_error("Invalid costume");
        data.data+=bytes;data.size-=DWORD(bytes);
    }
    void ensureBooth(){
        if(vb[5])return;
        Asset outfits(112);skipCostume(outfits);skipCostume(outfits);
        D3D11_BUFFER_DESC b{};
        std::vector<float> booth;costume(outfits,7,booth,b);
        if(outfits.size)throw std::runtime_error("Terrace trailing bytes");
        b.BindFlags=D3D11_BIND_VERTEX_BUFFER;b.ByteWidth=UINT(4*booth.size());
        D3D11_SUBRESOURCE_DATA src={booth.data(),0,0};
        ok(d->CreateBuffer(&b,&src,&vb[5]));
    }
    int recent=-1,older=-1;
    void ensureMesh(int id){
        if(id==recent)return;
        if(id!=older&&older>=0){
            vb[older].Reset();ib[older].Reset();faces[older].Reset();
            if(!older)ib[8].Reset();
            if(older<2)ib[5+older].Reset();
        }
        older=recent;recent=id;
        if(vb[id])return;
        D3D11_BUFFER_DESC b{};
        Asset read(id<3?100+id:103+id);
        UINT signature,vertices;UINT& count=this->count[id];
        read(&signature,4);read(&vertices,4);read(&count,4);
        if(signature!=(id==Raccoon?0x32544550u:0x33544550u)||!vertices||vertices>500000||!count||count>1900000||count%3)
            throw std::runtime_error("Incorrect geometry");
        std::vector<float> v(vertices*14);std::vector<UINT> ix(count);
        read(v.data(),4*v.size());read(ix.data(),4*count);
        for(UINT index:ix)if(index>=vertices)throw std::runtime_error("Bad face");
        for(UINT i=0;i<vertices;i++)for(int j:{10,11})
            if(!(v[14*i+j]>=0&&v[14*i+j]<N))throw std::runtime_error("Bad bone index");
        if(id<2){
            Asset outfits(112);
            if(id)skipCostume(outfits);
            costume(outfits,id+5,v,b);
            if(!id){Asset scout(114);costume(scout,8,v,b,vertices);}
        }
        b={};b.BindFlags=D3D11_BIND_VERTEX_BUFFER;b.ByteWidth=UINT(4*v.size());b.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA src={v.data(),0,0};
        ok(d->CreateBuffer(&b,&src,&vb[id]));b.BindFlags=D3D11_BIND_INDEX_BUFFER;b.ByteWidth=4*count;
        src.pSysMem=ix.data();ok(d->CreateBuffer(&b,&src,&ib[id]));
        // The 07 raccoon stores fur and shading directly on its vertices (PET2).
        if(id==Raccoon){
            if(read.size)throw std::runtime_error("Unexpected raccoon payload");
            return;
        }
        UINT w=0,h=0;read(&w,4);read(&h,4);
        if(!w||!h||w>4096||h>4096||read.size!=4*w*h)throw std::runtime_error("Portrait missing");
        D3D11_TEXTURE2D_DESC spec={};spec.Width=w;spec.Height=h;spec.ArraySize=1;spec.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        spec.SampleDesc.Count=1;spec.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;spec.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ComPtr<ID3D11Texture2D> pic;ok(d->CreateTexture2D(&spec,nullptr,&pic));
        ctx->UpdateSubresource(pic.Get(),0,nullptr,read.data,4*w,0);
        ok(d->CreateShaderResourceView(pic.Get(),nullptr,&faces[id]));ctx->GenerateMips(faces[id].Get());
    }
    void load(){
        auto create=[&](D3D_DRIVER_TYPE type){
            return D3D11CreateDevice(nullptr,type,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&d,nullptr,&ctx);
        };
        if(FAILED(create(D3D_DRIVER_TYPE_HARDWARE))){warp=true;ok(create(D3D_DRIVER_TYPE_WARP));}
        Asset vert(115),p(116);
        ok(d->CreateVertexShader(vert.data,vert.size,nullptr,&vs));
        ok(d->CreatePixelShader(p.data,p.size,nullptr,&ps));
        D3D11_INPUT_ELEMENT_DESC e[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",0,DXGI_FORMAT_R32G32_FLOAT,0,40,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",0,DXGI_FORMAT_R32G32_FLOAT,0,48,D3D11_INPUT_PER_VERTEX_DATA,0}};
        ok(d->CreateInputLayout(e,5,vert.data,vert.size,&layout));
        ctx->IASetInputLayout(layout.Get());
        ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        D3D11_BUFFER_DESC b={};
        D3D11_SAMPLER_DESC sd={};sd.Filter=D3D11_FILTER_ANISOTROPIC;sd.MaxAnisotropy=8;sd.MaxLOD=D3D11_FLOAT32_MAX;
        sd.MipLODBias=-.54f;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;sd.ComparisonFunc=D3D11_COMPARISON_NEVER;
        ok(d->CreateSamplerState(&sd,&smoothUV));ctx->PSSetSamplers(0,1,smoothUV.GetAddressOf());
        b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;b.ByteWidth=N*48+32+sizeof(BellyPulse);b.Usage=D3D11_USAGE_DEFAULT;
        ok(d->CreateBuffer(&b,nullptr,&cb));
        ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());
        ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());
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
    #include "guest_gpu.h"
    void paint(Pose pose,int n,Pixel* dest);
};

inline void Renderer::paint(Pose pose,int n,Pixel* dest){
    int dst=n;
    if(!warp&&n<=640)n*=2;
    fit(n);if(pose.guest)guestPose(pose);else rig.setup(pose);
    bool terrace=pose.terraceTime>=0;
    if(pose.dressed()&&pose.actor==Titan&&!terrace){
        const auto& hip=rig.bones[1];
        for(int i=0;i<2;i++){
            float s=i?1.f:-1.f;
            float sway=.135f*pose.stride*s*sinf(pose.phase);
            float shrink=std::clamp(-hip.o.z*.41f,0.f,.32f);
            rig.bones[18+i]=hip*(X(sway)*scale(1,1,1-shrink)).about(anchors[0][1]);
        }
    }
    struct Rows{float vals[12];};
    struct {Rows rows[N];float centre,half,face,smile;BellyPulse belly;float sec,flare,light,pad;} uniforms{};
    for(int i=0;i<N;i++){
        auto& m=rig.bones[i];
        uniforms.rows[i]={{m.x.x,m.y.x,m.z.x,m.o.x,m.x.y,m.y.y,m.z.y,m.o.y,m.x.z,m.y.z,m.z.z,m.o.z}};
    }
    uniforms.sec=terrace?pose.terraceTime:pose.time;
    if(terrace){
        TerraceBeat beat(pose.terraceTime);
        uniforms.flare=beat.flare;uniforms.light=beat.flash;uniforms.pad=3+beat.scratch;
    }else if(pose.dressed())uniforms.flare=pose.act==Spin?.87f*bell(pose.age,0,.23f,1.05f,1.35f):.19f*pose.stride;
    if(pose.scout())uniforms.light=-1;
    uniforms.centre=rig.centre; uniforms.half=rig.half; uniforms.face=float(pose.actor);
    uniforms.smile=pose.act==Laugh&&pose.actor!=Raccoon?LaughBeat(pose.age).open:0.f;
    if(pose.act==Laugh){
        const auto& t=rig.bones[2];
        float z=pose.actor==Raccoon?1.356f:pose.actor==Titan?3.042f:pose.actor==Iron?3.003f:2.917f;
        float d=pose.actor==Raccoon?.374f:pose.actor==Titan?.426f:pose.actor==Doctor?.464f:.34f;
        float r=pose.actor==Raccoon?.422f:pose.actor==Titan?.747f:pose.actor==Sage?.503f:.631f;
        uniforms.belly.set(LaughBeat(pose.age),t.at({0,-d,z}),t.x,t.z,t.y*(-1),r,r*1.19f,r,pose.actor==Raccoon?1.06f:1.21f,
                          pose.actor==Raccoon?.49f:.46f,pose.actor==Raccoon?-.126f:-.181f,.431f,pose.actor==Raccoon?.306f:.221f,
                          pose.actor==Raccoon?.066f:pose.actor==Doctor?.042f:.068f);
    }
    ctx->UpdateSubresource(cb.Get(),0,nullptr,&uniforms,0,0);
    const float clear[4]={0,0,0,0};
    ctx->ClearRenderTargetView(rtv.Get(),clear);ctx->ClearDepthStencilView(dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
    UINT step=56,off=0;
    if(pose.guest)drawGuest();
    else{
    int mesh=skinIndex(pose.actor);ensureMesh(mesh);
    ctx->PSSetShaderResources(0,1,faces[mesh].GetAddressOf());
    ctx->IASetVertexBuffers(0,1,vb[mesh].GetAddressOf(),&step,&off);
    int index=pose.scout()?8:pose.dressed()?mesh+5:mesh;
    ctx->IASetIndexBuffer(ib[index].Get(),DXGI_FORMAT_R32_UINT,0);
    ctx->DrawIndexed(count[index],0,0);
    if(terrace&&pose.actor==Titan){
        ensureBooth();
        ctx->IASetVertexBuffers(0,1,vb[5].GetAddressOf(),&step,&off);
        ctx->IASetIndexBuffer(ib[7].Get(),DXGI_FORMAT_R32_UINT,0);
        ctx->DrawIndexed(count[7],0,0);
    }
    }
    if(samples>1)ctx->ResolveSubresource(resolved.Get(),0,target.Get(),0,DXGI_FORMAT_B8G8R8A8_UNORM);
    ctx->CopyResource(stage.Get(),samples>1?resolved.Get():target.Get());
    D3D11_MAPPED_SUBRESOURCE sub={};ok(ctx->Map(stage.Get(),0,D3D11_MAP_READ,0,&sub));
    if(n==dst){
        for(int j=0;j<n;j++)memcpy(dest+j*n,(BYTE*)sub.pData+j*sub.RowPitch,n*4);
    }else{
        // Premultiplied BGRA 2x resolve, directly from the mapped rows.
        const size_t pitch=sub.RowPitch/4;
        for(int y=0;y<dst;y++)for(int x=0;x<dst;x++){
            auto a=static_cast<const Pixel*>(sub.pData)+2*y*pitch+x*2;
            auto avg=[&](int shift){
                const Pixel mask=0x00ff00ff;
                return (((((a[0]>>shift)&mask)+((a[1]>>shift)&mask)+((a[pitch]>>shift)&mask)
                    +((a[pitch+1]>>shift)&mask)+0x00020002)>>2)&mask)<<shift;
            };
            dest[y*dst+x]=avg(0)|avg(8);
        }
    }
    ctx->Unmap(stage.Get(),0);
}
