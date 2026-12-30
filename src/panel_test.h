#pragma once
int panelTest(){
    stage.load();
    follow.start(7,Raccoon);follow.pinned=-1;
    auto save=[&](const wchar_t* name,float scale){
        Layer buf;buf.fit(int(ui::W*scale+.5f),int(ui::H*scale+.5f));
        ui::draw(buf.dc,scale);GdiFlush();
        FILE* file=_wfopen((dir+name).c_str(),L"wb");if(!file)throw std::runtime_error("Preview export failed");
        int wh[2]={buf.width,buf.height};fwrite(wh,4,2,file);
        fwrite(buf.data,4,buf.width*buf.height,file);fclose(file);
    };
    panelReset();save(L"zh.raw",1);
    if(ui::hit(270,505)!=Actions+Laugh||ui::hit(490,505)!=PickLaugh)return 111;
    for(int lang=0;lang<2;lang++){
        english=lang;updateTitle();
        for(int a=0;a<Actors;a++){
            follow.pin(a);panelReset();
            auto pick=options(PickLaugh);
            if(GetMenuItemCount(pick)!=Actors-1)return 112;
            DestroyMenu(pick);
            auto root=options(0);if(!root)return 113;DestroyMenu(root);
            demoPlay(Actions+Laugh);for(int i=0;i<23;i++)ui::tick(.033f);
            if(ui::playback.p.act!=Laugh)return 114;
            demoPlay(Scene+Shows*((a+1)%Actors)+LaughPair);
            for(int i=0;i<45;i++)ui::tick(.033f);
            if(!ui::playback.paired()||ui::playback.scene!=LaughPair)return 115;
        }
    }
    follow.pin(Spider);follow.p.outfit=2;panelReset();save(L"en.raw",1);
    demoPlay(Scene+Shows*Joker+LaughPair);for(int i=0;i<68;i++)ui::tick(.035f);
    save(L"duo.raw",1.25f);
    follow.pin(Raccoon);panelReset();demoPlay(Scene+Shows*Titan+Tease);
    for(int i=0;i<39;i++)ui::tick(.035f);
    save(L"speech.raw",1);
    // Exercise the actual panel command paths using an isolated profile.
    profile=dir+L"ui-check.ini";panelOpen=true;
    command(LangCN);command(Lead+Spider);
    int oldLook=follow.p.outfit;command(ChangeLook);
    if(english||follow.pinned!=Spider||oldLook==follow.p.outfit)return 116;
    command(LangEN);command(Sizes+3);command(Social);command(Gesture);
    if(!english||sizeID!=3||follow.interactions||gestures)return 117;
    command(Actions+Laugh);if(ui::playback.p.act!=Laugh)return 118;
    command(Scene+Shows*Joker+LaughPair);
    if(!ui::playback.paired()||ui::playback.scene!=LaughPair)return 119;
    wchar_t language[8]{};
    GetPrivateProfileStringW(L"Pet",L"Language",L"",language,8,profile.c_str());
    if(wcscmp(language,L"en")!=0)return 120;
    command(LangCN);if(stage.caption.english)return 121;
    follow.p.robes=0;
    for(int a:{Titan,Raccoon}){
        command(Lead+a);command(ChangeLook);
        if(!follow.p.dressed()||!ui::playback.p.dressed())return 122;
        save(a==Titan?L"dj.raw":L"dancer.raw",1);
        if(ui::hit(576,119)!=ChangeLook)return 123;
        HMENU choices=options(PickPair);
        int concert=Scene+Shows*(1-a)+Terrace;
        bool found=GetMenuState(choices,concert,MF_BYCOMMAND)!=UINT(-1);
        DestroyMenu(choices);if(!found)return 124;
        command(ChangeLook);if(follow.p.dressed())return 125;
        if(a==Raccoon){
            if(!ui::playback.p.scout())return 130;
            command(LangCN);command(Sizes+6);command(Gesture);command(Social);
            save(L"scout.raw",1);
            command(concert);for(int k=0;k<110;k++)ui::tick(.033f);
            if(ui::playback.scene!=Terrace||!follow.p.scout())return 132;
            command(ChangeLook);
            if(follow.p.robes)return 131;
        }
        command(concert);for(int k=0;k<102;k++)ui::tick(.033f);
        if(ui::playback.scene!=Terrace||!ui::playback.paired()||follow.p.robes)return 126;
        save(a==Titan?L"terrace.raw":L"terrace-en.raw",1.25f);
        command(LangEN);
    }
    command(Lead+Titan);command(ChangeLook);command(Lead+Raccoon);command(ChangeLook);
    if(follow.p.robes!=3||GetPrivateProfileIntW(L"Pet",L"TerraceLooks",0,profile.c_str())!=3)return 127;
    command(Lead+Spider);if(follow.p.dressed())return 128;
    command(Lead+Titan);if(!follow.p.dressed())return 129;
    command(LangCN);
    if(ui::hit(408,30)!=ImportGLB||ui::hit(510,33)!=Guide||ui::hit(106,517)!=PickModel)return 133;
    for(int n:sizeOrder){command(Sizes+n);if(sizeID!=n)return 134;}
    ui::activate(ui::Larger);if(sizes[sizeID]!=320)return 135;
    for(int i=0;i<sizeCount;i++)ui::activate(ui::Smaller);
    if(sizes[sizeID]!=48)return 136;
    command(Sizes+6);
    Str testFile=dir+L"薄荷号.glb";
    if(GetFileAttributesW(testFile.c_str())!=INVALID_FILE_ATTRIBUTES){
        if(!importFile(testFile,false)||!follow.p.guest||!ui::playback.p.guest)return 137;
        if(stage.pet.guest.images.empty()||stage.pet.guest.batches.size()<5)return 138;
        save(L"import.raw",1);
        if(ui::hit(570,120)!=Turn||ui::hit(560,572)!=DefaultPet)return 139;
        if(importFile(dir+L"missing-model.glb",false)||!follow.p.guest||modelPath!=testFile)return 140;
        command(Turn);if(stage.pet.guest.turn!=1||savedPath()!=testFile)return 141;
        command(LangEN);save(L"import-en.raw",1);
        for(int act:{Hop,Bow,Spin,Groove}){
            command(Actions+act);if(ui::playback.p.act!=act)return 142;
            for(int i=0;i<int(duration[act]*30);i++){
                ui::tick(1.f/30);stage.paint(ui::playback,80,0,0,1280,800);
                if(stage.draws!=1||stage.castClip)return 143;
                for(int x=0;x<80;x++)if(stage.result[x]||stage.result[79*80+x]||stage.result[x*80]||stage.result[x*80+79])return 144;
            }
        }
        follow.react(100,100,1);if(follow.p.act!=Hop)return 145;
        follow.react(100,100,1);if(follow.p.act!=Spin)return 146;
        for(int k=0;k<60*180;k++){
            follow.update(1.f/60,400,300,80,0,0,1280,800,false);
            if(!follow.p.guest||follow.paired())return 147;
        }
        command(DefaultPet);if(follow.p.guest||follow.pinned!=Titan||!follow.p.dressed())return 148;
        command(LoadLast);
        if(!follow.p.guest||stage.pet.guest.turn!=1)return 149;
        command(Lead+Iron);if(follow.p.guest||follow.pinned!=Iron||!modelPath.size())return 150;
        command(LangCN);
    }
    Str pilot=dir+L"星航员.glb";
    if(GetFileAttributesW(pilot.c_str())!=INVALID_FILE_ATTRIBUTES){
        command(Lead+Titan);command(Sizes+6);
        if(!importFile(pilot,false)||!follow.p.bound||stage.pet.guest.skeleton.binding!=glb::AutoSkin)return 151;
        save(L"bound.raw",1);
        if(ui::hit(767,436)!=PickRig||ui::hit(510,580)!=PickPair||ui::hit(289,504)!=Actions+Laugh)return 152;
        for(int actor:{Titan,Doctor,Sage,Iron}){
            command(Template+actor);
            if(!ui::playback.p.bound||ui::playback.p.actor!=actor||!follow.p.guest||follow.pinned!=actor)return 153;
            auto menu=options(PickLaugh);int count=GetMenuItemCount(menu);DestroyMenu(menu);
            if(count!=Actors)return 154;
            for(int other=0;other<Actors;other++)for(int move:{Pass,LaughPair}){
                command(Scene+Shows*other+move);
                if(!ui::playback.paired()||ui::playback.scene!=move||ui::playback.visitor!=other)return 155;
                ui::playback.age=2.2f;
                stage.paint(ui::playback,96,0,0,1280,800);
                if(stage.draws!=2||stage.mask!=((1u<<Actors)|(1u<<other))||stage.castClip)return 156;
            }
            command(TryTap);if(ui::playback.p.act!=Signature)return 157;
            ui::playback.react(420,280,1);if(ui::playback.p.act!=SixSeven)return 158;
        }
        command(Scene+Shows*Raccoon+Pass);
        for(int j=0;j<48;j++)ui::tick(.033f);
        save(L"exchange.raw",1);command(LangEN);save(L"exchange-en.raw",1);
        command(LangCN);command(Scene+Shows*Raccoon+LaughPair);
        for(int j=0;j<71;j++)ui::tick(.033f);
        save(L"guest-laugh.raw",1);
        command(RigidRig);if(follow.p.bound||follow.show(Pass,Titan))return 159;
        command(AutoRig);if(!follow.p.bound)return 160;
        command(Template+Doctor);command(DefaultPet);
        if(follow.p.guest||follow.pinned!=Titan||!follow.p.dressed())return 161;
        command(LoadLast);if(!follow.p.bound||follow.p.actor!=Doctor)return 162;
        int visitors=0;
        for(int j=0;j<60*800;j++){
            follow.update(1.f/60,320,300,96,0,0,1280,800,false);
            if(follow.paired())visitors|=1<<follow.visitor;
            if(!follow.p.bound||follow.p.actor!=Doctor)return 163;
        }
        if(visitors!=int(castMask))return 164;
        follow.update(.016f,14,10,96,0,0,1280,800,false);if(follow.paired())return 165;
        if(!importFile(dir+L"星航员-已绑骨.glb",false)||stage.pet.guest.skeleton.binding!=glb::SourceSkin)return 166;
        command(Actions+SixSeven);for(int j=0;j<37;j++)ui::tick(.033f);
        save(L"mapped.raw",1);command(DefaultPet);
    }
    return 0;
}
