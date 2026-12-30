#pragma once
// Short accents are composited with the skinned pose, in the same click-through window.
// All distances here are relative to the chosen pet size.
inline void clickInk(Ink ink,const Rig& rig,const Follow& f,V origin,float n,V target){
    const int id=f.p.actor;
    const float t=f.p.age;
    auto ray=[](float theta){return V{cosf(theta),sinf(theta),0};};
    auto ring=[&](V center,float radius,float flat,float w,Pixel c,float k,float start=0.f,float end=tau){
        if(k<=0||radius<=0)return;
        auto pos=[&](float angle){V d=ray(angle)*radius;d.y*=flat;return center+d;};
        V last=pos(start);
        for(int i=1;i<=48;i++){
            V next=pos(mix(start,end,i/48.f));
            ink.stroke(last,next,w,c,k);last=next;
        }
    };
    auto point=[&](int i,V off=V{}){
        return origin+rig.project(rig.bones[i].at(rig.pivots(id)[i]+off),int(n));
    };
    const float line=std::max(.64f,.0044f*n);
    if(id==Raccoon){
        for(int j=0;j<2;j++){
            float u=(t-.094f-.227f*j)/.226f;
            if(u<0||u>1)continue;
            float s=j?1.f:-1.f;
            V paw=origin+rig.paw(j?1:-1,int(n));
            for(int i=0;i<3;i++){
                float k=bell(u,0,.212f,.481f,1);
                auto tip=[&](float a){
                    return paw+V{s*(.025f*(i-1)+.118f*a-.051f*a*a),-.145f*a+.014f*i,0}*n;
                };
                for(int m=0;m<8;m++)
                    ink.stroke(tip(m/8.f),tip((m+1)/8.f),line*(1.3f-m*.107f),i==1?0xfffff7cd:0xffffbe68,k*(1-m*.097f));
            }
            ink.star(paw,.38f*n,0xffffb969,u);
        }
    }else if(id==Titan){
        float u=(t-.317f)/.512f;
        if(u<0||u>1)return;
        V heel=point(15,{0,-.15f,-.305f});
        float k=bell(u,0,.058f,.31f,1),radius=(.045f+.452f*(1-(1-u)*(1-u)))*n;
        ring(heel,radius,.192f,3.2f*line,0xffb650ff,k*.32f);
        ring(heel,radius,.192f,1.32f*line,0xffffda91,k);
        ring(heel,.69f*radius,.192f,line,0xffd986ff,.91f*k);
        for(int i=0;i<19;i++){
            float v=.25f+.73f*(.5f+.5f*sinf(79*i));
            V shift=ray(i*2.4f)*radius;shift.y*=.186f;
            V chip=heel+shift*v+V{0,-.148f*n*v*4*u*(1-u),0};
            ink.stroke(chip,chip+V{shift.x*.045f,-.022f*n*(1-u),0},line*(.85f+.82f*v),i%3?0xffffc15c:0xffcd8bff,k);
        }
    }else if(id==Iron){
        float k=bell(t,.055f,.182f,.46f,.66f);
        if(k<=0)return;
        V hand=origin+sourcePoint(rig,id,int(n));
        V to=target;
        // Keep the pulse local even if the click came mid-flight.
        float dist=length(to-hand);
        if(dist>.48f*n)to=hand+(to-hand)*(.48f*n/dist);
        float blast=bell(t,.177f,.221f,.365f,.468f);
        ink.glow(hand,.074f*n,0xff3edbff,k);
        ink.beam(hand,lerp(hand,to,ramp((t-.171f)/.063f)),n,blast,0xff64f6ff,t);
        ink.star(to,n*.544f,0xff62efff,(t-.225f)/.299f);
        ink.glow(to,.042f*n,0xffa5ffff,blast);
    }else if(id==Doctor){
        float k=bell(t,.056f,.241f,.695f,1.047f);
        if(k<=0)return;
        V mid=lerp(point(6),point(9),.5f)+V{0,.071f*n,0};
        float r=(.159f+.025f*sinf(t*5))*n*k;
        Pixel c=0xff4affac;
        ring(mid,r,1,3*line,0xff00b695,.38f*k);
        ring(mid,r,1,line,c,k);ring(mid,r*.774f,1,.69f*line,0xffd4ffd3,k);
        for(int i=0;i<24;i++){
            V a=ray(i*tau/24+2.38f*t);
            ink.stroke(mid+a*r*(i%3?.887f:.80f),mid+a*r,.67f*line,c,k);
            if(i%3==0){
                float angle=i*tau/24-2.91f*t;
                ink.stroke(mid+ray(angle)*(.742f*r),mid+ray(angle+3*pi/4)*(.742f*r),.77f*line,0xff70ffd7,.95f*k);
            }
        }
        ink.glow(mid,.044f*n,0xff40ff8b,k);
        ink.stroke(mid,mid+ray(-9*t)*(.67f*r),line,0xffe0ffe5,k);
    }else if(id==Sage){
        float k=bell(t,.057f,.195f,.738f,1.085f);
        if(k<=0)return;
        V center=origin+V{.329f*n,.418f*n,0};
        float r=.167f*n*(.63f+.37f*k);
        float arc=tau*ramp((t-.085f)/.597f);
        for(int i=0;i<3;i++)
            ring(center,r*(1-.065f*i),1.08f,i?line:line*2.95f,i==2?0xfffff5b3:0xffff960c,k*(i?.93f:.32f),pi-.13f*i,pi+arc);
        for(int i=0;i<53;i++){
            float u=fmodf(3.73f*t+.259f*i,1.f);
            float theta=pi+arc*fmodf(i*.618f,1.f);
            V d=ray(theta),side={-d.y,d.x,0};d.y*=1.08f;
            V tip=center+(d*(1+.24f*u)+side*(u*u*.327f))*r;
            tip.y+=n*.094f*u*u;
            ink.stroke(tip,tip+side*(n*(.012f+.026f*u)),line*.8f,i%3?0xffff9e25:0xffffefab,k*(1-u));
        }
        V d=ray(pi+arc);d.y*=1.08f;
        V tip=center+d*r;
        ink.stroke(point(6),tip,1.64f*line,0xffff9209,.58f*k);
        ink.stroke(point(6),tip,.61f*line,0xfffee286,k);
        ink.glow(tip,n*.055f,0xffffbc36,k);
    }
}
