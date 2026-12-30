#pragma once
#include "math.hx"
#include "stride.h"
#include "joints.h"
#include "human_rest.h"
enum Actor{Raccoon,Titan,Iron,Spider,Joker,Doctor,Sage,Actors};
constexpr unsigned castMask=(1u<<Actors)-1;
inline bool specialRig(int a){return a==Spider||a==Joker;}
inline int skinIndex(int a){return a>=Doctor?a-2:a;}
enum Act {None,Wave,Groove,Bow,Spin,Groom,Nap,Hop,Dribble,Peek,Cheer,SixSeven,Chatter,Signature,Laugh,Count};
constexpr float duration[Count]={0,1.87f,3.24f,1.59f,1.35f,3.26f,5.25f,1.54f,3.45f,2.32f,1.66f,2.26f,5.60f,1.18f,LaughBeat::length};
#include "chatter.h"
struct Pose{
    float time=0,phase=0,stride=0,brisk=0,dash=0,yaw=-.2f,vertical=0,wheel=0,age=0;
    Act act=None;
    int actor=0,outfit=0;
    // Separate wardrobe choices for the dancer and the DJ. A duet borrows
    // these clothes without changing either saved preference.
    unsigned robes=0;
    float terraceTime=-1;
    bool scout()const{return actor==Raccoon&&(robes&4)&&terraceTime<0;}
    bool dressed()const{return !guest&&(actor==Titan||actor==Raccoon)&&(terraceTime>=0||(robes&(1u<<actor)));}
    bool tapped=false,guest=false,bound=false;
    float reach=0,recoil=0,focus=0,flight=0,crouch=0,cheer=0,listen=0,shrug=0,shake=0;
    float groupScale=1,duty=1,span=.071f;
};
inline M scale(float x,float y,float z){M m;m.x.x=x;m.y.y=y;m.z.z=z;return m;}
struct Rig{
    M bones[N];
    const V* custom=nullptr;
    const V* pivots(int actor)const{return custom?custom:anchors[skinIndex(actor)-1];}
    float centre=1.53f,half=1.76f;
    float air=0,ball=0,bounce=0;
    V project(V w,int n)const{return {n*(.5f+.5f*w.x/half),n*(.5f-.5f*(w.z-centre+.079f*w.y)/half),0};}
    V paw(int side,int n)const{int id=side<0?10:13;return project(bones[id].at(rest[0][id]),n);}
    // Solve both hinge chains in body space and keep contact with the ground throughout support.
    void chain(int a,V start,V goal,V pole,M hand,const V *b=rest[0]){
        V v=b[a+1]-b[a],w=b[a+2]-b[a+1];
        float l=length(v),m=length(w);
        V dir=unit(goal-start);
        float dist=std::clamp(length(goal-start),fabsf(l-m)+.008f,l+m-.0002f);
        float along=(l*l-m*m+dist*dist)/(2*dist);
        V mid=start+dir*along+unit(pole-dir*dot(dir,pole))*sqrtf(std::max(0.f,l*l-along*along));
        V end=start+dir*dist;
        bones[a]=bind(aim(v,mid-start),b[a],start);
        bones[a+1]=bind(aim(w,end-mid),b[a+1],mid);
        bones[a+2]=bind(hand,b[a+2],end);
    }
    float jet=0,power=0;
    // The 07 raccoon has an alternate open paw on each wrist.
    // Roll it into view on the pickup, then restore the regular hand for
    // talking, fighting, tool use and locomotion.
    void spreadHand(int side,V pivot,int hand,const SixSevenBeat& six){
        const float s=side?1.f:-1.f;
        M& open=bones[26+side];
        open=scale(0,0,0);
        if(six.amount<=.38f)return;
        const float k=ramp((six.amount-.38f)/.52f);
        M& normal=bones[hand];
        V tip=normal.at(pivot);
        // One attachment per wrist, even on the pickup and release frames.
        // Fold the spread hand along the moving forearm before fanning out.
        V elbow=rest[0][hand-1];
        V reach=unit(tip-bones[hand-1].at(elbow));
        M lift=Z(s*(.75f+.084f*s*six.echo))*Y(-s*.34f)*X(.21f-.33f*s*six.echo);
        V forward=lift.dir({0,-1,0});
        lift=aim(forward,lerp(reach,forward,k))*lift;
        M fold=scale(.89f+.11f*k,.628f+.372f*k,1.31f-.31f*k);
        open=bind(lift*fold,{},tip);
        normal=bind(scale(0,0,0),pivot,tip);
    }
    void suit(Pose p);
    void terrace(Pose p);
    void setup(Pose p){
        custom=nullptr;
        jet=power=0;
        if(p.terraceTime>=0){terrace(p);return;}
        if(p.actor){suit(p);return;}
        centre=1.53f;half=1.76f;
        air=bounce=ball=0;
        const V *b=rest[0];
        const float t=p.time,u=p.age,q=p.phase;
        auto band=[&](Act a,float attack,float release){
            return p.act==a?bell(u,0,attack,duration[a]-release,duration[a]):0.f;
        };
        float wave=std::max(p.reach,band(Wave,.29f,.41f)),dance=band(Groove,.32f,.35f),bow=band(Bow,.53f,.58f);
        float spin=band(Spin,.24f,.32f),wash=band(Groom,.54f,.47f),nap=band(Nap,.81f,.72f);
        float jump=band(Hop,.25f,.37f),show=band(Dribble,.36f,.42f),peek=band(Peek,.37f,.45f),yay=band(Cheer,.32f,.48f);
        SixSevenBeat six(p.act==SixSeven?u:-1.f);
        LaughBeat laugh(p.act==Laugh?u:-1.f);
        Phrase line(p.act==Chatter?u:-1.f);
        const float chat=line.amount,side=line.side,tap=line.left+line.right;
        yay=std::max(yay,p.cheer);
        float turns=p.act==Spin?ramp((u-.13f)/1.054f):0;
        float beat=sinf(u*9.3f-.56f),washBeat=sinf(11.8f*u),breathe=sinf(t*2.27f);
        float walk=p.stride,slow=1-walk,run=p.brisk*walk,dash=p.dash*walk,step=sinf(q),lift=cosf(q);
        float up=std::max(0.f,p.wheel),down=std::max(0.f,-p.wheel);
        down=std::max(down,p.crouch);
        float h=sat((u-.31f)/.65f),arc=jump*4*h*(1-h);
        float crouch=jump*(bell(u,.01f,.245f,.30f,.44f)+.82f*bell(u,.82f,1.01f,1.06f,1.43f));
        float turnhead=peek*(1-2*ramp((u-.82f)/.56f));
        float hop=dance*powf(fabsf(beat),3);
        air=.46f*arc+.087f*hop+.051f*dash*fabsf(step)+.062f*up;
        float toss=std::clamp((u-.52f)/.79f,0.f,3.f);
        float halfCycle=1-fabsf(fmodf(toss,1.f)*2-1);
        bounce=show*halfCycle*(.55f+.45f*halfCycle);
        ball=show;
        float bob=.016f*breathe*slow-(.089f+.041f*(1-p.duty))*walk*step*step-.012f*walk-.135f*(1-p.duty)*walk-.029f*dash-.042f*run;
        // Two offset swats. The paw winds up, slices across and settles as the other lifts.
        float flick=p.act==Signature?bell(u,0,.10f,.58f,.92f):0;
        float beatL=flick*bell(u,0,.10f,.235f,.425f),beatR=flick*bell(u,.219f,.329f,.46f,.67f);
        float swipe=beatL-beatR;
        float bobDown=.235f*down+.241f*nap+.188f*crouch+.096f*bow+.047f*show+.078f*wash+.048f*dance+.047f*peek;
        float sway=-.037f*walk*lift+.085f*dance*beat-.037f*wave-.093f*turnhead;
        float pitch=.053f*walk+.112f*dash+.07f*run+.44f*bow+.15f*wash+.16f*nap+.082f*show+.081f*crouch+.08f*down;
        bobDown+=flick*(.108f+.073f*cosf(27.f*u+.67f));
        pitch+=.191f*flick;
        sway+=.125f*swipe;
        bobDown+=.126f*laugh.stance+.032f*laugh.shake;
        pitch-=.369f*laugh.arch;
        sway+=.079f*laugh.rock;
        bobDown+=six.amount*(.041f+.063f*six.dip);
        sway+=.056f*six.amount*six.beat;
        bobDown+=.124f*chat-.028f*tap+.032f*line.breakTime;
        sway+=.112f*side+.018f*(line.left-line.right);
        M pelvis=Z(.091f*walk*step+.09f*dance*beat+.058f*side).about(b[1]);
        pelvis.o=pelvis.o+V{sway,-.152f*laugh.arch,bob-.021f-bobDown};
        bones[0]=M();bones[1]=pelvis;
        bones[2]=pelvis*(Z(-.21f*walk*step-.28f*dance*beat-.15f*show-.108f*peek)*Y(.037f*slow*sinf(t*1.8f)+.138f*dance*beat-.061f*wave-.114f*turnhead)*X(pitch)).about(b[2]);
        float tilt=.043f*sinf(1.34f*t)+.155f*wave+.14f*dance*beat-.118f*wash*washBeat+.205f*nap+.206f*turnhead+.068f*down;
        float nod=.029f*sinf(t*2.54f)-.238f*up+.23f*down-.24f*p.vertical-.128f*dash+.17f*bow+.244f*nap+.062f*wash+.128f*bounce-.14f*yay;
        float look=.09f*sinf(t*1.22f)*slow+.14f*walk*step-.132f*wave+.44f*turnhead+.28f*spin*sinf(tau*turns)-.092f*show;
        tilt+=.096f*laugh.rock;nod-=.229f*laugh.head;
        tilt+=.132f*six.amount*six.echo;
        nod+=.115f*six.amount*(six.dip-.5f);
        tilt+=.128f*side+.029f*(line.left-line.right);
        nod+=-.226f*chat+.078f*line.open+.12f*line.breakTime;
        look+=-.194f*chat-.079f*side-.06f*chat*sinf(6*u);
        tilt+=.219f*swipe;nod+=-.21f*flick+.123f*flick*sinf(26*u);
        look+=.22f*swipe;
        nod-=.27f*p.focus;look+=.24f*p.recoil;
        bones[3]=bones[2]*(Z(look)*X(nod)*Y(tilt)).about(b[3]);
        // Jaw hinges behind the muzzle. The second bone changes the cavity width for 扎 and 口.
        const float mouth=std::max(line.open*line.stress,1.37f*laugh.open);
        bones[24]=bones[3]*X(.317f*mouth).about(b[24]);
        bones[24].o=bones[24].o+bones[3].dir({0,-.025f*mouth,-.036f*mouth});
        M lips=scale(.01f+(.99f-.39f*line.round)*sqrtf(mouth),1,.014f+mouth*(.87f+.13f*line.round)).about(b[25]);
        lips.o.y+=.096f*(1-ramp(mouth*4.1f));
        bones[25]=bones[3]*lips;
        float blinkT=fmodf(t+1.50f,4.52f);
        float blink=std::max({nap,.93f*wash,.94f*bow,bell(blinkT,.08f,.149f,.192f,.285f),bell(blinkT,3.08f,3.139f,3.176f,3.26f)});
        blink=std::max(blink,std::min(1.f,laugh.open*1.45f));
        blink=std::max(blink,flick*bell(u,.135f,.172f,.191f,.251f));
        if(p.act==Chatter)blink=mix(blink,std::max({.145f*line.open,line.breakTime,bell(u,1.428f,1.488f,1.53f,1.622f),bell(u,4.988f,5.052f,5.11f,5.212f)}),chat);
        for(int j=0;j<2;j++){
            float s=j?1.f:-1.f;
            float twitch=bell(fmodf(t+.91f*j,3.23f),1.48f,1.56f,1.64f,1.85f);
            twitch+=flick*(.77f+.76f*sinf(28*u+j*1.8f));
            twitch+=.56f*(j?line.right:line.left);
            bones[4+j]=bones[3]*(Y(s*(.065f*sinf(3*t+s)+.21f*twitch+.32f*nap+.146f*down-.18f*up))*
                         X(-.09f*walk+.13f*twitch-.11f*dash-.06f*wave)).about(b[4+j]);
            bones[6+j]=bones[3]*scale(1,1,1-.931f*blink).about(b[6+j]);
            int knee=14+j*3,arm=8+j*3;
            Footfall gait(q,j,p.duty);
            float rise=gait.lift*walk;
            V foot=b[knee+2]+V{.057f*down*s+.044f*arc*s+.083f*nap*s,
                -.012f*walk+gait.travel*walk*(3.52f*p.span)-.133f*nap+.061f*spin*s,
                rise*(.122f+.109f*(1-p.duty)+.065f*p.brisk+.106f*p.dash)+.127f*arc+.081f*dance*std::max(0.f,s*beat)};
            foot=foot+V{.145f*s*laugh.stance,-.095f*s*laugh.stance,.066f*laugh.step};
            float kick=j?beatL:beatR;
            foot=foot+V{.074f*kick*s,-.126f*kick,.156f*kick};
            float accent=j?line.right:line.left;
            // Pivot on the toe pad instead of lifting a rigid leg. The knee swings out while the other foot bears the weight.
            float heel=.48f*accent;
            M shoe=Z(s*(.056f+.182f*laugh.stance+.17f*nap+.21f*chat+.098f*accent))*X(gait.roll*walk+.3f*arc+heel);
            V toe{0,-.334f,-.187f};
            foot=foot+V{.113f*s*chat,-.075f*chat,0}+(Z(s*.056f).dir(toe)-shoe.dir(toe))*chat;
            chain(knee,pelvis.at(b[knee]),foot,{s*(.16f+.664f*laugh.stance+.28f*chat+1.36f*accent),-1,0},shoe);
            V goal={s*(.442f+.031f*breathe+.052f*walk),-.296f-gait.travel*(.218f*walk+.101f*run),1.251f+.062f*breathe+.09f*run+.133f*dash};
            float roll=j?.06f:-2.27f;
            auto paw=[&](float v,V dst,float r){goal=lerp(goal,dst,v);roll=mix(roll,r,v);};
            paw(.51f*slow*(1-.5f*wave),{.264f*s,-.441f,1.362f+.015f*breathe},j?.19f:-1.88f);
            float counter=j?line.left:line.right;
            paw(chat,{s*(.341f+.124f*counter+.05f*line.breakTime),-.417f,1.384f+.111f*counter+.027f*line.open+.068f*line.breakTime},j?.32f:-2.04f);
            paw(spin,{s*.798f,-.16f,1.708f},s*.81f);
            paw(bow,{s*.135f,-.412f,1.197f},j?.09f:-1.75f);
            paw(dance,{s*.592f,-.361f,1.645f+.287f*beat*s},j?1.97f:beat*.45f);
            paw(up,{s*.716f,-.318f,1.964f},j?2.73f:.15f);
            paw(down,{s*.353f,-.414f,1.12f},j?.31f:-1.74f);
            paw(wash,{s*(.304f+.1f*s*washBeat),-.542f,1.894f+.099f*s*washBeat},j?2.64f:.05f);
            paw(nap,{s*.12f,-.491f,1.468f+.019f*breathe},j?.31f:-1.84f);
            paw(jump,{s*(.567f+.153f*arc),-.251f,1.46f+.475f*arc-.212f*crouch},j?2.02f:.31f);
            paw(peek,{s*.48f,-.46f,1.86f+.129f*s*turnhead},j?2.4f:.16f);
            paw(yay,{s*.667f,-.296f,1.98f+.096f*beat},j?2.89f:-.18f*beat);
            if(!j){
                // Call to the listener on the first phrase and point again after the pause.
                float address=chat*(bell(u,.02f,.39f,1.14f,1.57f)+bell(u,3.07f,3.49f,4.47f,4.97f));
                paw(address,{-.572f-.069f*line.open,-.428f,1.628f+.062f*line.open},-.64f);
                paw(wave,{-.773f+.083f*sinf(14.f*u),-.226f,1.935f+.049f*cosf(14.f*u)},.11f+.49f*sinf(14*u));
                paw(show,{-.73f,-.39f,1.64f-.154f*show*sinf(toss*tau)},-1.42f);
            }else paw(show,{.515f,-.214f,1.337f},.14f);
            paw(six.amount,{s*(.493f+.046f*s*six.echo),-.438f,1.481f+s*.234f*six.beat},j?0.f:-pi);
            paw(laugh.hold,{s*.275f,-.361f,1.312f+s*.012f},j?.3f:-1.92f);
            float swat=j?beatR:beatL;
            float slash=ramp((u-(j?.334f:.104f))/.137f);
            paw(swat,{s*(.771f-.66f*slash),-.529f-.134f*sinf(pi*slash),1.945f-.64f*slash},j?2.28f-.9f*slash:.38f-.96f*slash);
            float face=std::max({swat,dance,up,jump,peek,yay,wave,six.amount});
            float turn=(1-face)*(1-show)*(j?-.39f:1.26f);
            M palm=Z(turn)*X(1.05f*show*(j?0:1)-six.amount*(1.39f-.21f*s*six.echo))*Y(roll);
            chain(arm,bones[2].at(b[arm]),bones[2].at(goal),{s*.92f,.71f,-.43f},palm);
            spreadHand(j,b[arm+2],arm+2,six);
            if(laugh.hold>.30f){
                // Turn the open paw pads into the fur, with fingers following the belly.
                const float k=ramp((laugh.hold-.30f)/.57f);
                V wrist=bones[arm+2].at(b[arm+2]);
                M hug=bones[2]*Z(s*.225f)*Y(-s*1.315f)*X(-1.149f);
                V reach=unit(wrist-bones[arm+1].at(b[arm+1]));
                V fingers=hug.dir({0,-1,0});
                hug=aim(fingers,lerp(reach,fingers,k))*hug;
                bones[26+j]=bind(hug*scale(.93f,.91f,.97f),{},wrist);
                bones[arm+2]=bind(scale(0,0,0),b[arm+2],wrist);
            }
        }
        M tail=bones[1];
        for(int i=0;i<4;i++){
            float delay=t*2.2f-i*.46f,frac=i*.3333f;
            float wag=.075f*sinf(delay)+.044f*walk*sinf(q-.54f*i)+.088f*dance*sinf(u*9.3f-.4f*i);
            wag+=.075f*six.amount*sinf(10.2f*u-.6f*i);
            wag+=.13f*laugh.hold*sinf(7*u-i*.46f);
            wag+=.136f*flick*sinf(15.6f*u-.55f*i);
            wag+=.054f*chat*sinf(6.33f*u-.52f*i);
            M local=Z(wag+(i==0?.37f*walk+.275f*dash+.13f*bow:0))*Y(-.057f*cosf(delay)-.021f*run-.046f*up+.079f*nap*(1-frac));
            tail=tail*local.about(b[20+i]);bones[20+i]=tail;
        }
        M world=Z(p.yaw+turns*tau-.349f*laugh.stance*(1-ramp(fabsf(p.yaw)/.45f)));
        world.o.z=std::min(air,.079f);
        for(M &m:bones)m=world*m;
        half/=p.groupScale;
        centre=1.53f+(half-1.76f)*.87f;
    }
};


#include "human.h"
#include "terrace_motion.h"
