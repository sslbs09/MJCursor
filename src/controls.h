#pragma once
HWND mainWindow{};
bool panelOpen=false,wheelAvailable=true,rigShowcase=false;
void openPanel();
void panelReset();
void closePanel();
void demoPlay(int id);
bool on(int id){
    switch(id){
        case Swing:return follow.web.swingOn;
        case Social:return follow.interactions;
        case Automatic:return follow.autoPlay;
        case Gesture:return gestures;
        case Shuffle:return follow.pinned<0;
    }
    return false;
}
void updateTitle(){
    stage.caption.language(english);
    if(mainWindow)SetWindowTextW(mainWindow,title());
    if(host){
        SetWindowTextW(host,title());SetWindowTextW(pet,title());
        Str tip=title();
        if(!wheelAvailable)tip+=tr(L"（滚轮不可用）",L" (wheel unavailable)");
        wcscpy_s(tray.szTip,tip.c_str());
        Shell_NotifyIconW(NIM_MODIFY,&tray);
    }
}
void command(int id){
    if(!id)return;
    rigShowcase=false;
    pendingPress=false;
    int lead=follow.p.actor;
    bool refresh=false,save=false;
    if(id==Guide){guide();return;}
    if(id==ImportGLB||id==LoadLast){
        bool ok=id==ImportGLB?chooseFile():loadPrevious(true);
        if(ok){config(true);if(!panelOpen)openPanel();else InvalidateRect(mainWindow,nullptr,FALSE);}
        wasPressed=GetAsyncKeyState(VK_LBUTTON)<0;pendingPress=false;return;
    }
    if(follow.p.guest&&(id==Turn||(id>=AutoRig&&id<=RigidRig))){
        const auto& g=stage.pet.guest;
        save=importFile(modelPath,true,(g.turn+(id==Turn))&3,id==Turn?g.mode:glb::Mode(id-AutoRig),lead);
    }
    if(follow.p.bound&&canDrive(id-Template)){
        follow.useModel(id-Template,true);refresh=save=true;
    }
    if(follow.p.guest&&(id==Next||id==Shuffle||id==DefaultPet||(id>=Lead&&id<Lead+Actors))){
        if(previousPin>=0)follow.pin(previousPin);else follow.next();
        if(id==Shuffle||id==DefaultPet){
            if(id==Shuffle&&follow.pinned>=0)follow.next();
            id=0;
        }
        lead=follow.p.actor;
        stage.pet.guest=Renderer::Guest{};
        refresh=save=true;
    }
    if(id==OpenPanel){openPanel();return;}
    if(id==Exit){running=false;return;}
    if(id==Hide){
        hidden=!hidden;follow.valid=false;
        if(hidden)ShowWindow(pet,SW_HIDE);
    }
    if(id==LangCN||id==LangEN){english=id==LangEN;updateTitle();save=true;}
    if(id==Next||id==Shuffle){
        if(id==Shuffle&&follow.pinned<0)follow.pin(lead);else follow.next();
        refresh=save=true;
    }
    if(id>=Lead&&id<Lead+Actors){
        int selected=id-Lead;
        if(lead==selected){follow.pinned=lead;follow.cast.left=0;}
        else follow.pin(selected);
        refresh=save=true;
    }
    if(id==ChangeLook&&wardrobeLead(lead)){
        if(lead==Raccoon)follow.p.robes=(follow.p.robes&2u)|(follow.p.dressed()?4u:follow.p.scout()?0u:1u);
        else follow.p.robes^=1u<<lead;
        follow.valid=false;refresh=save=true;
    }
    if(id==ChangeLook&&lead==Spider){follow.dress();follow.valid=false;refresh=true;}
    if(id>=Sizes&&id<Sizes+sizeCount){sizeID=id-Sizes;save=true;}
    if(id==Swing){follow.web.swingOn=!follow.web.swingOn;save=true;}
    if(id==Social){follow.interactions=!follow.interactions;save=true;}
    if(id==Gesture){gestures=!gestures;save=true;}
    if(id==Automatic){follow.autoPlay=!follow.autoPlay;save=true;}
    if(refresh){
        hidden=false;follow.play(None);
        if(panelOpen)panelReset();
    }
    if(save)config(true);
    if((id>=Scene&&id<Scene+Shows*Actors)||(id>Actions&&id<Actions+Count)||id==TryTap){
        if(panelOpen)demoPlay(id);
        else{
            hidden=false;follow.valid=false;
            if(id>=Scene&&id<Scene+Shows*Actors)follow.show((id-Scene)%Shows,(id-Scene)/Shows);
            else if(id==TryTap){
                POINT pt{};GetCursorPos(&pt);follow.play(None);follow.react(pt.x,pt.y,1);
            }else if(hasAction(lead,id-Actions))follow.play(Act(id-Actions));
        }
    }
    if(panelOpen&&mainWindow)InvalidateRect(mainWindow,nullptr,FALSE);
    wasPressed=GetAsyncKeyState(VK_LBUTTON)<0;
}
void add(HMENU menu,int id,const Str& name,bool checked=false){
    AppendMenuW(menu,MF_STRING|(checked?MF_CHECKED:0),id,name.c_str());
}
void separator(HMENU m){AppendMenuW(m,MF_SEPARATOR,0,nullptr);}
void sub(HMENU m,HMENU child,const Str& name){AppendMenuW(m,MF_POPUP,(UINT_PTR)child,name.c_str());}
HMENU options(int type){
    int lead=follow.p.actor;
    HMENU m=CreatePopupMenu();
    if(type==PickRig){
        auto mode=stage.pet.guest.mode;
        add(m,AutoRig,tr(L"自动识别",L"Detect automatically"),mode==glb::Auto);
        add(m,HumanRig,tr(L"尝试人形绑定",L"Try humanoid rig"),mode==glb::Human);
        add(m,RigidRig,tr(L"只做整体跟随",L"Rigid motion only"),mode==glb::Rigid);
        if(follow.p.bound){
            separator(m);
            for(int a:{Titan,Iron,Doctor,Sage})add(m,Template+a,Str(actorName(a))+L"  ·  "+signature(a),lead==a);
        }
    }else if(type==PickModel){
        add(m,ImportGLB,tr(L"导入 GLB…",L"Import GLB…"));
        if(!modelPath.empty())add(m,LoadLast,Str(tr(L"上次导入  ·  ",L"Last model  ·  "))+modelName(),follow.p.guest);
        if(follow.p.guest)sub(m,options(PickRig),tr(L"绑定与动作模板",L"Rig and moves"));
        if(follow.p.guest)add(m,DefaultPet,tr(L"恢复内置角色",L"Restore built-in pet"));
        add(m,Guide,tr(L"导入教程",L"Import guide"));
    }else if(type==PickAction&&follow.p.guest&&!follow.p.bound){
        for(int id:{Hop,Spin,Bow,Groove})add(m,Actions+id,guestLabel(id));
    }else if(type==PickAction){
        add(m,Actions+Laugh,moveLabel(lead,Laugh));
        if(lead!=Joker)add(m,TryTap,signature(lead));
        add(m,Actions+SixSeven,moveLabel(lead,SixSeven));separator(m);
        for(int i=1;i<repertoire(lead)&&i<SixSeven;i++)
            if(!(lead==Joker&&i==Groove))add(m,Actions+i,moveLabel(lead,i));
    }else if(type==PickPair||type==PickLaugh){
        for(int skit=Shows-1;skit>=Pass;skit--){
            if((type==PickLaugh)!=(skit==LaughPair))continue;
            for(int partner=0;partner<Actors;partner++)if(follow.allows(partner,skit))
                add(m,Scene+Shows*partner+skit,skit==LaughPair?Str(actorName(partner)):Str(duetName(skit))+L"   ·   "+actorName(partner));
        }
    }else if(type==PickSize){
        for(int i:sizeOrder)add(m,Sizes+i,std::to_wstring(sizes[i])+L" px",sizeID==i);
    }else if(type==PickLead){
        add(m,Shuffle,settingName(Shuffle),follow.pinned<0);separator(m);
        for(int i=0;i<Actors;i++)add(m,Lead+i,actorName(i),follow.pinned==i&&!follow.p.guest);
    }else if(type==PickLang){
        add(m,LangCN,L"简体中文",!english);add(m,LangEN,L"English",english);
    }else{
        add(m,OpenPanel,settingName(OpenPanel));SetMenuDefaultItem(m,OpenPanel,FALSE);
        separator(m);
        sub(m,options(PickModel),tr(L"我的模型",L"My models"));
        sub(m,options(PickLead),follow.p.guest?Str(tr(L"内置角色",L"Built-in pets")):Str(follow.pinned<0?settingName(Shuffle):tr(L"固定主角",L"Pinned"))+L"   ·   "+actorName(lead));
        add(m,Next,settingName(Next));
        if(follow.p.guest){
            add(m,Turn,tr(L"旋转 90°",L"Rotate 90°"));
            sub(m,options(PickAction),tr(L"我的动作",L"Model actions"));
            if(follow.p.bound){
                sub(m,options(PickLaugh),duetName(LaughPair));
                sub(m,options(PickPair),tr(L"双人互动",L"Duos"));
            }
        }else{
        if(lead==Spider||wardrobeLead(lead))
            add(m,ChangeLook,Str(tr(L"换装",L"Change outfit"))+L"   ·   "+lookName(follow.p));
        add(m,Actions+Laugh,moveLabel(lead,Laugh));
        sub(m,options(PickLaugh),duetName(LaughPair));
        sub(m,options(PickAction),tr(L"更多动作",L"More actions"));
        sub(m,options(PickPair),tr(L"双人互动",L"Duos"));
        }
        separator(m);
        sub(m,options(PickSize),tr(L"桌宠大小",L"Pet size"));
        for(int id:{Gesture,Automatic,Social,Swing})if(!follow.p.guest||(id!=Swing&&(id!=Social||follow.p.bound)))add(m,id,settingName(id),on(id));
        sub(m,options(PickLang),L"语言 / Language");separator(m);
        add(m,Hide,hidden?tr(L"恢复跟随",L"Resume"):tr(L"暂停并隐藏",L"Pause and hide"));
        add(m,Exit,settingName(Exit));
    }
    return m;
}
void popup(int type,POINT pos){
    if(menuOpen)return;
    menuOpen=true;pendingPress=false;
    HMENU m=options(type);
    HWND w=panelOpen?mainWindow:host;
    SetForegroundWindow(w);
    int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pos.x,pos.y,0,w,nullptr);
    PostMessageW(w,WM_NULL,0,0);DestroyMenu(m);menuOpen=false;
    wasPressed=GetAsyncKeyState(VK_LBUTTON)<0;
    command(id);
}
void menu(){POINT p{};GetCursorPos(&p);popup(0,p);}
