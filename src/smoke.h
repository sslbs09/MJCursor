#pragma once
#include "stage.h"
// Entirely synthetic. No windows, hardware input, global state or profile reads.
inline int smoke(){
    Stage s;s.load();
    auto check=[&](const Follow&f,int n,int l=0,int t=0){
        s.paint(f,n,l,t,l+1280,t+760);
        if(s.x<l||s.y<t||s.x+s.w>l+1280||s.y+s.h>t+760)return false;
        int filled=0;
        for(int i=0;i<s.w*s.h;i++){
            Pixel c=s.result[i];
            if((c>>24)>160)++filled;
            if(f.scene!=Fight&&(c>>24)>0&&(i<s.w||i>=s.w*(s.h-1)||i%s.w==0||i%s.w==s.w-1))return false;
        }
        return filled>n*n/12;
    };
    for(int n:{48,56,64,72,80,96,112,128,144,160,192,240,320}){
        Follow f;f.start(123,Raccoon);f.interactions=false;
        f.update(.016f,0,0,n,0,0,1280,760,false);
        for(int a=0;a<Count;a++){
            f.play(Act(a));f.p.age=.37f*duration[a];
            if(!check(f,n)||f.p.act==Chatter||s.captionX!=-1)return 11+a;
        }
        for(float cy : {0.f,380.f,759.f}){
            f.y=cy;
            if(!f.show(Tease,1))return 37;
            constexpr float beats[]={.43f,.72f,1.01f,1.32f,1.89f,2.16f,2.47f,2.79f,3.52f,3.87f,4.38f,4.78f};
            for(int beat=0;beat<12;beat++){
                int j=beat%4;
                f.age=.80f+beats[beat];
                if(!check(f,n)||s.captionX<0||s.mask!=3||s.captionIndex!=j)return 37;
                int hits[4]={};
                for(int y=s.captionY;y<s.captionY+Caption::band(n);y++)for(int x=0;x<Caption::span(n);x++){
                    auto v=s.result[y*s.w+x+s.captionX];
                    // The transparent margin above the listener can contain the purple crown.
                    auto src=s.panel[(y-s.captionY)*Caption::span(n)+x];
                    if((src>>24)!=255)continue;
                    if(v!=src)return 42;
                    if(((v>>16)&255)>134&&((v>>8)&255)<100&&(v&255)<90)
                      hits[std::clamp(int(floorf((x+.5f-Caption::span(n)*.5f)/(Caption::pixels(n)*1.052f)+2)),0,3)]++;
                }
                for(int i=0;i<4;i++)if((hits[i]>1)!=(i==j))return 38+j;
            }
        }
        f.play(None);
        for(int i=0;i<10;i++){
            f.update(.016f,-1280+i*25,-1080+i*30,n,-1280,-1080,0,-320,false);
            if(!check(f,n,-1280,-1080))return 30;
        }
        if(!f.dash||f.p.vertical>-.26f)return 31;
        f.update(.016f,1279,759,n,0,0,1280,760,true);
        if(!check(f,n)||f.p.act!=Signature)return 32;
        for(int d:{120,-120}){
            f.scroll(d);
            for(int i=0;i<12;i++)f.update(.016f,1279,759,n,0,0,1280,760,false);
            if(f.p.act!=None||f.p.wheel*d<60||!check(f,n))return 33;
        }
        for(int i=0;i<540;++i)f.update(.016f,1279,759,n,0,0,1280,760,false);
        if(f.p.act!=Groom||!check(f,n))return 34;
        f.update(.016f,1200,715,n,0,0,1280,760,false);
        if(f.p.act!=None)return 35;
        f.autoPlay=false;
        for(int i=0;i<1200;++i)f.update(.016f,1200,715,n,0,0,1280,760,false);
        if(f.p.act!=None)return 36;
    }
    // Both role orders, all 21 pairs, and all interruption paths.
    for(int lead=0;lead<Actors;lead++){
        Follow f;f.start(72+lead,lead);
        auto update=[&](float x=410,bool click=false){f.update(1/60.f,x,375,96,0,0,1280,760,click);};
        int visits=0,partners=0,duoTicks=0;bool routine67=false;
        for(int frame=0;frame<60*540;frame++){
            bool was=f.paired();update();
            routine67|=f.p.act==SixSeven;
            if(f.p.act==Chatter||f.p.actor!=lead)return 43;
            if(f.scene&&(!f.paired()||frame<60*35))return 44;
            if(f.paired()){
                ++duoTicks;partners|=1<<f.partner();
                if(!was)++visits;
            }
        }
        if(duoTicks>540*60/5||visits<6||(partners|(1<<lead))!=castMask)return 51;
        if(!routine67||!hasAction(lead,SixSeven)||hasAction(lead,Chatter))return 80;
        f.interactions=false;f.play(SixSeven);
        for(int i=0;i<136;i++){
            update();
            if((f.p.act==SixSeven)!=(i<135)||f.paired())return 81;
            if(lead==Spider&&(f.web.p.act==spider::SixSeven)!=(i<135))return 82;
            if(!check(f,96)||s.draws!=1||s.captionX>=0)return 83;
            if(!specialRig(lead))for(int j=0;j<2;j++){
                const M& hand=s.pet.rig.bones[(lead==Raccoon?10:6)+3*j];
                if(lead==Raccoon){
                    bool spread=length(s.pet.rig.bones[26+j].x)>.01f;
                    if(spread==(length(hand.x)>.01f))return 85;
                }else if(!(length(hand.x)>.99f&&length(hand.x)<1.01f))return 85;
            }
        }
        f.play(SixSeven);update(422);if(f.p.act!=None)return 84;
        f.play(None);
        for(int i=0;i<5400;i++){update();if(f.paired())return 52;}
        for(int other=0;other<Actors;other++)for(int type=Pass;type<Shows;type++){
            f.pin(lead);update();
            unsigned want=(1u<<lead)|(1u<<other);
            bool legal=lead!=other&&(type==Pass||type==LaughPair||((type==Tease||type==Terrace)&&want==3)||(type==Block&&want==6)||(type==Fight&&want==24));
            if(f.show(type,other)!=legal)return 53;
            if(!legal)continue;
            for(int n:{64,96,320})for(int i=0;i<4;i++){
                f.x=i%2?1280-n/2:n/2;f.y=i/2?760-n/2:n/2;
                f.age=i==0?.35f:i==1?1.633f:i==2?3.81f:showLength[type]-.28f;
                if(!check(f,n)||s.castClip||s.mask!=want||s.draws!=2)return 54+i;
                if(s.captionX>=0&&want!=3)return 58;
            }
            auto ended=[&](){return !f.scene&&!f.paired()&&check(f,96)&&s.draws==1&&s.mask==(1u<<lead)&&s.captionX==-1;};
            f.scroll(-120);if(!ended())return 60;
            f.show(type,other);update(411);if(!ended())return 61;
            f.show(type,other);update(411,true);if(!ended())return 62;
            f.show(type,other);f.age=showLength[type];update(411);if(!ended())return 63;
            f.show(type,other);f.next();
            if(f.p.actor==lead||f.paired()||!check(f,96)||s.draws!=1)return 64;
        }
    }
    // Drive actual press edges for all outfits. Jitter must not cancel a short
    // response, and 67 must survive extra clicks without restarting.
    for(int a=0;a<Actors;a++)for(int look=0;look<(a==Spider?3:1);++look){
        Follow tap;tap.start(823,a);tap.p.outfit=look;
        tap.interactions=tap.autoPlay=false;
        auto tick=[&](float x,bool click){tap.update(1/60.f,x,382,96,0,0,1280,760,click);};
        tick(500,false);tick(500,true);
        auto expected=a==Joker?SixSeven:a==Spider?Groove:Signature;
        if(!tap.p.tapped||tap.p.act!=expected||tap.p.outfit!=look)return 93;
        for(int j=0;j<15;j++)tick(504,false);
        if(tap.p.act!=expected||!check(tap,96)||s.draws!=1||s.captionX!=-1)return 94;
        if(a==Spider&&(!s.line.visible||tap.web.p.upright>.05f||fabsf(s.line.pin.x-500)>.1f))return 95;
        tick(502,true);
        if(tap.p.act!=SixSeven||!tap.p.tapped||tap.p.outfit!=look)return 96;
        for(int j=0;j<40;j++)tick(503,j%5==0);
        if(tap.p.age<.6f||tap.p.act!=SixSeven||!check(tap,96))return 97;
        tick(526,false);
        if(tap.p.act!=None||tap.p.tapped)return 98;
        if(!tap.show(Pass,(a+1)%Actors))return 99;
        tick(526,true);
        if(tap.paired()||tap.p.act!=expected||tap.p.outfit!=look)return 100;
    }
    // A third claim or a duplicate claim must fail before drawing any pixels.
    s.mask=s.draws=0;s.claim(Spider);s.claim(Titan);
    try{s.claim(Iron);return 70;}catch(const std::runtime_error&){}
    s.mask=s.draws=0;s.claim(Joker);
    try{s.claim(Joker);return 71;}catch(const std::runtime_error&){}
    unsigned initial=0;
    for(int seed=0;seed<64;seed++){
        Follow f;f.start(seed);initial|=1<<f.p.actor;
        for(int k=0;k<20;k++){
            int seen=0;
            for(int j=0;j<Actors;j++){
                int prev=f.p.actor;
                seen|=1<<prev;f.next();
                if(f.p.actor==prev)return 72;
            }
            if(seen!=castMask)return 73;
        }
    }
    if(initial!=castMask)return 74;
    Follow f;f.start(99);
    int seen=0,pairTicks=0,swaps=0;
    for(int i=0;i<60*1200;i++){
        int prev=f.p.actor;
        f.update(1/60.f,590,328,96,0,0,1280,760,false);
        seen|=1<<f.p.actor;
        if(prev!=f.p.actor){if(f.scene)return 75;swaps++;}
        if(f.paired())pairTicks++;
        if(i%901==0||prev!=f.p.actor){
            if(!check(f,96)||s.draws!=(f.paired()?2u:1u))return 76;
        }
    }
    if(seen!=castMask||pairTicks>60*1200/5||pairTicks<60*30||swaps<10)return 77;
    for(int outfit=0;outfit<3;outfit++){
    f.pin(Spider);f.p.outfit=outfit;bool swing=false,crawl=false,up=false;
    for(int i=0;i<220;i++){
        float pos=std::min(1120.f,50.f+float(i)*39);
        f.update(1/60.f,pos,440,96,0,0,1280,760,false);
        if(f.p.outfit!=outfit)return 87;
        if(f.web.p.upright<.08f)crawl=true;
        if(f.web.p.cast>.45f){
            s.paint(f,96,0,0,1280,760);
            if(!s.line.visible||s.mask!=8||s.draws!=1)return 78;
            swing=true;
        }
        if(i==144)f.scroll(120);
        if(f.web.p.wheel>.5f)up=true;
    }
    if(!swing||!crawl||!up||f.web.lands<1)return 79;
    }
    for(int seed=0;seed<50;seed++){
        Follow w;w.start(seed,Joker);
        int last=-1,looks=0;
        for(int i=0;i<18;i++){
            if(i%2){w.pin(Joker);if(!w.show(Fight,Spider))return 88;}
            else{w.pin(Spider);if(!w.show(Pass,Raccoon))return 89;}
            int outfit=w.p.outfit;
            if(outfit==last||outfit<0||outfit>2)return 90;
            looks|=1<<outfit;last=outfit;
            w.play(SixSeven);if(w.p.outfit!=outfit)return 91;
            if(i%3==2){if(looks!=7)return 92;looks=0;}
        }
    }
    return 0;
}
