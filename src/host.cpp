#include "stage.h"
#include "smoke.h"
#include <shellapi.h>
#include <commdlg.h>
#include <shellscalingapi.h>
#include <chrono>
#include <memory>
#include <cwchar>
#include <objidl.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <windowsx.h>
namespace {
using Time=std::chrono::steady_clock;
constexpr UINT TRAY=WM_APP+23;
enum Menu{Hide=101,Gesture,Exit,Automatic,Social,Shuffle,Next,Swing,ChangeLook,OpenPanel,LangCN,LangEN,TryTap,
        PickAction,PickPair,PickLaugh,PickSize,PickLead,PickLang,ImportGLB,LoadLast,Guide,Turn,PickModel,DefaultPet,PickRig,AutoRig,HumanRig,RigidRig,Template=136,Lead=150,Scene=160,Actions=220,Sizes=300};
static_assert(Scene+Shows*Actors<=Actions);
#include "locale_ui.h"
constexpr int sizes[]={96,144,192,240,320,64,80,48,56,72,112,128,160};
constexpr int sizeOrder[]={7,8,5,9,6,0,10,11,1,12,2,3,4};
constexpr int sizeCount=sizeof(sizes)/sizeof(*sizes);
struct Layer{
    HDC dc=nullptr;
    HBITMAP bitmap=nullptr;
    HGDIOBJ old=nullptr;
    Pixel* data=nullptr;
    int width=0,height=0;
    void fit(int w,int h){
        if(w==width&&h==height)return;
        clear();
        BITMAPINFO b={};b.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
        dc=CreateCompatibleDC(nullptr);
        bitmap=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&data,nullptr,0);
        if(!bitmap||!dc)throw std::runtime_error("Cannot create alpha surface");
        old=SelectObject(dc,bitmap);width=w;height=h;
    }
    bool show(HWND h,int x,int y,float opacity){
        POINT pt{x,y},from{};
        SIZE sz{width,height};
        BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(lroundf(255*opacity)),AC_SRC_ALPHA};
        return UpdateLayeredWindow(h,nullptr,&pt,&sz,dc,&from,0,&blend,ULW_ALPHA);
    }
    void clear(){
        if(dc&&old)SelectObject(dc,old);
        if(bitmap)DeleteObject(bitmap);
        if(dc)DeleteDC(dc);
        dc=nullptr;old=bitmap=nullptr;width=height=0;
    }
    ~Layer(){clear();}
};
std::wstring dir,profile;
Stage stage;
Follow follow;
Layer layer;
HWND host,pet;
NOTIFYICONDATAW tray{};
bool pendingPress=false,wakeMovement=false;
bool running=true,hidden=false,gestures=true,wasPressed=false,menuOpen=false;
int sizeID=0;
UINT taskbar;
void notify(){
    Shell_NotifyIconW(NIM_ADD,&tray);
}
#include "model_menu.h"
void config(bool save){
    if(save){
        WritePrivateProfileStringW(L"Model",L"Active",follow.p.guest?L"1":L"0",profile.c_str());
        if(follow.p.guest){
            WritePrivateProfileStringW(L"Model",L"Path16",encodePath(modelPath).c_str(),profile.c_str());
            WritePrivateProfileStringW(L"Model",L"Rig",std::to_wstring(stage.pet.guest.mode).c_str(),profile.c_str());
            WritePrivateProfileStringW(L"Model",L"Driver",std::to_wstring(follow.p.actor).c_str(),profile.c_str());
            WritePrivateProfileStringW(L"Model",L"Turn",std::to_wstring(stage.pet.guest.turn).c_str(),profile.c_str());
        }
        WritePrivateProfileStringW(L"Pet",L"TerraceLooks",std::to_wstring(follow.p.robes).c_str(),profile.c_str());
        WritePrivateProfileStringW(L"Pet",L"Language",english?L"en":L"zh",profile.c_str());
        WritePrivateProfileStringW(L"Pet",L"Pin",std::to_wstring((follow.p.guest?previousPin:follow.pinned)+1).c_str(),profile.c_str());
        WritePrivateProfileStringW(L"Pet",L"Swing",follow.web.swingOn?L"1":L"0",profile.c_str());
        WritePrivateProfileStringW(L"Pet",L"Social",follow.interactions?L"1":L"0",profile.c_str());
        WritePrivateProfileStringW(L"Pet",L"Auto",follow.autoPlay?L"1":L"0",profile.c_str());
        WritePrivateProfileStringW(L"Pet",L"Size",std::to_wstring(sizeID).c_str(),profile.c_str());
        WritePrivateProfileStringW(L"Pet",L"Gesture",gestures?L"1":L"0",profile.c_str());
    }else{
        int saved=GetPrivateProfileIntW(L"Pet",L"Pin",0,profile.c_str());
        LARGE_INTEGER stamp;QueryPerformanceCounter(&stamp);
        follow.start(stamp.LowPart^GetTickCount()^GetCurrentProcessId(),saved>=1&&saved<=Actors?saved-1:-1);
        follow.p.robes=GetPrivateProfileIntW(L"Pet",L"TerraceLooks",0,profile.c_str())&7u;
        follow.web.swingOn=GetPrivateProfileIntW(L"Pet",L"Swing",1,profile.c_str())!=0;
        follow.interactions=GetPrivateProfileIntW(L"Pet",L"Social",1,profile.c_str())!=0;
        follow.autoPlay=GetPrivateProfileIntW(L"Pet",L"Auto",1,profile.c_str())!=0;
        sizeID=std::clamp((int)GetPrivateProfileIntW(L"Pet",L"Size",6,profile.c_str()),0,sizeCount-1);
        gestures=GetPrivateProfileIntW(L"Pet",L"Gesture",1,profile.c_str())!=0;
    }
}
#include "controls.h"
#include "panel.h"
#include "panel_test.h"
LRESULT CALLBACK ownerProc(HWND w,UINT m,WPARAM a,LPARAM b){
    // Wheel input does not change GetCursorPos. Read just its direction
    // without capturing the pointer or suppressing the foreground scroll.
    if(m==WM_INPUT&&!panelOpen&&!hidden&&!menuOpen){
        RAWINPUT input{};UINT len=sizeof(input);
        if(GetRawInputData((HRAWINPUT)b,RID_INPUT,&input,&len,sizeof(RAWINPUTHEADER))==sizeof(input)
           &&input.header.dwType==RIM_TYPEMOUSE){
            if(input.data.mouse.lLastX||input.data.mouse.lLastY)wakeMovement=true;
            // Retain a quick down/up between two idle frames.
            USHORT flags=input.data.mouse.usButtonFlags;
            if(flags&RI_MOUSE_LEFT_BUTTON_UP)wasPressed=false;
            if(gestures&&(flags&RI_MOUSE_LEFT_BUTTON_DOWN)&&!wasPressed)pendingPress=true;
            if(flags&RI_MOUSE_WHEEL){wakeMovement=true;pendingPress=false;follow.scroll(static_cast<SHORT>(input.data.mouse.usButtonData));}
        }
    }
    if(m==TRAY&&b==WM_RBUTTONUP){menu();return 0;}
    if(m==TRAY&&b==WM_LBUTTONUP){openPanel();return 0;}
    if(m==WM_APP+24){openPanel();return 0;}
    if(m==WM_CLOSE||m==WM_ENDSESSION){running=false;return 0;}
    if(taskbar&&m==taskbar){notify();return 0;}
    return DefWindowProcW(w,m,a,b);
}
LRESULT CALLBACK petProc(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    return DefWindowProcW(w,m,a,b);
}
#include "legacy.h"
int run(bool scoutPreview,bool rigPreview){
    auto lock=CreateMutexW(nullptr,FALSE,L"Local\\MJ.Cursor.10");
    if(!lock)return 3;
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        if(auto prev=FindWindowW(L"MJ.Cursor.10.Tray",nullptr))PostMessageW(prev,WM_APP+24,0,0);
        CloseHandle(lock);return 0;
    }
    if(!reserveLegacySlots())return 0;
    config(false);stage.load();
    modelPath=savedPath();
    if(rigPreview){
        if(!importFile(dir+L"星航员.glb",false)||!follow.p.bound)throw std::runtime_error("Missing rig demo");
    }else if(scoutPreview){
        follow.pin(Raccoon);
        follow.p.robes=(follow.p.robes&2u)|4u;
    }else if(GetPrivateProfileIntW(L"Model",L"Active",0,profile.c_str())&&
        !loadPrevious(false)){
        WritePrivateProfileStringW(L"Model",L"Active",L"0",profile.c_str());
        inform(L"上次的 GLB 无法打开，已恢复内置角色。可在菜单中重新导入。",L"The previous GLB is unavailable. The built-in pet has been restored. You can import again.");
    }
    HINSTANCE inst=GetModuleHandleW(nullptr);
    WNDCLASSW cl={};cl.hInstance=inst;cl.lpfnWndProc=ownerProc;cl.lpszClassName=L"MJ.Cursor.10.Tray";
    cl.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));
    RegisterClassW(&cl);
    host=CreateWindowExW(WS_EX_TOOLWINDOW,cl.lpszClassName,title(),WS_POPUP,0,0,0,0,nullptr,nullptr,inst,nullptr);
    cl.lpfnWndProc=petProc;cl.lpszClassName=L"MJ.Cursor.10.Layer";RegisterClassW(&cl);
    pet=CreateWindowExW(WS_EX_TRANSPARENT|WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,
        cl.lpszClassName,title(),WS_POPUP,0,0,0,0,nullptr,nullptr,inst,nullptr);
    if(!host||!pet)throw std::runtime_error("Cannot create pet window");
    RAWINPUTDEVICE mouse{1,2,RIDEV_INPUTSINK,host};
    wheelAvailable=RegisterRawInputDevices(&mouse,1,sizeof(mouse))!=FALSE;
    tray.cbSize=sizeof tray;tray.hWnd=host;tray.uID=23;tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;tray.uCallbackMessage=TRAY;
    tray.hIcon=cl.hIcon;wcscpy_s(tray.szTip,title());
    taskbar=RegisterWindowMessageW(L"TaskbarCreated");notify();updateTitle();
    openPanel();
    if(rigPreview){rigShowcase=true;demoPlay(Scene+Shows*Raccoon+Pass);}
    auto last=Time::now(),due=last;
    HMONITOR screen=nullptr;MONITORINFO mon{};mon.cbSize=sizeof mon;
    UINT dpi=96;int cycle=0;
    wasPressed=GetAsyncKeyState(VK_LBUTTON)<0;
    while(running){
        MSG msg;
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT){running=false;break;}
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        if(!running)break;
        if(panelOpen||hidden){
            MsgWaitForMultipleObjectsEx(0,nullptr,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            last=due=Time::now();continue;
        }
        auto now=Time::now();
        if(pendingPress||(wakeMovement&&follow.quiet>1.f))due=now;
        wakeMovement=false;
        if(now<due){
            DWORD ms=(DWORD)std::max(1LL,std::chrono::duration_cast<std::chrono::milliseconds>(due-now).count());
            MsgWaitForMultipleObjectsEx(0,nullptr,ms,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            continue;
        }
        POINT cur;
        if(hidden||!GetCursorPos(&cur)){
            pendingPress=false;
            if(IsWindowVisible(pet))ShowWindow(pet,SW_HIDE);
            due=now+std::chrono::milliseconds(120);continue;
        }
        HMONITOR monitor=MonitorFromPoint(cur,MONITOR_DEFAULTTONEAREST);
        if(screen!=monitor||(++cycle%60)==0){
            if(!GetMonitorInfoW(monitor,&mon))throw std::runtime_error("Monitor unavailable");
            UINT dy=96;if(FAILED(GetDpiForMonitor(monitor,MDT_EFFECTIVE_DPI,&dpi,&dy)))dpi=96;
            screen=monitor;
        }
        RECT b=mon.rcWork;
        int n=std::min<int>({MulDiv(sizes[sizeID],dpi,96),int(b.right-b.left),int(b.bottom-b.top),960});
        bool press=GetAsyncKeyState(VK_LBUTTON)<0;
        float dt=std::chrono::duration<float>(now-last).count();
        follow.update(dt,cur.x,cur.y,n,b.left,b.top,b.right,b.bottom,
                      gestures&&(pendingPress||(press&&!wasPressed)),dpi/96.f);
        pendingPress=false;
        last=now;wasPressed=press;
        if(press){follow.quiet=0;if(follow.scene)follow.play(None);}
        stage.paint(follow,n,b.left,b.top,b.right,b.bottom);
        layer.fit(stage.w,stage.h);
        memcpy(layer.data,stage.result.data(),stage.result.size()*sizeof(Pixel));
        if(!layer.show(pet,stage.x,stage.y,follow.opacity()))throw std::runtime_error("Layered window failed");
        if(!IsWindowVisible(pet))ShowWindow(pet,SW_SHOWNOACTIVATE);
        int period=(!follow.scene&&!follow.fade&&follow.p.act==None&&follow.quiet>1.f)?64:(follow.paired()?23:16);
        if(stage.warp())period=std::max(period,33);
        due=std::max(now,due)+std::chrono::milliseconds(period);
    }
    Shell_NotifyIconW(NIM_DELETE,&tray);if(mainWindow)DestroyWindow(mainWindow);DestroyWindow(pet);DestroyWindow(host);CloseHandle(lock);return 0;
}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);
    dir=std::wstring(path).substr(0,std::wstring(path).find_last_of(L'\\')+1);
    profile=dir+L"MJCursor.ini";
    int result=1;
    bool panels=wcscmp(args,L"--panel-test")==0;
    bool test=wcscmp(args,L"--self-test")==0||panels;
    Gdiplus::GdiplusStartupInput input;ULONG_PTR gdip=0;
    if(Gdiplus::GdiplusStartup(&gdip,&input,nullptr)!=Gdiplus::Ok)return 106;
    if(!test){
        wchar_t lang[12]{};
        GetPrivateProfileStringW(L"Pet",L"Language",L"zh",lang,12,profile.c_str());
        english=wcscmp(lang,L"en")==0;
    }
    try{result=panels?panelTest():test?smoke():run(wcscmp(args,L"--preview-scout")==0,wcscmp(args,L"--preview-rig")==0);}
    catch(std::exception& e){
        if(tray.hWnd)Shell_NotifyIconW(NIM_DELETE,&tray);
        if(FILE* f=_wfopen((dir+L"startup-error.txt").c_str(),L"wb")){fputs(e.what(),f);fclose(f);}
        if(!test)MessageBoxW(nullptr,tr(L"启动失败。请查看程序旁的 startup-error.txt。",L"Startup failed. See startup-error.txt next to the app."),title(),MB_OK|MB_ICONERROR);
    }
    Gdiplus::GdiplusShutdown(gdip);CoUninitialize();return result;
}
