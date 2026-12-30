#pragma once
// Displacement is measured in sprite heights. Each anatomy has its own
// reachable half stride. Keep support motion linear and do the return in air.
struct Footfall{
    float travel,lift,roll;
    explicit Footfall(float phase,int foot,float duty){
        constexpr float pi=3.14159265359f;
        float f=fmodf(phase/pi+.5f*duty+foot,2.f);
        if(f<=duty){travel=2*f/duty-1;lift=roll=0;return;}
        float t=(f-duty)/(2-duty),arc=sinf(pi*t);
        // Ease through each contact boundary, with a short toe-off
        // and a slower heel placement surrounding the passing pose.
        travel=1-2*t*t*(3-2*t)+2*t*(1-t)*(1-2*t);
        lift=arc*(.81f+.19f*arc);
        roll=arc*(.115f+.29f*cosf(pi*t));
    }
};
inline void advanceStep(float &phase,float &span,float &duty,float ds,float dt,float limit,float brisk,float dash){
    float pace=ds/dt;
    float target=limit*(.39f+.61f*std::min(1.f,pace/.57f)+.32f*std::clamp((pace-.68f)/.85f,0.f,1.f));
    span+=(target-span)*(1-expf(-dt*12));
    // As stride length runs out, shorten the planted interval. Leave enough
    // time to bring the leg through even during a very large pointer jump.
    float cap=14.7f+1.55f*brisk+1.5f*dash;
    float ideal=1.570796327f*pace/(.944f*span);
    float contact=std::clamp(cap/std::max(ideal,.001f),.60f,1.f);
    duty+=(contact-duty)*(1-expf(-dt*14));
    float omega=std::min(cap,ideal*duty);
    phase=fmodf(phase+dt*omega,6.283185307f);
}
struct SixSevenBeat{
    float amount,beat,echo,dip;
    explicit SixSevenBeat(float sec){
        auto soft=[](float v){v=std::clamp(v,0.f,1.f);return v*v*(3-2*v);};
        amount=soft(sec/.29f)*soft((2.26f-sec)/.30f);
        float a=(sec-.22f)*10.2f;
        beat=sinf(a);echo=sinf(a-.48f);dip=.5f+.5f*cosf(a*2-.54f);
    }
};

// Both feet settle before the chest opens. The shoulders pulse against a held back arch.
struct LaughBeat{
    static constexpr float length=3.88f;
    float hold=0,arch=0,shake=0,rock=0,head=0,open=0,stance=0,step=0,belly=0,heave=0;
    explicit LaughBeat(float t){
        if(t<=0||t>=length)return;
        auto curve=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);};
        auto band=[&](float a,float b,float c,float d){return curve((t-a)/(b-a))*curve((d-t)/(d-c));};
        hold=band(0,.393f,3.21f,3.75f);
        stance=band(.026f,.315f,3.462f,length);
        step=4*stance*(1-stance);
        float first=band(.28f,.60f,1.43f,1.89f),second=band(1.81f,2.11f,2.998f,3.48f);
        float inhale=band(.02f,.23f,.25f,.44f);
        float wave=first+second;
        float phase=19.58f*t+.92f*sinf(3.52f*t);
        shake=wave*sinf(phase);
        // The lower, softer mass trails the chest. A short second harmonic
        // gives the release a quicker snap than the settling motion.
        float kick=phase-.83f;
        belly=wave*(sinf(kick)-.192f*cosf(2*kick));
        heave=wave*(sinf(kick-.545f)+.164f*sinf(2*kick-.78f));
        arch=.26f*hold+.665f*first+.74f*second-.373f*inhale+.118f*shake;
        rock=.82f*hold*sinf(3.21f*t-.86f);
        head=.175f*hold+.79f*wave+.176f*wave*sinf(phase-.86f)-.446f*inhale;
        open=.13f*hold+wave*(.682f+.188f*sinf(phase+.17f));
    }
};

// Oriented deformation volume shared by the three skinning pipelines.
// Applied *after* skinning so a palm and the cloth directly beneath it
// receive the same displacement regardless of their bone weights.
struct BellyPulse{
    float center[4],right[4],up[4],out[4],motion[4],grip[4];
    template<class Vec>
    void set(const LaughBeat& beat,Vec origin,Vec side,Vec vertical,Vec front,
             float width,float height,float depth,float gain,float palmX,float palmY,float palmW,float palmH,float curl){
        for(int v=0;v<3;v++){
            auto component=[v](Vec a){return v==0?a.x:v==1?a.y:a.z;};
            center[v]=component(origin); right[v]=component(side);
            up[v]=component(vertical); out[v]=component(front);
        }
        center[3]=beat.hold;right[3]=width;up[3]=height;out[3]=depth;
        motion[0]=gain*(.108f*beat.hold+.091f*beat.belly);
        motion[1]=gain*height*(.012f*beat.hold+.123f*beat.heave);
        motion[2]=gain*depth*(.182f*beat.hold+.155f*beat.belly);
        motion[3]=curl;
        grip[0]=palmX; grip[1]=palmY; grip[2]=palmW; grip[3]=palmH;
    }
};
static_assert(sizeof(BellyPulse)==96);
