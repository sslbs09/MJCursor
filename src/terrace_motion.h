#pragma once
constexpr float terraceLength=10.4f;
struct TerraceBeat{
    float t,beat,step,lift,drop,scratch,reach,spin,flare,turn,exit,flash;
    explicit TerraceBeat(float time):t(time){
        beat=t*tau/.504f;
        step=sinf(beat);lift=.5f-.5f*cosf(beat);
        drop=bell(t,1.03f,1.29f,9.34f,9.89f);
        scratch=drop*(.68f*sinf(beat-.5f)+.32f*sinf(2*beat-1.11f));
        reach=bell(t,3.25f,3.68f,4.06f,4.49f)+bell(t,6.51f,6.92f,7.04f,7.48f);
        spin=bell(t,4.07f,4.48f,5.14f,5.74f);
        exit=bell(t,7.15f,7.61f,8.02f,8.69f);
        turn=ramp((t-4.26f)/1.034f)-ramp((t-7.34f)/.972f);
        flare=.87f*spin+.72f*exit;
        flash=0;
        for(float x:{1.196f,3.25f,4.967f,7.269f,9.053f}){
            float dt=t-x;
            flash+=bell(dt,-.069f,.008f,.063f,.376f);
        }
    }
};
inline void Rig::terrace(Pose p){
    TerraceBeat a(p.terraceTime);
    float t=a.t;
    jet=power=ball=bounce=air=0;
    for(auto &m:bones)m=M();
    if(p.actor==Titan){
        const V* r=anchors[0];
        centre=2.58f;half=3.04f;
        float lean=.058f+.099f*a.drop+.038f*a.lift;
        float pulse=.053f*sinf(a.beat-.73f);
        float cue=bell(t,.22f,.73f,1.054f,1.44f)+bell(t,8.21f,8.59f,8.92f,9.21f);
        M hip;hip.o={.054f*sinf(a.beat*.5f),0,-.042f-.068f*a.lift};
        M torso=hip*(Z(-.063f+.068f*sinf(a.beat*.5f))*X(lean)).about(r[2]);
        bones[1]=hip;bones[2]=torso;
        bones[3]=torso*(Z(.27f*a.reach+.06f*a.step)*X(-.059f+.13f*a.lift-.23f*cue)*Y(pulse)).about(r[3]);
        for(int j=0;j<2;j++){
            float s=j?1.f:-1.f;
            int arm=4+j*3,leg=10+j*3;
            chain(leg,hip.at(r[leg]),r[leg+2],{s*.25f,-1,0},Z(.103f*s),r);
            bones[18+j]=hip*(Z(.038f*a.step)*scale(1,1,1+.33f*hip.o.z)).about(r[1]);
            float wave=bell(t,5.03f,5.61f,6.14f,6.64f);
            // Both palms share the sloped turntable plane. The right fingers
            // follow the record back and forth, left hand rides the crossfader.
            V goal=!j?V{-1.192f+.279f*a.scratch,-.942f-.072f*cosf(a.beat),3.563f+.013f*a.lift}
                     :V{.294f+.143f*sinf(a.beat*.5f),-1.013f,3.554f+.032f*a.step};
            if(j)goal=lerp(goal,{1.423f,-.576f,4.421f+.086f*a.step},wave);
            else goal=goal+V{.18f*cue,.086f*cue,.493f*cue};
            M palm=Z((j?-.17f:.069f)+.133f*a.scratch)*X(j?(-.804f-2.26f*wave):(-.819f-.247f*cue));
            chain(arm,torso.at(r[arm]),goal,{s*.88f,-.2f,-.66f},palm,r);
        }
        bones[0]=X(.261f);bones[0].o={0,-1.237f,2.988f};
        return;
    }
    const V *b=rest[0];
    centre=1.55f;half=1.88f;
    float dance=bell(t,2.47f,3.12f,8.19f,9.16f);
    float hop=bell(t,2.64f,2.947f,2.99f,3.26f)+.81f*bell(t,4.36f,4.621f,4.676f,4.933f);
    float groove=sin(tau*(t-3.23f)/.994f);
    float cross=bell(t,3.5f,3.98f,4.08f,4.33f)+.89f*bell(t,6.09f,6.49f,6.66f,7.035f);
    float down=bell(t,3.88f,4.14f,4.211f,4.498f)+bell(t,7.81f,8.175f,8.303f,8.656f);
    M hip=Z(.21f*groove*dance).about(b[1]);
    hip.o=hip.o+V{.138f*groove*dance,0,-.045f-.132f*dance*a.lift-.143f*down};
    M chest=hip*(Z(-.35f*groove*dance)*Y(.139f*groove*dance-.178f*a.reach)*X(.265f*down-.077f*a.spin)).about(b[2]);
    M face=chest*(Z(-.214f-.267f*groove*dance)*X(-.049f+.072f*a.step-.081f*a.spin)*Y(.09f*a.step)).about(b[3]);
    bones[1]=hip;bones[2]=chest;bones[3]=face;
    for(int i=0;i<2;i++){
        float s=i?1.f:-1.f;
        bones[4+i]=face*X(.117f*a.step).about(b[4+i]);
        bones[6+i]=face*scale(1,1,1-.945f*bell(fmodf(t,2.1f),.5f,.566f,.62f,.707f)).about(b[6+i]);
        int leg=14+i*3,arm=8+i*3;
        float raised=std::max(0.f,-s*groove)*dance;
        V foot=b[leg+2]+V{s*(.078f*dance-.263f*cross),-.143f*raised+.08f*s*cross,.226f*raised+.13f*hop};
        chain(leg,hip.at(b[leg]),foot,{.272f*s,-1,0},Z(.168f*s)*X(.317f*raised));
        V dst={s*.44f,-.274f,1.244f};
        dst=lerp(dst,{s*(.668f+.137f*s*groove),-.368f,1.561f+.33f*s*groove},dance);
        dst=lerp(dst,i?V{1.01f,-.025f,1.738f}:V{-.287f,-.506f,1.38f},a.reach);
        dst=lerp(dst,{s*.66f,-.116f,2.221f+.099f*s*a.step},a.spin);
        dst=lerp(dst,{s*.875f,.268f,1.211f+.21f*s},a.exit);
        chain(arm,chest.at(b[arm]),chest.at(dst),{s*.59f,.36f,-1},M());
        V wrist=bones[arm+2].at(b[arm+2]);
        V dir=unit(wrist-bones[arm+1].at(b[arm+1]));
        bones[26+i]=bind(aim({0,-1,0},dir)*Y(.87f*s)*scale(.88f,.84f,.88f),{},wrist);
        bones[arm+2]=bind(scale(0,0,0),b[arm+2],wrist);
    }
    M tail=hip;
    for(int i=0;i<4;i++){
        tail=tail*(Z(.16f*sinf(t*7-i*.53f)-.211f*a.spin+.166f*a.exit)*Y(-.084f*groove)).about(b[20+i]);
        bones[20+i]=tail;
    }
    bones[24]=face;bones[25]=face*scale(.01f,.01f,.01f).about(b[25]);
    M world=Z(-.119f+.184f*groove*dance-.45f*down-tau*a.turn);
    world.o.z=.182f*hop;
    for(auto &m:bones)m=world*m;
}
