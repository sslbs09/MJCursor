#pragma once
#include "cast_rules.h"
struct Follow {
    float x=0,y=0,px=0,py=0,speed=0,quiet=0,hold=0,dir=0,turnSign=1;
    int sx=1,sy=1,lastN=0,screenX=0,screenY=0;
    float tapX=0,tapY=0;
    bool pendingTap=false;
    unsigned choice=0;
    bool autoPlay=true,interactions=true;
    // Exactly one lead. The second slot exists only during a compatible skit.
    int visitor=-1,scene=Off,pinned=-1;
    float age=0,rotation=0,visit=0,fade=0;
    bool valid=false,brisk=false,dash=false;
    Pose p;
    spider::Follow web;
    std::mt19937 rng{0};
    Deck cast,guests[Actors];
    std::array<int,Actors> previous=[](){std::array<int,Actors> a; a.fill(-1);return a;}();
    std::array<int,3> wardrobe{0,1,2};
    int available=0,lastLook=-1;
    void dress(){
        if(!available){
            std::shuffle(wardrobe.begin(),wardrobe.end(),rng);
            if(wardrobe[2]==lastLook)std::swap(wardrobe[2],wardrobe[rng()%2]);
            available=3;
        }
        p.outfit=lastLook=wardrobe[--available];
    }
    unsigned encounters[Actors][Actors]={};
    int partner()const{return scene?visitor:-1;}
    bool allows(int other,int skit)const{
        if(!p.guest)return compatible(p.actor,other,skit);
        return p.bound&&member(other)&&(skit==Pass||skit==LaughPair||
               (skit==Block&&compatible(p.actor,other,Block)));
    }
    bool paired()const{return allows(visitor,scene);}
    void useModel(int driver,bool bound){
        pin(driver);p.guest=true;p.bound=bound;visit=interval(38,55);
    }
    Deck customGuests;
    int lastCustom=-1;
    float interval(int a,int b){return float(std::uniform_int_distribution<int>(a,b)(rng));}
    void play(Act a){
        p.tapped=pendingTap=false;
        p.age=0;p.act=hasAction(p.actor,a)?a:None;
        if(p.actor==Spider)web.play(p.act==SixSeven?spider::SixSeven:p.act==Laugh?spider::Laugh:spider::Act(p.act));
        hold=0;scene=Off;visitor=-1;quiet=0;
    }
    void select(int actor){
        if(!member(actor))return;
        bool swing=web.swingOn;
        web=spider::Follow{};web.swingOn=swing;
        unsigned robes=p.robes;p=Pose{};p.robes=robes;p.actor=actor;if(actor==Spider)dress();play(None);
        choice=0;valid=false;fade=0;
        rotation=interval(72,96);
    }
    void next(){
        int actor=cast.take(rng,-1,p.actor);
        if(actor==p.actor)actor=cast.take(rng,-1,p.actor);
        pinned=-1;select(actor);fade=-.18f;
    }
    void start(unsigned seed,int fixed=-1){
        rng.seed(seed);cast.left=0;
        pinned=member(fixed)?fixed:-1;
        select(pinned<0?cast.take(rng,-1,-1):pinned);
        visit=interval(38,55);
    }
    void pin(int id){if(member(id)){pinned=id;select(id);cast.left=0;}}
    bool show(int id,int other){
        if(!allows(other,id))return false;
        if(other==Spider)dress();
        play(None);scene=id;visitor=other;age=0;p.wheel=0;fade=0;
        visit=interval(48,70);
        web.elapsed=-1;web.clearLine();web.p.upright=1;web.wheelHold=web.p.wheel=0;
        return true;
    }
    void invite(){
        if(p.bound){
            lastCustom=customGuests.take(rng,-1,lastCustom);
            int skit=allows(lastCustom,Block)&&rng()%2?Block:(rng()%3?Pass:LaughPair);
            show(skit,lastCustom);return;
        }
        int id=p.actor;
        int other=guests[id].take(rng,id,previous[id]);previous[id]=other;
        int skit=std::uniform_int_distribution<int>(0,3)(rng)==0?LaughPair:Pass;
        auto round=encounters[id][other]++;
        if(compatible(id,other,Terrace)&&round%3==1)skit=Terrace;
        else if(round%2==0){
            for(int k=Block;k<LaughPair;k++)if(compatible(id,other,k))skit=k;
        }
        show(skit,other);
    }
    void react(float mx,float my,float scale){
        // A second nearby press upgrades the gesture. Do not rewind 67 on rapid clicks.
        if(p.tapped&&p.act==SixSeven)return;
        bool twice=p.tapped&&p.age<=.36f&&hypotf(mx-tapX,my-tapY)<=10.f*scale;
        tapX=mx;tapY=my;
        if(p.guest&&!p.bound){play(twice?Spin:Hop);p.tapped=true;return;}
        if(p.actor==Spider&&web.elapsed>=0){pendingTap=true;return;}
        play((twice||p.actor==Joker)?SixSeven:p.actor==Spider?Groove:Signature);
        p.tapped=true;
        if(p.actor==Spider&&p.act==Groove){
            web.p.pounce=true;
            web.p.anchorX=mx;web.p.anchorY=my;
        }
    }
    void scroll(int d){
        if(d){play(None);dir=d>0?1.f:-1.f;hold=.23f;quiet=0;if(p.actor==Spider)web.scroll(d);}
    }
    float opacity()const{return fade>0?1-.94f*ramp(1-fade/.18f):1-.94f*ramp(-fade/.18f);}
    void schedule(float dt){
        if(p.guest&&!p.bound){
            if(autoPlay&&p.act==None&&quiet>(choice?12.f:6.5f)){
                constexpr Act actions[]={Hop,Spin,Bow,Groove};
                play(actions[choice++%4]);
            }
            return;
        }
        if(interactions)visit-=dt;
        if(pinned<0)rotation-=dt;
        if(fade<0){fade=std::min(0.f,fade+dt);return;}
        if(fade>0){
            fade-=dt;
            if(fade<=0)next();
            return;
        }
        if(scene||p.act!=None||web.elapsed>=0)return;
        if(pinned<0&&rotation<=0&&(quiet>.48f||rotation<-12)){
            fade=.18f;return;
        }
        if(interactions&&visit<=0&&quiet>3.4f){
            invite();return;
        }
        if(autoPlay&&quiet>(choice?12.f:6.5f)){
            constexpr Act routine[]={Groom,SixSeven,Dribble,Peek,Groove,Nap,Hop,Bow,Wave,Spin,Cheer,Laugh};
            constexpr Act spiderActs[]={Wave,SixSeven,Groove,Bow,Spin,Laugh};
            constexpr Act jokerActs[]={Wave,SixSeven,Bow,Spin,Laugh};
            Act a=p.actor==Spider?spiderActs[choice%6]:p.actor==Joker?jokerActs[choice%5]:routine[choice%12];
            ++choice;play(a);
        }
    }
    void update(float dt,float mx,float my,int n,int l,int t,int r,int b,bool click,float scale=1.f){
        dt=std::clamp(dt,.0002f,.067f);
        auto offset=[n](int &s,float v,int lo,int hi,float u){
            float room=s>0?hi-v:v-lo;
            if(room<n*(u+.12f)&&hi-lo-room>n*(u+.53f))s=-s;
            return std::clamp(v+n*s*u,lo+n*.5f,hi-n*.5f);
        };
        float tx=offset(sx,mx,l,r,.46f),ty=offset(sy,my,t,b,.28f);
        if(!valid||lastN!=n||screenX!=l||screenY!=t){
            x=tx;y=ty;px=mx;py=my;web.valid=false;
            lastN=n;screenX=l;screenY=t;valid=true;
            p.yaw=-.21f*sx;turnSign=-float(sx);
            p.stride=p.brisk=p.vertical=p.dash=p.wheel=0;
            speed=quiet=hold=0;brisk=dash=false;
        }
        p.time+=dt;p.age+=dt;

        if(p.age>actionTime(p.actor,p.act)){p.act=None;p.tapped=false;}
        if(scene){
            age+=dt;
            if(age>=showLength[scene]||mx!=px||my!=py)play(None);
        }
        if(p.act!=None&&(p.tapped?hypotf(mx-tapX,my-tapY)>14*scale:hypotf(mx-px,my-py)>2*scale))play(None);
        if(pendingTap&&hypotf(mx-tapX,my-tapY)>14*scale)pendingTap=false;
        if(click||(pendingTap&&web.elapsed<0))react(mx,my,scale);
        float delta=hypotf(mx-px,my-py);
        px=mx;py=my;
        if(p.actor==Spider){
            web.update(dt,mx,my,n,l,t,r,b,false,scale);
            x=web.x;y=web.y;sx=web.sx;sy=web.sy;speed=web.speed;
            p.duty=web.p.duty;p.span=web.p.span;p.phase=web.p.phase;p.yaw=-web.p.yaw;p.vertical=web.p.vertical;
            p.wheel=web.p.wheel;p.stride=web.p.stride;p.brisk=web.p.brisk;
            quiet=(web.quiet>0&&p.act==None&&!scene)?quiet+dt:0;
            schedule(dt);return;
        }
        float gain=1-expf(-dt*15);
        speed=mix(speed,std::min(delta/(dt*scale),5800.f),gain);
        brisk=speed>(brisk?260:340);
        dash=speed>(dash?745:1050);
        p.brisk=mix(p.brisk,brisk?1.f:0.f,gain);
        p.dash=mix(p.dash,dash?1.f:0.f,1-expf(-dt*10));
        float oldX=x,oldY=y;
        x=mix(x,tx,1-expf(-dt*11.7f));y=mix(y,ty,1-expf(-dt*11.7f));
        float dist=hypotf(x-oldX,y-oldY),rate=dist/(dt*scale);
        float walk=ramp(rate/18);
        p.stride=mix(p.stride,walk,1-expf(-dt*19));
        constexpr float spans[]={.095f,.104f,.109f,.094f,.116f,.094f,.091f};
        advanceStep(p.phase,p.span,p.duty,dist/n,dt,spans[p.actor],p.brisk,p.dash);
        float vy=(oldY-y)/std::max(.001f,dist),vx=(x-oldX)/std::max(.001f,dist);
        p.vertical=mix(p.vertical,p.act==None?vy*walk:0,gain);
        hold=std::max(0.f,hold-dt);
        p.wheel=mix(p.wheel,hold>0?dir:0,1-expf(-dt*(hold>0?18.f:9.f)));
        quiet=(delta>.1f||rate>1||fabsf(p.wheel)>.02f||p.act!=None||scene)?0:quiet+dt;
        float yaw=-.21f*sx;
        if(rate>4){
            if(fabsf(vx)>.42f)turnSign=vx>0?1.f:-1.f;
            yaw=turnSign*mix(.26f,1.235f,ramp(fabsf(vx)));
        }else if(quiet<.17f)yaw=p.yaw;
        if(p.act!=None)yaw=p.act==Bow?.45f:p.act==Dribble?-.23f:0.f;
        if(p.act==Signature)yaw=p.actor==Iron?-.72f*sx:p.actor==Titan?.28f:p.actor==Raccoon?-.19f*sx:0.f;
        p.yaw=mix(p.yaw,yaw,1-expf(-dt*9.7f));
        schedule(dt);
    }
};
