#pragma once
#include "render.h"
#include "follow.h"
// Coordinates are physical pixels relative to the work area. Paint into
// the same premultiplied DIB as the 3-D pass, even if the hook is far away.
struct WebLayer{
    int x=0,y=0,w=0,h=0,ox=0,oy=0;
    Pixel* dst=nullptr;
    V tip{},hand{},pin{};
    bool visible=false;
    void bounds(const Rig& rig,const Follow& f,int n,int left,int top,int right,int bottom){
        ox=std::clamp(int(lroundf(f.x))-n/2,left,right-n);
        oy=std::clamp(int(lroundf(f.y))-n/2,top,bottom-n);
        x=ox;y=oy;w=h=n;
        visible=f.p.cast>0;
        if(!visible)return;
        int i=rig.wrist;
        V grip=lerp(rig.bones[i].at(rig.joint[i]),rig.bones[i+7].at(rig.joint[i+7]),.69f);
        hand=rig.project(grip,n)+V{float(ox),float(oy),0};
        pin={f.p.anchorX,f.p.anchorY,0};
        tip=lerp(hand,pin,f.p.cast);
        int pad=std::max(10,int(.061f*n));
        x=std::max(left,std::min(ox,int(tip.x)-pad));
        y=std::max(top,std::min(oy,int(tip.y)-pad));
        w=std::min(right,std::max(ox+n,int(tip.x)+pad))-x;
        h=std::min(bottom,std::max(oy+n,int(tip.y)+pad))-y;
    }
    void ink(int i,int j,Pixel rgb,float a){
        if(unsigned(i)>=unsigned(w)||unsigned(j)>=unsigned(h))return;
        Pixel& p=dst[j*w+i];
        unsigned alpha=unsigned(255*sat(a)),back=255-alpha,t=0;
        for(int k=0;k<=24;k+=8)t|=((((rgb>>k)&255)*alpha+((p>>k)&255)*back+127)/255)<<k;
        p=t;
    }
    void stroke(V a,V b,float r,Pixel c,float alpha){
        V d=b-a;float square=dot(d,d);
        if(square<.01f)return;
        bool vertical=fabsf(d.y)>fabsf(d.x);
        if(vertical){std::swap(a.x,a.y);std::swap(b.x,b.y);std::swap(d.x,d.y);}
        int pad=int(1.5f*r)+2;
        for(int i=int(std::min(a.x,b.x))-pad;i<=int(std::max(a.x,b.x))+pad;i++){
            int mid=int(a.y+d.y*sat((i-a.x)/d.x));
            for(int j=mid-pad;j<=mid+pad;j++){
                V v{float(i)-a.x,float(j)-a.y,0};
                float dist=length(v-d*sat(dot(v,d)/square));
                if(dist<r+.55f)ink(vertical?j:i,vertical?i:j,c,alpha*sat(r+.55f-dist));
            }
        }
    }
    void draw(Pixel* data,int n,const Follow& f,const Pixel* sprite){
        dst=data;
        if(visible)std::fill_n(data,w*h,0u);
        int tx=ox-x,ty=oy-y;
        for(int j=0;j<n;j++)memcpy(data+(ty+j)*w+tx,sprite+j*n,n*4);
        if(visible){
            V off{float(x),float(y),0};
            V from=hand-off,to=tip-off;
            float r=std::clamp(.0057f*n,.85f,3.7f);
            stroke(from,to,r+.96f,0xff173252,.76f);
            stroke(from,to,r,0xffdaedff,1);
            stroke(from,to,r*.45f,0xffffffff,1);
            if(f.p.cast>.97f){
                float size=std::clamp(n*.045f,5.f,22.f);
                auto point=[&](int i,float rad){
                    return to+V{cosf(i*tau/7+.19f),sinf(i*tau/7+.19f),0}*(size*rad);
                };
                for(int i=0;i<7;i++){
                    stroke(to,point(i,1),r*.73f,0xfff3fbff,.96f);
                    stroke(point(i,.62f),point(i+1,.62f),r*.47f,0xffd0eeff,.94f);
                }
            }
        }
    }
};
