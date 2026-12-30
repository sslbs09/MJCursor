#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
constexpr float pi=3.14159265359f,tau=2*pi;
inline float sat(float t){return std::clamp(t,0.f,1.f);}
inline float ramp(float t){t=sat(t);return t*t*(3-2*t);}
inline float bell(float t,float a,float b,float c,float d){return ramp((t-a)/(b-a))*ramp((d-t)/(d-c));}
struct V {
    float x=0,y=0,z=0;
    V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
    V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
    V operator*(float t)const{return {x*t,y*t,z*t};}
};
#include "rig.h"
struct M {
    V x{1,0,0},y{0,1,0},z{0,0,1},o{};
    V dir(V v)const{return x*v.x+y*v.y+z*v.z;}
    V at(V v)const{return dir(v)+o;}
    M operator*(M b)const{return {dir(b.x),dir(b.y),dir(b.z),at(b.o)};}
    M about(V v)const{M m=*this;m.o=m.o+v-m.dir(v);return m;}
};
inline M X(float t){float c=cosf(t),s=sinf(t);return {{1,0,0},{0,c,s},{0,-s,c}};}
inline M Y(float t){float c=cosf(t),s=sinf(t);return {{c,0,-s},{0,1,0},{s,0,c}};}
inline M Z(float t){float c=cosf(t),s=sinf(t);return {{c,s,0},{-s,c,0},{0,0,1}};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(V a){return sqrtf(dot(a,a));}
inline V unit(V a){return a*(1/std::max(.00001f,length(a)));}
inline V lerp(V a,V b,float t){return a+(b-a)*t;}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline M aim(V a,V b){
    a=unit(a);b=unit(b);
    V axis=cross(a,b);float c=dot(a,b);
    if(c<-.9999f){
        V orth=unit(cross(a,fabsf(a.x)>.7f?V{0,1,0}:V{1,0,0}));
        return aim(orth,b)*aim(a,orth);
    }
    auto rot=[&](V v){V w=cross(axis,v);return v+w+cross(axis,w)*(1/(1+c));};
    return {rot({1,0,0}),rot({0,1,0}),rot({0,0,1})};
}
inline M bind(M m,V src,V dst){m.o=dst-m.dir(src);return m;}
enum Act{None,Wave,Shoot,Salute,Spin,SixSeven,Laugh};
struct Pose{
    float time=0,phase=0,stride=0,upright=1,yaw=.36f,tilt=0,age=0;
    float brisk=0,vertical=0,wheel=0,duty=1,span=.077f;
    Act act=None;
    float guard=0,jab=0,parry=0,pull=0,shot=0,block=0;
    int side=1,outfit=0;
    bool raw=false,pounce=false;
    float air=0,reach=0,lead=1,swing=0,land=0,cast=0,anchorX=0,anchorY=0;
};
struct Rig {
    M bones[N];
    V joint[N];
    void setRest(int outfit){
        std::copy_n(::spider::joint,N,joint);
        if(!outfit)return;
        // The supplied variants have low wrists and an upright bind pose.
        for(int j=0;j<2;j++){
            float s=j?-1.f:1.f;int a=j?29:10;
            joint[a]={s*4.28f,15.99f,.367f};
            joint[a+1]={s*(outfit==1?7.25f:7.47f),12.116f,.29f};
            joint[a+2]={s*7.685f,8.53f,-1.25f};
            for(int i=a+3;i<=a+17;i++)joint[i]=joint[a+2]+V{0,-1.37f,-.56f};
        }
    }
    float web=0,centre=7,half=11.8f;
    int wrist=31;
    V project(V v,float n)const{
        return {n*(.5f+.5f*v.x/half),n*(.5f-.5f*(v.y-centre+.196f*v.z)/half),0};
    }
    // Two-link IK with a small amount of extra reach only when wrapping
    // the arms around the belly. Legs always keep their bind length.
    void solve(int a,V start,V target,V pole,M endRotation,float grip=0){
        V u=joint[a+1]-joint[a],v=joint[a+2]-joint[a+1];
        float l=length(u),m=length(v);
        float stretch=1+grip*std::clamp(1.036f*length(target-start)/(l+m)-1,0.f,.322f);
        l*=stretch;m*=stretch;
        float dist=std::clamp(length(target-start),fabsf(l-m)+.02f,l+m-.003f);
        V dir=unit(target-start),offset=unit(pole-dir*dot(dir,pole));
        float along=(l*l-m*m+dist*dist)/(2*dist);
        V pivot=start+dir*along+offset*sqrtf(std::max(0.f,l*l-along*along));
        V tip=start+dir*dist;
        auto sleeve=[&](V axis,V dst){
            M r=aim(axis,dst);
            if(stretch<=1)return r;
            V n=unit(axis),d=r.dir(n)*(stretch-1);
            return M{r.x+d*n.x,r.y+d*n.y,r.z+d*n.z};
        };
        bones[a]=bind(sleeve(u,pivot-start),joint[a],start);
        bones[a+1]=bind(sleeve(v,tip-pivot),joint[a+1],pivot);
        bones[a+2]=bind(endRotation,joint[a+2],tip);
    }
    void setup(Pose p){
        setRest(p.outfit);
        if(p.raw){for(auto& b:bones)b=M{};centre=11.25f;half=14.8f;web=0;return;}
        float t=p.time,u=p.age,f=p.air;
        LaughBeat laugh(p.act==Laugh?u:-1.f);
        SixSevenBeat six(p.act==SixSeven?u:-1.f);
        float wave=p.act==Wave?bell(u,0,.31f,1.46f,1.9f):0;
        float shoot=p.act==Shoot?bell(u,0,.134f,.39f,.69f):0;
        float salute=p.act==Salute?bell(u,0,.26f,.62f,1.f):0;
        float spin=p.act==Spin?ramp(u/.84f):0;
        web=p.act==Shoot&&!p.pounce?bell(u,.072f,.18f,.36f,.525f):0;
        int hand=p.pounce?(p.side>0?31:12):p.reach>0?(p.lead>0?12:31):31;
        wrist=hand;
        float stand=p.upright*(1-f);
        float tall=f+stand;
        float w=p.stride*(1-f),q=p.phase;
        float wheel=p.wheel*stand;
        float up=std::max(0.f,wheel),down=std::max(0.f,-wheel);
        float climb=p.vertical*stand*(1-fabsf(wheel));
        float rise=std::max({wave,shoot,p.reach*.66f});
        float breath=.09f*sinf(2.85f*t);
        float turn=p.yaw+spin*tau+.447f*laugh.stance*(1-ramp(fabsf(p.yaw)/.45f));
        float h=4.94f+.20f*w*sinf(2*q)+breath-.46f*p.land+.25f*rise;
        h=mix(h,8.54f-.19f*w-1.41f*(1-p.duty)*w+.17f*w*cosf(2*q)-.20f*w*p.brisk+breath-2.24f*down-.54f*salute,p.upright);
        if(p.outfit)h+=2.42f*(1-p.upright);
        h-=1.35f*laugh.stance+.31f*laugh.shake;
        h-=six.amount*(.21f+.32f*six.dip);
        h-=.73f*p.guard+.65f*p.parry+.58f*p.pull;
        V hip{.24f*w*mix(sinf(q),cosf(q),stand),mix(h,6.12f,f),mix(4.06f,mix(.16f,1.18f,f),tall)};
        hip.x+=.474f*laugh.rock;hip.z-=1.83f*laugh.arch;
        hip.x+=.43f*six.amount*six.beat;
        M base=Y(turn);
        float lean=mix(-1.451f+.088f*rise-.049f*salute+.013f*sinf(2.1f*t),-.207f+.115f*p.swing,f);
        lean=mix(lean,-.037f-(.048f+.077f*p.brisk)*w+.025f*breath+.113f*climb-.34f*salute-.46f*down+.067f*up,stand);
        lean+=.431f*laugh.arch;
        lean+=.29f*p.pull+.14f*p.parry-.21f*p.jab-.069f*p.guard;
        M torso=bind(Z(.026f*w*cosf(q))*X(lean),joint[3],hip);
        bones[0]=bones[1]=bones[2]=bones[3]=torso;
        bones[4]=bind(X(lean*.893f),joint[3],hip);
        bones[5]=torso;bones[6]=torso*Y(.037f*w*cosf(q)).about(joint[6]);
        V neck=bones[6].at(joint[7]);
        float chin=-.192f-.112f*salute+.04f*sinf(t*1.57f)+.081f*f+.061f*p.tilt;
        chin=mix(chin,-.051f+.036f*cosf(q*2)*w+.32f*climb+.34f*wheel-.31f*salute,stand);
        chin+=(p.outfit?.862f:1.042f)*laugh.head;
        chin-=.114f*six.amount*six.dip;
        bones[7]=bind(X(.49f*lean+.51f*chin),joint[7],neck);
        V skull=bones[7].at(joint[8]);
        bones[8]=bind(Y((-.42f+.31f*p.guard)*p.yaw+.046f*sinf(1.41f*t))*X(chin)*Z(.038f*sinf(2*t)+.064f*wave-.094f*six.amount*six.echo),joint[8],skull);
        centre=mix(mix(6.72f,12.45f,p.upright),10.65f,f)+.33f*rise;
        half=mix(mix(12.55f,13.94f,p.upright),14.6f,f)+.46f*rise;
        if(p.outfit){centre+=.39f*f-1.06f*stand;half+=.45f*f-stand;}
        if(p.pounce){
            half+=(p.outfit?1.95f:.65f)*shoot;
            centre-=.53f*shoot;
        }
        centre-=1.32f*down;
        half+=.48f*up;
        for(int k=0;k<2;k++){
            int a=k?29:10,leg=k?51:47;
            float s=k?-1.f:1.f,ph=q+k*pi;
            float step=w*cosf(ph),toes=w*std::max(0.f,-sinf(ph)),kneel=w*std::max(0.f,sinf(ph));
            V ankle={s*3.54f,1.35f+1.12f*toes,(p.outfit?8.88f:7.87f)-1.19f*step};
            // Opposite halves of the cycle lift the two feet. Even at a
            // brisk pace one sole stays down throughout the step.
            Footfall gait(q,k,p.duty);
            float liftHeight=.95f+.38f*p.brisk+.98f*fabsf(climb);
            V walkingFoot={s*2.06f,1.36f+liftHeight*gait.lift*w,.62f+(2.f*half*p.span)*w*gait.travel};
            ankle=lerp(ankle,walkingFoot,p.upright);
            ankle=ankle+V{s*1.245f*laugh.stance,.56f*laugh.step,-s*.791f*laugh.stance};
            bool leadArm=s*p.side>0;
            ankle.z+=(leadArm?-1.f:1.f)*(.99f*p.guard+.29f*p.pull);
            V tucked={s*3.54f,3.62f+s*.97f*p.lead,2.48f-s*2.79f*p.lead+.98f*p.swing};
            solve(leg,bones[4].at(joint[leg]),lerp(ankle,tucked,f),
                  {s*(mix(.83f,.09f,stand)+.829f*laugh.stance),.06f,-1.2f},Y(-s*.19f)*X(mix(-.28f*toes,-gait.roll*w,stand)-.63f*f));
            bones[leg+3]=bones[leg+2];
            bones[a-1]=bones[6];
            V shoulder=bones[a-1].at(joint[a]);
            V plant={s*5.02f,1.02f+1.40f*kneel,-4.26f+1.29f*step};
            float hello=k?0:wave,cast=a+2==hand?shoot:0,reach=a+2==hand?p.reach:0;
            V grip={s*5.36f,shoulder.y+4.35f,shoulder.z-1.85f};
            V sweep={s*6.21f,shoulder.y-2.6f,shoulder.z+3.76f};
            step=mix(step,-gait.travel*w,stand);
            V moving={s*5.45f,shoulder.y-4.91f+(.3f+.54f*p.brisk)*w,
                      shoulder.z-.65f-.41f*p.brisk*w+(1.61f+.67f*p.brisk)*step};
            if(p.outfit){
                moving.x=s*(7.64f+.18f*w);
                moving.y=shoulder.y-7.34f+(.38f+.75f*p.brisk)*w;
                moving.z=shoulder.z-1.63f+(2.17f+.65f*p.brisk)*step;
                plant.x=s*6.84f;plant.z-=1.22f;
                grip.x=6.5f*s;grip.y=shoulder.y+6.48f;
            }
            float high=sat(-step)*std::max(0.f,climb);
            float low=sat(-step)*std::max(0.f,-climb);
            moving.y+=2.44f*high+.41f*low;moving.z-=1.64f*high+1.05f*low;
            float point=k?0:up;
            moving=lerp(moving,{s*6.31f,shoulder.y+3.99f,shoulder.z-1.94f},point);
            moving=lerp(moving,{s*6.84f,shoulder.y-3.51f,shoulder.z-3.07f},down);
            V palm=lerp(lerp(plant,moving,p.upright),sweep,f);
            palm=lerp(palm,grip,reach);
            palm=lerp(palm,{s*(6.35f+.52f*sinf(10*t)),shoulder.y+2.25f,shoulder.z-2.77f},hello);
            palm=lerp(palm,{s*5.25f,shoulder.y+.51f,shoulder.z-5.1f},cast);
            if(p.pounce){
                // One hand stays planted while the near wrist shoots above the shoulder.
                V punch={s*(p.outfit?5.55f:4.65f),shoulder.y+1.05f,shoulder.z-(p.outfit?5.4f:5.72f)};
                palm=lerp(palm,punch,cast);
            }
            palm=lerp(palm,{s*4.65f,shoulder.y+.18f,shoulder.z-2.88f},p.guard*stand);
            palm=lerp(palm,{s*4.53f,shoulder.y+2.43f,shoulder.z-3.59f},p.block);
            float strike=leadArm?p.jab:0,thread=leadArm?p.shot:0;
            palm=lerp(palm,{s*3.49f,shoulder.y+1.22f,shoulder.z-5.5f},std::max(strike,thread));
            palm=lerp(palm,{s*5.68f,shoulder.y-1.33f,shoulder.z-2.04f},p.pull*(leadArm?1.f:.85f));
            palm=lerp(palm,{s*6.42f,shoulder.y-1.65f+2.10f*s*six.beat,shoulder.z-4.12f},six.amount);
            float lift=std::max({hello,cast,reach,point,strike,thread});
            float pitch=mix(mix(1.27f,.26f+.13f*w-.28f*step+.58f*high+.38f*down,p.upright),.03f,f);
            pitch=mix(pitch,2.82f+.23f*sinf(12*t)*hello,std::max({hello,reach,point}));
            pitch=mix(pitch,2.31f,p.guard*stand);
            pitch=mix(pitch,2.86f,p.block);
            pitch=mix(pitch,1.65f,std::max({cast,thread,strike}));
            pitch=mix(pitch,1.72f+.24f*s*six.echo,six.amount);
            if(p.outfit){
                float action=std::max({hello,cast,point,strike,thread,p.guard*stand,p.block,p.pull,six.amount});
                palm.x+=s*1.1f*action;
                palm.z-=(p.pounce?1.02f:1.86f)*action;
                pitch-=.23f*stand;
            }
            // Lay each wrist on its own side of the belly, just above the waistband.
            V belly=hip+X(lean).dir({s*(p.outfit?3.43f:2.671f),p.outfit?2.168f+.14f*s:2.713f+.091f*s,p.outfit?-6.573f:-4.041f});
            palm=lerp(palm,belly,laugh.hold);
            M end=Y(-s*.81f*six.amount)*X(pitch)*Y(-s*1.56f*six.amount+s*1.28f*(1-lift)*(1-tall))*Z(-s*(.44f-.18f*hello*sinf(11*t)));
            if(p.outfit)end=Y(-s*.74f*six.amount)*X(pitch)*Y(-s*1.35f*six.amount);
            end=X(lean*laugh.hold)*Y(s*(p.outfit?1.076f:.947f)*laugh.hold)*X((p.outfit?1.298f:1.267f)*laugh.hold)*end;
            solve(a,shoulder,palm,{s*(.67f+.1f*f-.39f*stand),-.38f,.93f},end,laugh.hold);
            for(int j=a+3;j<=a+17;j++){
                bool fold=(j-a>=9&&j-a<15);
                float curl=.06f+.48f*p.guard+(fold?.67f:-.51f)*thread+.57f*stand+.49f*f+.58f*reach+(fold?.95f:-.06f)*cast;
                curl=mix(curl,.042f,six.amount);
                curl=mix(curl,.101f,laugh.hold);
                bones[j]=bones[parent[j]]*Z(-s*curl).about(joint[j]);
            }
        }
        float wall=-.98f*sinf(p.yaw)*p.vertical*(1-tall)*(1-p.reach);
        // When the crawl turns up/down the outer boot and paper tail
        // describe a wider arc than they do in the horizontal pose.
        half+=1.78f*fabsf(p.vertical)*(1-tall);
        M roll=Z(wall+.49f*std::clamp(p.swing,-.97f,.97f)*f).about({0,centre,0});
        for(auto& b:bones)b=roll*base*b;
        bones[55]=bones[49];bones[56]=bones[50];bones[57]=bones[53];bones[58]=bones[54];
    }
};
