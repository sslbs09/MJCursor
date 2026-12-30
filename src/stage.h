#pragma once
#include "render.h"
#include "follow.h"
#include "caption.h"
#include "effects.h"
#include "battle.h"
#include "response.h"

struct Stage{
    Renderer pet;
    clown::Battle duo;
    spider::WebLayer line;
    int lastActor=0;
    Caption caption;
    std::vector<Pixel> panel,canvas;
    int x=0,y=0,w=0,h=0;
    std::vector<Pixel> result;
    bool warp()const{return pet.warp||duo.warp();}
    void load(){pet.load();}
    // The ball uses the actual skinned wrist, including the projection and the arm's damping.
    void dribble(float t){
        Rig &g=pet.rig;
        if(g.ball<=0)return;
        float r=w*.058f*g.ball;
        if(r<.4f)return;
        V a=g.paw(-1,w);
        float cx=a.x-r*(.45f+.31f*g.bounce);
        float cy=mix(a.y+r*1.52f,w*(.5f+.5f*g.centre/g.half)-r,g.bounce);
        float sq=1-.17f*ramp((g.bounce-.91f)*11.1f),rx=r/sq,ry=r*sq;
        for(int j=std::max(0,int(cy-ry-1));j<std::min(h,int(cy+ry+2));++j)
        for(int i=std::max(0,int(cx-rx-1));i<std::min(w,int(cx+rx+2));++i){
            float u=(i+.5f-cx)/rx,v=(j+.5f-cy)/ry,z2=u*u+v*v;
            float alpha=sat(.5f+(1-sqrtf(z2))*r)*g.ball;
            if(alpha<=0)continue;
            float z=sqrtf(std::max(0.f,1-z2));
            float lit=.58f+.53f*sat(.78f*z-.45f*u-.5f*v);
            float spec=.35f*powf(sat(.9f*z-.24f*u-.36f*v),32);
            float stripe=fabsf(u*.67f+v*.68f+.32f*z*sinf(5*t));
            V c=stripe<.113f?V{1,.97f,.74f}:stripe<.16f?V{.51f,.18f,.075f}:V{1,.398f,.146f};
            c=c*lit+V{spec,spec,spec};
            Pixel &dst=result[j*w+i];
            auto ch=[&](float val,int b){
                return uint32_t(lroundf(255*sat(val)*alpha+((dst>>b)&255)*(1-alpha)))<<b;
            };
            dst=ch(c.x,16)|ch(c.y,8)|ch(c.z,0)|ch(1,24);
        }
    }
    int castClip=0;
    unsigned mask=0,draws=0;
    void concert(const Follow&,int,int,int);
    void group(const Follow&,int,int,int,int,int);
    void claim(int id,bool guest=false){
        unsigned bit=1u<<(guest?int(Actors):std::clamp(id,0,int(Actors)));
        if(draws>=2||!member(id)||(mask&bit))
            throw std::runtime_error("Invalid desktop cast");
        ++draws;mask|=bit;lastActor=id;
    }
    V contact(int id,int slot,int n){
        if(id==Spider){
            auto &g=duo.spider.rig;
            int j=slot?31:12;
            auto q=g.project(g.bones[j].at(g.joint[j]),n);
            return {q.x,q.y,0};
        }
        if(id==Joker){
            auto &g=duo.joker.rig;
            float side=slot?-1.f:1.f;
            auto v=g.bones[slot?14:13].at({side*.59f,-.172f,1.105f});
            return {n*(.5f+.5f*v.x/g.half),n*(.5f-.5f*(v.z-g.centre+.079f*v.y)/g.half),0};
        }
        return id==Raccoon&&slot==0?pet.rig.paw(1,n):sourcePoint(pet.rig,id,n);
    }
    void chuckle(const Pose& p,int n,int slot){
        if(p.act!=Laugh)return;
        LaughBeat laugh(p.age);
        if(laugh.open<.02f)return;
        Ink ink{result.data(),n,n};
        for(int i=0;i<3;i++){
            float theta=-1.12f+.46f*i+.08f*laugh.shake;
            V d{cosf(theta),sinf(theta),0};
            float side=slot==0?1.f:-1.f;d.x*=side;
            V c{(.5f+side*(p.actor==Raccoon?.197f:.119f))*n,
                n*(.222f+.045f*laugh.arch+.018f*laugh.shake),0};
            V a=c+d*(.035f*n),b=c+d*((.057f+.068f*laugh.open)*n);
            ink.stroke(a,b,std::max(1.36f,n*.012f),0xff372622,.80f*laugh.open);
            ink.stroke(a,b,std::max(.78f,n*.007f),0xffffdf82,laugh.open);
        }
    }
    void drawActor(Pose p,int n,int slot=-1,const spider::Pose* gait=nullptr){
        claim(p.actor,p.guest);
        result.resize(n*n);w=h=n;
        if(p.actor==Spider){
            spider::Pose q;
            q.yaw=-p.yaw;q.age=p.age;q.act=p.act==SixSeven?spider::SixSeven:p.act==Laugh?spider::Laugh:spider::Act(p.act);q.time=p.time;
            q.vertical=p.vertical;q.wheel=p.wheel;q.duty=p.duty;q.span=p.span;q.phase=p.phase;q.stride=p.stride;q.brisk=p.brisk;
            if(slot>=0){
                q.side=slot?-1:1;q.shot=p.reach;q.parry=p.recoil*.75f;
                q.guard=.44f*p.reach;q.vertical=-.56f*p.focus;q.wheel=p.cheer*.75f;
            }
            if(gait)q=*gait;
            q.outfit=p.outfit;duo.spider.paint(q,n,result.data());chuckle(p,n,slot);return;
        }
        if(p.actor==Joker){
            clown::Pose q;
            q.yaw=p.yaw;q.age=p.age;q.act=p.act==SixSeven?clown::SixSeven:p.act==Laugh?clown::Laugh:clown::Act(p.act);q.time=p.time;
            q.vertical=p.vertical;q.wheel=p.wheel;q.duty=p.duty;q.span=p.span;q.phase=p.phase;q.stride=p.stride;q.brisk=p.brisk;q.dash=p.dash;
            if(slot>=0){
                q.side=slot?1:-1;q.jab=p.reach;q.hit=.68f*p.recoil;
                q.guard=.55f*p.reach;q.look=-p.focus;q.wheel=p.cheer;
            }
            duo.joker.paint(q,n,result.data());chuckle(p,n,slot);return;
        }
        pet.paint(p,n,result.data());
        if(p.guest&&!p.bound)return;
        chuckle(p,n,slot);
        dribble(p.age);
        paintTools({result.data(),n,n},pet.rig,p,n);
    }
    int captionIndex=-1,captionX=-1,captionY=-1;
    float rise()const{return specialRig(lastActor)?0.f:std::max(0.f,pet.rig.air-(pet.rig.jet>.001f?.239f:.079f))*h/(2*pet.rig.half);}
    void paint(const Follow &f,int n,int l,int top,int r,int bottom){
        mask=0;draws=0;castClip=0;captionIndex=captionX=captionY=-1;
        if(f.paired()&&r-l>=64&&bottom-top>=64){
            if(f.scene==Fight){
                claim(Joker);claim(Spider);
                duo.paint(f,n,l,top,r,bottom);
                x=duo.x;y=duo.y;w=duo.w;h=duo.h;castClip=duo.clipped;
                result.swap(duo.result);
            }else group(f,n,l,top,r,bottom);
            return;
        }
        Pose single=f.p;if(single.act==Chatter)single.act=None;
        if(single.actor==Spider&&f.web.valid){
            drawActor(single,n,-1,&f.web.p);
            spider::Follow shot=f.web;
            if(shot.brace>0){
                float low=shot.brace;
                shot.x+=shot.sx*.12f*n*low;
                shot.y+=.211f*n*low;
                // Avoid a long streak when a click arrives far ahead of the follower.
                float dx=shot.p.anchorX-shot.x,dy=shot.p.anchorY-shot.y;
                float distance=hypotf(dx,dy);
                if(shot.p.pounce&&distance>1.24f*n){
                    shot.p.anchorX=shot.x+dx*(1.24f*n/distance);
                    shot.p.anchorY=shot.y+dy*(1.24f*n/distance);
                }
            }
            line.bounds(duo.spider.rig,shot,n,l,top,r,bottom);
            x=line.x;y=line.y;w=line.w;h=line.h;
            if(line.visible){
                canvas.resize(w*h);line.draw(canvas.data(),n,f.web,result.data());result.swap(canvas);
            }
            return;
        }
        drawActor(single,n);
        x=std::clamp(int(lroundf(f.x-.5f*n)),l,r-n);
        y=std::clamp(int(lroundf(f.y-.5f*n-rise())),top,bottom-n);
        if(single.act==Signature){
            int ox=x,oy=y,pad=int(.34f*n+3);
            x=std::max(l,ox-pad);y=std::max(top,oy-pad);
            w=std::min(r,ox+n+pad)-x;h=std::min(bottom,oy+n+pad)-y;
            canvas.assign(w*h,0);
            Ink ink{canvas.data(),w,h};
            ink.layer(result.data(),ox-x,oy-y,n,n,1);
            clickInk(ink,pet.rig,f,{float(ox-x),float(oy-y),0},float(n),{f.tapX-x,f.tapY-y,0});
            result.swap(canvas);
        }
    }
};


#include "ensemble.h"
