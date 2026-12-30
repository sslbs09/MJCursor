#pragma once
#include "terrace_stage.h"
// Composition is indexed by the two slots, never by the number of available models.
// Slot 0 faces right (Thanos when present), slot 1 faces left (Iron Man when present).
struct Pair{
    Pose poses[2];float dx[2]={},dy[2]={};
    float opacity=1,join=1,time=0;
    int show=Off;
    static float arc(float u){return 4*u*(1-u);}
    void reset(const Follow& f){
        time=f.age;show=f.scene;
        if(!f.paired())throw std::runtime_error("A pair needs a companion");
        int lead=f.p.actor,other=f.partner();
        constexpr int order[]={4,0,6,3,1,2,5};
        bool first=order[lead]<order[other];
        float t=time,limit=showLength[show];
        auto span=[&](float a,float b,float c,float d){return bell(t,a,b,c,d);};
        float live=show?span(0,.66f,limit-.69f,limit):0;
        join=live;
        opacity=span(.47f,.79f,limit-.83f,limit-.47f);
        for(int j=0;j<2;j++){
            bool primary=first==(j==0);
            int id=primary?lead:other;
            Pose &p=poses[j];p=f.p;p.actor=id;
            if(!primary)p.guest=p.bound=false;
            const float face=j?-1.f:1.f;
            if(!primary){
                p.act=None;p.age=0;p.phase+=1.8f;
                p.yaw+=.16f*face;
            }
            if(!id)p.groupScale=mix(1,.787f,join);
            if(!show)continue;
            p.act=None;p.age=0;
            p.stride=p.dash=p.vertical=p.brisk=p.wheel=0;
            p.phase=14*t+id;
            float angle=show==LaughPair?.47f:show==Tease?(id==0?.57f:.65f):show==Block?.67f:specialRig(id)?.92f:.47f;
            p.yaw=mix(p.yaw,angle*face,live);
            if(!primary){
                p.stride=1-live;dx[j]=-.105f*face*(1-live);
                dy[j]=id==2?-.171f*(1-live):0;
            }
            if(show==LaughPair){
                float delay=primary?.669f:1.079f;
                if(t>delay&&t<delay+LaughBeat::length){p.act=Laugh;p.age=t-delay;}
                p.yaw+=.17f*face*span(.41f,.741f,1.11f,1.51f);
            }else if(show==Pass){
                // Wind-up, exchange, answer and settle. Endpoints remain on the moving wrists.
                float send=span(.62f,1.11f,1.33f,1.86f);
                float answer=span(1.46f,1.99f,2.99f,3.44f);
                float catchBall=span(3.22f,3.79f,4.21f,4.58f);
                float arm=j?answer:std::max(send,catchBall);
                float impact=j?span(2.01f,2.15f,2.26f,2.63f):span(3.78f,3.93f,4.01f,4.37f);
                if(id==0){
                    if(j)p.reach=arm;else p.cheer=arm;
                    p.crouch=impact*.73f+(!j?.68f*span(.45f,.69f,.78f,1.05f):0);
                    p.focus=.8f*(span(1.18f,1.5f,1.76f,2.04f)+span(2.85f,3.25f,3.5f,3.83f));
                }else{
                    p.reach=.82f*arm;p.recoil=.86f*impact;
                    p.focus=.48f*live-.86f*span(1.21f,1.54f,1.66f,2.04f)-.83f*span(2.87f,3.19f,3.44f,3.79f);
                    if(id==2){p.flight=.72f*span(1.21f,1.97f,2.91f,3.54f);dy[j]-=.088f*p.flight;}
                }
                p.cheer=std::max(p.cheer,span(4.35f,4.62f,4.89f,5.26f));
            }else if(show==Block){
                float push=span(1.62f,1.97f,4.23f,4.49f),hit=span(4.42f,4.68f,4.87f,5.41f);
                if(id==1){
                    float parry=span(1.29f,1.52f,1.79f,2.03f)+span(2.20f,2.46f,2.74f,2.98f)+span(3.09f,3.41f,4.46f,4.81f);
                    p.reach=.54f*span(.78f,1.31f,4.46f,4.91f)+.46f*parry;
                    p.recoil=hit+push*(.069f+.069f*sinf(t*7));
                }else{
                    p.reach=span(.94f,1.52f,4.49f,4.94f);
                    p.flight=.88f*span(.39f,1.22f,4.64f,5.42f);
                    p.recoil=hit+push*(.15f-.131f*sinf(t*7));dy[j]-=.113f*p.flight;
                }
                dx[j]+=face*(.026f*push-.088f*hit);
                p.crouch=span(5.03f,5.36f,5.45f,5.81f);
            }else if(show==Tease&&id==0){
                if(t>=.80f&&t<=6.40f){p.act=Chatter;p.age=t-.80f;}
            }else if(show==Tease&&id==1){
                // Notice the little speaker, lean in, recoil on the second phrase, then shrug.
                p.listen=span(.39f,1.05f,5.89f,6.57f);
                p.focus=.56f*p.listen;
                p.crouch=.96f*span(1.11f,1.86f,3.09f,3.76f)+.45f*span(4.14f,4.57f,5.27f,5.82f);
                p.recoil=.75f*span(3.22f,3.54f,3.65f,4.18f);
                p.shrug=span(5.05f,5.65f,6.06f,6.59f);
                p.shake=span(5.19f,5.53f,6.12f,6.49f)*sinf(10.2f*(t-5.19f));
            }
        }
    }
    void effects(Ink screen,V *pt,float n){
        float t=time;
        auto span=[t](float a,float b,float c,float d){return bell(t,a,b,c,d);};
        if(show==Pass){
            float a=span(.74f,1.02f,4.09f,4.38f);if(a<=0)return;
            auto sample=[&](float s){
                bool back=s>2.05f;
                float u=back?sat((s-2.86f)/.96f):sat((s-1.22f)/.83f);
                return lerp(pt[back],pt[!back],u)+V{0,-n*arc(u)*(back?.379f:.277f),0};
            };

            for(int j=12;j>0;j--)screen.stroke(sample(t-j*.009f),sample(t-(j-1)*.009f),
                n*.0035f*(14-j),0xffff9726,.012f*(13-j)*a);
            V p=sample(t);
            float r=.063f*n;
            for(int y=std::max(0,int(p.y-r-1));y<std::min(screen.h,int(p.y+r+2));y++)
            for(int x=std::max(0,int(p.x-r-1));x<std::min(screen.w,int(p.x+r+2));x++){
                float xx=(x+.5f-p.x)/r,yy=(y+.5f-p.y)/r,rr=xx*xx+yy*yy;
                float mask=sat(.5f+(1-sqrtf(rr))*r);
                if(mask<=0)continue;
                float z=sqrtf(std::max(0.f,1-rr));
                float diffuse=sat(.61f*z-.6f*yy-.5f*xx);
                float seam=fabsf(.79f*xx+.55f*yy+.25f*z*sinf(6*t));
                float spec=powf(sat(.88f*z-.37f*yy-.3f*xx),42);
                V col=seam<.112f?V{1,.95f,.73f}:seam<.158f?V{.53f,.20f,.068f}:V{1,.455f,.116f};
                col=col*(.52f+.65f*diffuse)+V{.64f,.79f,.84f}*spec;
                auto channel=[](float val){return uint32_t(lroundf(sat(val)*255));};
                auto& dst=screen.px[y*screen.w+x];
                dst=Ink::over(0xff000000u|(channel(col.x)<<16)|(channel(col.y)<<8)|channel(col.z),dst,a*mask);
            }
            screen.star(pt[1],n*.66f,0xff87ebff,(t-2.05f)/.34f);
            screen.star(pt[0],n*.66f,0xffffad5b,(t-3.82f)/.34f);
        }else if(show==Block){
            for(auto hit : {1.58f,2.54f,3.49f}){
                float finish=hit<3.f?hit+.17f:4.48f;
                float power=span(hit-.221f,hit-.134f,finish,finish+.123f);
                if(power<=0)continue;
                float firing=ramp((t-hit+.22f)/.22f);
                V contact=pt[0];
                screen.beam(pt[1],lerp(pt[1],contact,firing),n,power,0xff35dbff,t);
                screen.glow(pt[1],n*.057f,0xff80eeff,.93f*power);
                float pulse=span(hit-.02f,hit+.042f,finish,finish+.127f);
                screen.glow(contact,n*(.054f+.009f*sinf(31*t)),0xffffebbd,pulse);
                screen.star(contact,n*.66f,0xffffc457,(t-hit)/.32f);
            }
            screen.star(pt[0],n*1.08f,0xffffba43,(t-4.42f)/.48f);
        }
    }
};

