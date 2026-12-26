#include "NightRail.h"

namespace tide {
namespace {
using enum Freight;
const Service lines[RailLines]={
    {5,6,L"壹   沉在水里的站台",L"原来学坊每天早晨的第一声钟，都来自一辆水下的空车。",
      L"司索人 · 渡青",L"敲钟学徒  乌豆",L"排钟学坊门房",L"粉笔盒",L"“我的手抖。请替我写四个字，今、天、上、课。”",
      L"黑板上挤满了回答。第一排的人把旁边的凳子也擦了一遍。",L"下课铃响了。乌豆还站在门外，等那盒粉笔。",L"课铃  ·  成功弹反时恢复 12 体力",
      0x112f4d,0x308991,0xff81f6e3,
      {{L"第一声早班铃",{Light,Relay,Skirmish,Luggage,Pair}},
       {L"铃锤检车所",{Courier,Sniper,Light,Anvil,Thunder}},
       {L"学徒通勤票",{Rescue,Pair,Relay,Skirmish,Pursuit}},
       {L"门房的红旗",{Luggage,Twins,Light,Anvil,Nightman}}}},
    {7,8,L"贰   送雨的末班车",L"每到落雨的日子，坏掉的表都会不约而同地走快一分钟。",
      L"剪雨人 · 九刻",L"缝伞师傅  娑",L"雨廊第三间铺子",L"四根伞骨",L"“这把伞两个人撑刚好。我要等一个迟到的人。”",
      L"雨下了一夜。早上你看见，水洼里有两双并排的脚印。",L"伞面已经缝好，细密的针脚一直通到街角。",L"伞架  ·  极限翻滚回 9 点生命",
      0x20315a,0x5c86a1,0xffa1ddff,
      {{L"漏掉的一分钟",{Sniper,Luggage,Relay,Pair,Rescue}},
       {L"半把旧伞",{Pursuit,Anvil,Skirmish,Light,Twins}},
       {L"听漏处",{Courier,Thunder,Sniper,Rescue,Anvil}},
       {L"雨还没停",{Twins,Courier,Pair,Thunder,Nightman}}}},
    {9,10,L"叁   带翅膀的邮戳",L"剧团散场以后，道具鸟把所有没寄出的情书叼上了车。",
      L"灰鸽侯 · 棋",L"提词员  米叶",L"未寄邮塔顶楼",L"剪碎的台词",L"“那句话我在幕布后说了三百遍，只有他没听见。”",
      L"米叶把戏里的名字划掉，写上自己的。那封信终于飞了出去。",L"最后一页只写了一个‘你’。她还缺一封信。",L"羽章  ·  换锋接刃额外积 8 潮息",
      0x422448,0xab5d68,0xffffbd74,
      {{L"纸鸟试飞",{Relay,Pursuit,Courier,Anvil,Sniper}},
       {L"寄不出的称呼",{Twins,Light,Thunder,Pair,Luggage}},
       {L"丢失的剧本",{Rescue,Anvil,Sniper,Pursuit,Twins}},
       {L"鸽群归巢",{Skirmish,Thunder,Luggage,Rescue,Nightman}}}},
    {11,12,L"肆   第七节空厢",L"钟室和总站之间，车掌总会数出一节图纸上没有的车厢。",
      L"验票吏 · 白镰",L"学徒车掌  乙",L"总站失物柜",L"打孔钳",L"“一钳一个月亮。夜班的人，也得有片星空。”",
      L"万千小孔里漏出了星光。车掌不再需要把灯藏到怀里。",L"检票亭里挂着一幅星图，有几颗星还没亮。",L"打孔  ·  破防一击额外积 8 潮息",
      0x302543,0x885d90,0xfff09df2,
      {{L"车门边的月相",{Anvil,Light,Twins,Sniper,Courier}},
       {L"检修道",{Thunder,Rescue,Pair,Luggage,Pursuit}},
       {L"窗上的小孔",{Sniper,Relay,Anvil,Courier,Twins}},
       {L"去往不存在的站",{Pursuit,Thunder,Skirmish,Relay,Nightman}}}},
    {12,14,L"伍   昨天开来的车",L"左边车窗里的人刚刚坐下，右边的人已经站了起来。",
      L"留影客 · 白栖",L"暗房师傅  霜",L"镜海背面",L"四块底片",L"“相片上只剩衣服。别擦，脸在玻璃背面。”",
      L"最后一块玻璃翻过来。合照里多了一个正在按快门的人。",L"她用布盖住冲印盘，让底片多留一天。",L"底片  ·  借相结束时恢复 18 体力",
      0x183347,0x82a1a7,0xff9bf2ff,
      {{L"重影",{Twins,Relay,Sniper,Rescue,Pair}},
       {L"底片见光",{Luggage,Thunder,Anvil,Twins,Courier}},
       {L"暗房翻面",{Pair,Rescue,Pursuit,Thunder,Light}},
       {L"镜中车掌",{Twins,Luggage,Pursuit,Anvil,Nightman}}}},
    {12,15,L"陆   不报站的支线",L"这条线没有名字。站台上每一位等车人，都带着一碗热汤。",
      L"分汤人 · 昙",L"灶台帮工  十七",L"无名港通宵灶",L"陶碗的残片",L"“汤凉了能再温。碗碎了，回来的人就找不着位子了。”",
      L"拼好的碗透着细细的金线。灶上那锅汤，第一次见了底。",L"一副筷子横在空位前。汤还在炉子上。",L"热汤  ·  药剂额外恢复 16 生命",
      0x382427,0xac7848,0xffffb354,
      {{L"碗底的姓氏",{Rescue,Anvil,Relay,Twins,Luggage}},
       {L"没开灯的食堂",{Skirmish,Pursuit,Thunder,Sniper,Pair}},
       {L"守夜的炉火",{Courier,Luggage,Rescue,Pair,Twins}},
       {L"最后一碗汤",{Thunder,Relay,Pursuit,Sniper,Nightman}}}},
    {12,13,L"柒   天尽线",L"两行铁轨铺到天边，列车第一次追上了当年离港的那声钟。",
      L"役夜人 · 朔",L"报时姑娘  荻",L"钟庭下的空房",L"四枚回程票",L"“哪怕他只能来一次，也该有一张回去的票。”",
      L"荻把票夹进他的旧靴子里。第二天，门口的泥地上有了新的鞋印。",L"她在门槛上坐下，数着亮起来的车窗。",L"回程  ·  每次击败敌人恢复 6 生命",
      0x421928,0xa34546,0xffff7651,
      {{L"逆光的轨枕",{Pursuit,Pair,Courier,Twins,Thunder}},
       {L"没有日期的票",{Sniper,Rescue,Anvil,Relay,Luggage}},
       {L"车头的时针",{Twins,Thunder,Skirmish,Pursuit,Pair}},
       {L"等我回来",{Anvil,Rescue,Twins,Thunder,Nightman}}}}
};
}
const Service& nightLine(int line){return lines[std::clamp(line,0,RailLines-1)];}
int serviceTo(int to){
    for(int i=0;i<RailLines;i++)if(lines[i].to==to)return i;
    return -1;
}
int Tickets::total()const{
    int n=0;for(const auto& s:lines)n+=s.parcels();return n;
}
int Tickets::complete()const{
    int n=0;for(const auto& s:lines)n+=s.arrived();return n;
}
bool Tickets::canWear(int id)const{
    return id==0||(id>0&&id<=RailLines&&lines[id-1].parcels()==RailStops);
}
bool Tickets::valid(const BellBook& book)const{
    if(!canWear(benefit)||pending< -1||pending>=RailLines||mishaps<0||mishaps>1000000)return false;
    for(int i=0;i<RailLines;i++){
        const auto& s=lines[i];
        if(s.progress<0||s.progress>RailStops*Cars||s.punched>=mark(s.progress/Cars))return false;
        if(s.carrying&&s.progress%Cars==0)return false;
        if((s.progress||i==pending)&&!book.defeated(nightLine(i).pier))return false;
    }
    if(pending<0)return !through;
    if(book.place<0)return false;
    if(!through)return true;
    const int start=nightLine(pending).pier;
    return book.defeated(book.place)&&(start==book.place||(start==12&&book.place>=LookingGlass));
}
float Train::lift()const{return 2.09f*std::sin(3.14159265f*jump/.372f);}
bool Train::marked(int side,float x)const{
    if(!beam||side!=beam)return false;
    return x>=rear()-.58f&&x<=front()+.58f;
}
bool Train::onRoof(V3 p)const{
    return std::abs(std::abs(p.z)-trackGap)<=roofDepth&&p.x>=-6.66f&&p.x<=coachLength*(Cars-1)+6.66f;
}
bool Train::canStand(V3 p)const{
    return onRoof(p)&&p.x>=rear()-.39f&&p.x<=front()+(cleared?.57f:0);
}
V3 Train::landing(V3 origin)const{
    float x=std::clamp(origin.x,rear()+.19f,front()-.19f);
    return {x,0,-railSide(origin)*trackGap};
}
int Train::needed()const{
    switch(job()){
    case Freight::Light:return 2;
    case Freight::Relay:return 3;
    case Freight::Luggage:return 2;
    case Freight::Rescue:return 3;
    case Freight::Courier:return 4;
    default:return 0;
    }
}
V3 Train::objective()const{
    if(cleared)return coachPoint(car,rail,0.f,6.74f);
    int i=std::min(3,signal);
    int side=(i%2?1:-1)*homeRail();
    if(job()==Freight::Rescue){
        constexpr float offsets[]={2.8f,-2.8f,4.28f};
        return coachPoint(car,side,i==1?1.f:-1.f,offsets[std::min(i,2)]);
    }
    if(job()==Freight::Courier){
        constexpr float offsets[]={-2.68f,.95f,-.21f,3.98f};
        return coachPoint(car,side,i%2?1.66f:-1.4f,offsets[i]);
    }
    if(job()==Freight::Luggage)return coachPoint(car,side,0,2.74f-i*3.08f);
    return coachPoint(car,side, i%2?1.34f:-1.48f, i==0?-2.95f:i==1?3.88f:-.61f);
}
}
