#pragma once
// Own the previous apps' single-instance slots until MJCursor exits.
// Switching is initiated only by a user-confirmed interactive launch.
inline bool reserveLegacySlots(){
    constexpr const wchar_t* classes[]={L"MJ.Cursor.09.Tray",L"MJ.Cursor.08.Tray",L"Five.Cursor.07.Tray",L"Five.Cursor.06.Tray",L"J67.Duo.Tray",L"Pair.Cursor.05.Tray",L"Pair.Cursor.04.Tray",L"Trio.Cursor.03.Tray",L"MJ.Spider.Tray",L"J67.Clown.Tray"};
    std::vector<HWND> current;
    for(auto name:classes)if(auto h=FindWindowW(name,nullptr))current.push_back(h);
    if(!current.empty()){
        if(MessageBoxW(nullptr,tr(L"检测到旧版桌宠。要先正常退出旧版，再启动七人随行吗？\n选择“否”会保留旧版并取消本次启动。",L"Close the previous desktop pet and launch MJ Universe?\nChoose No to keep the previous version running."),title(),MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return false;
        for(auto old:current)PostMessageW(old,WM_CLOSE,0,0);
    }
    static std::vector<std::unique_ptr<void,decltype(&CloseHandle)>> locks;
    for(auto name:{L"Local\\MJ.Cursor.09",L"Local\\MJ.Cursor.08",L"Local\\Five.Cursor.07",L"Local\\Five.Cursor.06",L"Local\\J67.DuoCursor.01",L"Local\\Trio.Cursor.03.01",L"Local\\MJ.FatSpiderCursor.01",L"Local\\J67.ClownCursor.01"}){
        bool ready=false;
        for(int i=0;i<60&&!ready;i++){
            HANDLE h=CreateMutexW(nullptr,FALSE,name);
            if(!h)break;
            if(GetLastError()!=ERROR_ALREADY_EXISTS){
                locks.emplace_back(h,CloseHandle);ready=true;break;
            }
            CloseHandle(h);Sleep(50);
        }
        if(!ready){
            MessageBoxW(nullptr,tr(L"旧版仍在运行。请从旧版托盘退出后重试。",L"Exit the previous version from the system tray and try again."),title(),MB_OK|MB_ICONINFORMATION);
            return false;
        }
    }
    return true;
}
