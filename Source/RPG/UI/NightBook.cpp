#include "Hud.h"
namespace tide {
namespace {
using W=std::wstring;
constexpr Color paper=0xffecd4,fog=0xacc2c1,brass=0xedbe78,green=0x7ef5de,gray=0x71898d,
                glass=0x11292f,night=0x030f14,coral=0xff946f;
constexpr const wchar_t* terms[]={L"合灯",L"断索",L"拾星",L"换班",L"解缚"};
constexpr const wchar_t* phaseNames[]={L"初更",L"二更",L"三更",L"终更"};
constexpr const wchar_t* wick[]={L"长明   ·   灯影攻击更远",L"守井   ·   多留一盏井灯",L"裁浪   ·   灯线上的伤害提高"};
void spark(Canvas& d,float x,float y,float r,Color c,float w=2){
    for(int k:{-1,1}){
        d.line(x,y-r,x+k*r*.72f,y,c,w);d.line(x,y+r,x+k*r*.72f,y,c,w);
    }
}
void choice(Canvas& d,const Game& g,int id,const W& option,const W& explain){
    float y=461.f+id*74;
    bool selected=g.cursor==id;
    float left=g.mode==Mode::NightChoice?103.f:394.f,right=g.mode==Mode::NightChoice?800.f:1206.f;
    d.rect(left,y,right-left,66,selected?brass:glass,selected?.17f:.45f);
    if(selected){
        d.line(left,y,right,y,brass,1,.8f);d.line(left,y+66,right,y+66,brass,1,.8f);
        spark(d,left+34,y+33,8,brass);
    }
    d.text(left+65,y+33,option,24,selected?paper:fog,-1,true);
    d.text(right-24,y+33,explain,18,selected?brass:fog,1);
}
void listing(Canvas& d,const Game& g){
    auto& w=g.watch;
    const int id=g.cursor;
    const auto& page=g.save.vigil;
    const bool ready=page.open(id);
    const auto& site=watchIsland(id);
    d.text(112,105,L"借  影  灯  塔",46,paper,-1,true);
    d.text(1483,103,W(L"守 夜     /     ")+std::to_wstring(page.complete())+L"   ·   六 夜",22,brass,1);
    d.line(112,158,1484,158,brass,1.3f,.54f);
    for(int i=0;i<Vigils;++i){
        float y=199+i*86.f;
        bool active=id==i;
        if(active){
            d.rect(110,y,590,75,brass,.134f);
            d.rect(110,y,3,75,brass);
            d.line(114,y,700,y,brass,1,.64f);
        }
        bool open=page.open(i);
        Color ink=page.harsh[i]?brass:page.times[i]?green:open?paper:gray;
        spark(d,143,y+38,11,ink);
        if(page.times[i])spark(d,143,y+38,5,ink,3);
        d.text(179,y+38,L"0"+std::to_wstring(i+1),19,ink,-1);
        d.text(244,y+38,watchIsland(i).name,26,active?paper:open?fog:gray,-1,true);
        d.text(677,y+38,!open?L"未至":page.times[i]?watchTime(w.harsh?page.harsh[i]:page.times[i]):L"首次守夜",18,ink,1);
    }
    d.line(741,199,741,715,gray,1,.53f);
    d.text(790,225,site.name,36,paper,-1,true);
    auto letter=W(ready?site.letter:L"完成前一夜，灯塔上的人会为你点亮下一盏灯。");
    if(letter.size()>29){
        auto split=letter.find_last_of(L"。？！，”",28);if(split==W::npos||split<8)split=26;
        d.text(790,290,letter.substr(0,split+1),22,fog,-1);
        d.text(790,325,letter.substr(split+1),22,fog,-1);
    }else d.text(790,301,letter,22,fog,-1);
    if(ready){
        for(int i=0;i<4;++i){
            d.text(796+161.f*i,380,terms[int(site.rounds[i].duty)],20,green,-1);
            if(i!=3)d.line(859+161.f*i,380,932+161.f*i,380,gray,1.6f);
        }
    }
    for(float top:{421.f,497.f,574.f})d.rect(785,top,707,61,glass,.59f);
    d.text(812,451,L"←     武器     →",20,brass,-1);
    d.text(1458,450,weapons[w.weapon],24,paper,1,true);
    d.text(812,527,g.gamepad?L"View    灯芯":L"M     灯芯",20,brass,-1);
    d.text(1458,527,wick[w.wick],21,green,1);
    d.text(812,605,g.gamepad?L"RT    风暴":L"K     风暴",20,brass,-1);
    d.text(1458,605,!page.times[id]?L"守过此夜后解锁":w.harsh?L"风暴   ·   从初更重试":L"普通   ·   从当前更重试",20,
           w.harsh?coral:fog,1);
    d.rect(785,655,707,69,ready?green:gray,ready?.17f:.06f);
    d.text(1138,689,ready?g.gamepad?L"A    举灯出发":L"Enter    举灯出发":L"灯还未亮",24,ready?green:gray);
    d.text(112,805,g.gamepad?L"B     离开灯塔":L"Esc     离开灯塔",21,paper,-1);
    if(page.complete()==Vigils)d.text(494,805,W(g.gamepad?L"Y":L"B")+L"    灯的归处   /   "+
        (page.light==1?L"岸上":page.light==2?L"海上":L"未定"),19,brass,-1);
    d.text(1481,805,L"不消耗旅途的药剂、余烬   ·   每夜通关后记录时间",18,fog,1);
}
void notebook(Canvas& d,const Game& g){
    d.text(800,120,L"一  人  守  两  盏  灯",43,paper,0,true);
    d.line(274,184,1326,184,brass,1,.56f);
    W hint[]={g.bindLabel(10)+L"    把影子留在脚下，再按一次换位置。影子会和你同时出刀。",
        L"把影子放在一枚灯印里，走进另一枚。见到两道实心环时出刀。",
        L"站在绳结一侧留影，再走到另一侧。灯线穿过红结发金光时出刀。",
        L"影子靠近中央的井。落星变金时出刀，也可以在它经过身边时弹反。",
        L"与影子前后夹击。重击能破盾，归潮也会在影子身旁爆开。",
        L"鲸腹被锁时先割断赤索。避开圈和红线，金色的攻击可以弹反。"};
    for(int i=0;i<6;i++){
        float y=245+i*82.f;
        spark(d,293,y,7,i?brass:green);
        d.text(326,y,i?terms[i-1]:L"留影",24,brass,-1,true);
        d.text(486,y,hint[i],21,paper,-1);
    }
    d.rect(510,754,580,76,green,.144f);
    d.text(800,792,g.gamepad?L"A    继续守夜":L"Enter    继续守夜",23,green);
}
void result(Canvas& d,const Game& g){
    auto& w=g.watch;
    if(g.mode==Mode::NightChoice){
        d.picture(Plate::Lightkeeper,0,0,1600,900);
        d.rect(0,0,720,900,night,.5f);
        for(int k=0;k<50;k++)d.rect(720+6.f*k,0,6,900,night,(50-k)*.01f);
        d.text(111,159,L"借 影 灯 塔      /      第 六 夜",19,green,-1);
        d.text(108,228,L"灯 的 归 处",49,paper,-1,true);
        d.line(110,283,365,283,brass,1,.64f);
        d.text(111,340,L"影子把提灯放进你的掌心，朝海的另一边指了指。",24,paper,-1);
        d.text(111,388,L"这次，轮到你给他照路了。",23,brass,-1);
        choice(d,g,0,L"挂在岸上",L"暖金的灯火将跟随你。");
        choice(d,g,1,L"送回海上",L"冷青的星光将跟随你。");
        d.text(111,673,L"可在守夜航图随时切换，旅途的结局不会改变。",19,fog,-1);
        d.text(111,793,g.gamepad?L"A     选择       B     稍后再定":L"Enter     选择       Esc     稍后再定",20,paper,-1);return;
    }
    d.text(800,146,w.island().name,27,brass,0,true);
    if(g.mode==Mode::NightRest){
        d.text(800,236,L"守 夜 暂 歇",43,paper,0,true);
        d.text(800,331,W(phaseNames[w.round])+L"   /   "+terms[int(w.duty())]+L"     ·     "+watchTime(int(w.elapsed*10)),23,green);
        choice(d,g,0,L"继续守夜",L"返回战场");
        choice(d,g,1,L"查看手册",L"五种守夜任务");
        choice(d,g,2,L"从初更开始",L"重置本夜计时");
        choice(d,g,3,L"守夜航图",L"放弃未完成的这一夜");
        return;
    }
    d.text(800,224,w.passed?L"黎 明 已 至":g.hero.health<=0?L"守 夜 人 倒 下":L"井 灯 已 熄",46,paper,0,true);
    W read=w.passed?W(w.island().after):g.hero.health<=0?L"重击与饮药前先等敌人收招。可以回到航图另选武器。":
            L"在井心留下灯影，等落星进入灯影的攻击范围后再挥刀。";
    d.text(800,303,read,22,fog);
    d.text(800,371,watchTime(std::max(1,int(w.elapsed*10+.5f)))+L"       合击   "+std::to_wstring(w.links)+
        L"       受击   "+std::to_wstring(w.hits)+L"       漏星   "+std::to_wstring(w.missed),21,green);
    bool final=w.chapter==Vigils-1;
    choice(d,g,0,!w.passed?(w.harsh?L"重试整夜":L"从当前更重试"):final?L"决定灯的归处":L"下一夜",
           w.passed?(final?L"为灯影选择一条路":watchIsland(w.chapter+1).name):w.harsh?L"风暴挑战":L"恢复生命与药剂，计时保留");
    choice(d,g,1,L"重守此夜",L"从初更重新计时");
    choice(d,g,2,L"守夜航图",L"换装或离开灯塔");
    if(w.passed)d.text(800,748,w.newRecord?L"本夜最佳时间已更新":L"已保留更快的记录",20,brass);
}
}
void drawWatch(Canvas& d,const Game& g){
    if(!g.playing()){
        d.rect(0,0,1600,900,night,g.mode==Mode::NightChart?.92f:.86f);
        if(g.mode==Mode::NightChart)listing(d,g);
        else if(g.mode==Mode::NightHelp)notebook(d,g);
        else result(d,g);
        return;
    }
    const auto& w=g.watch;
    bool well=w.duty()==Duty::Defend;
    d.rect(1115,32,443,123,night,.8f);
    d.text(1140,66,w.island().name,25,paper,-1,true);
    d.text(1534,65,W(w.harsh?L"风暴  /  ":L"")+phaseNames[w.round],19,brass,1);
    d.text(1140,111,terms[int(w.duty())],21,green,-1);
    if(well)for(int k=0;k<w.limit();++k)spark(d,1221+k*23.f,111,9,k<w.hearts?brass:gray,k<w.hearts?3.f:1.f);
    W count=w.wards?L"赤索   "+std::to_wstring(w.wards):g.arena?L"鲸腹已显":std::to_wstring(w.score)+L"  /  "+std::to_wstring(w.goal());
    d.text(1533,110,count,21,w.wards?coral:brass,1);
    if(g.msgTime>0){d.rect(497,80,606,49,night,.83f);d.text(800,104,g.msg,21,brass);}
    if(g.save.trip.tracker&&w.quiet<=0){
        d.rect(407,670,786,47,night,.8f);
        d.text(800,693,watchHint(g),22,paper);
    }
    d.rect(0,829,1600,71,night,.82f);
    d.text(52,864,g.bindLabel(10)+L"  留影     "+g.bindLabel(4)+L"  合击     "+g.bindLabel(5)+L"  重击     "+g.bindLabel(6)+L"  弹反     "+g.bindLabel(7)+L"  翻滚",19,paper,-1);
    d.text(1543,864,g.bindLabel(12)+L"  守夜手册      "+(g.gamepad?L"Start":L"Esc")+L"  暂停",19,brass,1);
}
}
