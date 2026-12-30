#pragma once
namespace ui {
namespace gp=Gdiplus;
constexpr int W=918,H=622;
constexpr DWORD white=0xfff2f4f9,muted=0xffa1a8b8,accent=0xffcdf779,black=0xff15171e,flat=0xff252933,edge=0xff383d48;
constexpr int Close=510,Mini=511,Smaller=512,Larger=513,OnDesktop=514;
struct Box{float x,y,w,h;};
struct Target{Box area;int id;};
std::vector<Target> buttons;
int hover=0,down=0,focus=0,lastDemo=0;
float zoom=1;
bool showFocus=false;
Follow playback;
struct Picture{int w=0,h=0;std::vector<Pixel> rgba;};
Picture icons[Actors];
Time::time_point stamp;
void boxPath(gp::GraphicsPath& path,Box v,float r){
    float d=std::min({2*r,v.w,v.h});
    path.AddArc(v.x,v.y,d,d,180.f,90.f);
    path.AddArc(v.x+v.w-d,v.y,d,d,270.f,90.f);
    path.AddArc(v.x+v.w-d,v.y+v.h-d,d,d,0.f,90.f);
    path.AddArc(v.x,v.y+v.h-d,d,d,90.f,90.f);
    path.CloseFigure();
}
struct Paint {
    gp::Graphics g;
    explicit Paint(HDC dc,float scale,bool clear=true):g(dc){
        g.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(gp::TextRenderingHintClearTypeGridFit);
        g.SetInterpolationMode(gp::InterpolationModeHighQualityBicubic);
        if(clear)g.Clear(gp::Color(black));
        g.ScaleTransform(scale,scale);
    }
    void box(Box v,DWORD c,float r=10,DWORD stroke=0){
        gp::GraphicsPath p;boxPath(p,v,r);
        gp::SolidBrush b{gp::Color(c)};g.FillPath(&b,&p);
        if(stroke){gp::Pen pen(gp::Color(stroke),1.f);g.DrawPath(&pen,&p);}
    }
    void text(Box v,const Str& s,float size,DWORD color=white,bool bold=false,int align=0){
        gp::Font font(english&&s!=L"中"?L"Segoe UI":L"Microsoft YaHei UI",size,bold?gp::FontStyleBold:gp::FontStyleRegular,gp::UnitPixel);
        gp::StringFormat format(gp::StringFormat::GenericTypographic());
        format.SetAlignment(align==1?gp::StringAlignmentCenter:align==2?gp::StringAlignmentFar:gp::StringAlignmentNear);
        format.SetLineAlignment(gp::StringAlignmentCenter);format.SetFormatFlags(gp::StringFormatFlagsNoWrap);
        gp::SolidBrush b{gp::Color(color)};
        g.DrawString(s.c_str(),-1,&font,gp::RectF(v.x,v.y,v.w,v.h),&format,&b);
    }
    void dot(float x,float y,float r,DWORD c,float ry=0){
        if(!ry)ry=r;
        gp::SolidBrush b{gp::Color(c)};g.FillEllipse(&b,x-r,y-ry,2*r,2*ry);
    }
    void line(float x,float y,float X,float Y,DWORD c,float w=1.5f){
        gp::Pen p(gp::Color(c),w);p.SetStartCap(gp::LineCapRound);p.SetEndCap(gp::LineCapRound);
        g.DrawLine(&p,x,y,X,Y);
    }
    void arc(float x,float y,float r,float q,float from,float d,DWORD c,float w=1.5f){
        gp::Pen p(gp::Color(c),w);p.SetStartCap(gp::LineCapRound);p.SetEndCap(gp::LineCapRound);
        g.DrawArc(&p,x-r,y-q,2*r,q*2,from,d);
    }
    void arrow(float x,float y,DWORD c){line(x-4,y-2,x,y+2,c);line(x,y+2,x+4,y-2,c);}
    void face(float x,float y,DWORD c){
        arc(x,y,8.5f,8.5f,0,360,c);arc(x,y,4,4,21,138,c);
        for(int i:{-1,1})arc(x+3*i,y-1,1.21f,1.24f,198,144,c,1.36f);
    }
    void users(float x,float y,DWORD c){
        arc(x-3,y-3.4f,3.43f,3.43f,0,360,c);
        arc(x-3,y+6.7f,6,4.2f,180,180,c);
        arc(x+3,y-3.4f,3.43f,3.43f,-68,143,c);
        arc(x+3,y+6.7f,6,4.2f,-69,69,c);
    }
    void shuffle(float x,float y,DWORD c){
        line(x-7,y-4,x-4,y-4,c);line(x-4,y-4,x+3,y+4,c);line(x+3,y+4,x+7,y+4,c);
        line(x-7,y+4,x-4,y+4,c);line(x-4,y+4,x+3,y-4,c);line(x+3,y-4,x+7,y-4,c);
        for(int i:{-1,1}){line(x+7,y+i*4,x+5,y+i*4-2,c);line(x+7,y+i*4,x+5,y+i*4+2,c);}
    }
    void play(float x,float y,DWORD c){
        gp::PointF pts[]={{x-4,y-6},{x+5,y},{x-4,y+6}};
        gp::SolidBrush b{gp::Color(c)};g.FillPolygon(&b,pts,3);
    }
    void target(Box v,int id){buttons.push_back({v,id});}
    void button(Box v,int id,const Str& label,bool prime=false,int symbol=0,bool drop=false){
        target(v,id);
        DWORD bg=prime?(down==id?0xffa7ce57:hover==id?0xffdefca7:accent):
                      (down==id?0xff414955:hover==id?0xff363d4a:flat);
        box(v,bg,10,prime?0:edge);
        float x=v.x+22,y=v.y+v.h*.5f;
        DWORD c=prime?0xff14230c:white;
        if(symbol==1)face(x,y,c);
        if(symbol==2)users(x,y,c);
        if(symbol==3)play(x,y,c);
        if(symbol==4)shuffle(x,y,c);
        if(symbol==5){line(x-3,y-5,x-3,y+5,c,3);line(x+3,y-5,x+3,y+5,c,3);}
        if(symbol==6){
            line(x-2,y-6,x-8,y,c);line(x-8,y,x-2,y+6,c);line(x-8,y,x+7,y,c);
        }
        if(drop)arrow(v.x+v.w-18,y,c);
        text({v.x+(symbol?22.f:0),v.y,v.w-(symbol?22.f:0)-(drop?18.f:0),v.h},label,14,c,true,1);
    }
    void image(Box v,int w,int h,Pixel* data){
        gp::Bitmap bmp(w,h,4*w,PixelFormat32bppPARGB,(BYTE*)data);
        g.DrawImage(&bmp,v.x,v.y,v.w,v.h);
    }
};
void portraits(){
    int n=348;
    if(icons[0].w)return;
    Asset sheet(113);
    for(auto& pic:icons){
        pic.w=pic.h=n;pic.rgba.resize(n*n);sheet(pic.rgba.data(),4*n*n);
    }
}
void avatar(Paint& p,int id,float x,float y){
    auto& pic=icons[id];
    static constexpr DWORD back[]={0xff635044,0xff494363,0xff5b3940,0xff354760,0xff513e65,0xff563947,0xff6c5942};
    static constexpr float width[]={.52f,.247f,.216f,.262f,.222f,.223f,.232f};
    float n=38/width[id];
    auto state=p.g.Save();
    gp::GraphicsPath cut;cut.AddEllipse(x-19,y-19,38.f,38.f);p.g.SetClip(&cut);
    p.dot(x,y,19,back[id]);
    float top=id==Raccoon?.077f:id==Iron?.092f:id==Joker?.061f:.074f;
    p.image({x-n*.5f,y-13-top*n,n,n},pic.w,pic.h,pic.rgba.data());
    p.g.Restore(state);
}

void background(HDC dc,float scale){
    portraits();buttons.clear();
    Paint p(dc,scale);
    const int lead=follow.p.actor;
    p.box({24,16,36,36},accent,11);
    for(int i=0;i<4;i++)p.dot(31.6f+6.9f*i,30+(i==0||i==3?2.f:-2.f),2.65f,black,3.42f);
    p.dot(42,39,7.43f,black,5.34f);p.dot(38,40,4,black);p.dot(46,40,4,black);
    p.text({72,13,169,41},tr(L"MJ 宇宙",L"MJ Universe"),21,white,true);
    float infoX=english?226:187;
    p.line(infoX,25,infoX,43,edge);
    p.dot(infoX+22,34,3.42f,hidden?muted:accent);
    p.text({infoX+34,17,193,34},hidden?tr(L"已暂停",L"Paused"):tr(L"跟随已开启",L"Following"),13,muted);
    p.button({365,16,111,35},ImportGLB,tr(L"导入 GLB",L"Import GLB"));
    p.button({484,16,66,35},Guide,tr(L"教程",L"Guide"));
    Box quit{558,16,111,35};p.target(quit,Exit);
    if(hover==Exit)p.box(quit,0xff462b34,9);
    DWORD qc=hover==Exit?0xffffaab2:muted;
    p.arc(578,33.5f,6.5f,6.5f,-59,298,qc,1.65f);
    p.line(578,25.5f,578,33,qc,1.65f);
    p.text({594,16,74,35},settingName(Exit),13,qc);
    p.box({685,16,105,35},0xff22262e,11,edge);
    for(int i=0;i<2;i++){
        int id=i?LangEN:LangCN;Box b{688.f+50*i,19,49,29};bool active=english==bool(i);
        p.target(b,id);
        if(active||hover==id)p.box(b,active?0xff404755:0xff30353f,8);
        p.text(b,i?L"EN":L"中",14,active?white:muted,true,1);
    }
    p.line(810,22,810,45,edge);
    for(int id:{Mini,Close}){
        float x=id==Mini?842:883;
        Box b{x-17,17,34,34};p.target(b,id);
        if(hover==id)p.box(b,id==Close?0xffb94450:edge,8);
        if(id==Mini)p.line(x-6,34,x+6,34,white);
        else{p.line(x-5,29,x+5,39,white);p.line(x+5,29,x-5,39,white);}
    }
    p.line(0,67,W,67,0xff303540,1);
    p.line(229,68,229,H,0xff303540,1);
    // Cast selector
    p.text({25,82,92,34},tr(L"角色",L"Cast"),17,white,true);
    bool shuffle=follow.pinned<0;
    Box sb{english?109.f:122.f,84,english?101.f:88.f,31};
    p.target(sb,Shuffle);
    p.box(sb,shuffle?0xff303d28:hover==Shuffle?edge:flat,15,shuffle?0xff4b5e34:edge);
    p.shuffle(sb.x+18,99.5f,shuffle?accent:muted);
    p.text({sb.x+27,84,sb.w-33,31},settingName(Shuffle),13,shuffle?accent:white,true,1);
    for(int a=0;a<Actors;a++){
        float y=122.f+a*53;
        Box row{14,y,201,52};p.target(row,Lead+a);
        bool hot=hover==Lead+a,active=a==lead&&!follow.p.guest;
        if(hot||active)p.box(row,active?0xff303a29:flat,12,active?0xff55643d:0);
        avatar(p,a,42,y+26);
        p.text({73,y,121,52},actorName(a),english&&a==Doctor?13.f:15.f,active?accent:white,active);
        if(active){p.line(190,y+26,194,y+30,accent,2);p.line(194,y+30,202,y+21,accent,2);}
    }
    p.button({18,498,193,43},PickModel,tr(L"我的模型",L"My models"),follow.p.guest,0,true);
    p.button({18,553,193,46},Next,settingName(Next),false,4);
    // Stage
    Box stageBox{250,88,390,390};
    auto saved=p.g.Save();
    gp::GraphicsPath curve;boxPath(curve,stageBox,18);p.g.SetClip(&curve);
    gp::LinearGradientBrush shade(gp::PointF(445,88),gp::PointF(445,478),gp::Color(0xff222935),gp::Color(0xff364155));
    p.g.FillPath(&shade,&curve);
    static constexpr DWORD hue[]={0xffe3af73,0xffb89bff,0xffff947f,0xff729eff,0xffc089fc,0xff61dfbb,0xfff0c373};
    DWORD tint=hue[lead]&0xffffff;
    gp::GraphicsPath halo;halo.AddEllipse(121.f,45.f,648.f,538.f);
    gp::PathGradientBrush light(&halo);light.SetCenterColor(gp::Color(0x5c000000|tint));
    gp::Color outside(tint);int num=1;light.SetSurroundColors(&outside,&num);
    p.g.FillPath(&light,&halo);
    for(int j=0;j<3;j++)p.arc(445,295,138.f+j*40,138.f+j*40,0,360,0x1effffff,1);
    for(int i=0;i<44;i++){
        float x=262+(i*137)%370,y=169+(i*i*17+11*i)%230;
        float r=i%5?.85f:1.47f;
        p.dot(x,y,r,0x69ffffff);
    }
    for(int j=6;j>0;j--)p.dot(445,400,40.f+8*j,0x1105080f,4.f+1.8f*j);
    p.arc(445,399,120,17,0,360,0x52ffffff,1.1f);
    p.arc(445,399,119,16,31,40,0x94ffffff,1.9f);
    p.g.Restore(saved);
    const bool guest=follow.p.guest;
    if(guest&&!follow.p.bound){
        p.button({250,492,190,49},Actions+Spin,guestLabel(Spin),true,3);
        p.button({450,492,190,49},Actions+Groove,guestLabel(Groove));
        p.button({250,553,190,46},Actions+Bow,guestLabel(Bow));
        p.button({450,553,190,46},DefaultPet,tr(L"恢复内置角色",L"Restore pet"),false,6);
    }else{
    p.button({250,492,190,49},Actions+Laugh,moveLabel(lead,Laugh),true,1);
    p.button({450,492,190,49},PickLaugh,duetName(LaughPair),false,2,true);
    p.button({250,553,190,46},Actions+SixSeven,moveLabel(lead,SixSeven));
    p.button({450,553,190,46},PickPair,tr(L"双人互动",L"Other duos"),false,0,true);
    }
    // Settings
    p.box({660,88,237,390},0xff1f222b,17,0xff313541);
    p.text({679,101,199,34},tr(L"跟随设置",L"Pet settings"),17,white,true);
    p.line(679,149,878,149,edge,1);
    p.text({679,159,198,29},tr(L"桌宠大小",L"Pet size"),14,muted);
    Box step{679,195,199,39};p.box(step,black,10,edge);
    p.target({720,195,116,39},PickSize);
    p.text(step,std::to_wstring(sizes[sizeID])+L" px",15,hover==PickSize?accent:white,true,1);
    for(int id:{Smaller,Larger}){
        int x=id==Smaller?700:857;bool lim=sizes[sizeID]==(id==Smaller?sizes[sizeOrder[0]]:320);
        Box b{float(x-18),198,36,33};
        if(!lim)p.target(b,id);
        if(hover==id)p.box(b,edge,8);
        DWORD c=lim?0xff555962:white;p.line(x-5,214,x+5,214,c,1.8f);
        if(id==Larger)p.line(x,209,x,219,c,1.8f);
    }
    int row=0;
    for(int id:{Gesture,Automatic,Social,Swing}){
        float y=270.f+row*54;
        if(guest&&!follow.p.bound&&id==Social){
            p.text({679,y-18,202,36},tr(L"单击弹跳，双击转圈",L"Click to hop, double to spin"),13,muted);
            row++;continue;
        }
        if(guest&&id==Swing){
            p.button({678,y-19,201,40},PickRig,tr(L"绑定与动作模板",L"Rig and moves"),false,0,true);
            break;
        }
        bool checked=on(id);
        Box b{670,y-22,217,44};p.target(b,id);
        if(hover==id)p.box(b,0xff2b303b,8);
        p.text({679,y-17,154,34},settingName(id),14,white);
        p.box({840,y-11,38,22},checked?accent:0xff535967,11);
        p.dot(checked?867:851,y,8,checked?black:white);
        if(row++<3)p.line(679,y+27,878,y+27,0xff313540,1);
    }
    p.button({660,492,237,49},Hide,hidden?tr(L"恢复跟随",L"Resume pet"):tr(L"暂停并隐藏",L"Pause and hide"),false,hidden?3:5);
    p.button({660,553,237,46},Close,tr(L"收起到托盘",L"Back to tray"),false,6);
}
void draw(HDC dc,float scale){
    static Layer cache;
    static std::vector<Target> controls;
    static std::vector<int> previous;
    static float oldScale=0;
    const int lead=follow.p.actor;
    const bool shuffle=follow.pinned<0;
    std::vector<int> key={lead,shuffle,follow.p.guest,follow.p.bound,hidden,gestures,follow.autoPlay,follow.interactions,
                          follow.web.swingOn,english,sizeID,hover,down};
    if(oldScale!=scale||previous!=key){
        cache.fit(int(W*scale+.5f),int(H*scale+.5f));
        background(cache.dc,scale);
        controls=buttons;previous=key;oldScale=scale;
    }
    buttons=controls;
    BitBlt(dc,0,0,cache.width,cache.height,cache.dc,0,0,SRCCOPY);
    Paint p(dc,scale,false);
    Box stageBox{250,88,390,390};
    auto saved=p.g.Save();
    gp::GraphicsPath curve;boxPath(curve,stageBox,18);p.g.SetClip(&curve);
    Follow demo=playback;
    bool pair=demo.paired();
    int n=int((pair?163.f:255.f)*std::max(1.f,scale)+.5f);
    float k=std::max(1.f,scale);
    float xbase=445,ybase=demo.scene==Terrace?302.f:pair?322.f:285.f;
    // The preview shares the exact same pose mapper, rig and effects as the desktop.
    demo.x=1.42f*n;demo.y=1.16f*n;
    demo.web.x=demo.x;demo.web.y=demo.y;
    if(demo.p.tapped){demo.tapX=demo.x-.46f*n;demo.tapY=demo.y-.28f*n;demo.web.p.anchorX=demo.tapX;demo.web.p.anchorY=demo.tapY;}
    if(demo.scene==Fight)demo.x=.818f*n;
    int fw=int(2.84f*n),fh=int(2.32f*n);
    stage.paint(demo,n,0,0,fw,fh);
    p.image({xbase+(stage.x-fw*.5f)/k,ybase+(stage.y-fh*.5f)/k,stage.w/k,stage.h/k},stage.w,stage.h,stage.result.data());
    p.g.Restore(saved);
    p.box(stageBox,0,18,0xff454d5a);
    bool guest=follow.p.guest;
    p.text({271,100,guest?220.f:275.f,34},guest?modelName():Str(actorName(lead)),guest?17:22,white,true);
    Str state=pair?Str(duetName(demo.scene))+L"  ·  "+actorName(demo.visitor):
            demo.p.act!=None?Str(demo.p.tapped?signature(lead):moveLabel(lead,demo.p.act)):
            Str(lead==Spider||wardrobeLead(lead)?lookName(follow.p):shuffle?tr(L"随机轮换",L"Shuffle on"):tr(L"已固定",L"Pinned"));
    if(guest&&!pair){
        if(demo.p.act==None)state=Str(bindingLabel())+(follow.p.bound?Str(L"  ·  ")+actorName(lead):Str{});
        else if(!follow.p.bound)state=guestLabel(demo.p.act);
    }
    p.text({272,133,345,21},state,13,0xffc6d0dc);
    if(lastDemo&&(pair||demo.p.act!=None)){
        Box b{501,103,121,31};p.target(b,OnDesktop);
        p.box(b,hover==OnDesktop?edge:0xff1d2230,9,0xff526079);
        p.text(b,tr(L"在桌面播放",L"Play on desktop"),13,accent,true,1);
    }else if(guest){
        p.button({509,104,113,32},Turn,tr(L"旋转 90°",L"Rotate 90°"));
    }else if(lead==Spider||wardrobeLead(lead)){
        Box b{509,104,113,32};p.target(b,ChangeLook);
        p.box(b,hover==ChangeLook?edge:0xff1d2230,9,0xff526079);
        p.text(b,(lead==Spider||lead==Raccoon)?tr(L"换装",L"Outfit"):follow.p.dressed()?tr(L"换回原版",L"Original"):tr(L"换诛仙台",L"Zhuxian"),14,white,true,1);
    }
    p.target({256,157,378,255},TryTap);
    p.button({266,423,174,40},TryTap,(guest&&!follow.p.bound)?guestLabel(Hop):signature(lead),false,3);
    p.button({450,423,174,40},PickAction,tr(L"更多动作",L"More actions"),false,0,true);
    if(showFocus)for(auto v:buttons)if(v.id==focus)p.box(v.area,0,9,0xffe6ffb3);
}

int hit(int x,int y){
    float u=x/zoom,v=y/zoom;
    for(auto item:buttons){
        Box b=item.area;
        if(u>=b.x&&u<b.x+b.w&&v>=b.y&&v<b.y+b.h)return item.id;
    }
    return 0;
}
void activate(int id){
    if(!id)return;
    if(id==OnDesktop&&lastDemo){
        int selected=lastDemo;
        closePanel();command(selected);return;
    }
    if(id==Mini||id==Close){closePanel();return;}
    if(id==Smaller||id==Larger){
        for(int j=0;j<sizeCount;j++)if(sizeID==sizeOrder[j]){
            command(Sizes+sizeOrder[std::clamp(j+(id==Smaller?-1:1),0,sizeCount-1)]);break;
        }
        return;
    }
    if(id==PickRig||id==PickModel||id==PickSize||id==PickAction||id==PickLaugh||id==PickPair){
        POINT pt{};
        for(auto b:buttons)if(b.id==id){pt.x=LONG(b.area.x*zoom);pt.y=LONG((b.area.y+b.area.h)*zoom);break;}
        ClientToScreen(mainWindow,&pt);popup(id,pt);stamp=Time::now();return;
    }
    command(id);
}
void tick(float dt){playback.update(dt,420,280,196,0,0,1280,800,false);}
void place(HWND w,HMONITOR screen,UINT dpi,RECT* suggested=nullptr){
    MONITORINFO info{sizeof(info)};GetMonitorInfoW(screen,&info);auto r=info.rcWork;
    int mw=r.right-r.left,mh=r.bottom-r.top;
    zoom=std::min({dpi/96.f,(mw-12.f)/W,(mh-12.f)/H});
    int width=int(W*zoom+.5f),height=int(H*zoom+.5f);
    int x=suggested?std::clamp<int>(suggested->left,r.left,r.right-width):r.left+(mw-width)/2;
    int y=suggested?std::clamp<int>(suggested->top,r.top,r.bottom-height):r.top+(mh-height)/2;
    SetWindowPos(w,HWND_TOP,x,y,width,height,SWP_NOACTIVATE);
}
LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM a,LPARAM l){
    int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
    switch(m){
    case WM_CLOSE:closePanel();return 0;
    case WM_DPICHANGED:{
        RECT r=*(RECT*)l;
        place(w,MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST),HIWORD(a),&r);return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);
        RECT r;GetClientRect(w,&r);
        if(r.right>0&&r.bottom>0){
            static Layer back;
            back.fit(r.right,r.bottom);
            draw(back.dc,zoom);
            BitBlt(dc,0,0,r.right,r.bottom,back.dc,0,0,SRCCOPY);
        }
        EndPaint(w,&ps);return 0;}
    case WM_TIMER:{
        auto now=Time::now();
        if(playback.p.act==None&&!playback.scene&&now-stamp<std::chrono::milliseconds(92))return 0;
        if(!menuOpen&&panelOpen&&GetForegroundWindow()==w){
            tick(std::chrono::duration<float>(now-stamp).count());
            if(rigShowcase&&!playback.scene&&follow.p.bound){
                demoPlay(Scene+Shows*Raccoon+(lastDemo==Scene+Shows*Raccoon+Pass?LaughPair:Pass));
            }
            InvalidateRect(w,nullptr,FALSE);
        }
        stamp=now;return 0;}
    case WM_MOUSEMOVE:{
        int id=hit(x,y);
        SetCursor(LoadCursorW(nullptr,id?IDC_HAND:IDC_ARROW));
        if(hover!=id){hover=id;InvalidateRect(w,nullptr,FALSE);}
        TRACKMOUSEEVENT e={sizeof(e),TME_LEAVE,w,0};TrackMouseEvent(&e);return 0;}
    case WM_MOUSELEAVE:hover=0;InvalidateRect(w,nullptr,FALSE);return 0;
    case WM_LBUTTONDOWN:
        showFocus=false;down=hit(x,y);
        if(!down&&y<67*zoom){SendMessageW(w,WM_NCLBUTTONDOWN,HTCAPTION,l);return 0;}
        if(down){SetCapture(w);InvalidateRect(w,nullptr,FALSE);}
        return 0;
    case WM_CAPTURECHANGED:down=0;return 0;
    case WM_LBUTTONUP:{
        int id=down;down=0;
        if(GetCapture()==w)ReleaseCapture();
        if(hit(x,y)==id)activate(id);
        InvalidateRect(w,nullptr,FALSE);return 0;}
    case WM_KEYDOWN:{
        if(a==VK_ESCAPE){closePanel();return 0;}
        if(a==VK_TAB&&!buttons.empty()){
            int i=-1,n=int(buttons.size());
            if(showFocus)for(int j=0;j<n;j++)if(buttons[j].id==focus)i=j;
            int dir=(GetKeyState(VK_SHIFT)&0x8000)?-1:1;
            if(i<0&&dir<0)i=0;
            showFocus=true;focus=buttons[(i+dir+n)%n].id;
            InvalidateRect(w,nullptr,FALSE);return 0;
        }
        if((a==VK_SPACE||a==VK_RETURN)&&showFocus){activate(focus);return 0;}
        break;}
    }
    return DefWindowProcW(w,m,a,l);
}
} // namespace ui
void panelReset(){
    auto& f=ui::playback;
    f=Follow{};f.start(91,follow.p.actor);f.p.outfit=follow.p.outfit;f.p.robes=follow.p.robes;f.p.guest=follow.p.guest;f.p.bound=follow.p.bound;
    f.interactions=f.autoPlay=false;ui::lastDemo=0;
    ui::tick(.016f);ui::stamp=Time::now();
}
void demoPlay(int id){
    panelReset();
    auto& f=ui::playback;
    if(id==TryTap)f.react(420,280,1);
    else if(id>=Scene&&id<Scene+Shows*Actors)f.show((id-Scene)%Shows,(id-Scene)/Shows);
    else if(id>Actions&&id<Actions+Count)f.play(Act(id-Actions));
    ui::lastDemo=id;
}
void closePanel(){
    if(!panelOpen)return;
    rigShowcase=false;panelOpen=false;pendingPress=false;KillTimer(mainWindow,1);
    ShowWindow(mainWindow,SW_HIDE);
    follow.valid=false;follow.web.valid=false;follow.play(None);wasPressed=GetAsyncKeyState(VK_LBUTTON)<0;
}
void openPanel(){
    if(!mainWindow){
        WNDCLASSW c{};c.hInstance=GetModuleHandleW(nullptr);c.lpfnWndProc=ui::wnd;c.hIcon=tray.hIcon;
        c.hCursor=LoadCursorW(nullptr,IDC_ARROW);c.lpszClassName=L"MJ.Cursor.10.Main";RegisterClassW(&c);
        mainWindow=CreateWindowExW(WS_EX_APPWINDOW,c.lpszClassName,title(),WS_POPUP|WS_SYSMENU,0,0,ui::W,ui::H,nullptr,nullptr,c.hInstance,nullptr);
        if(!mainWindow)throw std::runtime_error("Main window unavailable");
        DWORD round=2;DwmSetWindowAttribute(mainWindow,33,&round,sizeof round);
    }
    if(!panelOpen){
        panelOpen=true;pendingPress=false;
        ShowWindow(pet,SW_HIDE);panelReset();
        POINT pt{};GetCursorPos(&pt);
        auto mon=MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST);
        UINT dpi=96,dy=96;GetDpiForMonitor(mon,MDT_EFFECTIVE_DPI,&dpi,&dy);
        ui::place(mainWindow,mon,dpi);
        ui::hover=ui::focus=ui::down=0;ui::showFocus=false;
        SetTimer(mainWindow,1,stage.warp()?50:33,nullptr);
    }
    ShowWindow(mainWindow,SW_SHOWNORMAL);SetForegroundWindow(mainWindow);UpdateWindow(mainWindow);
}
