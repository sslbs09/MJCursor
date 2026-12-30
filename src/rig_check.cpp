#include "stage.h"
#include <io.h>
#include <fcntl.h>
#include <cassert>
int wmain(int argc,wchar_t** argv){
    if(argc<2)return 1;
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    _setmode(_fileno(stdout),_O_BINARY);
    auto mesh=glb::read(argv[1]);
    auto& sk=mesh.skeleton;
    int count[16]{};
    for(auto& v:mesh.vertices){
        float w=0;
        for(int j=0;j<4;j++){
            if(v.bone[j]>15||!std::isfinite(v.weight[j])||v.weight[j]<0)return 2;
            w+=v.weight[j];if(v.weight[j]>.15f)count[v.bone[j]]++;
        }
        if(fabsf(w-1)>.0001f)return 3;
    }
    fprintf(stderr,"binding %d | vertices %zu | radius %.3f\n",int(sk.binding),mesh.vertices.size(),sk.span);
    for(int i=1;i<=15;i++){
        auto a=sk.rest[i];fprintf(stderr,"%d  %.3f %.3f %.3f  %d\n",i,a.x,a.y,a.z,count[i]);
        if(sk.binding&&!count[i])return 4;
    }
    if(!sk.binding)return 5;
    Stage stage;stage.load();stage.pet.uploadGuest(mesh);
    bool check=argc>2;int total=0,errors=0;
    int n,scene,driver,other;float t;
    while(scanf("%d%d%d%d%f",&n,&scene,&driver,&other,&t)==5){
        int w=int(2.6f*n),h=int(1.9f*n);
        Follow f;f.start(91,driver);f.useModel(driver,true);f.p.time=t+4;f.p.yaw=-.148f;f.x=w*.5f;f.y=h*.5f;
        if(scene>0&&!f.show(scene,other))return 6;
        if(scene<0){f.play(Act(-scene));f.p.age=t;}
        if(!scene){
            f.p.stride=1;f.p.phase=7*t;f.p.yaw=.82f;f.p.brisk=ramp((t-1)*4);f.p.dash=ramp((t-2)*4);
        }
        f.age=t;
        stage.paint(f,n,0,0,w,h);
        if(stage.draws!=(scene>0?2:1)||stage.mask!=((1u<<Actors)|(scene>0?1u<<other:0)))return 7;
        int filled=0;bool bad=stage.castClip;
        for(int i=0;i<int(stage.result.size());i++){
            if((stage.result[i]>>24)>100)++filled;
            if((i<stage.w||i>=stage.w*(stage.h-1)||i%stage.w==0||i%stage.w==stage.w-1)&&stage.result[i])bad=true;
        }
        if(filled<n*n*.014f||bad){
            if(errors++<10)fprintf(stderr,"edge %d scene %d driver %d partner %d t %.3f filled %d\n",n,scene,driver,other,t,filled);
        }
        if(!check){
            int meta[]={stage.w,stage.h,stage.x,stage.y};
            fwrite(meta,4,4,stdout);fwrite(stage.result.data(),4,stage.result.size(),stdout);fflush(stdout);
        }
        ++total;
    }
    fprintf(stderr,"frames %d, bad %d\n",total,errors);
    return errors?9:0;
}
