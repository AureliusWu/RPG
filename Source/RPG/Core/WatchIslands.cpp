#include "Tide.h"

namespace tide {
const WatchIsland& watchIsland(int which){
    using D=Duty;
    // Every island is a four-part night. Ringing both notes and cutting a
    // stretched rope use the same lantern, but require different positioning.
    static const WatchIsland coast[Vigils]={
        {L"借火堤",L"灯塔里还有个人。你举起手，他也举起手。沛把一盏灯放在你们中间。",
         L"“我第一次点亮它时，也得有个人帮忙。”灯背刻着两个相同的名字。",
         0x102337,0x384957,0xbb8347,0x74e9db,
         {{{D::Couple,3,0,0},{D::Unbind,3,1,0},{D::Beacon,2,2,1},{D::Couple,4,4,1}}}},
        {L"流星井",L"小孩说天上有一口井。每到晚上，旧的星星就从那里掉进海里。",
         L"你们把捡来的星星放进空药瓶。小孩挑了最小的一颗，说那是他家。",
         0x142235,0x435375,0xcdb68a,0x9cdfff,
         {{{D::Defend,7,0,0},{D::Couple,3,3,2},{D::Unbind,4,5,1},{D::Defend,11,2,2}}}},
        {L"潮线织坊",L"织机开动时，海上的绳结都会收紧。有人用它缝补被风扯开的航图。",
         L"荻裁下最后一段线。她缝的不是地图，是一件两个人才撑得起来的雨衣。",
         0x211832,0x564462,0xce9c61,0xf0acdf,
         {{{D::Unbind,5,3,2},{D::Beacon,3,4,3},{D::Defend,9,4,1},{D::Unbind,6,7,3}}}},
        {L"白鸥瞭台",L"守岸人把一年的风向写在旗子上。今夜的旗子全指向同一片无风的海。",
         L"旗布落下，一群不怕人的白鸥飞了出来。它们的脚上都系着报平安的信。",
         0x14383d,0x527c7b,0xf2c58a,0x9efdc9,
         {{{D::Couple,4,6,4},{D::Beacon,3,6,1},{D::Unbind,5,9,3},{D::Defend,13,5,4}}}},
        {L"倒燃灯室",L"越往下，灯光越亮。你在玻璃后看见自己的影子，比你先一步转身。",
         L"“换班了。”你们第一次同时开口，铁门后传来鲸的呼吸。",
         0x341d27,0x654344,0xe7a354,0xffbb69,
         {{{D::Defend,10,6,3},{D::Unbind,6,8,4},{D::Couple,5,9,2},{D::Beacon,4,8,4}}}},
        {L"鲸背上的灯塔",L"海面正在升高。整座灯塔驮在一头鲸的背上，而锁住它的，正是那串旧名字。",
         L"鲸潜了下去。留在原地的只剩一盏灯。你们可以把它放上岸，也可以还给海。",
         0x101b2c,0x33415d,0xb19060,0x65ffe8,
         {{{D::Couple,4,7,2},{D::Defend,12,7,1},{D::Unbind,5,9,4},{D::Leviathan,1,0,0}}}}
    };
    return coast[std::clamp(which,0,Vigils-1)];
}
bool Keepsake::valid()const{
    if(light<0||light>2||(light&&complete()!=Vigils))return false;
    for(int i=0;i<Vigils;++i){
        if(times[i]<0||times[i]>360000||harsh[i]<0||harsh[i]>360000)return false;
        if((times[i]&&!open(i))||(!times[i]&&harsh[i]))return false;
    }
    return true;
}
std::wstring watchTime(int tenths){
    if(tenths<1)return L"—";
    int sec=tenths/10%60;
    return std::to_wstring(tenths/600)+L" 分 "+(sec<10?L"0":L"")+std::to_wstring(sec)+L"."+std::to_wstring(tenths%10)+L" 秒";
}
bool NightWatch::coupled(V3 at)const{
    if(!hasShade)return false;
    return (length(at-first)<watchSealRadius&&length(shade-second)<watchSealRadius)||
           (length(at-second)<watchSealRadius&&length(shade-first)<watchSealRadius);
}
bool NightWatch::across(V3 at,V3 point,float radius)const{
    if(!hasShade)return false;
    V3 line=at-shade;
    const float span=length(line);
    if(span<3.2f)return false;
    const V3 axis=line*(1.f/span);
    const float t=dot(axis,point-shade);
    return t>=1.32f&&t<=span-1.32f&&length(shade+axis*t-point)<radius;
}
bool NightWatch::covered(V3 at,V3 point,float reach)const{
    return length(point-at)<=reach||(hasShade&&(length(point-shade)<=reach||across(at,point,watchEdge)));
}
std::wstring watchHint(const Game& g){
    const auto& w=g.watch;
    auto hand=g.bindLabel(10),sword=g.bindLabel(4);
    if(w.duty()==Duty::Beacon)return w.hasShade?L"灯影会和你同时出刀    ·    击退守夜人":hand+L" 留灯影在身后，形成夹击";
    if(w.duty()==Duty::Defend){
        if(!w.hasShade||length(w.shade)>2.7f)return hand+L" 在井心留下灯影，拦截落星";
        return sword+L" 挥刀拦星    /    "+g.bindLabel(6)+L" 贴身弹回";
    }
    if(w.duty()==Duty::Leviathan&&!w.wards)
        return L"避开鲸尾和潮圈。赤索出现时，用灯线割断";
    if(w.score>=w.goal()&&w.duty()!=Duty::Leviathan)return L"灯已燃起    ·    击退剩余守卫";
    if(w.duty()==Duty::Couple){
        if(w.coupled(g.hero.p))return sword+L"  出刀合灯";
        if(w.hasShade&&(length(w.shade-w.first)<watchSealRadius||length(w.shade-w.second)<watchSealRadius))
            return L"走进另一枚菱形灯印，出刀合灯";
        return hand+L" 在任一菱形灯印里留下灯影";
    }
    if(w.across(g.hero.p,w.target))return sword+L"  灯线已穿过绳结    ·    出刀割断";
    return w.hasShade?L"让灯线穿过赤色绳结，再出刀":hand+L" 留影，走到赤结另一边，再出刀";
}
}
