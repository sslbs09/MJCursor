#pragma once
using Str=std::wstring;
using Text=const wchar_t*;
bool english=false;
Text tr(Text cn,Text en){return english?en:cn;}
Text title(){return tr(L"MJ 宇宙 · 七人随行 10",L"MJ Universe · Desktop Pets 10");}
Text actorName(int id){
    static constexpr Text cn[]={L"小浣熊",L"灭建国",L"钢铁蛋",L"MJ",L"小丑",L"奇异大专",L"古一"};
    static constexpr Text en[]={L"Raccoon",L"Mie Jianguo",L"Gang Tiedan",L"MJ",L"Joker",L"Qiyi Dazhuan",L"Ancient One"};
    return tr(cn[id],en[id]);
}
Text outfitName(int id){
    static constexpr Text cn[]={L"原版卷纸",L"精修战衣",L"校服"};
    static constexpr Text en[]={L"Paper roll",L"Classic suit",L"School jacket"};
    return tr(cn[id],en[id]);
}
bool wardrobeLead(int id){return id==Raccoon||id==Titan;}
Text lookName(const Pose& p){
    if(p.actor==Spider)return outfitName(p.outfit);
    if(p.scout())return tr(L"星际侦察兵",L"Star Scout");
    if(p.dressed())return p.actor==Titan?tr(L"诛仙台 · 白绫 DJ",L"Zhuxian · Blindfold DJ"):tr(L"诛仙台 · 夜舞",L"Zhuxian · Midnight");
    return tr(L"原版",L"Original");
}
Text signature(int id){
    static constexpr Text cn[]={L"双爪连拍",L"重踏",L"掌心炮",L"伏低吐丝",L"67 手势",L"时间法阵",L"金色传送门"};
    static constexpr Text en[]={L"Double swipe",L"Ground stomp",L"Repulsor",L"Web shot",L"67 gesture",L"Time spell",L"Gold portal"};
    return tr(cn[id],en[id]);
}
Text moveLabel(int lead,int id){
    if(id==Laugh)return tr(L"捧腹大笑",L"Belly laugh");
    if(id==SixSeven)return tr(L"67 手势",L"67 gesture");
    if(id==Signature)return signature(lead);
    static constexpr Text cn[Actors][SixSeven]={
        {L"",L"挥挥手",L"左右摇摆",L"鞠躬",L"转一圈",L"揉脸洗脸",L"打个盹",L"蓄力蹦跳",L"拍皮球",L"探头张望",L"举爪欢呼"},
        {L"",L"举手招呼",L"重步摇摆",L"礼节鞠躬",L"旋身",L"活动手腕",L"抱臂休息",L"蓄力重跳",L"蓄力推掌",L"左右巡视",L"举手庆祝"},
        {L"",L"举掌致意",L"机械舞",L"鞠躬",L"悬空旋转",L"检查掌心",L"低头待命",L"喷射起跳",L"掌心脉冲",L"扫描",L"胜利手势"},
        {L"",L"挥手",L"手腕吐丝",L"鞠躬",L"转圈"},
        {L"",L"挥手",L"67 手势",L"鞠躬",L"转圈"},
        {L"",L"举手致意",L"随拍摇摆",L"行礼",L"披风旋身",L"凝视掌心",L"抱臂冥想",L"跃起",L"翡翠法阵",L"左右巡视",L"举手欢呼"},
        {L"",L"拂袖招呼",L"摇摆",L"行礼",L"回身",L"凝神",L"入定",L"轻跃",L"金色法阵",L"环顾",L"举手致意"}
    };
    static constexpr Text en[Actors][SixSeven]={
        {L"",L"Wave",L"Sway",L"Bow",L"Spin",L"Wash face",L"Take a nap",L"Spring up",L"Bounce ball",L"Peek around",L"Cheer"},
        {L"",L"Salute",L"Heavy steps",L"Formal bow",L"Spin",L"Roll wrists",L"Fold arms",L"Power jump",L"Palm strike",L"Look around",L"Celebrate"},
        {L"",L"Salute",L"Robot dance",L"Bow",L"Hover spin",L"Check palm",L"Stand by",L"Jet jump",L"Palm pulse",L"Scan",L"Victory pose"},
        {L"",L"Wave",L"Shoot web",L"Bow",L"Spin"},
        {L"",L"Wave",L"67 gesture",L"Bow",L"Spin"},
        {L"",L"Salute",L"Sway",L"Bow",L"Cloak spin",L"Inspect palm",L"Meditate",L"Leap",L"Emerald spell",L"Look around",L"Cheer"},
        {L"",L"Wave sleeve",L"Sway",L"Bow",L"Turn",L"Focus",L"Meditate",L"Light step",L"Golden spell",L"Look around",L"Salute"}
    };
    return tr(cn[lead][id],en[lead][id]);
}
Text duetName(int scene){
    static constexpr Text cn[]={L"",L"来回传球",L"赤手挡炮",L"扎口扎口",L"MJ 与小丑交手",L"双人大笑",L"来，诛仙台等你"};
    static constexpr Text en[]={L"",L"Play catch",L"Block the blast",L"Za Kou Za Kou",L"MJ vs. Joker",L"Laugh together",L"Zhuxian Terrace"};
    return tr(cn[scene],en[scene]);
}
Text settingName(int id){
    switch(id){
        case Gesture:return tr(L"点击互动",L"Click reactions");
        case Social:return tr(L"偶尔双人互动",L"Occasional duos");
        case Swing:return tr(L"MJ 高速荡丝",L"MJ web swinging");
        case Automatic:return tr(L"自动单人动作",L"Idle animations");
        case Shuffle:return tr(L"随机轮换",L"Shuffle");
        case Next:return tr(L"随机换人",L"Next random pet");
        case Exit:return tr(L"退出桌宠",L"Quit app");
        case OpenPanel:return tr(L"主菜单",L"Main menu");
    }
    return L"";
}
