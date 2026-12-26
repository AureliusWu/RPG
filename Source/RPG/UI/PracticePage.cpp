#include "Mariner.h"
#include <cmath>

namespace tide {
namespace {
using namespace ink;
W duration(float time){
    int tenths=int(std::round(time*10));
    return n(tenths/10)+L"."+n(tenths%10)+L" 秒";
}
void list(Canvas& d,const Game& g){
    const auto& book=g.school;
    d.art();
    d.rect(0,0,1600,900,dusk,.86f);
    d.rect(92,61,1416,798,dusk,.73f);
    d.text(145,125,L"试   剑   场",47,white,-1,true);
    d.text(1458,129,L"练习期间，原来的旅途会停在进入前的那一刻。",20,green,1);
    rule(d,145,1458,173);
    constexpr const wchar_t* aim[]={L"弹反剑士的近身斩击三次",L"用重击处决破防的敌人两次",
        L"将三支飞箭弹回去",L"完成三次极限翻滚",L"切换一次锁定，击败三名守卫",L"带着三瓶药，连胜三阵",L"弹反后换武器，接刃命中两次"};
    for(int i=0;i<drillCount;++i){
        float top=202+i*76.f;bool active=g.cursor==i;
        Color hue=active?brass:fog;
        strip(d,146,top,589,68,active,hue);
        if(book.best[i]>0)checkMark(d,180,top+34,green,1.2f);
        else gem(d,180,top+34,active?8.f:5.f,hue);
        d.text(210,top+34,drillNames[i],26,active?white:hue,-1,true);
        d.text(365,top+34,aim[i],20,active?white:fog,-1);
    }
    d.line(794,204,794,726,steel,1.4f);
    const int weapon=book.weapon;
    d.text(866,238,L"试 用 武 器     /     0"+n(weapon+1)+L"   ·   05",20,green,-1);
    strip(d,859,293,600,71,true,brass);
    d.text(895,328,L"‹",34,brass);d.text(1420,328,L"›",34,brass);
    d.text(1160,328,weapons[weapon],32,white,0,true);
    constexpr const wchar_t* style[]={
        L"弹反或极限翻滚后，用下一刀追击。",
        L"挥动较慢。重击能快速击溃敌人的架势。",
        L"近身连斩，第三段命中可恢复体力。",
        L"弹反后，轻击牵引小型敌人，重击突进。",
        L"极限翻滚后，轻击折返。也可保持距离。"};
    if(g.cursor==int(Drill::Relay))
        d.text(868,412,W(L"副武器    /    ")+weapons[weapon==0?1:0]+L"   ·   每次换锋会互换两把武器",20,fog,-1);
    else d.text(868,412,style[weapon],21,fog,-1);
    rule(d,866,1456,465,steel);
    d.text(868,509,L"练 习 要 领",19,green,-1);
    wrap(d,868,561,g.drillHint(g.cursor),26,21,white);
    if(book.best[g.cursor]>0)d.text(1455,509,L"本次最快   "+duration(book.best[g.cursor]),18,brass,1);
    strip(d,860,656,598,68,true,green);
    d.text(1159,690,prompt(g)+L"   开始试剑",24,white,0,true);
    rule(d,145,1458,765,steel);
    d.text(148,811,g.gamepad?L"B    退出试剑场":L"Esc    退出试剑场",21,white,-1);
    d.text(1458,811,L"↑  ↓   选择练习       ←  →   更换武器       试用不会解锁武器",19,brass,1);
}
void outcome(Canvas& d,const Game& g){
    const auto& p=g.school;
    const bool pause=g.mode==Mode::Interlude;
    const Color hue=pause?brass:p.passed?green:rose;
    d.rect(0,0,1600,900,dusk,.80f);d.rect(370,91,860,718,dusk,.86f);
    d.text(800,157,W(L"试 剑 场    /    ")+drillNames[int(p.lesson)]+L"      ·      "+(p.aspect?shapeName(p.aspect):weapons[p.weapon]),22,brass);
    rule(d,481,1119,203);
    d.text(800,260,pause?L"暂   歇":p.passed?L"灯   火   长   明":L"再   试   一   剑",49,hue,0,true);
    d.text(800,337,L"用时  "+duration(p.elapsed)+L"       弹反  "+n(p.parries)+L"       踏浪  "+n(p.sidesteps)+L"       受击  "+n(p.hits),22,white);
    W note=g.drillHint(int(p.lesson));
    if(!pause){
        if(p.passed)note=L"本次最快    "+duration(p.best[int(p.lesson)])+(p.hits?L"":L"     ·     无伤");
        else if(p.lesson==Drill::Lock&&!p.retargets)note=L"锁定后，朝另一人移动的同时再按锁定键。";
        else if(!p.feedback.empty())note=p.feedback;
    }
    d.text(800,398,note,21,fog);
    const wchar_t* options[]={pause?L"继续试剑":p.passed?L"选择下一式":L"重新挑战",
        pause||p.passed?L"重试本式":L"换一把武器",L"选择练习",L"离开试剑场"};
    if(p.aspect){
        options[0]=pause?L"继续借相":L"重新挑战";
        options[1]=pause?L"重新挑战":L"下一个海主";
        options[2]=L"上一个海主";options[3]=L"返回借相谱";
    }
    for(int i=0;i<4;i++){
        float y=465+68.f*i;bool focus=i==g.cursor;
        strip(d,481,y,638,60,focus,brass);
        if(focus)gem(d,517,y+30,6,brass);
        d.text(800,y+30,options[i],22,focus?white:fog,0,true);
    }
    d.text(800,767,g.gamepad?L"↑  ↓   选择     A   确认     B   返回":L"↑  ↓   选择     Enter   确认     Esc   返回",18,fog);
}
struct Timing {float time=9;bool dodge=false;};
Timing impact(const Game& g){
    Timing hit;
    for(auto& h:g.run.dangers){
        if(h.life>=0&&h.life<hit.time&&hazardCovers(h,g.hero.p))hit={h.life,true};
    }
    for(auto& e:g.mobs){
        if(e.kind==Kind::Archer||e.health<=0)continue;
        if(e.state!=Act::Windup&&(e.state!=Act::Attack||e.hit))continue;
        if(length(e.p-g.hero.p)>(e.kind==Kind::Brute?3.82f:2.9f))continue;
        float t=e.state==Act::Windup?e.duration-e.elapsed+(e.kind==Kind::Brute?.95f:.69f)*.12f:e.duration*.12f-e.elapsed;
        if(t>=0&&t<hit.time)hit={t,false};
    }
    for(auto& s:g.shots){
        if(s.friendly)continue;
        V3 diff=g.hero.p-s.p,along=unit(s.velocity);
        float range=dot(diff,along);
        V3 normal=diff-along*range;
        float disc=.49f-dot(normal,normal);
        if(range<=0||disc<0)continue;
        float t=(range-std::sqrt(disc))/std::max(.01f,length(s.velocity));
        if(t>=0&&t<hit.time)hit={t,false};
    }
    return hit;
}
}
void drawSchool(Canvas& d,const Game& g){
    using namespace ink;
    if(g.mode==Mode::School){list(d,g);return;}
    if(!g.playing()){outcome(d,g);return;}
    const auto& p=g.school;
    d.rect(1148,33,404,119,dusk,.80f);
    d.text(1171,64,W(L"试剑场    /    ")+drillNames[int(p.lesson)],24,white,-1,true);
    d.text(1528,64,n(p.result())+L" / "+n(p.goal()),24,brass,1);
    d.text(1171,113,duration(p.elapsed)+L"     受击   "+n(p.hits),18,green,-1);
    d.text(1528,113,p.aspect?shapeName(p.aspect):weapons[g.save.weapon],19,brass,1);
    d.rect(358,163,884,52,dusk,.86f);
    if(p.aspect){
        const auto& a=aspectOf(p.aspect);
        d.text(800,189,a.gift,22,white);
        d.rect(425,709,750,59,dusk,.91f);
        W promptText=g.borrow.on()?g.bindLabel(4)+L"    "+a.light+L"        "+g.bindLabel(5)+L"    "+a.heavy+
            L"        "+g.bindLabel(8)+L"    收势":g.spirit>=g.skillCost()?g.bindLabel(8)+L"    借相    /    "+a.title:W(L"打倒这批对手，下阵会重新蓄满潮息");
        d.text(800,738,promptText,23,brass);
    }else d.text(800,189,p.flash>0?p.feedback:g.drillHint(int(p.lesson)),22,p.flash>0?brass:white);
    auto upcoming=impact(g);
    if(upcoming.time<=1.3f&&p.lesson!=Drill::Gauntlet&&p.lesson!=Drill::Lock){
        const float active=upcoming.dodge?.24f:.255f;
        const bool near=upcoming.time<active;
        const float distance=std::min(1.f,upcoming.time/1.22f)*406;
        const float lengthOfWindow=active/1.22f*406;
        d.rect(549,681,502,105,dusk,.91f);
        d.rect(597,748,406,9,steel);
        d.rect(1003-lengthOfWindow,748,lengthOfWindow,9,brass,.92f);
        d.line(1003,739,1003,767,brass,1.5f);
        gem(d,1003-distance,752.5f,9,white,3);
        W text=near?g.bindLabel(upcoming.dodge?7:6)+(upcoming.dodge?L"    翻  滚":L"    弹  反"):L"等菱形滑进右侧的亮区";
        d.text(800,713,text,23,near?green:white);
    }else if(p.lesson==Drill::Relay){
        d.rect(501,723,598,52,dusk,.84f);
        d.text(800,749,g.exchange.primed>0?g.bindLabel(4)+L"   接刃    /    "+weapons[g.save.weapon]:
            g.bindLabel(14)+L"   换锋    /    "+weapons[g.reserveArm()],22,g.exchange.offer>0?brass:green);
    }else if(p.lesson==Drill::Lock){
        d.rect(537,723,526,52,dusk,.84f);
        d.text(800,749,(p.retargets?W(L"已换目标"):W(L"等待换目标"))+L"      ·      击败    "+n(p.defeats)+L" / 3",22,white);
    }
    d.text(55,855,g.footGuide(),18,white,-1);
    d.text(1545,855,g.gamepad?L"菜单键    暂停 / 离开试剑场":L"Esc    暂停 / 离开试剑场",19,brass,1);
}
}
