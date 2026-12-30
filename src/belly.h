R"belly(
// Torso-local volume. A broad central patch moves both hands without
// stretching individual fingers, then fades through the sleeves and hips.
float palmShade(float3 contact){
    float r=dot(contact.xy,contact.xy);
    return 1-contact.z*(.25*exp2(-r*1.32)+.22*(1-smoothstep(.37,1.03,r)));
}
void bellyPulse(inout float3 p,inout float3 n,float torso,float hand,out float3 contact){
    contact=0;
    if(abCenter.w<=0)return;
    float3 v=p-abCenter.xyz;
    float3 dist=float3(dot(v,abRight.xyz),dot(v,abUp.xyz),dot(v,abOut.xyz));
    float3 size=float3(abRight.w,abUp.w,abOut.w);
    float3 q=dist/size;
    float close=smoothstep(.59,.998,abCenter.w);
    contact.xy=(float2(abs(q.x),q.y)-abGrip.xy)/abGrip.zw;
    contact.z=torso*close*smoothstep(-.81,-.19,q.z);
    // Curl the fingertips toward the cloth. Leave the palm heel at the sleeve.
    if(hand>0){
        float tip=1-smoothstep(.02,.58,abs(contact.x+1));
        float outer=smoothstep(.11,.94,contact.x);
        float adjust=abMove.w*(.41-.91*tip-1.13*outer);
        p+=abOut.xyz*(close*hand*adjust*abOut.w);
    }
    float3 u=saturate((float3(abs(q.x),abs(q.y),-q.z)-float3(.38,.155,.185))/float3(.963,.994,.951));
    float3 weight=1-u*u*(3-2*u);
    float w=weight.x*weight.y*weight.z;
    if(w<=0)return;
    float3 delta=abRight.xyz*(dist.x*abMove.x)+abUp.xyz*abMove.y+abOut.xyz*abMove.z;
    p+=w*delta;

    // Inverse-transpose of the local displacement gradient for moving highlights.
    float3 df=6*u*(u-1)*float3(weight.y*weight.z,weight.x*weight.z,weight.x*weight.y)
             *float3(sign(q.x),sign(q.y),-1)/(float3(.963,.994,.951)*size);
    float3 gradient=abRight.xyz*df.x+abUp.xyz*df.y+abOut.xyz*df.z;
    float slope=w*abMove.x/(1+w*abMove.x);
    n-=abRight.xyz*(slope*dot(abRight.xyz,n));
    gradient-=abRight.xyz*(slope*dot(abRight.xyz,gradient));
    n-=gradient*(dot(n,delta)/max(.32,1+dot(gradient,delta)));
}
)belly"
