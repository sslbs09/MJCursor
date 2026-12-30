#pragma once
// A single, silent cue sheet drives the mouth, emphasis, captions and foot accents.
struct Phrase{
    float amount=0,open=0,round=0,stress=0,left=0,right=0,side=0,breakTime=0,caption=0;
    int active=-1;
    explicit Phrase(float t){
        if(t<0||t>duration[Chatter])return;
        amount=bell(t,0,.32f,5.03f,5.60f);
        caption=bell(t,.10f,.255f,5.08f,5.36f);
        breakTime=bell(t,2.93f,3.095f,3.24f,3.42f);
        constexpr float centers[]={.43f,.72f,1.01f,1.32f, 1.89f,2.16f,2.47f,2.79f, 3.52f,3.87f,4.38f,4.78f};
        constexpr float forces[]={1,.82f,.93f,.93f, .95f,.84f,.99f,.82f, 1,.88f,1,.97f};
        for(int i=0;i<12;i++){
            float dt=t-centers[i],span=i>=8?1.22f:1;
            float env=bell(dt/span,-.123f,-.029f,.031f,.143f);
            float kick=bell(dt/span,-.131f,.009f,.031f,.158f);
            if(i<4||(i>=8&&i<10))left=std::max(left,kick);
            else right=std::max(right,kick);
            if(env>open){
                open=env;round=float(i%2);active=i%4;
                stress=forces[i];
            }
        }
        side=bell(t,.05f,.31f,1.33f,1.69f)-bell(t,1.43f,1.79f,2.8f,3.13f)
            +bell(t,3.16f,3.45f,3.93f,4.23f)-bell(t,3.98f,4.29f,4.85f,5.29f);
    }
};
