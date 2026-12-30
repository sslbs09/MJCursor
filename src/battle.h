#pragma once
namespace spider {
#include "spider/web.h"
}
namespace clown {
#include "clown/render.h"
// The two original rigs share the stage and the seven-actor scheduler.
struct Battle {
    Renderer joker;
    ::spider::Renderer spider;
    int x=0,y=0,w=0,h=0,n=0,ax=0,ay=0,bx=0,by=0;
    std::vector<Pixel> a,b,result;
    int collisions=0,clipped=0;
    float alpha=1,thread=0;
    void load(){joker.load();spider.load();}
    bool warp()const{return joker.warp||spider.warp;}
    static Pixel over(Pixel fg,Pixel bg,int k){
        if(!fg||!k)return bg;
        if(k==255&&(fg>>24)==255)return fg;
        unsigned back=255-((fg>>24)*k+127)/255,col=0;
        for(int shift=0;shift<32;shift+=8){
            unsigned u=(((fg>>shift)&255)*k+((bg>>shift)&255)*back+127)/255;
            col|=std::min(255u,u)<<shift;
        }
        return col;
    }
    void blit(const std::vector<Pixel>& src,int xx,int yy,int opacity,bool second){
        for(int j=0;j<n;j++)for(int i=0;i<n;i++){
            Pixel fg=src[j*n+i];
            if(!fg)continue;
            if(i==0||j==0||i==n-1||j==n-1)clipped++;
            Pixel &dst=result[(yy+j-y)*w+xx+i-x];
            if(second&&(fg>>24)>210&&(dst>>24)>210)collisions++;
            dst=over(fg,dst,opacity);
        }
    }
    void line(V a,V b,float radius,Pixel color,float opacity){
        V d=b-a;
        if(opacity<=0||dot(d,d)<.01f)return;
        int l=std::max(x,int(std::min(a.x,b.x)-radius-1)),r=std::min(x+w-1,int(std::max(a.x,b.x)+radius+1));
        int t=std::max(y,int(std::min(a.y,b.y)-radius-1)),bottom=std::min(y+h-1,int(std::max(a.y,b.y)+radius+1));
        for(int j=t;j<=bottom;j++)for(int i=l;i<=r;i++){
            V v{float(i)-a.x,float(j)-a.y,0};
            float edge=radius+.5f-length(v-d*sat(dot(v,d)/dot(d,d)));
            if(edge>0){
                Pixel& pix=result[(j-y)*w+i-x];
                pix=over(color,pix,int(sat(opacity*sat(edge))*255));
            }
        }
    }
    void silk(V a,V b,float amount,float tension,float opacity){
        V tip=lerp(a,b,amount);
        float radius=std::clamp(n*.006f,1.05f,3.5f);
        for(int pass=0;pass<2;pass++){
            V last=a;
            for(int i=1;i<=12;i++){
                float v=i/12.f;
                V next=lerp(a,tip,v)+V{0,(1-tension)*.065f*n*sinf(v*pi),0};
                if(pass==0)line(last,next,radius+.65f,0xff243452,opacity*.78f);
                else line(last,next,radius,0xffe3f4ff,opacity);
                last=next;
            }
        }
    }
    void spark(V point,float z){
        if(z<=0||z>=1)return;
        for(int i=0;i<8;i++){
            float rad=tau*i/8+.15f;
            V d{cosf(rad),sinf(rad),0};
            float k=n*(i%2?.68f:1.f);
            line(point+d*(k*(.012f+z*.114f)),point+d*(k*(.076f+z*.07f)),std::max(1.1f,n*.008f)*(1-.5f*z),
                 i%2?0xffffa232:0xffffecad,1-ramp((z-.5f)*2));
        }
    }
    V heroHand(int dir){
        int i=dir==1?12:31;
        const auto &g=spider.rig;
        auto p=g.project(g.bones[i].at(g.joint[i]),n);
        return {bx+p.x,by+p.y,0};
    }
    V clownHand(int dir){
        const auto &g=joker.rig;
        V p=g.bones[dir==1?14:13].at({-dir*.59f,-.172f,1.105f});
        return {ax+n*(.5f+.5f*p.x/g.half),ay+n*(.5f-.5f*(p.z-g.centre+.079f*p.y)/g.half),0};
    }
    void paint(const ::Follow& f,int size,int l,int top,int r,int bottom){
        bool hero=f.p.actor==Spider;
        int d=(f.x-l<r-f.x?1:-1)*(hero?-1:1);
        n=std::max(1,std::min({size,int((r-l)/2.52f),int((bottom-top)/1.84f)}));
        float t=f.age;
        collisions=clipped=0;
        auto pos=[](float v,int mn,int mx){return std::clamp(int(lroundf(v)),mn,mx);};
        auto pulse=[t](float a,float b,float c,float d){return bell(t,a,b,c,d);};
        float arrive=pulse(0,.48f,6.4f,showLength[Fight]);
        float hang=1-pulse(.12f,.76f,6.f,6.81f);
        alpha=pulse(0,.19f,6.65f,6.95f);
        float duck=pulse(2.04f,2.28f,2.46f,2.86f);
        float settle=pulse(.45f,.71f,.91f,1.24f);
        float wind=pulse(1.73f,2.07f,2.12f,2.27f);
        float jab=pulse(2.11f,2.29f,2.39f,2.68f);
        float swing=pulse(2.68f,2.93f,3.03f,3.28f);
        float block=pulse(2.72f,2.89f,3.11f,3.35f);
        float counter=pulse(3.25f,3.48f,3.55f,3.78f);
        float hit=pulse(3.46f,3.63f,3.81f,4.18f);
        float shoot=pulse(4.02f,4.25f,4.89f,5.25f);
        float yank=pulse(4.63f,4.91f,5.1f,5.45f);
        float stumble=pulse(4.78f,5.07f,5.2f,5.63f);
        float recoil=pulse(5.28f,5.61f,5.71f,6.04f);
        float close=pulse(1.73f,2.23f,3.45f,3.81f);
        float pivot=pulse(.61f,1.03f,6.23f,6.89f);
        Pose p;p.time=f.p.time;p.yaw=f.p.yaw;
        p.act=None;p.stride=0;p.side=d;
        p.look=hang*arrive;
        p.yaw=mix(p.yaw,1.19f*d,pivot);
        if(t>.78f&&t<1.94f){p.act=Dance;p.age=(t-.78f)*1.405f;p.yaw-=d*.49f*pulse(.78f,1.04f,1.61f,1.94f);}
        p.guard=pulse(1.66f,2.06f,5.25f,5.73f);
        p.wind=wind;p.jab=jab;p.swing=swing;p.hit=hit+.6f*recoil;
        p.brace=pulse(4.06f,4.46f,4.82f,5.08f);
        p.tug=stumble;
        p.stride=.86f*std::max(pulse(1.79f,2.03f,2.09f,2.32f),pulse(4.89f,5.02f,5.42f,5.84f));
        p.phase=17.f*t;
        if(t>5.74f){p.act=Bow;p.age=(t-5.74f)*1.06f;}
        ::spider::Pose q;
        q.time=f.p.time;q.yaw=d*1.14f;q.side=d;q.lead=-d;
        q.air=hang;q.reach=hang;q.swing=.52f*d*sinf((t-.52f)*4.14f);
        q.upright=1-std::max({duck,settle,.68f*pulse(5.56f,5.84f,6.08f,6.33f)});
        q.guard=pulse(1.12f,1.52f,5.25f,5.61f);
        q.parry=block;q.block=block;q.jab=counter;q.shot=shoot;q.pull=yank;
        q.stride=.66f*duck;q.phase=17*t;
        if(hero){
            q.air*=arrive;q.reach*=arrive;
            q.swing*=arrive;q.yaw=mix(-f.p.yaw,q.yaw,arrive);
        }
        float span=1.04f+.23f*hang-.09f*close-.035f*jab-.286f*swing-.436f*counter+.12f*yank-.048f*stumble;
        if(f.p.outfit)span+=.046f*close+.108f*counter+.07f*swing+.045f*jab;
        float anchorX=f.x-.5f*n-(hero?d*1.04f*n:0);
        float safeX=std::clamp(anchorX,float(l)+std::max(0,-d)*std::min(1.43f*n,float(r-l-n)),
                                float(r-n)-std::max(0,d)*std::min(1.43f*n,float(r-l-n)));
        float base=mix(anchorX,safeX,arrive)+d*n*(.12f*close-.063f*wind+.072f*jab-.138f*hit+.246f*stumble-.072f*recoil);
        float floor=mix(f.y-.5f*n,std::clamp(f.y-.5f*n,top+std::min(.56f*n,.5f*(bottom-top-n)),bottom-n-std::min(.19f*n,.5f*(bottom-top-n))),arrive);
        ax=pos(base,l,r-n);ay=pos(floor,top,bottom-n);
        bx=pos(mix(anchorX,safeX,arrive)+d*n*span,l,r-n);
        by=pos(floor+n*(-.56f*hang+.16f*(1-q.upright)-.065f*hit),top,bottom-n);
        if(hero){
            bx=pos(mix(f.x-.5f*n,float(bx),arrive),l,r-n);
            by=pos(mix(f.y-.5f*n,float(by),arrive),top,bottom-n);
        }
        x=std::min(ax,bx);y=std::min(ay,by);w=abs(ax-bx)+n;h=abs(ay-by)+n;
        a.resize(n*n);b.resize(n*n);
        q.outfit=f.p.outfit;
        joker.paint(p,n,a.data());spider.paint(q,n,b.data());
        result.assign(w*h,0);
        blit(a,ax,ay,hero?int(alpha*255):255,false);blit(b,bx,by,hero?255:int(alpha*255),true);
        V palm=heroHand(d),cuff=clownHand(d);
        if(hang>.001f){
            int j=d==1?31:12;
            auto hand=spider.rig.project(spider.rig.bones[j].at(spider.rig.joint[j]),n);
            silk({bx+hand.x,by+hand.y,0},{bx+n*.51f,float(y),0},1,1,alpha*hang*(hero?arrive:1));
        }
        thread=pulse(4.23f,4.48f,5.11f,5.32f);
        if(thread>0)silk(palm,cuff,thread,pulse(4.45f,4.7f,5.06f,5.2f),1);
        spark(lerp(clownHand(-d),palm,.42f),(t-2.92f)/.21f);
        spark(palm+V{-.085f*d*n,-.025f*n,0},(t-3.45f)/.21f);
        spark(cuff,(t-4.48f)/.16f);
    }
};

}
