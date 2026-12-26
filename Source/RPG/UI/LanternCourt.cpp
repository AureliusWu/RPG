#include "Mariner.h"
namespace tide {
namespace morning {
using namespace ink;
W dismiss(const Game& g){return g.gamepad?L"B":L"Esc";}
Color color(const Game& g){return aspectOf(g.land()).color;}
void border(Canvas& d,float a,float b,float w,float h,Color tone){
    for(float i:{-1.f,1.f})for(float j:{-1.f,1.f}){
        float x=a+(i<0?w:0),y=b+(j<0?h:0);
        d.line(x,y,x+i*28,y,tone,2,.65f);
        d.line(x,y,x,y+j*26,tone,2,.65f);
        gem(d,x+i*7,y+j*7,3,tone,1,.6f);
    }
}
void sheet(Canvas& d,const Game& g){
    auto hue=color(g);
    d.rect(0,0,1600,900,0x061319,.78f);
    d.rect(218,94,1164,698,dusk,.93f);
    border(d,218,94,1164,698,hue);
    monogram(d,g.land(),800,163,1.67f,hue);
    d.text(800,232,W(L"海主旧梦     /     ")+legend(g.land()).ruler,21,hue);
    rule(d,311,659,231,hue,.38f);rule(d,941,1289,231,hue,.38f);
}
void button(Canvas& d,const Game& g,int id,float y,const W& words,Color tone){
    bool current=id==g.cursor;
    strip(d,253,y,1094,70,current,tone);
    if(current)gem(d,302,y+35,7,tone);
    d.text(800,y+35,words,24,current?tone:fog,0,current);
}
void oldMap(Canvas& d,const Game& g){
    auto hue=color(g);
    d.rect(0,0,1600,900,0x051319,.97f);
    auto& memory=g.past();
    auto& scene=g.tale();
    auto& plan=g.town();
    d.text(104,96,scene.story,42,white,-1,true);
    d.text(1490,101,W(legend(g.land()).name)+L"     /     旧街    "+n(countBits(memory.visited))+L"  /  11",22,hue,1);
    rule(d,105,1499,145);
    d.rect(106,181,738,524,0x12272c,.73f);
    for(int i=0;i<15;i++)d.line(115+i*51.f,182,115+i*51.f,704,green,1,.053f);
    for(int i=0;i<10;i++)d.line(107,189+i*56.f,843,189+i*56.f,green,1,.05f);
    border(d,106,181,738,524,hue);
    float x0=0,x1=0,z0=0,z1=0;
    for(auto p:plan.sites){
        x0=std::min(x0,p.x);x1=std::max(x1,p.x);z0=std::min(z0,p.z);z1=std::max(z1,p.z);
    }
    auto projection=[&](V3 p){
        return V3{168.f+(p.x-x0)*606.f/(x1-x0),0,223.f+(p.z-z0)*441.f/(z1-z0)};
    };
    const int start=g.dream.room<0?g.dream.last:g.dream.room;
    int lead=plan.next(start,g.cursor,memory);
    for(int i=0;i<OldStreets;i++)for(int j=i+1;j<OldStreets;j++)if(plan.connected(i,j)){
        auto a=projection(plan.sites[i]),b=projection(plan.sites[j]);
        bool pass=plan.walk(i,j,memory),next=(start==i&&j==lead)||(start==j&&i==lead);
        d.line(a.x,a.z,b.x,b.z,next?brass:pass?hue:ash,next?5.f:2.6f,next?.95f:pass?.51f:.17f);
    }
    for(int i=0;i<OldStreets;i++){
        auto pt=projection(plan.sites[i]);
        bool seen=memory.remembers(i),here=i==start,focus=i==g.cursor;
        bool open=plan.next(start,i,memory)>=0||seen;
        auto tone=here?white:focus?brass:seen?hue:open?white:ash;
        d.rect(pt.x-17,pt.z-17,34,34,dusk,.98f);
        gem(d,pt.x,pt.z,23,tone,here?3.f:1.65f,open?1.f:.63f);
        d.text(pt.x,pt.z,i<10?L"0"+n(i):n(i),17,tone);
        if(focus)ring(d,pt.x,pt.z,29,brass,2);
        strip(d,918,182+47.f*i,592,44,focus,brass);
        d.text(940,204+47.f*i,i<10?L"0"+n(i):n(i),17,tone,-1);
        d.text(994,204+47.f*i,scene.street[i],21,tone,-1,true);
        W tag=here?W(L"所在"):i==8&&seen?W(scene.token):seen?W(L"循灯"):i==3?W(L"刃路   /   多一瓶药"):
              i==4?W(L"巧路   /   延长破防"):i==8?W(L"遗物"):open?W(L"可前往"):W(L"未通");
        d.text(1484,204+47.f*i,tag,17,here?hue:open?brass:ash,1);
    }
    if(memory.remembers(8)&&g.cursor==8){
        d.text(106,740,W(scene.token)+L"   ·   "+scene.kept,20,brass,-1);
    }else d.text(106,740,g.dreamHow(),20,hue,-1);
    d.text(107,812,dismiss(g)+L"    返回旧街",21,white,-1);
    d.text(1496,811,g.dream.room<0?prompt(g)+L"选定路线    /    已亮的灯可以直接前往":W(L"先完成眼前这段往事，再换街道。"),20,brass,1);
}
void field(Canvas& d,const Game& g){
    auto& t=g.tale();auto& dream=g.dream;
    auto hue=color(g);bool shape=g.borrow.on();
    auto text=[&](float x,float y,const W& line,float size,Color tint,int align=0){
        d.text(x+1,y+2,line,size,0x020708,align);d.text(x,y,line,size,tint,align);
    };
    text(128,126,shape?W(shapeName(g.land()))+L"    ·    "+g.bindLabel(8)+L"  还身":g.bindLabel(8)+L"  借相   "+shapeName(g.land()),18,shape?hue:brass,-1);
    int zone=dream.room<0?g.town().locate(g.hero.p):dream.room;
    text(1545,57,t.story,28,hue,1);
    W regionName=zone<0?W(L"灯桥"):W(t.street[zone]);
    text(1545,99,regionName+L"     /     "+n(countBits(g.past().visited))+L"  ·  11",20,white,1);
    if(g.msgTime>0){
        float width=std::min(1240.f,62+23.5f*g.msg.size());
        d.rect(800-width*.5f,157,width,47,dusk,.83f);
        d.text(800,180,g.msg,22,brass);
    }
    if(dream.flash>0){
        float a=std::min(1.f,dream.flash*2);
        d.rect(704,103,192,41,dusk,.8f*a);d.text(800,123,L"解  印",20,hue,0,true,a);
    }
    if(dream.puzzle()){
        W progress=dream.wall?L"王印":dream.room==8?L"旧物":L"解阵";
        d.rect(666,33,268,53,dusk,.85f);
        d.text(698,59,progress,20,hue,-1,true);
        d.text(902,59,n(dream.step)+L"  /  "+n(dream.locks),21,white,1);
        for(int i=0;i<dream.locks;i++)gem(d,782+i*22.f,59,i<dream.step?7.f:5.f,i<dream.step?brass:ash,2.1f);
    }
    if(shape){
        const auto& face=aspectOf(g.land());
        text(56,707,g.bindLabel(4)+L"  "+face.light+L"    "+g.bindLabel(5)+L"  "+face.heavy,21,hue,-1);
        if(g.land()==5||g.land()==8)text(56,671,(g.land()==5?L"炉火  ":L"吞潮  ")+n(g.borrow.heat)+L" / 2",19,brass,-1);
        else if(g.land()==6&&g.borrow.paired)text(56,671,L"伞影已留",19,brass,-1);
    }
    W hint=g.dreamHint();
    if(dream.room<0&&zone>=0&&zone!=10&&length(g.hero.p-g.town().sites[zone])<2.36f){
        hint+=zone?L"     /     "+g.bindLabel(10)+L"  循灯":L"     /     "+g.bindLabel(10)+L"  醒来";
    }
    float w=std::min(985.f,std::max(428.f,72+23.5f*hint.size()));
    d.rect(800-w*.5f,831,w,47,0x030c12,.88f);
    d.text(800,854,hint,22,dream.puzzle()?white:brass);
    text(53,854,dismiss(g)+L"   暂歇",19,white,-1);
    text(1545,854,g.bindLabel(12)+L"   旧街图",19,white,1);
}
}
void inviteDream(Canvas& d,const Game& g){
    using namespace ink;
    auto hue=morning::color(g);
    strip(d,173,410,370,184,true,hue);
    d.text(358,453,L"海 主 旧 梦",24,white,0,true);
    d.text(358,503,g.tale().story,21,hue);
    d.text(358,552,W(g.gamepad?L"RT":L"K")+(g.past().decree?L"   重访":L"   入梦"),20,brass);
}
void drawDream(Canvas& d,const Game& g){
    using namespace ink;
    using namespace morning;
    if(g.mode==Mode::Run){field(d,g);return;}
    if(g.mode==Mode::TownPlan){oldMap(d,g);return;}
    sheet(d,g);auto& t=g.tale();auto hue=color(g);
    auto heading=[&](const W& title,const W& line,const W& more){
        d.text(800,305,title,44,white,0,true);
        d.text(800,384,line,24,white);
        if(!more.empty())d.text(800,442,more,21,hue);
    };
    if(g.mode==Mode::Memory){
        heading(t.story,W(t.writ)+L"     /     "+t.order,t.discovery);
        button(d,g,0,526,g.past().visited?W(L"续梦     /     ")+t.street[g.past().camp]:W(L"入梦     /     化身")+shapeName(g.land()),hue);
        if(g.past().decree)button(d,g,1,604,L"重听嘱托     /     更换借相回报",brass);
        button(d,g,g.rows()-1,526+(g.rows()-1)*78.f,L"放下铜镜",hue);
        d.text(800,837,L"旧梦中不消耗潮息。每条街独立记录，醒来会带着原来的装备与余烬。",20,fog);
    }else if(g.mode==Mode::Verdict){
        heading(t.story,t.testimony,g.past().remembers(8)?t.kept:L"旧街里还有一件没能带走的东西。");
        auto ending=[&](int id,const W& line,const W& effect){
            float y=478+id*78.f;bool selected=g.cursor==id;
            strip(d,253,y,1094,70,selected,hue);
            d.text(287,y+35,line,21,selected?white:fog,-1,true);
            d.text(1318,y+35,effect,19,selected?brass:ash,1);
        };
        ending(0,t.pledge,L"还刃   ·   收势时可换锋接刃");
        ending(1,t.mercy,L"回灯   ·   首次弹反恢复 20 生命");
        d.text(800,696,W(L"带回岸上，借用【")+shapeName(g.land())+L"】时生效。再次照镜可更换。",21,hue);
        if(!g.log().won())d.text(800,741,L"取回本海灯芯后，可在武库装备这副身躯。",19,fog);
    }else if(g.mode==Mode::Abandon){
        heading(t.story,g.dreamHow(),L"");
        button(d,g,0,424,L"继续",hue);
        button(d,g,1,502,L"查看旧街图",hue);
        button(d,g,2,580,g.dream.room<0?L"回到已记录的灯":L"重试这条街",hue);
        button(d,g,3,658,L"醒来，回到海门灯台",hue);
    }else if(g.mode==Mode::Repeat){
        heading(L"灯火隔着一场雨",g.dreamHow(),L"在刚才的街口重来。醒来时不会损失余烬。");
        button(d,g,0,526,W(L"重试     /     ")+t.street[std::max(0,g.dream.room)],hue);
        button(d,g,1,604,L"醒来",hue);
    }
    if(g.mode!=Mode::Memory)d.text(800,836,prompt(g)+L"决定       "+dismiss(g)+(g.mode==Mode::Abandon?L"   继续":L"   醒来"),20,fog);
}
}
