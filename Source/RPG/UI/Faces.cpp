#include "Mariner.h"

namespace tide {
namespace {
using namespace ink;
void dialPortrait(Canvas& d,int id,float x,float y,float time,Color tone){
    ring(d,x,y,110,tone,1.3f,.23f,72);
    ring(d,x,y,92,tone,1.5f,.52f,48);
    for(int j=0;j<32;j++){
        float a=tau*j/32.f+time*.055f;
        float dx=std::sin(a),dy=std::cos(a);
        float radius=j%4?105.f:112.f;
        d.line(x+dx*96,y+dy*96,x+dx*radius,y+dy*radius,tone,j%4?1.3f:2.4f,j%4?.34f:.8f);
    }
    for(float s:{-1.f,1.f}){
        gem(d,x+127*s,y,6,tone,1.8f);
        d.line(x+139*s,y,x+174*s,y,tone,1.2f,.5f);
    }
    monogram(d,id,x,y,3.4f,tone);
}
}
void drawFaces(Canvas& d,const Game& g){
    using namespace ink;
    const int id=g.cursor;
    bool lit=g.save.ownsAspect(id);
    const auto& spec=aspectOf(id);
    Color tone=id?spec.color:brass;
    d.rect(0,0,1600,900,0x041218,.978f);
    d.text(106,94,L"海 主   /   借 相 谱",43,white,-1,true);
    d.text(1499,99,W(L"取回灯芯，借用海主的身体。     ")+n(g.save.trip.lamps())+L"  /  8",21,brass,1);
    rule(d,104,1498,137);
    for(int i=0;i<=SeaCount;i++){
        const float y=168.f+i*66;
        bool on=i==id,has=g.save.ownsAspect(i);
        Color accent=on?tone:has?white:ash;
        strip(d,104,y,506,59,on,accent);
        monogram(d,i,145,y+30,1.03f,accent);
        d.text(184,y+29,shapeName(i),23,accent,-1,true);
        d.text(307,y+30,i?legend(i).name:L"刻印归潮",18,has?fog:ash,-1);
        if(i==g.save.aspect)d.text(584,y+30,L"当前",18,brass,1);
        else d.text(584,y+30,has?L"可用":L"未解",17,has?green:ash,1);
    }
    d.rect(696,168,802,262,0x15323b,.52f);
    dialPortrait(d,id,889,298,g.save.trip.steady?0:g.clock,tone);
    d.text(1084,217,id?location(id):W(L"沉潮回廊"),19,tone,-1);
    d.text(1080,275,id?legend(id).ruler:L"归钟之人",33,white,-1,true);
    wrap(d,1083,335,id?(lit?spec.memory:legend(id).danger):L"听得到剑柄里的潮声吗？那是守灯人的心跳。",17,21,fog);
    if(id){
        d.text(699,475,g.bindLabel(4)+L"   "+spec.light+L"       "+g.bindLabel(5)+L"   "+spec.heavy,25,tone,-1,true);
        d.text(1494,475,g.bindLabel(8)+L"  借相  8 秒    /    再按收势",21,brass,1);
        rule(d,700,1496,513,fog,.28f);
        d.text(698,555,spec.gift,22,white,-1);
        d.text(698,602,spec.advice,20,fog,-1);
        const int gift=g.save.past[id-1].decree;
        if(gift)d.text(698,650,gift==1?L"旧梦  ·  还刃    /    收势后立刻换锋，下一击可以接刃。":L"旧梦  ·  回灯    /    每次借相后的首次弹反回复 20 生命。",19,brass,-1);
        else d.text(698,650,lit?L"借相时仍可弹反、翻滚和喝药，仅集潮祝福可让轻重击蓄力。":W(L"击败")+legend(id).ruler+L"后可装备。现在可以试用。",19,brass,-1);
    }else{
        d.text(699,475,g.bindLabel(8)+L"   "+runeName(g.save.scraps.rune),25,tone,-1,true);
        d.text(1494,475,L"当前刻印",20,fog,1);
        rule(d,700,1496,513,fog,.28f);
        d.text(699,557,runeDetail(g.save.scraps.rune),22,white,-1);
        d.text(699,607,L"选择守灯人，继续用手里的武器施展归潮。",20,fog,-1);
        d.text(699,651,L"在遗迹里更换刻印，回到这里切换借相。",19,brass,-1);
    }
    strip(d,697,688,418,70,lit,lit?tone:ash);
    d.text(906,722,lit?prompt(g)+(g.save.aspect==id?L"保持当前":id?L"装备借相":L"换回归潮"):W(L"尚未取得灯芯"),23,lit?tone:ash);
    if(id){
        strip(d,1136,688,362,70,true,brass);
        d.text(1317,722,g.gamepad?L"RT   试相三阵":L"K   试相三阵",23,white);
    }
    d.text(106,818,g.gamepad?L"B    返回武库":L"Esc    返回武库",21,white,-1);
    d.text(1498,818,L"↑  ↓    选择        归潮和借相只能选一种。试用结束后会回到这里。",19,brass,1);
}
void aspectKeys(Canvas& d,const Game& g){
    const auto& b=g.borrow;
    const auto& v=aspectOf(b.active);
    d.rect(42,665,292,58,ink::dusk,.84f);
    d.text(54,691,g.bindLabel(4)+L"   "+v.light+L"      "+g.bindLabel(5)+L"   "+v.heavy,20,v.color,-1);
    d.rect(43,718,290*b.left/borrowTime,3,v.color);
    ink::W status=g.bindLabel(8)+L"    收势";
    if(b.active==5||b.active==8)status+=(b.active==5?L"      炉火   ":L"      吞潮   ")+ink::n(b.heat)+L" / 2";
    else if(b.paired)status+=L"      伞影就绪";
    d.text(54,806,status,19,ink::white,-1);
}
}
