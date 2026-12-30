R"face(
// Shared by the two portrait shaders. Bind-space landmarks track the skinned head.
// lip height, mouth half-width, eye height, eye offset
float4 laughLandmarks(){
    if(viewPose.z==1)return float4(4.531,.122,4.694,.080);
    if(viewPose.z==2)return float4(4.479,.116,4.682,.090);
    if(viewPose.z==4)return float4(1.6035,.047,1.664,.032);
    if(viewPose.z==5)return float4(4.411,.111,4.637,.091);
    return float4(4.147,.144,4.443,.122);
}
float laughX(float x){return x+(viewPose.z==5?.013:0);}
float3 smilePose(float3 p){
    float amount=viewPose.w;
    if(amount<=0 || p.y>-.04)return p;
    float4 f=laughLandmarks();
    float x=laughX(p.x)/f.y, z=(p.z-f.x)/f.y;
    float front=smoothstep(.04,.08,-p.y)*(1-smoothstep(1.05,1.9,abs(x)));
    float jaw=front*smoothstep(-1.85,-.68,z)*(1-smoothstep(-.43,.16,z));
    float cheek=front*(1-smoothstep(.15,.83,abs(z)))*saturate(x*x);
    p.z+=f.y*amount*(.113*cheek-.435*jaw);
    p.y+=f.y*amount*(.067*jaw-.054*cheek);
    return p;
}
float3 laughColor(float3 p,float3 c){
    float amount=viewPose.w;
    if(amount<=0 || p.y>-.05)return c;
    float4 f=laughLandmarks();
    float x=laughX(p.x)/(f.y*(.72+.36*amount)), y=(p.z-f.x)/f.y;
    float xx=x*x;
    float mid=-.185*amount+.136*xx;
    float height=.048+.484*amount;
    float v=(y-mid)/height;
    float d=xx+v*v;
    if(d<1.32){
        float edge=smoothstep(.07,.31,amount)*(1-smoothstep(.96,1.32,d));
        float3 lip=viewPose.z==4?float3(.57,.035,.032):float3(.30,.092,.092);
        float3 cavity=float3(.115,.025,.039)+float3(.070,.024,.022)*d;
        float tongue=1-smoothstep(-.65,-.51,v-xx*.63);
        cavity=lerp(cavity,float3(.67,.186,.23),tongue);
        float teeth=smoothstep(.31,.43,v+xx*.34+.04*cos(19*x));
        cavity=lerp(cavity,float3(1,.965,.87)*(.98-.32*xx),teeth);
        c=lerp(c,lerp(cavity,lip,smoothstep(.78,.99,d)),edge);
    }
    float e=(abs(laughX(p.x))-f.w)/f.y, z=(p.z-f.z)/f.y;
    float lid=e*e+z*z*3.5;
    if(lid<.55){
        float squeeze=smoothstep(.26,.61,amount);
        float3 skin=viewPose.z==1?float3(.62,.51,.55):viewPose.z==4?float3(.53,.49,.46):
                    viewPose.z==6?float3(.86,.724,.637):float3(.71,.58,.51);
        float fold=abs(z-.059+.62*e*e);
        skin*=1-.19*smoothstep(.07,.31,abs(z));
        c=lerp(c,skin,(1-smoothstep(.105,.48,lid))*squeeze);
        c=lerp(c,float3(.091,.043,.04),squeeze*(1-smoothstep(.019,.073,fold))*(1-smoothstep(.34,.51,abs(e))));
    }
    return c;
}
)face"
