#pragma once
#include "render.h"
struct Ink {
    Pixel *px;int w,h;
    static Pixel over(Pixel fore,Pixel back,float strength=1){
        if(!fore||strength<=0)return back;
        unsigned k=unsigned(255*sat(strength)+.5f);
        if(k==255&&(fore>>24)==255)return fore;
        unsigned m=255-((fore>>24)*k+127)/255,p=0;
        for(unsigned i=0;i<32;i+=8){
            unsigned c=(((fore>>i)&255)*k+((back>>i)&255)*m+127)/255;
            p|=std::min(c,255u)<<i;
        }
        return p;
    }
    void layer(Pixel* from,int x,int y,int width,int height,float opacity){
        if(opacity<=0)return;
        for(int j=std::max(0,-y);j<std::min(height,h-y);j++)
          for(int i=std::max(0,-x);i<std::min(width,w-x);i++){
            Pixel f=from[j*width+i];if(!f)continue;
            auto &dst=px[(j+y)*w+i+x];dst=over(f,dst,opacity);
          }
    }
    void stroke(V a,V b,float r,Pixel c,float strength=1){
        if(strength<=0||r<=0)return;
        V d=b-a;float den=std::max(.0001f,dot(d,d));
        int x0=std::max(0,int(std::min(a.x,b.x)-r-1)),x1=std::min(w,int(std::max(a.x,b.x)+r+2));
        int y0=std::max(0,int(std::min(a.y,b.y)-r-1)),y1=std::min(h,int(std::max(a.y,b.y)+r+2));
        for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
            V v=V{x+.5f,y+.5f,0}-a;
            float edge=sat(r+.5f-length(v-d*sat(dot(d,v)/den)));
            if(edge>0)px[y*w+x]=over(c,px[y*w+x],strength*edge);
        }
    }
    void dotAt(V a,float r,Pixel c,float k){stroke(a,a,r,c,k);}
    void glow(V a,float r,Pixel c,float k){
        if(k<=0)return;
        if(r<.2f)return;
        const float radius=1.92f*r,inv=1/(r*r);
        for(int y=std::max(0,int(a.y-radius));y<std::min(h,int(a.y+radius+1));y++)
        for(int x=std::max(0,int(a.x-radius));x<std::min(w,int(a.x+radius+1));x++){
            float u=x+.5f-a.x,v=y+.5f-a.y,f=(u*u+v*v)*inv;
            if(f>3.65f)continue;
            float glow=.78f*expf(-1.27f*f)*ramp(1.7f-.48f*f),core=sat(1.64f*expf(-5.83f*f));
            auto &p=px[y*w+x];p=over(c,p,k*glow);p=over(0xfffffff0,p,k*core);
        }
    }
    void star(V a,float n,Pixel color,float progress){
        if(progress<0||progress>=1)return;
        for(int i=0;i<10;i++){
            float angle=tau*i*.1f+.46f*progress;
            V ray=V{cosf(angle),sinf(angle),0}*n;
            stroke(a+ray*(.023f+.146f*progress),a+ray*((i%2?.099f:.146f)+.116f*progress),
                  std::max(1.f,n*.009f)*(1-progress*.53f),i%2?color:0xfffffbe1,1-progress);
        }
    }
    void jet(V pt,float n,float k,float t,float drift){
        if(k<=0)return;
        float span=n*k*(.124f+.021f*sinf(t*37));
        span=std::min(span,std::max(0.f,h-pt.y-.022f*n-2.f));
        V u=V{drift,1,0}*span;
        if(span<1)return;
        float r=std::max(1.f,n*.018f);
        for(int y=std::max(0,int(pt.y));y<std::min(h,int(pt.y+span+1));y++){
            float d=sat((y+.5f-pt.y)/span);
            float cx=pt.x+u.x*d+.046f*r*sinf(d*11+43*t);
            for(int x=std::max(0,int(cx-r*2.25f));x<std::min(w,int(cx+r*2.25f+1));x++){
                float dx=(x+.5f-cx)/r,spread=1-.72f*d;
                float q=dx*dx/(spread*spread),f=1-d*d;
                auto& p=px[y*w+x];
                p=over(0xff249bfd,p,k*f*.87f*expf(-.73f*q));
                p=over(0xff7affff,p,k*f*expf(-2*q));
                p=over(0xfffdffff,p,k*sat((1-1.53f*d)*1.74f)*expf(-5*q));
            }
        }
        glow(pt,n*.031f,0xff7cf8ff,k);
    }
    void beam(V a,V b,float n,float strength,Pixel color,float t){
        if(strength<=0)return;
        float r=std::max(1.f,n*(.010f+.002f*sinf(51*t)));
        stroke(a,b,r*3,color,.125f*strength);stroke(a,b,r*1.75f,color,.34f*strength);
        stroke(a,b,r,color,strength);stroke(a,b,r*.47f,0xfffffff5,strength);
        for(int i=0;i<4;i++){
            float u=fmodf(1+t*1.5f+i*.25f,1.f);
            stroke(lerp(a,b,u),lerp(a,b,u+.054f),r*1.14f,0xffffffff,.7f*strength);
        }
    }
};
inline V sourcePoint(const Rig& rig,int id,int n){
    if(id==0)return rig.paw(-1,n);
    const V *j=rig.pivots(id);
    int hand=(id==Iron||id==Sage)?6:9;
    V offset=rig.custom?unit(j[hand]-j[hand-1])*.178f:V{0,0,id==Titan?-.302f:-.218f};
    return rig.project(rig.bones[hand].at(j[hand]+offset),n);
}
inline void paintTools(Ink canvas,const Rig& rig,Pose p,int n){
    if(!p.actor)return;
    if(rig.jet>.01f)for(int i:{12,15}){
        V ankle=rig.pivots(p.actor)[i];
        V foot=rig.project(rig.bones[i].at({ankle.x,-.025f,.047f}),n);
        canvas.jet(foot,n,rig.jet,p.time+i*.38f,-.374f*sinf(p.yaw));
    }
    if(rig.power>.01f){
        V a=sourcePoint(rig,p.actor,n);
        Pixel col=p.actor==Doctor?0xff66f5a3:p.actor==Sage?0xffffbe59:0xff4feaff;
        if(p.actor==Doctor||p.actor==Sage){
            float radius=n*(.067f+.013f*sinf(p.time*4))*rig.power;
            for(int j=0;j<32;j++){
                auto pt=[&](int i,float r){float u=tau*i/32.f+.93f*p.time;return a+V{cosf(u),sinf(u),0}*(radius*r);};
                canvas.stroke(pt(j,1),pt(j+1,1),std::max(.65f,.004f*n),col,rig.power);
                if(j%4==0)canvas.stroke(pt(j,.89f),pt(j+12,.89f),std::max(.52f,.003f*n),col,.87f*rig.power);
            }
        }
        float space=std::max(0.f,std::min({a.x,a.y,n-a.x,n-a.y})-2.f);
        canvas.glow(a,std::min(space*.48f,n*(.05f+.008f*sinf(24*p.time))),col,rig.power);
        if(p.act==Dribble)canvas.star(a,std::min(n*.82f,space*3.55f),col,(p.age-.951f)/.49f);
    }
}
