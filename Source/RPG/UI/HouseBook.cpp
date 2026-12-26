#include "Mariner.h"
namespace tide {
namespace {
using namespace ink;
W nameOf(int id){return id?cabin(id).pet:L"独行";}
W numbering(int value){return L"0"+n(value);}
Color inkFor(int i){return mix(legend(i).light,white,.34f)&0xffffff;}
W taskKey(const Game& g){return g.gamepad?L"A":L"Enter";}
W closeKey(const Game& g){return g.gamepad?L"B":L"Esc";}
void hullSign(Canvas& d,float x,float y,Color c){
    for(float s:{-1.f,1.f}){
        d.line(x,y+23,x+42*s,y-4,c,2.2f);
        d.line(x+42*s,y-4,x+21*s,y+19,c,1.8f);
        d.line(x+21*s,y+19,x,y+23,c,1.8f);
        d.line(x+s*27,y-4,x+s*8,y-26,c,2.2f);
        d.line(x+s*27,y-4,x+s*8,y+4,c,1.3f);
        d.line(x+s*8,y+4,x+s*8,y-26,c,1.3f);
        d.line(x+s*9,y+28,x+s*52,y+28,c,1.f,.56f);
    }
    d.line(x,y-34,x,y+14,c,1.65f);gem(d,x,y-37,4,c);
}
void row(Canvas& d,const Game& g,int i,float x,float y,float w,const W& heading,const W& value,Color c){
    bool hot=g.cursor==i;
    strip(d,x,y,w,54,hot,c);
    if(hot)gem(d,x+24,y+27,5,c,1.5f);
    d.text(x+48,y+27,heading,22,hot?white:fog,-1);
    d.text(x+w-21,y+27,value,18,c,1);
}
void deck(Canvas& d,const Game& g){
    const auto& state=g.houseboat;
    const auto& ship=g.save.house;
    int near=state.nearby();
    d.rect(56,46,386,112,dusk,.84f);
    hullSign(d,128,107,brass);
    d.text(205,81,L"候 鸟 号",30,white,-1,true);
    d.text(205,124,L"余烬   "+n(g.save.purse)+L"    ·    "+nameOf(ship.friendId),19,brass,-1);
    // The deck chart mirrors the physical berths, bow at the top.
    d.rect(1150,45,394,235,dusk,.9f);
    d.text(1175,76,L"船舱   "+n(countBits(ship.berths))+L" / 8",21,white,-1,true);
    d.text(1515,76,g.bindLabel(12)+L"    选舱",18,brass,1);
    rule(d,1179,1516,105);
    d.line(1348,126,1348,243,fog,1,.43f);
    for(int i=1;i<=8;i++){
        float s=i%2?-1.f:1.f,x=1348+37*s,y=240.f-36*((i-1)/2);
        Color c=near==i?brass:ship.built(i)?green:canFrame(i,g.save.trip)?white:ash;
        if(ship.built(i))checkMark(d,x,y,c,.83f);else gem(d,x,y,5,c,1.33f);
        d.text(x+18*s,y,cabin(i).room,17,c,int(-s));
        if(near==i)ring(d,x,y,12,c,1.31f);
    }
    gem(d,1348+state.p.x*2.86f,194+5.11f*state.p.z,5.5f,white,2.3f);
    d.rect(52,792,296,72,dusk,.91f);
    d.text(200,829,g.gamepad?L"菜单键   返回灯火":L"Esc     返回灯火",21,brass);
    d.rect(1192,792,352,72,dusk,.88f);
    d.text(1368,829,g.bindLabel(5)+L"    留声匣  /  换曲",19,white);
    if(near){
        d.rect(520,730,560,88,dusk,.94f);rule(d,550,1050,731);
        d.text(800,756,W(legend(near).name)+L"    /    "+legend(near).npc,17,inkFor(near));
        d.text(800,789,g.bindLabel(10)+L"    "+cabin(near).room+L"    ·    "+cabin(near).pet,23,white);
    }else{
        d.rect(498,799,604,58,dusk,.82f);
        d.text(800,829,ship.berths?L"靠近柜台更换随行伙伴。舱图可以直接带你过去。":L"走近柜台，用余烬修好船舱，带走一只机关伙伴。",19,white);
    }
    if(g.msgTime>0){
        d.rect(556,68,488,54,dusk,.89f);d.text(800,95,g.msg,20,green);
    }
}
void roster(Canvas& d,const Game& g){
    const auto& ship=g.save.house;
    d.rect(0,0,1600,900,dusk,.91f);
    d.text(222,110,L"候 鸟 号    /    八  海  舱  图",38,white,-1,true);
    d.text(1374,110,L"随行   "+nameOf(ship.friendId)+L"      /      精制   "+n(countBits(ship.brass))+L" · 8",22,green,1);
    rule(d,221,1379,164);
    for(int rowId=0;rowId<SeaCount;rowId++){
        int i=rowId+1;
        float x=221.f+593*(rowId%2),y=206.f+127*(rowId/2);
        const auto& a=cabin(i);
        bool hot=rowId==g.cursor,done=ship.built(i),unlocked=canFrame(i,g.save.trip);
        Color c=hot?brass:done?green:unlocked?white:ash;
        strip(d,x,y,565,114,hot,c);
        monogram(d,i,x+65,y+58,1.22f,hot?brass:inkFor(i));
        d.text(x+130,y+36,W(a.room)+L"  ·  "+a.pet,25,hot?white:c,-1,true);
        d.text(x+130,y+78,a.action,19,fog,-1);
        W label=!unlocked?L"灯芯 "+n(legend(i).cost):!done?n(a.price)+L" 余烬":ship.tuned(i)?L"已精制":L"已修建";
        d.text(x+544,y+36,label,18,c,1);
        if(ship.friendId==i)d.text(x+544,y+78,L"随行中",17,green,1);
    }
    d.text(800,753,W(legend(g.cursor+1).npc)+L"    /    "+cabin(g.cursor+1).talent,21,brass);
    d.text(800,821,(g.gamepad?W(L"方向键"):W(L"↑ ↓ ← →"))+L"   选择      "+taskKey(g)+L"   前往柜台      "+closeKey(g)+L"   回到船上",20,fog);
}
void order(Canvas& d,const Game& g){
    d.rect(0,0,1600,900,dusk,.73f);
    d.rect(431,190,738,531,dusk,.988f);
    int i=g.houseboat.station;
    bool tuned=g.save.house.built(i);
    auto& a=cabin(i);
    W action=tuned?W(L"精制    /    ")+a.pet:W(L"修建    /    ")+a.room;
    d.text(800,254,action,38,white,0,true);rule(d,487,1113,308);
    d.text(800,361,tuned?a.upgrade:a.talent,22,green);
    d.text(800,417,L"余烬    "+n(g.save.purse)+L"      →      "+n(g.save.purse-g.orderCost()),24,brass);
    d.text(800,464,L"本次花费不能撤销。随行伙伴可以随时回船更换。",17,fog);
    row(d,g,0,489,505,622,L"再想想",closeKey(g),green);
    row(d,g,1,489,579,622,tuned?L"确认精制":L"确认修建",L"−  "+n(g.orderCost()),brass);
    d.text(800,681,taskKey(g)+L"    选择",18,ash);
}
void card(Canvas& d,const Game& g){
    auto& a=g.houseboat;
    int i=a.station;
    const auto& spec=cabin(i);const auto& story=legend(i);
    const auto& ship=g.save.house;
    bool built=ship.built(i),tuned=ship.tuned(i),open=canFrame(i,g.save.trip);
    int answer=g.save.trip.islands[i-1].request;
    Color dye=inkFor(i);
    d.rect(799,0,801,900,dusk,.974f);
    for(int j=0;j<10;j++)d.rect(799.f-13*(j+1),0,13.5f,900,dusk,.9f-j*.087f);
    d.rect(64,60,540,82,dusk,.92f);monogram(d,i,118,101,.88f,dye);
    d.text(171,101,numbering(i)+L"  /  "+story.name+L"  ·  "+spec.room,23,white,-1,true);
    d.rect(87,690,591,132,dusk,.93f);
    d.text(116,721,built?W(story.npc):W(L"舱室草图   ·   ")+story.npc,19,dye,-1);
    W tale=answer>=2&&built?(answer==2?spec.answerA:spec.answerB):spec.description;
    wrap(d,116,764,tale,26,20,white);
    if(g.save.past[i-1].remembers(8)){
        d.rect(87,840,591,44,dusk,.93f);
        d.text(117,862,W(L"旧梦遗物     /     ")+recollection(i).token,19,brass,-1);
    }
    d.text(864,98,L"候 鸟 号    /    机 关 伙 伴",20,brass,-1);
    d.text(1469,98,L"余烬   "+n(g.save.purse),22,brass,1);
    rule(d,865,1469,130);
    d.text(864,200,spec.pet,50,white,-1,true);
    d.text(1469,200,ship.friendId==i?L"随 行 中":tuned?L"已精制":built?L"已修建":L"未修建",21,dye,1);
    d.text(864,282,W(L"触发   /   ")+spec.action,21,green,-1);
    d.text(864,326,spec.talent,20,white,-1);
    d.text(864,402,tuned?W(L"精制   /   已启用"):answer>=2?W(L"精制   /   已收到回礼"):W(L"精制   /   答复《")+story.tale+L"》后可制作",20,tuned?green:brass,-1);
    d.text(864,445,spec.upgrade,20,tuned?white:fog,-1);
    if(g.msgTime>0)d.text(864,495,g.msg,18,green,-1);
    W tag=!open?L"需要 "+n(story.cost)+L" 灯芯":tuned?L"已完成":built&&answer<2?L"等待心愿答复":n(g.orderCost())+L" 余烬";
    row(d,g,0,864,527,606,built?L"精制机关":L"修建船舱",tag,g.canOrder()?brass:ash);
    row(d,g,1,864,589,606,ship.friendId==i?L"让伙伴留在船上":L"请它随行",L"一次一位",built?green:ash);
    row(d,g,2,864,651,606,L"展开舱图",g.gamepad?L"视图键":L"M",brass);
    row(d,g,3,864,713,606,L"离开柜台",closeKey(g),brass);
    d.text(864,818,L"伙伴只参与岸上战斗。试剑、海战和守夜保持原规则。",18,fog,-1);
}
}
void drawHouse(Canvas& d,const Game& g){
    if(g.mode==Mode::Deck)deck(d,g);
    else if(g.mode==Mode::Manifest)roster(d,g);
    else if(g.mode==Mode::Order)order(d,g);
    else card(d,g);
}
void drawInvitation(Canvas& d,const Game& g){
    const auto& crew=g.save.house;
    d.rect(1057,410,370,184,dusk,.84f);
    rule(d,1082,1402,413);
    d.text(1086,456,L"候 鸟 号",28,white,-1,true);
    d.text(1399,456,n(countBits(crew.berths))+L"  /  8 舱",19,brass,1);
    d.text(1086,505,!crew.berths?L"修建船舱   ·   结交机关伙伴":W(L"随行    ")+nameOf(crew.friendId),19,green,-1);
    d.text(1086,551,g.gamepad?L"视图键    登船":L"M    登船",20,brass,-1);
}
void drawPet(Canvas& d,const Game& g){
    int id=g.save.house.friendId;
    if(!id||!g.attend())return;
    const auto& p=g.pet;
    W detail=p.remaining>0?(id==4?n(p.charges)+L" 鳞":W(L"响应")):p.cooldown>0?n(int(std::ceil(p.cooldown)))+L" 秒":cabin(id).action;
    const Color c=p.remaining>0?brass:p.cooldown>0?fog:green;
    d.rect(364,104,249,37,dusk,.81f);
    gem(d,381,123,6,inkFor(id),2);
    d.text(397,122,cabin(id).pet,17,white,-1);
    d.text(601,122,detail,16,c,1);
}
}