inline void Stage::group(const Follow &f,int size,int l,int top,int r,int bottom){
    int n=std::max(1,std::min({size,int((r-l)/2.30f),int((bottom-top)/1.56f)}));
    int width=std::min(r-l,int(2.30f*n)),height=std::min(bottom-top,int(1.56f*n));
    int x0=std::clamp(int(lroundf(f.x-width*.5f)),l,r-width);
    int y0=std::clamp(int(lroundf(f.y-.905f*n)),top,bottom-height);
    if(f.scene==Terrace){concert(f,n,width,height);x=x0;y=y0;return;}
    Pair set;set.reset(f);
    castClip=0;
    canvas.assign(width*height,0);
    Ink ink{canvas.data(),width,height};
    V points[2];
    for(int i=0;i<2;i++){
        Pose p=set.poses[i];
        drawActor(p,n,i);
        for(int k=0;k<n;k++)
            if(result[k]||result[n*n-k-1]||result[n*k]||result[(k+1)*n-1])castClip++;
        const float gap=f.scene==Block?.554f:f.scene==LaughPair?.396f:f.scene==Pass?.512f:f.scene==Tease?.322f:.481f;
        float xx=width*.5f+n*((i?gap:-gap)+set.dx[i])-.5f*n;
        float yy=n*(.422f+set.dy[i]+(p.actor==0?.002f:0))-rise();
        bool primary=f.p.guest?p.guest:p.actor==f.p.actor;
        if(primary){
            xx=mix(f.x-x0-n*.5f,xx,set.join);yy=mix(f.y-y0-n*.5f,yy,set.join);
        }
        int ix=std::clamp(int(lroundf(xx)),0,width-n),iy=std::clamp(int(lroundf(yy)),0,height-n);
        points[i]=V{float(ix),float(iy),0}+contact(p.actor,i,n);
        float alpha=(primary?1:set.opacity);
        ink.layer(result.data(),ix,iy,n,n,alpha);
        if(f.scene==Tease&&mask==3&&p.act==Chatter&&p.actor==0&&set.opacity>=.999f){
            int cw=Caption::span(n),ch=Caption::band(n);
            panel.assign(cw*ch,0);caption.draw(panel.data(),cw,n,false,Phrase(p.age));
            captionIndex=Phrase(p.age).active;
            captionX=std::clamp(ix+(n-cw)/2-int(.038f*n),2,std::max(2,width-cw-2));
            captionY=std::max(1,iy+int(.159f*n)-ch);
            ink.layer(panel.data(),captionX,captionY,cw,ch,alpha);
        }
    }
    set.effects(ink,points,n);
    result.swap(canvas);w=width;h=height;x=x0;y=y0;
}
