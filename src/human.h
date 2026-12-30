#pragma once
// MJ figures use lowered arms. All hand rotations stay relative to these wrists.
inline void Rig::suit(Pose p){
    const bool iron=p.actor==2;
    const bool master=p.actor>=Doctor,sage=p.actor==Sage;
    const V *r=pivots(p.actor);
    const float t=p.time,u=p.age,step=sinf(p.phase),drive=cosf(p.phase);
    const float walk=p.stride,fast=p.brisk*walk,dash=p.dash*walk;
    auto env=[&](Act a,float start,float end){
        return p.act==a?bell(u,0,start,duration[a]-end,duration[a]):0.f;
    };
    SixSevenBeat six(p.act==SixSeven?u:-1.f);
    LaughBeat laugh(p.act==Laugh?u:-1.f);
    float greet=env(Wave,.33f,.39f),dance=env(Groove,.36f,.44f),bow=env(Bow,.57f,.61f);
    float spin=env(Spin,.31f,.38f),check=env(Groom,.48f,.58f),resting=env(Nap,.76f,.84f);
    float leap=env(Hop,.18f,.34f),burst=env(Dribble,.44f,.55f),scan=env(Peek,.45f,.57f);
    float victory=std::max(env(Cheer,.37f,.43f),p.cheer);
    float up=std::max(0.f,p.wheel),down=std::max(0.f,-p.wheel);
    float wind=burst*bell(u,.06f,.61f,.75f,1.04f);
    float strike=burst*bell(u,.74f,1.023f,2.25f,2.84f);
    float extend=std::max({p.reach,strike,.50f*up});
    float recoil=p.recoil+.26f*burst*bell(u,1.01f,1.14f,1.18f,1.47f);
    float armRaise=std::max({greet,victory,up});
    float beat=sinf(9.3f*u-.56f),swing=dance*beat;
    float slow=1-walk;
    float idle=sinf(t*(iron?2.48f:1.74f));
    float turn=p.act==Spin?tau*ramp((u-.10f)/1.17f):0;
    float v=sat((u-.29f)/.72f);
    float airborne=leap*4*v*(1-v);
    float sink=leap*(bell(u,0,.22f,.28f,.54f)+bell(u,.84f,1.044f,1.09f,1.43f));
    float flight=iron?std::max({p.flight,dash,.66f*spin,.39f*up}):0;
    // Dedicated one-shot actions. Keep the slower menu performances independent.
    const bool tapped=p.act==Signature;
    const float impulse=tapped?bell(u,0,.122f,.551f,.89f):0;
    float stomp=tapped&&p.actor==Titan?bell(u,.008f,.166f,.224f,.329f):0;
    float shock=tapped&&p.actor==Titan?bell(u,.238f,.342f,.391f,.786f):0;
    float blast=tapped&&iron?bell(u,.083f,.195f,.459f,.748f):0;
    float kick=blast*bell(u,.199f,.248f,.276f,.427f);
    float rune=tapped&&master?bell(u,0,.174f,.793f,1.101f):0;
    float trace=tau*ramp((u-.085f)/.597f);
    if(tapped&&iron)flight=std::max(flight,.83f*bell(u,.042f,.227f,.478f,.849f));
    float sweep=scan*(1-2*ramp((u-.87f)/.56f));
    float side=.34f*p.shake;
    float hip=-.062f*walk*drive+.134f*swing+.108f*side;
    float weight=.026f-.016f*idle+.028f*walk+.139f*walk*step*step+.119f*(1-p.duty)*walk+.073f*fast+.102f*dash;
    weight+=.32f*down+.13f*wind+.101f*extend+.176f*recoil+.075f*bow+.245f*resting+.34f*sink+.11f*dance+.23f*p.crouch+.16f*fabsf(side);
    float pitch=.133f*p.listen+.021f*idle+.098f*walk+.088f*fast+.077f*dash+.435f*bow+.134f*down+.13f*sink+.11f*resting+.076f*check+.085f*extend-.136f*recoil+.30f*flight;
    float handSide=(iron||sage)?-1.f:1.f;
    float twist=.119f*step*walk+.118f*swing+.092f*side+((.15f*wind-.19f*extend)*handSide);
    float nod=.032f*sinf(2.12f*t)+.245f*down-.19f*up-.226f*p.vertical+.21f*check+.138f*bow+.256f*resting-.36f*flight-.15f*victory+.165f*p.focus;
    hip+=-.20f*stomp+.083f*shock+.092f*rune*sinf(trace);
    weight+=.56f*shock+.059f*stomp+.097f*rune+.06f*kick;
    pitch+=-.169f*stomp+.37f*shock-.32f*kick-.167f*blast+.125f*rune;
    twist+=.38f*stomp-.296f*shock-.211f*blast+.224f*rune*cosf(trace)*handSide;
    nod+=-.17f*stomp+.185f*shock-.107f*rune+.174f*blast;
    weight+=(master?.156f:.344f)*laugh.stance+(master?.034f:.056f)*laugh.shake;
    hip+=(master?.064f:.118f)*laugh.rock;
    pitch-=(p.actor==Titan?.404f:.363f)*laugh.arch;
    twist+=.103f*laugh.rock+.027f*laugh.shake;
    nod-=.273f*laugh.head;
    centre=iron?2.578f:2.48f;half=iron?3.098f:2.99f;
    for(auto &m:bones)m=M();
    ball=bounce=0;
    jet=iron?std::max(flight,airborne):0;
    air=(iron?.58f:.46f)*airborne+flight*(.48f+.066f*sinf(7*t))+.052f*dance*fabsf(beat);
    power=std::max({burst*(.32f+.68f*strike),p.reach,.61f*victory,.44f*check,.38f*up});
    hip+=six.amount*six.beat*(iron?.095f:.118f);
    weight+=six.amount*(.072f+.109f*six.dip);
    twist+=six.amount*six.beat*(iron?.116f:.085f);
    nod+=.105f*six.amount*(six.dip-.65f);
    M pelvis=Z(.064f*step*walk+.067f*side).about(r[1]);
    pelvis.o=pelvis.o+V{hip,-(master?.225f:.332f)*laugh.arch,-weight};
    bones[1]=pelvis;
    M torso=pelvis*(Z(-twist)*Y(.082f*swing+.069f*side-.032f*recoil*handSide)*X(pitch)).about(r[2]);
    bones[2]=torso;
    float neckYaw=.087f*sinf(t*1.6f)+.58f*sweep+.296f*check*handSide+.067f*step*walk-.157f*side;
    if(p.actor==Titan)neckYaw+=-.176f+.391f*p.listen+.312f*p.shake;
    nod+=.058f*p.listen-.092f*p.shrug;
    bones[3]=torso*(Z(neckYaw)*X(nod)*Y(-.212f*p.shrug+.046f*idle+.072f*swing+.069f*side)).about(r[3]);
    if(!iron&&!master)power=0;
    if(tapped)power=0;
    if(master){
        // The two panels follow opposite knees. Keep the long hem off the floor.
        for(int i=0;i<2;i++){
            float s=i?1.f:-1.f;
            Footfall gait(p.phase,i,p.duty);
            float trail=walk*gait.travel*(sage?.224f:.293f);
            M cloth=Z(.09f*spin*s+.036f*swing+.13f*s*rune)*X(trail+.139f*s*rune*sinf(trace-.25f)+.047f*sinf(t*2+s)*slow);
            float shorten=sat(weight-.049f)*(sage?.39f:.13f);
            // Flare the skirt around the knees when the feet move apart.
            float spread=laugh.stance*(sage?.082f:.127f);
            M flare=scale(1,1+spread,1-shorten);
            flare.z.x=-s*spread;
            bones[18+i]=pelvis*(cloth*X(-.109f*laugh.stance)*flare).about(r[1]);
        }
        bones[20]=torso*(Y(.076f*sinf(3*t)+.242f*spin)*X(-.094f*walk-.061f*sinf(t*3.5f))).about(r[2]+V{.24f,-.55f,.59f});
    }
    for(int j=0;j<2;j++){
        float s=j?1.f:-1.f;
        int leg=10+j*3,arm=4+j*3;
        Footfall gait(p.phase,j,p.duty);
        float rise=walk*gait.lift;
        M ankle=Z(s*(.067f+.145f*resting))*X(gait.roll*walk*(1-flight)+.553f*flight+.21f*airborne);
        V foot=r[leg+2]+V{(.057f*down+.066f*dance+.075f*resting+.085f*p.crouch)*s,
            gait.travel*walk*2.f*half*p.span*(1-flight)+(.155f+.12f*s)*flight,
            rise*(.128f+.192f*(1-p.duty)+.125f*p.brisk+.115f*p.dash)*(1-flight)+(.181f+.073f*s)*flight+.146f*airborne+.085f*dance*std::max(0.f,beat*s)};
        if(tapped&&p.actor==Titan&&j==1){
            foot=foot+V{.34f*impulse,-.522f*stomp,.947f*stomp};
            ankle=ankle*X(-.42f*stomp);
        }
        float out=master?.166f:.374f;
        foot=foot+V{s*out*laugh.stance,-s*(master?.079f:.169f)*laugh.stance,(master?.041f:.086f)*laugh.step};
        ankle=Z(s*.19f*laugh.stance)*ankle;
        chain(leg,pelvis.at(r[leg]),foot,{s*(.16f+(master?-.285f:.616f)*laugh.stance),-1,0},ankle,r);
        bool tool=(s==handSide);
        float stride=-gait.travel*(.356f*walk+.149f*fast)*(1-.98f*flight);
        float lift=armRaise*(tool?1.f:.78f*victory);
        float fore=tool?extend:master?.39f*extend:0;
        float carry=tool?check:0;
        float lateral=s*(.094f+.062f*walk+.152f*spin+.085f*flight+.164f*lift+.079f*fore);
        float l=length(r[arm+1]-r[arm])+length(r[arm+2]-r[arm+1]);
        float swingArm=std::clamp((sage?.74f:1.f)*stride+.32f*flight-.029f*idle-.085f,-.85f,.85f);
        V off={s*(.298f+.076f*walk)*l,l*swingArm,-l*(.919f-.54f*swingArm*swingArm-.06f*fast)};
        float pitchHand=-.164f+stride*.75f,rollHand=0,yawHand=lateral;
        auto pose=[&](float k,V dst,float x,float z=0,float y=0){
            off=lerp(off,dst*l,k);pitchHand=mix(pitchHand,x,k);
            yawHand=mix(yawHand,z,k);rollHand=mix(rollHand,y,k);
        };
        pose(.94f*flight,{s*.369f,.38f,-.78f},.59f);
        pose(bow,{s*.17f,-.33f,-.68f},-.76f);
        pose(resting,{-s*.322f,-.52f,-.42f},-1.38f,-s*.86f);
        pose(scan,{s*.31f,-.328f,-.80f},-.58f);
        pose(dance,{s*(.404f+.101f*s*beat),-.52f,-.248f+.365f*s*beat},-1.735f-.284f*s*beat,.36f*s);
        pose(spin,{s*.876f,-.105f,-.11f},-1.44f,1.26f*s);
        pose(leap,{s*.64f,-.25f,.39f*airborne-.47f*sink},-1.59f-1.05f*airborne,.61f*s);
        pose(p.shrug,{s*.367f,-.525f,-.162f},-1.61f,.8f*s);
        pose(carry,{s*.056f,-.582f,.017f},-2.375f,.35f*s);
        pose(lift,{s*(.357f+.159f*greet*sinf(13*u)),-.324f,.355f},-2.993f,.24f*s,.516f*greet*sinf(13*u));
        pose(wind,{s*.257f,-.391f,-.195f},-1.26f);
        pose(fore,{s*.088f,-.966f,.016f+.074f*recoil},iron||master?-2.89f:-1.97f,.12f*s);
        pose(six.amount,{s*(.231f+.052f*s*six.echo),-.627f,-.307f+.343f*s*six.beat},
             -1.53f-.251f*s*six.echo,.643f*s);
        if(tapped){
            if(p.actor==Titan){
                pose(stomp,{s*.69f,-.36f,.233f},-2.64f,.657f*s);
                pose(shock,{s*.56f,-.548f,-.621f},-.724f,s*.48f);
            }else if(iron){
                if(tool){
                    pose(impulse,{-.322f,-.426f,-.292f},-1.74f);
                    pose(blast,{-.145f,-.981f+.172f*kick,.118f+.134f*kick},-2.954f,-.327f);
                }else pose(impulse,{s*.45f,.512f,-.611f},.66f);
            }else if(sage){
                // The gold spark follows the palm around a complete, tilted circle.
                if(tool)pose(rune,{-.326f-.443f*cosf(trace),-.582f,-.18f+.483f*sinf(trace)},-2.83f+.419f*cosf(trace),-.39f);
                else pose(rune,{.618f,-.337f,-.171f-.306f*sinf(trace)},-1.243f,.94f);
            }else{
                float rot=.48f*trace-.58f;
                pose(rune,{s*(.256f+.292f*cosf(rot)),-.59f,-.245f+s*.452f*sinf(rot)},-2.684f,.62f*s,-s*.6f*rune);
            }
        }
        if(laugh.hold>0){
            // Brace below the widest part. Right and left depths differ around the scarf.
            float radius=p.actor==Titan?.716f:sage?.475f:iron?.579f:s>0?.521f:.517f;
            float depth=p.actor==Titan?.302f:iron?.306f:sage?.282f:s>0?.398f:.289f;
            float angle=p.actor==Titan?1.072f:iron?1.182f:sage?1.16f:s>0?1.297f:1.082f;
            V belly={s*radius,-depth,r[2].z-(master?.039f:.053f)+.019f*s};
            if(custom)belly={s*std::clamp(.87f*fabsf(r[arm].x),.32f,.64f),r[2].y-.35f,r[2].z-.05f};
            pose(laugh.hold,(belly-r[arm])*(1.f/l),-1.532f,-s*angle,-s*.021f);
        }
        V start=torso.at(r[arm]);
        M hand=torso*Z(yawHand)*Y(rollHand)*X(pitchHand)*Z(s*pi*std::max(six.amount,std::max(carry,p.shrug)));
        // Retarget the bind-pose hand axis as well as the forearm for A/T poses.
        if(custom)hand=hand*aim(r[arm+2]-r[arm+1],{0,0,-1});
        chain(arm,start,start+torso.dir(off),{s*(.47f+(sage?1.68f:.39f)*laugh.hold),.48f,-.98f},hand,r);
        bones[16+j]=torso;
    }
    M world=Z(p.yaw+turn-.413f*laugh.stance*(1-ramp(fabsf(p.yaw)/.45f)));
    world.o.z=std::min(jet>.001f?.239f:.079f,air);
    for(M &m:bones)m=world*m;
}
