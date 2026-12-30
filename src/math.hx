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
constexpr int N=28;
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
