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
constexpr int N=15;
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

enum Act{None,Wave,Dance,Bow,Spin,SixSeven,Laugh};
struct Pose {
    float time=0,phase=0,stride=0,brisk=0,dash=0,yaw=-.2f,vertical=0,wheel=0;
    float age=0,duty=1,span=.09f;
    Act act=None;
    float guard=0,wind=0,jab=0,swing=0,hit=0,tug=0,brace=0,look=0;
    int side=1;
    bool raw=false;
};
struct Rig {
    M bones[N];
    float centre=.90f,half=.994f;
    // Only the laugh can extend the sleeves along the arm axes.
    // Keep the palms rigid and the two knee chains at bind length.
    void solve(int a,int b,int c,V from,V joint,V tip,V start,V goal,V pole,M hand,bool follow=false,float grip=0){
        V u=joint-from,v=tip-joint;
        float l=length(u),m=length(v);
        V dir=unit(goal-start);
        float stretch=1+grip*std::clamp(1.054f*length(goal-start)/(l+m)-1,0.f,.202f);
        l*=stretch;m*=stretch;
        float dist=std::clamp(length(goal-start),fabsf(l-m)+.014f,l+m-.0003f);
        float along=(l*l-m*m+dist*dist)/(2*dist);
        V mid=start+dir*along+unit(pole-dir*dot(dir,pole))*sqrtf(std::max(0.f,l*l-along*along));
        V end=start+dir*dist;
        M elbow=aim(v,end-mid);
        auto sleeve=[&](M r,V axis){
            if(stretch<=1)return r;
            V n=unit(axis),d=r.dir(n)*(stretch-1);
            return M{r.x+d*n.x,r.y+d*n.y,r.z+d*n.z};
        };
        bones[a]=bind(sleeve(aim(u,mid-start),u),from,start);
        bones[b]=bind(sleeve(elbow,v),joint,mid);
        bones[c]=bind(follow?hand*elbow:hand,tip,end);
    }
    void setup(Pose p){
        float t=p.time,q=p.phase,u=p.age;
        if(p.raw){for(auto& b:bones)b=Z(p.yaw);return;}
        float wave=p.act==Wave?bell(u,0,.34f,1.36f,1.8f):0;
        LaughBeat laugh(p.act==Laugh?u:-1.f);
        SixSevenBeat six(p.act==SixSeven?u:-1.f);
        float dance=p.act==Dance?bell(u,0,.25f,1.29f,1.62f):six.amount;
        float bow=p.act==Bow?bell(u,0,.40f,.76f,1.24f):0;
        float turn=p.act==Spin?ramp(u/.98f):0;
        float spin=p.act==Spin?bell(u,0,.28f,.69f,1.f):0;
        float beat=p.act==SixSeven?six.beat:sinf((u-.16f)*10.2f);
        float w=p.stride*(1-.7f*std::max({dance,bow,spin}));
        float run=w*p.dash;
        float lift=std::max(0.f,p.wheel),dip=std::max(0.f,-p.wheel);
        float pitch=p.vertical*(1-fabsf(p.wheel));
        float breath=.006f*sinf(t*2.88f);
        float side=.026f*w*cosf(q)+dance*.037f*beat+.005f*sinf(1.99f*t);
        float drop=.018f+.047f*w+.043f*(1-p.duty)*w+.013f*p.brisk*w+.097f*dip+.054f*bow;
        float bounce=(.019f*w+.034f*run)*cosf(2*q)-.033f*dance*beat*beat;
        drop+=.051f*p.guard+.062f*p.wind+.065f*p.tug+.062f*p.hit;
        side+=.037f*p.side*(p.wind-p.jab+p.hit);
        drop+=.117f*laugh.stance+.023f*laugh.shake;side+=.037f*laugh.rock;
        V pelvis{0,0,.85f};
        V pos{side,-.121f*laugh.arch,.85f-drop+bounce+breath+.016f*lift};
        M root=Z(p.yaw+turn*tau-.413f*laugh.stance*(1-ramp(fabsf(p.yaw)/.45f)));
        float lean=.017f+.056f*w+.127f*run-.103f*pitch+.21f*dip+.545f*bow-.083f*lift;
        float twist=.09f*w*cosf(q)+.15f*dance*beat+.12f*wave+.008f*sinf(1.55f*t);
        lean+=.092f*p.guard-.23f*p.wind+.30f*p.jab+.22f*p.swing-.38f*p.hit+.48f*p.tug-.17f*p.brace;
        twist+=p.side*(.28f*p.wind-.29f*p.jab+.27f*p.swing-.15f*p.hit);
        lean-=.436f*laugh.arch;twist+=.087f*laugh.rock;
        bones[0]=bind(Z(-.053f*w*cosf(q)),pelvis,pos);
        bones[1]=bind(Z(twist)*Y(.92f*side+.08f*dance*beat)*X(lean),pelvis,pos);
        V neck{0,-.002f,1.49f};
        float chin=-.06f+.025f*sinf(2.4f*t)-.30f*pitch-.27f*p.wheel+.34f*bow+.09f*dance*cosf(20.4f*u);
        chin-=.651f*laugh.head;
        chin+=.06f*p.jab-.28f*p.hit+.38f*p.tug-.30f*p.look;
        bones[2]=bind(Z((-.46f+.26f*p.guard)*p.yaw+.03f*sinf(t*1.45f)+.14f*dance*beat)*Y(.04f*sinf(t*2.12f)+.12f*wave)*X(chin),neck,bones[1].at(neck));
        for(int i=0;i<2;i++){
            float s=i?-1.f:1.f;
            Footfall gait(q,i,p.duty);
            float step=-gait.travel*w,rise=w*gait.lift;
            V hip{s*.119f,0,.765f},knee{s*.148f,.036f,.45f},ankle{s*.185f,.062f,.079f};
            V foot{s*(.184f+.013f*dance),.062f-(2*half*p.span)*step,
                   .079f+rise*(.067f+.037f*p.brisk+.105f*p.dash+.095f*fabsf(pitch))};
            foot=foot+V{.117f*s*laugh.stance,-.075f*s*laugh.stance,.052f*laugh.step};
            foot.z+=.04f*dance*std::max(0.f,s*beat);
            bool leadArm=s*p.side<0;
            foot.y+=(leadArm?-1:1)*(.098f*p.guard+.047f*p.jab+.061f*p.brace);
            foot.z+=leadArm?.053f*p.hit:.14f*p.tug;
            solve(7+i,9+i,11+i,hip,knee,ankle,bones[0].at(hip),foot,{s*(.33f+.574f*laugh.stance),-1,0},Z(s*(.067f+.175f*laugh.stance))*X(gait.roll*w));
            V shoulder{s*.234f,.022f,1.378f},elbow{s*.397f,-.022f,1.242f},wrist{s*.558f,-.125f,1.143f};
            V start=bones[1].at(shoulder);
            float forward=std::max(0.f,-step);
            V target=start+V{s*(.114f+.018f*w),-.089f+(.164f+.092f*p.brisk)*step-.097f*run,
                             -.397f+.037f*w+(.049f+.11f*p.dash)*forward+.110f*run+.095f*forward*pitch};
            float hello=i?lift:wave;
            target=lerp(target,start+V{s*(.209f+.062f*sinf(13*t)),-.152f,.253f},hello);
            target=lerp(target,start+V{s*.238f,-.207f,-.237f},dip);
            target=lerp(target,start+V{s*.205f,-.270f,-.05f+s*.168f*beat},dance);
            target=lerp(target,start+V{s*.36f,-.076f,.009f},spin);
            target=lerp(target,start+V{s*.127f,i?.17f:-.29f,-.177f},bow);
            target=lerp(target,start+V{s*.102f,-.235f,leadArm?.069f:-.016f},p.guard);
            target=lerp(target,start+V{s*.126f,.058f,-.178f},leadArm?p.wind:0);
            target=lerp(target,start+V{-s*.026f,-.443f,.055f},leadArm?p.jab:p.swing);
            target=lerp(target,start+V{s*.246f,.048f,.179f},p.hit);
            target=lerp(target,start+V{s*.139f,leadArm?-.387f:.168f,leadArm?.087f:-.004f},p.tug);
            target=lerp(target,start+V{s*.157f,leadArm?-.414f:-.105f,-.053f},p.brace);
            target=lerp(target,bones[1].at({s*.207f,-.305f,.986f+.007f*s}),laugh.hold);
            M palm=Y(-s*(.40f*dance+.15f*hello))*Z(s*(.12f*bow-.27f*laugh.hold));
            solve(3+i,5+i,13+i,shoulder,elbow,wrist,start,target,
                  {s*(.60f+1.22f*laugh.hold),1.f,-.56f-1.44f*laugh.hold-1.92f*dance-1.66f*p.guard},palm,true,laugh.hold);
            if(laugh.hold>0){
                // Orient the palm plane independently from the elbow. The thumb stays on top.
                auto &h=bones[13+i];
                V along=unit({s*.715f,-.371f,-.599f}),back=unit({s*.597f,-.047f,.801f});
                V fingers=bones[1].dir(unit({-s*.826f,-.56f,-.032f}));
                V normal=bones[1].dir(unit({s*.56f,-.826f,-.108f}));
                M turn=aim(along,fingers);
                V oldBack=turn.dir(back);
                M wrap=aim(oldBack-fingers*dot(oldBack,fingers),normal-fingers*dot(normal,fingers))*turn;
                V pivot=h.at(wrist);
                h=bind(aim(h.z,lerp(h.z,wrap.z,laugh.hold))*h,wrist,pivot);
                h=bind(aim(h.x,lerp(h.x,wrap.x,laugh.hold))*h,wrist,pivot);
            }
            if(dance>0){
                // Open palm, wrist just above or below the elbow on each count.
                auto &h=bones[13+i];
                M facing=X(-.97f-.21f*s*(p.act==SixSeven?six.echo:beat))*Z(-s*.17f);
                M raised=bind(facing,wrist,h.at(wrist));
                h=bind(aim(h.z,lerp(h.z,raised.z,dance))*h,wrist,h.at(wrist));
                h=bind(aim(h.x,lerp(h.x,raised.x,dance))*h,wrist,h.at(wrist));
            }
        }
        for(auto& b:bones)b=root*b;
    }
};
