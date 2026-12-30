#include "glb.h"
#include "vendor/json.hpp"
#include <memory>
#include <cstdio>
#include <cstring>
#include <set>
#include "auto_skin.h"
namespace glb {
using Json=nlohmann::json;
using Byte=unsigned char;
using Bytes=std::vector<Byte>;
static void check(bool test,Error e=Invalid){if(!test)throw e;}
template<class T>static T value(const Byte* p){T q;memcpy(&q,p,sizeof(q));return q;}
static size_t number(const Json& v,size_t max=0xffffffffu){
    check(v.is_number_unsigned()&&v.get<uint64_t>()<=max);return v.get<size_t>();
}
static size_t get(const Json& o,const char* k,size_t def=0){return o.contains(k)?number(o.at(k)):def;}
static const Json& at(const Json& a,size_t i){check(a.is_array()&&i<a.size());return a.at(i);}
static float scalar(const Json& a,size_t i){
    auto &v=at(a,i);check(v.is_number());float f=v.get<float>();check(std::isfinite(f)&&fabsf(f)<1.e9f);return f;
}
static V vec(const Json& a,size_t i=0){return {scalar(a,i),scalar(a,i+1),scalar(a,i+2)};}
static bool finite(V a){return fabsf(a.x)<1.e12f&&fabsf(a.y)<1.e12f&&fabsf(a.z)<1.e12f;}
static M nodeTransform(const Json& n){
    if(n.contains("matrix")){
        auto& a=n.at("matrix");check(a.size()==16);return {vec(a),vec(a,4),vec(a,8),vec(a,12)};
    }
    M m;
    if(n.contains("rotation")){
        auto& q=n.at("rotation");
        V v=vec(q);float w=scalar(q,3);
        check(fabsf(dot(v,v)+w*w-1)<.01f);
        auto rot=[&](V a){return a+cross(v,cross(v,a)+a*w)*2;};
        m={rot(m.x),rot(m.y),rot(m.z)};
    }
    if(n.contains("scale")){V s=vec(n.at("scale"));m.x=m.x*s.x;m.y=m.y*s.y;m.z=m.z*s.z;}
    if(n.contains("translation"))m.o=vec(n.at("translation"));
    return m;
}
struct View{const Byte* data;size_t length,stride;};
struct Attribute{
    const Byte* p=nullptr;
    size_t count=0,step=0,component=0,width=0;
    bool normalized=false;
    unsigned integer(size_t i)const{
        auto b=p+i*step;
        return component==5121?*b:component==5123?value<uint16_t>(b):value<uint32_t>(b);
    }
    float f(size_t i,int j)const{
        auto b=p+i*step;
        if(component==5126){auto x=value<float>(b+j*4);check(fabsf(x)<1.e9f);return x;}
        return component==5121?b[j]/255.f:value<uint16_t>(b+j*2)/65535.f;
    }
    V xyz(size_t i)const{return {f(i,0),f(i,1),f(i,2)};}
};
struct Reader{
    Json doc;
    Sources sources;
    Model model;
    const Byte* binary{};
    size_t length=0;
    std::set<size_t> visited;
    std::map<size_t,int> pictures;size_t pictureBytes=0;
    View view(size_t n){
        auto &v=at(doc.at("bufferViews"),n);
        check(get(v,"buffer")==0&&!v.contains("extensions"),Features);
        size_t off=get(v,"byteOffset"),bytes=get(v,"byteLength");
        check(off<=length&&bytes&&bytes<=length-off);
        return {binary+off,bytes,get(v,"byteStride")};
    }
    Attribute attr(size_t idx,size_t width,bool joints=false){
        auto &a=at(doc.at("accessors"),idx);
        check(!a.contains("sparse")&&a.contains("bufferView"),Features);
        auto v=view(number(a.at("bufferView")));
        size_t off=get(a,"byteOffset"),n=get(a,"count"),kind=get(a,"componentType");
        auto& type=a.at("type");
        size_t dim=type=="SCALAR"?1:type=="VEC2"?2:type=="VEC3"?3:type=="VEC4"?4:type=="MAT4"?16:0;
        check(width?width==dim:dim==3||dim==4);
        bool norm=a.value("normalized",false);
        if(joints)check(!norm&&(kind==5121||kind==5123));
        else if(dim==16)check(!norm&&kind==5126);
        else if(dim==1)check(!norm&&(kind==5121||kind==5123||kind==5125));
        else check(kind==5126||((kind==5121||kind==5123)&&norm),Features);
        size_t unit=kind==5121?1:kind==5123?2:4,bytes=dim*unit,step=v.stride?v.stride:bytes;
        check(n&&n<=2400000&&step>=bytes&&step<=252&&off<v.length&&off+step*(n-1)+bytes<=v.length);
        return {v.data+off,n,step,kind,dim,norm};
    }
    int image(const Json& t){
        check(get(t,"texCoord")==0&&!t.contains("extensions"),Features);
        auto& tex=at(doc.at("textures"),number(t.at("index")));
        size_t ix=number(tex.at("source"));
        if(pictures.count(ix))return pictures.at(ix);
        auto& im=at(doc.at("images"),ix);
        check(im.contains("bufferView")&&!im.contains("uri"),Texture);
        View v=view(number(im.at("bufferView")));
        check(v.length>=12&&v.length<=24*1024*1024&&pictures.size()<32,Texture);
        check((im.at("mimeType")=="image/png"&&!memcmp(v.data,"\x89PNG\r\n\x1a\n",8))||
              (im.at("mimeType")=="image/jpeg"&&v.data[0]==255&&v.data[1]==216),Texture);
        pictureBytes+=v.length;check(pictureBytes<=96*1024*1024,Texture);
        int id=int(model.images.size());
        model.images.emplace_back(v.data,v.data+v.length);
        return pictures[ix]=id;
    }
    // Invert the affine inverse bind matrix at the origin. All points and
    // bone pivots then pass through exactly the same node / unit conversion.
    size_t skin(size_t id,M world){
        const auto& skin=at(doc.at("skins"),id);
        const auto& list=skin.at("joints");
        check(list.is_array()&&list.size()<=2048&&sources.bones.size()+list.size()<=65535,Size);
        Attribute ib;
        if(skin.contains("inverseBindMatrices")){
            ib=attr(number(skin.at("inverseBindMatrices")),16);check(ib.count>=list.size());
        }
        size_t start=sources.bones.size();
        for(size_t j=0;j<list.size();j++){
            const auto& node=at(doc.at("nodes"),number(list.at(j)));
            SourceBone bone;
            std::string name=node.value("name","");
            if(name.size()<256)bone.kind=bodyPart(name);
            if(ib.p){
                auto v=[&](int k){return V{ib.f(j,k),ib.f(j,k+1),ib.f(j,k+2)};};
                V x=v(0),y=v(4),z=v(8),q=v(12);
                float det=dot(x,cross(y,z));
                if(fabsf(det)>1.e-15f){
                    bone.p=world.at(V{dot(q,cross(y,z)),dot(q,cross(z,x)),dot(q,cross(x,y))}*(-1/det));
                    bone.valid=finite(bone.p);
                }
            }
            sources.bones.push_back(bone);
        }
        return start;
    }
    void primitive(const Json& obj,M m,size_t skeleton){
        check(get(obj,"mode",4)==4&&!obj.contains("extensions"),Features);
        auto& attrs=obj.at("attributes");
        auto pos=attr(number(attrs.at("POSITION")),3);
        size_t n=pos.count;auto base=model.vertices.size();
        check(base+n<=500000&&model.batches.size()<512,Size);
        auto opt=[&](const char* name,size_t width){
            if(!attrs.contains(name))return Attribute{};
            auto a=attr(number(attrs.at(name)),width);check(a.count==n);return a;
        };
        auto normal=opt("NORMAL",3),uv=opt("TEXCOORD_0",2),col=opt("COLOR_0",0);
        Attribute joints,weights;
        if(skeleton!=SIZE_MAX&&attrs.contains("JOINTS_0")&&attrs.contains("WEIGHTS_0")){
            joints=attr(number(attrs.at("JOINTS_0")),4,true);weights=opt("WEIGHTS_0",4);
            check(joints.count==n);
            sources.vertex.resize(base+n);
        }
        V tint{1,1,1};float alpha=1,cut=-1;int tex=-1;
        if(obj.contains("material")){
            auto& mat=at(doc.at("materials"),number(obj.at("material")));
            if(mat.contains("pbrMetallicRoughness")){
                auto& pbr=mat.at("pbrMetallicRoughness");
                if(pbr.contains("baseColorFactor")){
                    auto& c=pbr.at("baseColorFactor");tint=vec(c);alpha=sat(scalar(c,3));
                }
                if(pbr.contains("baseColorTexture")){
                    check(uv.p,Texture);tex=image(pbr.at("baseColorTexture"));
                }
            }
            if(mat.value("alphaMode","OPAQUE")=="MASK")cut=sat(mat.value("alphaCutoff",.5f));
            if(mat.value("alphaMode","OPAQUE")=="BLEND")cut=.35f;
        }
        V nx=cross(m.y,m.z),ny=cross(m.z,m.x),nz=cross(m.x,m.y);
        float sign=dot(nx,m.x)<0?-1.f:1.f;
        for(size_t j=0;j<n;j++){
            Vertex q{};q.pos=m.at(pos.xyz(j));check(finite(q.pos));
            if(normal.p){
                V t=normal.xyz(j);
                q.normal=unit((nx*t.x+ny*t.y+nz*t.z)*sign);check(finite(q.normal));
            }
            V c=col.p?col.xyz(j):V{1,1,1};
            q.color={powf(sat(c.x*tint.x),1/2.2f),powf(sat(c.y*tint.y),1/2.2f),powf(sat(c.z*tint.z),1/2.2f)};
            q.alpha=alpha*(col.width==4?sat(col.f(j,3)):1.f);q.cut=cut;
            q.kind=tex<0?21.f:22.f;
            if(tex>=0){q.u=uv.f(j,0);q.v=uv.f(j,1);}
            if(joints.p){
                auto ptr=joints.p+j*joints.step;
                for(int k=0;k<4;k++){
                    size_t ix=skeleton+(joints.component==5121?ptr[k]:value<uint16_t>(ptr+2*k));
                    check(ix<sources.bones.size());
                    sources.vertex[base+j][k]=uint16_t(ix+1);
                    q.weight[k]=sat(weights.f(j,k));
                }
            }
            model.vertices.push_back(q);
        }
        Attribute ix;
        if(obj.contains("indices"))ix=attr(number(obj.at("indices")),1);
        size_t first=model.indices.size(),count=ix.p?ix.count:n;
        check(count&&count%3==0);check(first+count<=2400000,Size);
        for(size_t j=0;j<count;j++){
            auto k=ix.p?ix.integer(j):unsigned(j);check(k<n);
            model.indices.push_back(unsigned(base+k));
        }
        if(!normal.p){
            for(size_t j=first;j<first+count;j+=3){
                auto &a=model.vertices[model.indices[j]],&b=model.vertices[model.indices[j+1]],&c=model.vertices[model.indices[j+2]];
                V v=unit(cross(b.pos-a.pos,c.pos-a.pos))*sign;
                a.normal=a.normal+v;b.normal=b.normal+v;c.normal=c.normal+v;
            }
            for(size_t j=base;j<base+n;j++)model.vertices[j].normal=unit(model.vertices[j].normal);
        }
        model.batches.push_back({unsigned(first),unsigned(count),tex});
    }
    void visit(size_t index,M parent,int depth=0){
        check(depth<128&&visited.size()<8192,Size);
        check(visited.insert(index).second);
        auto& node=at(doc.at("nodes"),index);M m=parent*nodeTransform(node);
        check(finite(m.x)&&finite(m.y)&&finite(m.z)&&finite(m.o));
        if(node.contains("mesh")){
            auto& mesh=at(doc.at("meshes"),number(node.at("mesh")));
            size_t sk=node.contains("skin")?skin(number(node.at("skin")),m):SIZE_MAX;
            for(auto& item:mesh.at("primitives"))primitive(item,m,sk);
        }
        if(node.contains("children"))for(auto& ch:node.at("children"))visit(number(ch),m,depth+1);
    }
    Model parse(const Bytes& file,int turn,Mode mode){
        auto u=[&](size_t i){check(i+4<=file.size());return value<uint32_t>(file.data()+i);};
        check(u(0)==0x46546c67&&u(4)==2&&u(8)==file.size()&&u(16)==0x4e4f534a);
        size_t header=u(12);check(header<=8*1024*1024,Size);
        size_t off=20+header;check(off+8<file.size()&&u(off+4)==0x004e4942);
        size_t bytes=u(off);check(bytes<=file.size()-off-8);binary=file.data()+off+8;
        unsigned tokens=0;
        doc=Json::parse(file.data()+20,file.data()+off,[&](int depth,Json::parse_event_t,Json&){
            check(depth<96&&++tokens<600000,Size);return true;
        });
        check(doc.at("asset").at("version")=="2.0"&&doc.at("buffers").size()==1,Features);
        auto& buf=at(doc.at("buffers"),0);check(!buf.contains("uri"),Features);
        length=get(buf,"byteLength");check(length>0&&length<=bytes);
        auto& scene=at(doc.at("scenes"),get(doc,"scene"));
        // glTF Y-up / +Z front to the desktop Z-up / -Y front.
        for(auto& n:scene.at("nodes"))visit(number(n),Z((turn&3)*pi*.5f)*M{{1,0,0},{0,0,1},{0,-1,0}});
        check(!model.indices.empty(),NoMesh);
        V lo=model.vertices[model.indices[0]].pos,hi=lo;
        for(auto k:model.indices){
            auto t=model.vertices[k].pos;
            lo={std::min(lo.x,t.x),std::min(lo.y,t.y),std::min(lo.z,t.z)};
            hi={std::max(hi.x,t.x),std::max(hi.y,t.y),std::max(hi.z,t.z)};
        }
        V center=(lo+hi)*.5f;float radius=0;
        for(auto k:model.indices)radius=std::max(radius,::length(model.vertices[k].pos-center));
        check(radius>1.e-8f&&std::isfinite(radius),NoMesh);
        if(mode==Rigid||!fitHumanoid(model,sources,lo,hi,mode)){
            for(auto& v:model.vertices){
                v.pos=(v.pos-center)*(.815f/radius);
                v.weight[0]=1;v.weight[1]=v.weight[2]=v.weight[3]=0;
                for(auto &id:v.bone)id=0;
            }
        }
        return std::move(model);
    }
};
Model read(const std::wstring& path,int turn,Mode mode){
    std::unique_ptr<FILE,decltype(&fclose)> f(_wfopen(path.c_str(),L"rb"),fclose);
    check(f!=nullptr,File);check(!fseek(f.get(),0,SEEK_END),File);
    long len=ftell(f.get());check(len>0&&len<=96*1024*1024,Size);rewind(f.get());
    Bytes bytes(len);check(fread(bytes.data(),1,len,f.get())==bytes.size(),File);
    try{return Reader{}.parse(bytes,turn,mode);}
    catch(const Json::exception&){throw Invalid;}
}
}
