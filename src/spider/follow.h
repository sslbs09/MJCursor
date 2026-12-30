#pragma once
#include "motion.h"
struct Follow{
    float x=0,y=0,mx0=0,my0=0,dx=0,dy=0,quiet=0,cool=0;
    // Speed in logical pixels per second, independent of sprite size.
    float speed=0,fastTime=0,crawlHold=0,lowTime=0,webWindow=0;
    float wheelHold=0,wheelDir=0,brace=0;
    bool brisk=false;
    float ax=0,ay=0,bx=0,by=0,hx=0,hy=0,duration=0,elapsed=-1;
    int sx=1,sy=1,screenX=0,screenY=0,lastN=0;
    bool valid=false,swingOn=true;
    int launches=0,lands=0;
    Pose p;
    void play(Act a){p.age=0;p.act=a;p.pounce=false;}
    void scroll(int delta){
        if(!delta||elapsed>=0||p.act!=None)return;
        wheelDir=delta>0?1.f:-1.f;
        wheelHold=.22f;
        quiet=0;
    }
    void clearLine(){
        p.reach=p.air=p.cast=p.swing=p.land=0;
    }
    void update(float dt,float mx,float my,int n,int left,int top,int right,int bottom,bool click,float scale=1.f){
        dt=std::clamp(dt,.0002f,.067f);
        auto xbound=[&](float v){return std::clamp(v,left+.5f*n,right-.5f*n);};
        auto ybound=[&](float v){return std::clamp(v,top+.5f*n,bottom-.5f*n);};
        auto flip=[&](int& s,float mouse,int lo,int hi,float offset){
            float room=s>0?hi-mouse:mouse-lo;
            if(room<n*(offset+.12f)&&hi-lo-room>n*(offset+.53f))s=-s;
        };
        flip(sx,mx,left,right,.46f);flip(sy,my,top,bottom,.28f);
        float tx=xbound(mx+n*sx*.46f),ty=ybound(my+n*sy*.28f);
        if(!valid||screenX!=left||screenY!=top||lastN!=n){
            x=tx;y=ty;dx=dy=0;mx0=mx;my0=my;
            speed=fastTime=crawlHold=lowTime=webWindow=wheelHold=cool=quiet=brace=0;
            p.stride=p.brisk=p.vertical=p.wheel=0;p.upright=1;brisk=false;
            p.yaw=.36f*sx;screenX=left;screenY=top;lastN=n;
            valid=true;elapsed=-1;clearLine();
        }
        p.time+=dt;p.age+=dt;cool-=dt;
        const float dur[]={0,1.93f,.73f,1.04f,.87f,2.26f,LaughBeat::length};
        if(p.age>dur[p.act]){p.act=None;p.pounce=false;}
        if(click&&elapsed<0&&(p.act!=Shoot||p.age>.46f))play(Shoot);
        float movement=hypotf(mx-mx0,my-my0);
        float gain=1-expf(-dt*16.f);
        float limit=1950.f*scale;
        dx=mix(dx,std::clamp((mx-mx0)/dt,-limit,limit),gain);
        dy=mix(dy,std::clamp((my-my0)/dt,-limit,limit),gain);
        mx0=mx;my0=my;
        float gap=hypotf(tx-x,ty-y)/scale;
        float oldx=x,oldy=y;
        speed=mix(speed,std::min(6800.f,movement/(dt*scale)),gain);
        brisk=speed>(brisk?260.f:340.f);
        p.brisk=mix(p.brisk,brisk?1.f:0.f,1-expf(-dt*13.f));
        // Ignore brief spikes. One very long step can occur on waking from idle.
        if(elapsed>=0||p.act!=None){
            fastTime=crawlHold=webWindow=lowTime=wheelHold=0;
        }else{
            fastTime=speed>1050.f?std::min(.1f,fastTime+dt):0.f;
            if(fastTime>=.042f||movement/scale>185.f||(crawlHold>0&&speed>760.f))
                crawlHold=.32f;
            else crawlHold=std::max(0.f,crawlHold-dt);
            if(speed>1900.f||movement/scale>185.f)webWindow=.31f;
            else webWindow=std::max(0.f,webWindow-dt);
        }
        // Count time already spent in a fully planted crawl. A large gap
        // alone (e.g. flipping at a screen edge) must never launch a swing.
        if(crawlHold>0&&p.upright<.08f&&p.stride>.4f)lowTime+=dt;
        else lowTime=0;
        if(elapsed<0&&swingOn&&cool<=0&&lowTime>=.067f&&webWindow>0&&gap>90.f){
            ax=x;ay=y;bx=tx;by=ty;
            p.lead=fabsf(tx-x)>.14f*n?(tx>x?1:-1):(sx>0?-1:1);
            elapsed=0;duration=0;play(None);++launches;
        }
        clearLine();
        if(elapsed>=0){
            elapsed+=dt;
            const float launch=.15f;
            if(duration==0){
                bx=xbound(tx+.11f*dx);by=ybound(ty+.11f*dy);
                if(elapsed>.044f){
                    float span=hypotf(bx-ax,by-ay);
                    float sideways=1-ramp(fabsf(bx-ax)/(.66f*n));
                    hx=std::clamp(.5f*(ax+bx)+sideways*n*.77f*p.lead,float(left+9),float(right-9));
                    hy=std::max(float(top+10),std::min(ay,by)-std::max(n*1.05f,span*.55f));
                    duration=std::clamp(.285f+.085f*sqrtf(span/n),.33f,.58f);
                }
            }
            float v=duration>0?sat((elapsed-launch)/duration):0;
            float phase=ramp(v);
            p.reach=ramp(elapsed/.134f)*(1-ramp((v-.68f)/.274f));
            p.cast=duration>0?ramp((elapsed-.049f)/.086f)*(1-ramp((v-.69f)/.145f)):0;
            p.air=ramp((elapsed-.112f)/.158f)*(1-ramp((v-.58f)/.42f));
            p.land=bell(elapsed,.002f,.063f,.091f,.167f)*.53f;
            p.anchorX=hx;p.anchorY=hy;
            if(duration>0){
                // Commit the overhead attachment once. Adjust only the landing
                // point, tapering steering before release to prevent a snap.
                float g=1-expf(-dt*18.5f*(1-ramp((v-.44f)/.45f)));
                bx=mix(bx,xbound(tx+dx*.037f*(1-v)),g);
                by=mix(by,ybound(ty+dy*.037f*(1-v)),g);
                float a0=atan2f(ax-hx,ay-hy),a1=atan2f(bx-hx,by-hy);
                float a=mix(a0,a1,phase);
                float radius=mix(hypotf(ax-hx,ay-hy),hypotf(bx-hx,by-hy),phase);
                // A short pull-up makes a hop visible for nearly vertical trips.
                radius-=.136f*n*sinf(pi*phase);
                x=xbound(hx+sinf(a)*radius);y=ybound(hy+cosf(a)*radius);
                p.swing=a;
                float post=elapsed-launch-duration;
                if(post>=-.062f)p.land=bell(post,-.062f,.025f,.049f,.158f);
                if(post>=.134f){elapsed=-1;++lands;cool=.85f;clearLine();}
                else if(post>0){
                    x=bx=mix(bx,tx,1-expf(-dt*5));y=by=mix(by,ty,1-expf(-dt*5));
                }
            }
        }else{
            float rate=swingOn&&cool<=0&&webWindow>0?6.4f:11.8f;
            float g=1-expf(-dt*rate);
            x=mix(x,tx,g);y=mix(y,ty,g);
        }
        float dist=hypotf(x-oldx,y-oldy),travel=dist/(dt*scale);
        float up=elapsed<0&&crawlHold<=0?1.f:0.f;
        p.upright+=std::clamp(up-p.upright,-dt*7.6f,dt*4.6f);
        if(p.pounce){
            p.side=sx;
            // Drop, brace, fire, let the silk go, then rise again.
            p.upright=std::min(p.upright,1-bell(p.age,0,.135f,.446f,.688f));
            p.cast=bell(p.age,.118f,.213f,.395f,.514f);
        }
        // Unwind the screen-space foot offset even when a second tap changes poses.
        brace=p.pounce?1-p.upright:std::max(0.f,brace-dt*5.5f);
        float walk=elapsed<0?ramp(travel/18.f):0;
        p.stride=mix(p.stride,walk,1-expf(-dt*18));
        if(elapsed<0){
            if(p.upright>.5f)advanceStep(p.phase,p.span,p.duty,dist/n,dt,.091f,p.brisk,0);
            else p.phase=fmodf(p.phase+dt*18.4f*ramp(travel/31.f),tau);
        }
        // Positive pitch is up. Use both axes for gait and feed the
        // vertical component to the head, limbs and wall-crawl orientation.
        float vert=(elapsed<0&&p.act==None)?(oldy-y)/std::max(.001f,dist)*walk:0;
        p.vertical=mix(p.vertical,vert,gain);
        wheelHold=std::max(0.f,wheelHold-dt);
        p.wheel=mix(p.wheel,wheelHold>0?wheelDir:0,1-expf(-dt*(wheelHold>0?17.f:9.f)));
        quiet=(movement>.1f||elapsed>=0||travel>1.f||fabsf(p.wheel)>.03f)?0:quiet+dt;
        float aim=.36f*sx;
        if(elapsed>=0)aim=-.74f*p.lead;
        else if(travel>4.f){
            float horizontal=(oldx-x)/std::max(.001f,dist);
            float facing=fabsf(horizontal)>.42f?(horizontal>0?1.f:-1.f):(p.yaw<0?-1.f:1.f);
            aim=facing*mix(1.17f,mix(.38f,1.235f,ramp(fabsf(horizontal))),p.upright);
        }else if(quiet<.16f)aim=p.yaw;
        if(p.act==SixSeven||p.act==Laugh)aim=0;
        if(p.act==Wave||p.act==Shoot)aim=p.act==Shoot?.49f:-.37f;
        if(p.pounce)aim=1.02f*sx;
        p.yaw=mix(p.yaw,aim,1-expf(-dt*(elapsed>=0?14.f:9.5f)));
        p.tilt=mix(p.tilt,float(sy),gain);
    }
};
