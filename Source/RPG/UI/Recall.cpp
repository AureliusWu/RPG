#include "Hud.h"

namespace tide {
namespace second {
using W=std::wstring;
constexpr Color page=0x060f16,pale=0xffefd8,brass=0xf6c171,grey=0xafc4c8,
                red=0xff865a,green=0x78e4cd,bar=0x375362;
W num(int n){return std::to_wstring(n);}
W timeLabel(float seconds){
    int h=int(.5f+std::max(seconds,0.f)*100);
    return num(h/100)+L"."+num(h/10%10)+num(h%10);
}
W cause(const Contact& hit){
    switch(hit.kind){
    case Threat::Extinguish:return L"最后一颗火星落地";
    case Threat::Wreck:return L"船体破裂";
    case Threat::Beam:return L"横梁";
    case Threat::Floor:return L"不可弹反";
    case Threat::Arrow:return L"飞矢";
    default:return L"近身攻击";
    }
}
W advice(const Game& g,const Contact& hit){
    if(hit.kind==Threat::Extinguish)return L"迎向火星按 "+g.bindLabel(6)+L" 反弹，或用武器扫开。";
    if(hit.kind==Threat::Wreck)return g.bindLabel(7)+L"   侧向冲刺离开炮线，留意剩余风力。";
    if(hit.kind==Threat::Beam)return g.bindLabel(10)+L"   切到另一列车，或翻过标线。";
    if(hit.early>0)return L"弹反窗口早了约 "+num(int(hit.early*1000+.5f))+L" 毫秒。稍等再按 "+g.bindLabel(6)+L"。";
    if(hit.winded)return L"命中时体力见底。少追一刀，留力防守。";
    if(hit.drinking)return L"喝药时无法还手。等对方挥空再补给。";
    if(hit.kind==Threat::Floor)return g.bindLabel(7)+L"   离开预警范围，或迎着攻击翻滚。";
    if(hit.attacking)return L"出招时被截住了。先弹反，再贴近重击。";
    if(hit.kind==Threat::Arrow)return L"等飞矢快要触身，按 "+g.bindLabel(6)+L" 弹回去。";
    return L"等脚边出现「反」，按 "+g.bindLabel(6)+L"，再重击。";
}
W pose(const Game& g){
    if(g.afloat())return g.boat.safe>0?L"闪避保护":L"掌舵";
    if(g.riding()&&g.train.commuting())return L"跃轨";
    if(g.hero.state==Act::Parry)return g.hero.elapsed<.255f?L"弹反窗口":L"弹反收势";
    if(g.hero.state==Act::Dodge)return g.inv>0?L"翻滚保护":L"翻滚收势";
    if(g.hero.state==Act::Heal)return L"饮药";
    if(g.hero.state==Act::Stun)return L"踉跄";
    if(g.hero.state==Act::Attack)return L"轻击";
    if(g.hero.state==Act::Heavy)return L"重击";
    if(g.hero.state==Act::Skill)return L"战技";
    return g.hero.moving>.1f?L"移动":L"静止";
}
void notch(Canvas& d,float x,float y,float r,Color c,bool solid){
    for(int i:{1,-1})for(int j:{1,-1})d.line(x+i*r,y,x,y+j*r,c,2.47f);
    if(solid)d.rect(x-r*.34f,y-r*.34f,r*.68f,r*.68f,c);
}
void vitals(Canvas& d,const Game& g){
    bool sea=g.afloat();
    int hp=int(std::ceil(sea?g.boat.hp:g.hero.health));
    int limit=int(std::ceil(sea?g.boat.hpMax:g.hero.cap));
    d.rect(49,40,391,93,page,.89f);
    d.text(74,68,sea?L"船体":L"生命",19,grey,-1);
    d.text(141,69,num(hp)+L" / "+num(limit),22,pale,-1);
    d.text(412,69,pose(g),20,brass,1);
    d.rect(74,94,337,9,bar);
    d.rect(74,94,337.f*hp/std::max(1,limit),9,red);
    d.rect(74,112,268,6,bar);
    d.rect(74,112,268*std::clamp(sea?g.boat.wind/100.f:g.stamina/g.maxStamina(),0.f,1.f),6,green);
    if(sea)return;
    V3 target=cameraTarget(g),cam=target+cameraOffset(g);
    V3 dir=unit(target-cam),up=cross(V3{1,0,0},dir),gap=g.hero.p-cam;
    float k=HudViewport::focal/std::max(.1f,dot(gap,dir));
    drawTells(d,g,{800+gap.x*k,450-dot(gap,up)*k,1},false);
}
}
void drawRewindKey(Canvas& d,const Game& g){
    using namespace second;
    float y=g.review.promptY(g);
    d.rect(551,y-26,498,52,page,.92f);
    d.line(552,y+25,1048,y+25,bar,1.78f);
    notch(d,578,y,6,green,true);
    d.text(802,y,g.gamepad?L"视图键    回看最后一击  /  自己试一次":L"M    回看最后一击  /  自己试一次",21,green);
}
void drawSecondChance(Canvas& d,const Game& g){
    using namespace second;
    auto& r=g.review;
    auto& scene=g.visible();
    const bool practice=r.trial(),result=r.state==Viewing::Result;
    vitals(d,scene);
    d.rect(568,41,464,65,page,.94f);
    d.text(800,73,practice?L"借 招    /    亲 自 试 一 次":result?L"借 招    /    收 势":L"回 灯    /    最 后 一 击",25,practice?green:brass,0,true);
    d.rect(1159,40,393,93,page,.89f);
    d.text(1185,68,practice?L"练习剩余":result?L"练习次数":L"距命中",19,grey,-1);
    if(practice)d.text(1527,68,timeLabel(r.deadline-r.elapsed)+L" 秒",23,green,1);
    else if(result)d.text(1527,68,num(r.retries),23,green,1);
    else d.text(1527,68,timeLabel(r.remaining())+L" 秒",23,brass,1);
    W cost=cause(r.last);
    if(r.last.damage>0)cost+=L"    − "+num(r.last.damage);
    d.text(1527,108,practice||result?L"练习不计入存档":cost,20,practice||result?grey:red,1);
    float age=0;
    int button=r.pressed(age);
    if(button>=0){
        d.rect(49,142,391,42,page,.89f);
        d.text(74,163,L"按下   "+g.bindLabel(button),20,green,-1);
        d.text(412,163,timeLabel(age)+L" 秒前",19,grey,1);
    }
    if(practice){
        d.rect(349,816,902,57,page,.91f);
        W actions=scene.afloat()?g.bindLabel(7)+L"  冲刺      "+g.bindLabel(6)+L"  反击":
            g.bindLabel(6)+L"  弹反      "+g.bindLabel(7)+L"  翻滚"+(scene.riding()?L"      "+g.bindLabel(10)+L"  跃轨":W());
        d.text(800,842,actions+(g.gamepad?L"         菜单键   放下":L"         Esc   放下"),22,pale);
        d.rect(350,870,900*std::clamp(r.elapsed/r.deadline,0.f,1.f),3,green);
        return;
    }
    d.rect(100,670,1400,214,page,.96f);
    if(result){
        d.text(178,711,r.survived?L"挺过了这一击":L"没能撑过原来的时刻",28,r.survived?green:brass,-1,true);
        W summary=W(L"受伤  ")+num(r.injuries);
        if(!scene.afloat())summary=L"弹反  "+num(r.deflected)+L"       极限翻滚  "+num(r.rolled)+L"       "+summary;
        d.text(1420,714,summary,21,pale,1);
        d.text(800,770,L"只在练习里改写这几秒。回到旅途时，会保留原来的结算。",22,grey);
        d.line(179,803,1421,803,bar);
        d.text(446,842,g.gamepad?L"A    回看原来的战斗":L"Enter    回看原来的战斗",22,pale);
        d.text(1083,842,g.gamepad?L"RT    从同一刻再试":L"K    从同一刻再试",23,green);
        return;
    }
    W speed=r.paused?W(L"暂停"):r.rate<.4f?W(L"¼ 速"):r.rate<.9f?W(L"半速"):W(L"原速");
    d.text(165,710,speed,24,brass,-1,true);
    d.text(800,710,advice(g,r.last),24,pale);
    d.text(1431,710,g.gamepad?L"B   返回":L"Esc   返回",19,grey,1);
    auto x=[&](float t){return 212+1176*t/r.duration;};
    d.line(212,772,1388,772,bar,5);
    d.line(212,772,x(r.head),772,green,4);
    for(float t=.25f;t<r.duration;t+=.25f){
        bool tick=int(t*4+.5f)%4==0;
        d.line(x(t),tick?755.f:763.f,x(t),769,grey,tick?2.f:1.f);
    }
    for(int n=0;n<12;n++){
        float at=r.mark(n);if(at<0)break;
        notch(d,x(at),772,n?7.f:11.f,red,true);
    }
    d.line(x(r.head),751,x(r.head),795,pale,3.8f);
    W play=r.paused?(r.remaining()<.001f?L"重看":L"继续"):L"暂停";
    d.text(172,839,(g.gamepad?W(L"A    "):W(L"Enter    "))+play,21,pale,-1);
    d.text(523,839,L"← →   微调",20,grey);
    d.text(762,839,L"↑ ↓   变速",20,grey);
    d.rect(928,809,385,57,green,.14f);
    d.text(1120,838,g.gamepad?L"RT   自己试一次":L"K   自己试一次",23,green,0,true);
}
}
