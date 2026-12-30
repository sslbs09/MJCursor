#pragma once
#include "glb.h"
#include <cctype>
#include <bitset>
namespace glb {
// Joint numbers are the common 15-joint subset used by Rig::suit.
// Determine the side by position in bind space, independent of the artist's L/R convention.
struct SourceBone {V p;int kind=0;bool valid=false;};
struct Sources{
    std::vector<SourceBone> bones;
    std::vector<std::array<uint16_t,4>> vertex;
};
inline int bodyPart(const std::string& name){
    std::string key;
    for(unsigned char c:name)if(std::isalnum(c))key+=char(std::tolower(c));
    auto has=[&](const char* text){return key.find(text)!=std::string::npos;};
    if(has("twist")||has("helper")||has("end")||has("roll"))return 0;
    if(has("hips")||has("pelvis"))return 1;
    if(has("chest")||has("spine")||has("clavicle")||has("shoulder"))return 2;
    if(has("head")||has("neck")||has("jaw")||has("eye"))return 3;
    if(has("forearm")||has("lowerarm")||has("elbow"))return 5;
    if(has("hand")||has("wrist")||has("thumb")||has("finger"))return 6;
    if(has("uparm")||has("upperarm")||has("leftarm")||has("rightarm")||key=="arml"||key=="armr")return 4;
    if(has("upleg")||has("thigh")||has("upperleg"))return 10;
    if(has("shin")||has("calf")||has("lowerleg")||has("knee")||has("leftleg")||has("rightleg"))return 11;
    if(has("foot")||has("ankle")||has("toe"))return 12;
    return 0;
}
// Sample triangle cross-sections, rather than vertex counts. Dense faces and
// low-poly limbs then carry the same weight in arm and leg measurements.
struct Outline{
    static constexpr int C=100,H=100;
    using Row=std::bitset<2*C+1>;
    Row rows[H];
    void add(V a,V b,V c){
        auto q=[](float v){return std::clamp(v*H,-200.f,200.f);};
        int y0=std::max(0,int(q(std::min({a.z,b.z,c.z}))));
        int y1=std::min(H-1,int(q(std::max({a.z,b.z,c.z}))));
        for(int y=y0;y<=y1;y++){
            float z=(y+.5f)/H;
            float left=1,right=-1;
            auto edge=[&](V u,V v){
                if((u.z<=z)==(v.z<=z))return;
                float x=mix(u.x,v.x,(z-u.z)/(v.z-u.z));
                left=std::min(left,x);right=std::max(right,x);
            };
            edge(a,b);edge(b,c);edge(c,a);
            if(left<=right){
                int i=std::clamp(int(lroundf(left*C))+C,0,2*C);
                int j=std::clamp(int(lroundf(right*C))+C,0,2*C);
                rows[y]|=(~Row{}<<i)&(~Row{}>>(2*C-j));
            }
        }
    }
    bool hit(int x,int y)const{return rows[y].test(C+x);}
    // Return the centre of the outermost interval, ignoring tiny seams.
    float limb(int sign,int y,bool separate)const{
        int i=78;while(i>0&&!hit(sign*i,y))--i;
        if(i<=1)return 0;
        int j=i;while(j>0&&(hit(sign*(j-1),y)||(j>1&&hit(sign*(j-2),y))))--j;
        if(separate&&j<1)return 0;
        return .005f*(i+j);
    }
    float zAt(int sign,float x)const{
        int i=sign*std::clamp(int(lroundf(x*C)),1,98);
        int high=94;while(high>=35&&!hit(i,high))--high;
        if(high<35)return 0;
        int low=high;while(low>32&&(hit(i,low-1)||hit(i,low-2)))--low;
        return .005f*(low+high+1);
    }
};
inline float smooth(float a,float b,float x){return ramp((x-a)/(b-a));}
inline bool fitHumanoid(Model& model,Sources& src,V lo,V hi,Mode mode){
    const float h=hi.z-lo.z;
    if(!(h>1.e-7f))return false;
    V center=(lo+hi)*.5f;center.z=lo.z;
    float width=(hi.x-lo.x)/h,depth=(hi.y-lo.y)/h;
    auto norm=[&](V v){return (v-center)*(1/h);};
    std::array<V,N> r{};
    std::array<bool,N> found{};
    auto slot=[](const SourceBone& b){return b.kind>=4&&b.p.x>0?b.kind+3:b.kind;};
    for(auto &b:src.bones){
        if(!b.valid||!b.kind)continue;
        b.p=norm(b.p);
        int id=slot(b);
        if(!(fabsf(b.p.x)<.85f&&fabsf(b.p.y)<.4f&&b.p.z>=0&&b.p.z<=1.05f)){b.valid=false;continue;}
        if(!found[id]){r[id]=b.p;found[id]=true;}
    }
    bool named=!src.vertex.empty();
    for(int k=4;k<=15;k++)named&=found[k];
    for(int side=0;side<2&&named;side++){
        int a=4+3*side,l=a+6;
        for(int k:{a,a+1,l,l+1}){
            float len=length(r[k+1]-r[k]);
            if(len<.051f||len>.39f)named=false;
        }
        named&=r[l].z>r[l+1].z&&r[l+1].z>r[l+2].z&&r[a].z>r[l].z;
    }
    if(named){
        r[1]=(r[10]+r[13])*.5f;
        V shoulders=(r[4]+r[7])*.5f;
        r[2]=lerp(r[1],shoulders,.27f);
        if(!found[3]||r[3].z<shoulders.z-.03f||r[3].z>shoulders.z+.16f)r[3]=shoulders+V{0,0,.048f};
    }else{
        if(width<.18f||width>1.55f||depth>.80f)return false;
        Outline o;
        for(size_t i=0;i<model.indices.size();i+=3){
            auto sample=[&](int k){return norm(model.vertices[model.indices[i+k]].pos);};
            o.add(sample(0),sample(1),sample(2));
        }
        int gaps=0,highest=0;
        for(int y=6;y<=51;y++)if(!o.hit(0,y)&&o.limb(-1,y,true)>.018f&&o.limb(1,y,true)>.018f){gaps++;highest=y;}
        float hip=std::clamp((highest+6)*.01f,.40f,.535f);
        if(mode==Auto&&(gaps<10||highest<26||depth>width*.95f))return false;
        r[1]={0,0,hip};
        for(int sign:{-1,1}){
            int a=sign<0?4:7,l=a+6;
            auto at=[&](int y){return std::clamp(o.limb(sign,y,true),.041f,.121f)*sign;};
            r[l]={at(int(hip*72)),0,hip};
            r[l+1]={at(int(hip*55)),-.012f,hip*.55f};
            r[l+2]={at(12),.006f,.058f};
            int xmax=0;
            for(int y=32;y<92;y++)for(int x=xmax+1;x<=78;x++)if(o.hit(sign*x,y))xmax=x;
            float ext=.01f*xmax;
            if(ext>.275f){
                // A or T pose, the elbow follows the middle arm section.
                float shoulder=std::clamp(ext*.225f,.091f,.138f);
                float wrist=ext-std::min(.084f,ext*.15f);
                float elbow=mix(shoulder,wrist,.49f);
                float ze=o.zAt(sign,elbow),zw=o.zAt(sign,wrist);
                // Extrapolate inwards from the forearm so ears, helmets and hair
                // cannot raise the shoulder into the head in a T pose.
                float za=ze+(ze-zw)*(elbow-shoulder)/(wrist-elbow);
                if(mode==Auto&&(za<.575f||ze<.385f||zw<.315f||za>.92f))return false;
                za=std::clamp(za,.636f,.866f);
                if(ze==0)ze=za;
                if(zw==0)zw=ze;
                r[a]={sign*shoulder,0,za};
                r[a+1]={sign*elbow,.004f,ze};
                r[a+2]={sign*wrist,0,zw};
            }else{
                int count=0,low=100,high=0;
                for(int y=36;y<=80;y++){
                    if(o.limb(sign,y,true)<.113f)continue;
                    count++;low=std::min(low,y);high=std::max(high,y);
                }
                if(mode==Auto&&(count<9||low>56||high<59))return false;
                float shoulder=std::clamp(.01f*high+.098f,.69f,.822f);
                float wrist=std::clamp(low*.01f+.075f,.405f,.529f);
                float elbow=(wrist+shoulder)*.5f;
                auto reach=[&](float z){float x=o.limb(sign,int(z*100),true);return sign*(x>.11f?x:std::max(.132f,ext-.036f));};
                r[a]={sign*std::clamp(ext*.51f,.081f,.126f),0,shoulder};
                r[a+1]={reach(elbow),.005f,elbow};
                r[a+2]={reach(wrist),-.012f,wrist};
            }
        }
        float top=.5f*(r[4].z+r[7].z);
        if(mode==Auto&&(fabsf(r[4].z-r[7].z)>.12f||fabsf(r[6].z-r[9].z)>.21f||top-hip<.14f))return false;
        r[2]={0,0,mix(hip,top,.275f)};r[3]={0,0,top+.047f};
    }
    if(!named){
        float y0=1,y1=-1;
        for(auto &v:model.vertices){
            V p=norm(v.pos);
            if(fabsf(p.x)>.18f&&p.z>.32f&&p.z<.86f){y0=std::min(y0,p.y);y1=std::max(y1,p.y);}
        }
        if(y0<y1)for(auto& b:r)b.y+=std::clamp((y0+y1)*.5f,-.05f,.05f);
    }
    // Attribute weights are remapped only if the source skeleton is complete.
    // Accessories without weights use the same falloff as an unrigged figure.
    auto& sk=model.skeleton;
    sk.binding=named?SourceSkin:AutoSkin;
    float extent=0;
    for(int a:{4,7}){
        float reach=length(r[a]-r[a+1])+length(r[a+1]-r[a+2]);
        extent=std::max(extent,fabsf(r[a].x)+reach+.097f);
    }
    sk.span=std::max(3.19f,extent*5.55f);
    for(int i=1;i<=15;i++)sk.rest[i]=r[i]*5.0f;
    for(size_t i=0;i<model.vertices.size();i++){
        auto& v=model.vertices[i];V p=norm(v.pos);v.pos=p*5;
        int s=p.x<0?-1:1,a=s<0?4:7,l=a+6;
        float x=fabsf(p.x);
        float weight[N]{};
        float total=0;
        if(named&&i<src.vertex.size()){
            for(int j=0;j<4;j++){
                unsigned k=src.vertex[i][j];if(!k)continue;
                auto& b=src.bones[k-1];if(!b.valid||!b.kind)continue;
                weight[slot(b)]+=v.weight[j];total+=v.weight[j];
            }
        }
        if(total<.01f){
            // Distance to the arm centreline with a smooth wrist, elbow and armpit blend.
            auto param=[&](int k){V d=r[k+1]-r[k];return dot(p-r[k],d)/std::max(1.e-7f,dot(d,d));};
            float u=param(a),w=param(a+1);
            float armDist=std::min(length(p-lerp(r[a],r[a+1],sat(u))),length(p-lerp(r[a+1],r[a+2],std::clamp(w,0.f,1.7f))));
            float side=smooth(fabsf(r[a].x)-.038f,fabsf(r[a].x)+.037f,x);
            float arm=side*(1-smooth(.083f,.157f,armDist));
            if(x>fabsf(r[a].x)+.06f&&p.z>.35f)arm=std::max(arm,smooth(.35f,.46f,p.z));
            if(x<.185f)arm*=1-smooth(r[a].z+.027f,r[a].z+.062f,p.z);
            float elbow=smooth(.815f,1.185f,1+.5f*(u-1+w));
            float wrist=smooth(.832f,1.107f,w);
            weight[a]=arm*(1-elbow);weight[a+1]=arm*elbow*(1-wrist);weight[a+2]=arm*elbow*wrist;
            float body=1-arm;
            float legs=body*(1-smooth(r[l].z-.086f,r[l].z+.044f,p.z));
            float knee=smooth(r[l+1].z-.064f,r[l+1].z+.064f,p.z);
            float ankle=smooth(r[l+2].z-.017f,r[l+2].z+.045f,p.z);
            weight[l]=legs*knee;weight[l+1]=legs*(1-knee)*ankle;weight[l+2]=legs*(1-knee)*(1-ankle);
            float head=smooth(r[3].z-.014f,r[3].z+.027f,p.z);
            float spine=smooth(r[1].z-.02f,r[2].z+.064f,p.z);
            weight[3]=(body-legs)*head;weight[2]=(body-legs)*(1-head)*spine;weight[1]=(body-legs)*(1-head)*(1-spine);
        }
        float sum=0;
        for(int k=0;k<4;k++){
            auto best=std::max_element(weight+1,weight+16);
            v.bone[k]=uint8_t(best-weight);v.weight[k]=*best;sum+=*best;*best=0;
        }
        for(auto& f:v.weight)f/=std::max(1.e-6f,sum);
    }
    // Keep separate small, rigid parts such as visor lenses, cuffs and gloves
    // on one bone. Continuous meshes and existing authored skin stay blended.
    if(!named)for(auto& part:model.batches){
        V low{1,1,1},high{-1,-1,-1};
        float score[16]{};
        for(size_t j=part.start;j<part.start+part.count;j++){
            auto& v=model.vertices[model.indices[j]];V p=v.pos*.2f;
            low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)};
            high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)};
            for(int k=0;k<4;k++)score[v.bone[k]]+=v.weight[k];
        }
        bool helmet=low.z>=r[3].z-.016f&&low.x>-.195f&&high.x<.195f;
        if(!helmet&&(high.x-low.x>.14f||high.z-low.z>.176f||high.y-low.y>.19f))continue;
        int id=helmet?3:int(std::max_element(score+1,score+16)-score);
        if(!helmet&&score[id]<.575f*part.count)continue;
        for(size_t j=part.start;j<part.start+part.count;j++){
            auto& v=model.vertices[model.indices[j]];v.bone[0]=uint8_t(id);
            v.weight[0]=1;v.weight[1]=v.weight[2]=v.weight[3]=0;
        }
    }
    return true;
}
}
