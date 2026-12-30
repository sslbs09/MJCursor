#include "stage.h"
#include <io.h>
#include <fcntl.h>
#include <cassert>
int wmain(int argc,wchar_t**argv){
    if(argc<2)return 2;
    _setmode(_fileno(stdout),_O_BINARY);
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    Stage stage;stage.load();
    int n,scene,leader,other,group,frames=0,edge=0;float t;
    while(scanf("%d%d%d%d%d%f",&n,&scene,&leader,&other,&group,&t)==6){
        int w=int(2.60f*n+.8f),h=int(1.90f*n+.8f);
        Follow f;f.select(leader);f.p.outfit=group;f.p.time=8+t;f.x=w*.5f;f.y=h*.55f;f.p.yaw=-.12f;
        if(scene>0&&!f.show(scene,other))return 21;
        f.p.outfit=group;
        if(group==3){f.p.robes=3;f.p.outfit=0;}
        if(scene<0){f.play(Act(-scene));f.p.age=t;if(f.p.act==SixSeven)f.p.yaw=0;}
        if(group==4){f.p.robes=4;f.p.outfit=0;}
        f.age=t;
        if(!scene){
            f.p.stride=1;f.p.brisk=ramp((t-1.02f)*5);
            f.p.dash=ramp((t-2.1f)*5);f.p.phase=7*t+4*std::max(0.f,t-1.02f)+4*std::max(0.f,t-2.1f);
            f.p.yaw=1.03f;
        }
        stage.paint(f,n,0,0,w+2,h+2);
        bool paired=scene>0;
        if((stage.mask!=((1u<<leader)|(paired?(1u<<other):0u)))||stage.draws!=(paired?2u:1u))return 23;
        if(stage.captionX>=0&&(stage.mask!=3||scene!=Tease||stage.draws!=2))return 24;
        if(scene==Tease&&stage.captionIndex!=Phrase(t-.80f).active)return 25;
        if(scene==Fight&&stage.duo.collisions>n*n/140){
            fprintf(stderr,"Collision size=%d outfit=%d t=%.3f area=%d\n",n,group,t,stage.duo.collisions);
            return 26;
        }
        int clip=stage.castClip;
        for(int i=0;i<stage.w*stage.h;i++){
            if(scene!=Fight&&(i<stage.w||i>=stage.w*(stage.h-1)||i%stage.w==0||i%stage.w==stage.w-1)&&stage.result[i])clip++;
        }
        if(clip&&edge++<100)fprintf(stderr,"Clip size=%d scene=%d lead=%d guest=%d look=%d time=%.3f count=%d part=%d\n",n,scene,leader,other,group,t,clip,stage.castClip);
        if(argc==2){
            int meta[]={stage.w,stage.h,stage.x,stage.y};
            fwrite(meta,4,4,stdout);fwrite(stage.result.data(),4,stage.result.size(),stdout);fflush(stdout);
        }
        frames++;
    }
    fprintf(stderr,"%d single/pair frames, %d clipped, WARP %d, MSAA %d\n",frames,edge,stage.warp(),stage.pet.samples);
    return edge>0;
}
