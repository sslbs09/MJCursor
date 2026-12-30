#pragma once
// The terrace is a transparent miniature stage. The bright arcs stay behind
// the characters and never wash out the rest of the desktop.
inline void terraceFloor(Ink ink,float n,const TerraceBeat &a,float opacity){
    float t=a.t,cx=ink.w*.5f,cy=1.19f*n;
    float radius=.983f*n,ry=.157f*n;
    for(int j=0;j<2;j++){
        float s=j?1.f:-1.f;
        if(a.flash>.002f){
            ink.glow({cx+.70f*s*n,n*.344f,0},.161f*n,0xff797fff,opacity*a.flash*.72f);
            V from={cx+.71f*n*s,.125f*n,0};
            float seed=floorf(2*t)+2*j;
            for(int k=1;k<=13;k++){
                float u=k/13.f;
                V to{cx+n*s*(.734f+.13f*u+.085f*sinf(71*u+seed)),n*(.125f+1.04f*u),0};
                ink.stroke(from,to,n*.032f,0xff6362fa,a.flash*.18f*opacity);
                ink.stroke(from,to,n*.009f,0xffafacff,a.flash*.76f*opacity);
                ink.stroke(from,to,std::max(.64f,.0032f*n),0xffedfcff,a.flash*opacity);
                if(k==4||k==8){
                    V q=from+V{-.101f*s,.142f,0}*n;
                    ink.stroke(from,q,.004f*n,0xffb2b4ff,a.flash*.88f*opacity);
                    ink.stroke(q,q+V{-.024f*s,.135f,0}*n,.002f*n,0xffd2d8ff,a.flash*.75f*opacity);
                }
                from=to;
            }
        }
    }
    for(int y=int(cy-ry-1);y<=int(cy+ry+.082f*n);y++)for(int x=int(cx-radius);x<=int(cx+radius);x++){
        float dx=(x+.5f-cx)/radius,dy=(y+.5f-cy)/ry;
        if(fabsf(dx)>=1)continue;
        float edge=sqrtf(1-dx*dx);
        if(dy< -edge||dy>edge+.437f)continue;
        float r=sqrtf(dx*dx+dy*dy),u=dy-edge;
        Pixel c=u>0?(u<.086f||u>.344f?0xffb0805f:0xff27233b):0xff28334b;
        if(u<=0){
            if(fabsf(r-.969f)<.014f||fabsf(r-.718f)<.009f)c=0xffccaa82;
            else if(fabsf(r-.894f)<.008f)c=0xff82aec7;
            else if(r>.74f&&r<.864f&&cosf(atan2f(dy,dx)*46+t*.8f)>.965f)c=0xff9ba2ba;
            else if(r<.709f)c=0xff354565;
        }
        if(u<=0){
            float lit=.65f+.22f*sat(.49f-dy)+.19f*(1-r)+a.flash*.233f;
            if(r<.71f){
                float groove=cosf(16*atan2f(dx,dy));
                lit*=.84f+.11f*cosf(33*r)+.066f*groove;
            }
            auto scale=[&](int n){return std::min(255u,unsigned(((c>>n)&255)*lit))<<n;};
            c=0xff000000u|scale(16)|scale(8)|scale(0);
        }
        float aa=sat(.5f+ry*std::min(dy+edge,.437f-u));
        auto& out=ink.px[y*ink.w+x];out=Ink::over(c,out,opacity*.98f*aa);
    }
    for(int i=0;i<26;i++){
        float f=fmodf(i*.617f+t*.224f,1.f),phase=i*2.53f+t*.37f;
        V pos{cx+n*(.89f*cosf(phase)+.049f*sinf(f*9)),cy-n*(.095f+.973f*f),0};
        ink.dotAt(pos,n*(.003f+.003f*(i%3)),i%3?0xffe3d1bb:0xffa5e6ff,opacity*.84f*sinf(pi*f));
    }
}
inline void Stage::concert(const Follow& f,int n,int width,int height){
    float t=f.age;
    TerraceBeat a(t);
    float fade=bell(t,0,.375f,terraceLength-.443f,terraceLength);
    canvas.assign(width*height,0);
    Ink ink{canvas.data(),width,height};
    terraceFloor(ink,float(n),a,fade);
    float dance=bell(t,2.317f,3.271f,7.466f,8.711f);
    float enter=bell(t,2.13f,2.89f,8.056f,8.76f);
    for(int i=0;i<2;i++){
        Pose p;p.actor=i?Raccoon:Titan;p.terraceTime=t;p.time=t;
        drawActor(p,n,i);
        for(int k=0;k<n;k++)if(result[k]||result[n*n-k-1]||result[n*k]||result[(k+1)*n-1])castClip++;
        float offset=i?.599f-.298f*dance+.069f*sinf(t*6.235f)*dance-.212f*a.exit:-.341f*enter;
        float x=width*.5f+n*(offset-.5f);
        float y=n*(i?.341f+.017f*a.exit:.238f);
        const float alpha=fade*(i?enter:1);
        V foot={x+.5f*n,y+(i?.899f:.918f)*n,0};
        for(int k=0;k<7;k++){
            float dx=n*(i?.126f:.209f)*(1-.061f*k);
            ink.stroke(foot-V{dx,0,0},foot+V{dx,0,0},n*(.052f-.006f*k),0xff080e22,.108f*alpha);
        }
        if(i==1)ink.glow({x+.511f*n,y+.451f*n,0},n*.25f,0xff6966bf,.184f*alpha);
        ink.layer(result.data(),int(x+.5f),int(y+.5f),n,n,alpha);
    }
    result.swap(canvas);w=width;h=height;
}
