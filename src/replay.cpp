#include <stage.h>
#include <io.h>
#include <fcntl.h>
#include <cstdio>
#include <cstdlib>
// Reuse the actual follower, pose mapper and renderer with a synthetic pointer.
int wmain(int argc,wchar_t**){
    _setmode(_fileno(stdout),_O_BINARY);
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    Stage s;s.load();
    int id,n,frames,mode;
    float speed;
    while(scanf("%d%d%d%d%f",&id,&n,&frames,&mode,&speed)==5){
        int outfit=id/10;id%=10;
        Follow f;f.start(824,id);f.p.outfit=outfit;f.autoPlay=f.interactions=false;
        int width=8192,height=6000;float mx=2800,my=3200;
        for(int i=0;i<frames;i++){
            float t=float(i)/60;
            float step=speed/60;
            if(mode==0)mx+=step;
            if(mode==1){
                if(t<1.3f)mx+=step;
                else if(t<2.65f)mx-=step;
                else if(t<3.45f)my-=step;
                else if(t<4.32f)my+=step;
            }
            if(mode==2&&t>.3f&&t<1.5f)mx+=step;
            if(mode==9){
                if(t>=.33f&&t<2.64f)mx+=.375f*n/60;
                if(t>=2.64f&&t<3.88f)mx+=1.66667f*n/60;
                if(t>=3.95f&&t<5.46f)mx-=.91f*n/60;
                if(t>=5.55f&&t<6.02f)my-=.92f*n/60;
                if(t>=6.02f&&t<6.5f)my+=.9f*n/60;
            }
            if(mode==3&&i==12)f.play(Act(11));
            if(mode==4&&i==12)f.show(Tease,1);
            if(mode==5)mx-=step;
            if(mode==6)my-=step;
            if(mode==7)my+=step;
            if(mode>=11&&speed<0&&i==0){f.sx=f.web.sx=-1;f.sy=f.web.sy=-1;}
            bool click=(mode>=11&&i==12)||(mode==12&&i==25);
            if(mode==13&&i==18)mx+=5;
            if(mode==13&&i==40)mx+=28;
            if(mode==14&&i<13)mx+=24;
            f.update(1/60.f,mx,my,n,0,0,width,height,click);
            if(mode==8)f.p.yaw=speed;
            if(mode==10){
                f.web.p.upright=0;f.web.p.stride=1;f.web.p.phase=t*16;
                f.web.p.yaw=speed;
            }
            s.paint(f,n,0,0,width,height);
            if(s.draws>2||s.w<=0||s.h<=0||s.x<0||s.y<0||s.x+s.w>width||s.y+s.h>height)return 13;
            int clip=0;
            if(!f.paired()&&!s.line.visible&&s.w==n&&s.h==n)
                for(int j=0;j<n;j++)clip+=!!(s.result[j]|s.result[(n-1)*n+j]|s.result[j*n]|s.result[j*n+n-1]);
            if(f.p.act==Signature||(f.p.tapped&&id==Spider&&s.line.visible)){
                for(int j=0;j<n;j++)clip+=!!(s.canvas[j]|s.canvas[(n-1)*n+j]|s.canvas[j*n]|s.canvas[j*n+n-1]);
            }
            float meta[24]={float(s.w),float(s.h),float(s.x),float(s.y),f.x,f.y,f.p.phase,f.p.stride,f.p.yaw,float(clip),float(f.p.act),f.p.wheel};
            for(int j=0;j<2;j++){
                int k=12+j*6;
                auto store=[&](float x,float y,float z,int code){meta[k+code*3]=x;meta[k+code*3+1]=y;meta[k+code*3+2]=z;};
                if(!specialRig(id)){
                    auto& r=s.pet.rig;int leg=(id?12:16)+3*j,hand=(id?6:10)+j*3;
                    const V* a=id?anchors[skinIndex(id)-1]:rest[0];
                    for(int p=0;p<2;p++){
                        int b=p?hand:leg;V v=r.bones[b].at(a[b]);V q=r.project(v,n);store(q.x,q.y,v.z,p);
                    }
                }else if(id==3){
                    auto& r=s.duo.spider.rig;
                    for(int p=0;p<2;p++){
                        int b=p?(j?31:12):(j?53:49);auto v=r.bones[b].at(r.joint[b]);auto q=r.project(v,n);store(q.x,q.y,v.y,p);
                    }
                }else{
                    auto& r=s.duo.joker.rig;float sign=j?-1:1;
                    for(int p=0;p<2;p++){
                        auto v=p?r.bones[13+j].at({sign*.558f,-.125f,1.143f}):r.bones[11+j].at({sign*.185f,.062f,.079f});
                        store(n*(.5f+.5f*v.x/r.half),n*(.5f-.5f*(v.z-r.centre+.079f*v.y)/r.half),v.z,p);
                    }
                }
            }
            fwrite(meta,4,24,stdout);
            if(argc==1)fwrite(s.result.data(),4,s.w*s.h,stdout);
        }fflush(stdout);
    }
    return 0;
}
