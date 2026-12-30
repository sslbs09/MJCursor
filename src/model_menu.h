// One local GLB slot, independent of the built-in cast and wardrobe.
Str modelPath;
int previousPin=-1;
Str modelName(){
    Str file=modelPath.substr(modelPath.find_last_of(L"\\/")+1);
    if(file.size()>4)file.resize(file.size()-4);
    if(file.size()>14)file.resize(13),file+=L"…";
    return file;
}
Str guestLabel(int action){
    if(action==Spin)return tr(L"转圈",L"Spin");
    if(action==Bow)return tr(L"鞠躬",L"Bow");
    if(action==Groove)return tr(L"摇摆",L"Sway");
    return tr(L"弹跳",L"Hop");
}
void config(bool save);
void panelReset();
extern bool panelOpen;
extern HWND mainWindow;
void inform(Text zh,Text en,UINT icon=MB_ICONINFORMATION){
    menuOpen=true;
    MessageBoxW(panelOpen?mainWindow:host,tr(zh,en),title(),MB_OK|icon);
    menuOpen=false;
}
void guide(){
    Str file=dir+L"guide.html";
    if(GetFileAttributesW(file.c_str())!=INVALID_FILE_ATTRIBUTES&&
       (INT_PTR)ShellExecuteW(panelOpen?mainWindow:host,L"open",file.c_str(),nullptr,dir.c_str(),SW_SHOWNORMAL)>32)return;
    inform(L"导入直立 T 姿或 A 姿的本地 GLB，选择「绑定与动作模板」。人形可使用双人互动。非人形可选「只做整体跟随」。完整教程请将压缩包内 guide.html 放回程序旁。",
           L"Import a T-pose or A-pose GLB and open Rig and moves. Humanoids can join duos. Use Rigid motion only for other models. Keep guide.html beside the app for the illustrated guide.");
}
// The legacy INI is ANSI. Encode UTF-16 code units losslessly even on non-Chinese systems.
Str encodePath(const Str& path){
    Str s;for(wchar_t c:path)for(int b=12;b>=0;b-=4)s+=L"0123456789ABCDEF"[(c>>b)&15];return s;
}
Str savedPath(){
    wchar_t buf[8196]{};
    UINT n=GetPrivateProfileStringW(L"Model",L"Path16",L"",buf,8196,profile.c_str());
    if(n%4||n>8192)return {};
    Str path;
    for(UINT j=0;j<n;j+=4){
        unsigned v=0;
        for(int k=0;k<4;k++){
            auto p=wcschr(L"0123456789ABCDEF",buf[j+k]);if(!p)return {};
            v=v*16+unsigned(buf[j+k]<=L'9'?buf[j+k]-L'0':buf[j+k]-L'A'+10);
        }
        if(!v)return {};
        path+=wchar_t(v);
    }
    return path;
}
bool canDrive(int actor){return actor==Titan||actor==Iron||actor==Doctor||actor==Sage;}
Text bindingLabel(){
    auto binding=stage.pet.guest.skeleton.binding;
    if(binding==glb::SourceSkin)return tr(L"沿用原骨骼",L"Mapped rig");
    if(binding==glb::AutoSkin)return tr(L"已自动绑骨",L"Auto-rigged");
    return stage.pet.guest.mode==glb::Rigid?tr(L"整体跟随",L"Rigid motion"):tr(L"未识别人形 · 整体跟随",L"No humanoid detected · Rigid");
}
bool importFile(const Str& path,bool report=true,int turn=0,glb::Mode mode=glb::Auto,int driver=Iron){
    if(!canDrive(driver))driver=Iron;
    HCURSOR old=report?SetCursor(LoadCursorW(nullptr,IDC_WAIT)):nullptr;
    glb::Error error=glb::Invalid;
    try{
        if(path.size()<7||path.size()>2048||path[1]!=L':'||path[2]!=L'\\'||path.find(L':',2)!=Str::npos||
           _wcsicmp(path.c_str()+path.size()-4,L".glb")||GetDriveTypeW(path.substr(0,3).c_str())==DRIVE_REMOTE)throw glb::File;
        auto mesh=glb::read(path,turn,mode);
        auto& renderer=stage.pet;
        auto prior=std::move(renderer.guest);
        try{
            renderer.uploadGuest(mesh);renderer.guest.turn=turn&3;renderer.guest.mode=mode;
            // Reject empty or fully cut-out meshes before changing the active pet.
            Pose p;p.actor=driver;p.guest=true;p.bound=mesh.skeleton.binding!=glb::Unbound;
            Pixel probe[96*96];bool visible=false;
            for(int i=0;i<4&&!visible;i++){
                p.yaw=i*1.92f;renderer.paint(p,96,probe);
                visible=std::count_if(std::begin(probe),std::end(probe),[](Pixel c){return c>>24;})>=5;
            }
            if(!visible)throw glb::NoMesh;
        }catch(...){renderer.guest=std::move(prior);throw;}
        if(!follow.p.guest)previousPin=follow.pinned;
        modelPath=path;follow.useModel(driver,mesh.skeleton.binding!=glb::Unbound);hidden=false;
        if(panelOpen)panelReset();
        if(report)SetCursor(old);
        return true;
    }catch(glb::Error e){error=e;}catch(const std::exception&){error=glb::Invalid;}
    if(report){
        SetCursor(old);
        if(error==glb::File)inform(L"无法读取本地 .glb 文件，请检查文件位置。",L"Cannot open this local .glb file. Check its location.",MB_ICONWARNING);
        else if(error==glb::Size)inform(L"模型过大。请控制在 96 MiB、50 万顶点、80 万三角面以内，精简节点和材质。",L"Reduce the model to 96 MiB, 500k vertices and 800k triangles or less. Simplify nodes and materials.",MB_ICONWARNING);
        else if(error==glb::Texture)inform(L"请使用内嵌 PNG 或 JPEG 颜色贴图和第一套 UV，单边不超过 4096，总像素不超过 3200 万。",L"Use embedded PNG or JPEG base colors and UV0. Max 4096 per side and 32 MP total.",MB_ICONWARNING);
        else if(error==glb::NoMesh)inform(L"找不到可见的三角面，请检查默认场景和不透明度。",L"No visible triangles. Check the default scene and opacity.",MB_ICONWARNING);
        else inform(L"无法读取此模型。请从 Blender 导出标准 GLB 2.0，关闭压缩，使用三角网格和内嵌 PNG 或 JPEG。",L"Cannot load this model. Export uncompressed GLB 2.0 with triangle meshes and embedded PNG or JPEG.",MB_ICONWARNING);
    }
    return false;
}
bool loadPrevious(bool report){
    int turn=GetPrivateProfileIntW(L"Model",L"Turn",0,profile.c_str());
    int mode=GetPrivateProfileIntW(L"Model",L"Rig",0,profile.c_str());
    int driver=GetPrivateProfileIntW(L"Model",L"Driver",Iron,profile.c_str());
    return importFile(modelPath,report,turn,glb::Mode(std::clamp(mode,0,2)),driver);
}
bool chooseFile(){
    wchar_t name[2049]{};
    OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=panelOpen?mainWindow:host;
    of.lpstrFilter=L"glTF Binary (*.glb)\0*.glb\0\0";
    of.lpstrTitle=tr(L"导入本地 GLB 模型",L"Import local GLB model");
    of.lpstrFile=name;of.nMaxFile=2049;
    of.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
    menuOpen=true;BOOL ok=GetOpenFileNameW(&of);menuOpen=false;
    return ok&&importFile(name);
}
