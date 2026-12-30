// Offline benchmark. Build beside the same revision of host.cpp as the app.
#include "host.cpp"
#include <psapi.h>
int wmain(int argc,wchar_t** argv){
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    Gdiplus::GdiplusStartupInput input;ULONG_PTR gdip=0;
    Gdiplus::GdiplusStartup(&gdip,&input,nullptr);
    auto start=Time::now();
    stage.load();follow.start(91,Titan);panelReset();
    Layer buf;buf.fit(ui::W,ui::H);ui::draw(buf.dc,1);GdiFlush();
    auto ms=[](Time::time_point s){return std::chrono::duration<double,std::milli>(Time::now()-s).count();};
    auto memory=[](){
        PROCESS_MEMORY_COUNTERS_EX pm={};pm.cb=sizeof(pm);
        GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&pm,sizeof(pm));
        printf("  ws %.1f MiB private %.1f MiB\n",pm.WorkingSetSize/1048576.,pm.PrivateUsage/1048576.);
    };
    printf("First panel %.1f ms",ms(start));memory();
    if(argc>1){
        FILE* out=_wfopen(argv[1],L"wb");
        for(auto &pic:ui::icons)fwrite(pic.rgba.data(),4,pic.rgba.size(),out);
        fclose(out);
    }
    start=Time::now();
    for(int j=0;j<60;j++){ui::tick(.090f);ui::draw(buf.dc,1);GdiFlush();}
    printf("Panel %.2f ms/frame\n",ms(start)/60);
    for(int a:{Titan,Raccoon,Iron,Spider,Joker,Doctor,Sage}){
        follow.pin(a);follow.p.outfit=1;follow.x=480;follow.y=400;
        start=Time::now();stage.paint(follow,96,0,0,1024,768);
        printf("Actor %d first %.1f ms",a,ms(start));memory();
        for(int n:{96,320}){
            start=Time::now();
            for(int j=0;j<180;j++){follow.p.time=j*.05f;stage.paint(follow,n,0,0,1024,768);}
            printf("%d %.3f ms/frame  ",n,ms(start)/180);
        }
        puts("");
    }
    Gdiplus::GdiplusShutdown(gdip);CoUninitialize();return 0;
}
