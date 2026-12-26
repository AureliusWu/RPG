#include "Mariner.h"

namespace tide {
namespace ink {
namespace {
Color pinColor(const Game& g,int i){
    if(!g.log().allows(i))return 0x75858b;
    if(g.log().done(i))return 0x7cb4a1;
    if(sanctuary(i))return g.log().seen&mark(i)?brass:white;
    if(i==Secret)return heather;
    if(errand(i))return green;
    if(captain(i)||i==Throne)return rose;
    return white;
}
void symbol(Canvas& d,const Game& g,int i,float x,float y){
    const auto& b=g.log();
    Color c=pinColor(g,i);
    d.rect(x-18,y-18,36,36,dusk);
    if(captain(i)||i==Throne||i==Secret)ring(d,x,y,22,c,1.7f,1,6);
    else if(errand(i))gem(d,x,y,23,c);
    else ring(d,x,y,19,c,1.6f);
    if(b.done(i))checkMark(d,x,y,green,1.19f);
    else if(sanctuary(i)){
        gem(d,x,y-1,8,c,2);
        if(b.seen&mark(i))gem(d,x,y-1,3,c,4);
        d.line(x-7,y+10,x+7,y+10,c,1.5f);
    }else if(captain(i)||i==Throne){
        for(float s:{-1.f,1.f}){
            d.line(x,y-8,x+5*s,y-1,c,2);d.line(x+5*s,y-1,x+10*s,y-6,c,2);
            d.line(x+10*s,y-6,x+7*s,y+6,c,2);d.line(x+7*s,y+6,x,y+6,c,2);
        }
    }else if(i==Secret)monogram(d,7,x,y,.81f,c);
    else if(errand(i))d.text(x,y,n(i-Petition+1),16,c);
    else d.text(x,y,W(trialName(chart(g.land()).trials[i])).substr(0,1),17,c);
    if(i==g.run.pin)gem(d,x,y,29,brass,2.2f);
    if(i==g.cursor){
        ring(d,x,y,32,brass,2.4f,1,8,g.clock*.6f);
        for(float s:{-1.f,1.f})d.rect(x+35*s-2,y-2,5,5,white);
    }
}
void drawRoute(Canvas& d,const Game& g,bool mini){
    const auto& map=chart(g.land());
    const auto& log=g.log();
    const float scale=std::min(189.f/map.width,147.f/map.height);
    auto place=[&](V3 point){
        if(!mini)return projectSite(map,point);
        return V3{1410+(point.x-map.width*.5f)*scale,0,608+(point.z-map.height*.5f)*scale};
    };
    auto segment=[&](int a,int b,Color c,float w,float opacity){
        V3 x=place(map.sites[a]),y=place(map.sites[b]);
        d.line(x.x,x.z,y.x,y.z,c,w,opacity);
    };
    for(int i=0;i<SiteCount;i++)for(int j=i+1;j<SiteCount;j++)if(map.adjacent(i,j)){
        bool open=log.allows(i)&&log.allows(j);
        segment(i,j,open?fog:ash,mini?1.4f:3.f,open?.56f:.21f);
        if(!mini&&!open&&log.allows(i)!=log.allows(j)){
            V3 p=place((map.sites[i]+map.sites[j])*.5f);
            d.line(p.x-4,p.z+4,p.x+4,p.z-4,rose,2.8f);
            d.line(p.x-4,p.z-4,p.x+4,p.z+4,rose,2.8f);
        }
    }
    const int goal=mini?g.recommend():g.cursor;
    int at=map.nearest(g.hero.p);
    if(goal>=0&&log.allows(goal)){
        for(int nSteps=0;at!=goal&&nSteps<SiteCount;++nSteps){
            int next=map.towards(at,goal,log);
            if(next<0)break;
            segment(at,next,brass,mini?3.2f:4,.95f);at=next;
        }
    }
    for(int i=0;i<SiteCount;i++){
        V3 p=place(map.sites[i]);Color c=pinColor(g,i);
        if(mini){
            if(!log.allows(i)){d.rect(p.x-2,p.z-2,4,4,ash,.62f);continue;}
            if(errand(i)||i==Secret||i==Throne||captain(i))gem(d,p.x,p.z,5,c,1.75f);
            else if(log.done(i))checkMark(d,p.x,p.z,c,.53f);
            else d.rect(p.x-3.5f,p.z-3.5f,7,7,c);
            if(i==goal)ring(d,p.x,p.z,8,brass,1.5f,1,10);
        }else symbol(d,g,i,p.x,p.z);
    }
    if(g.save.lost&&g.save.trip.graveSea==g.land()){
        V3 p=place(g.save.grave);gem(d,p.x,p.z,mini?6.f:14.f,rose,3);
        if(!mini)d.text(p.x,p.z-29,L"遗烬",16,rose);
    }
    V3 player=place(g.hero.p);
    float r=mini?7.7f:12.7f;
    V3 nose=player+g.hero.dir*r;
    V3 foot=player-g.hero.dir*(r*.58f),side={-g.hero.dir.z*r*.57f,0,g.hero.dir.x*r*.57f};
    for(float s:{-1.f,1.f}){
        V3 q=foot+side*s;
        d.line(nose.x,nose.z,q.x,q.z,dusk,7.3f);
        d.line(nose.x,nose.z,q.x,q.z,green,3.7f);
    }
    if(!mini)ring(d,player.x,player.z,15,green,1.3f,.9f,20);
}
}
void islandPage(Canvas& d,const Game& g){
    auto& b=g.log();auto& site=chart(g.land());
    int i=g.cursor;
    bool open=b.allows(i),camp=sanctuary(i),lit=(b.seen&mark(i))!=0;
    Color hue=pinColor(g,i);
    d.rect(0,0,1600,900,dusk,.983f);
    d.text(89,72,location(g.land()),45,white,-1,true);
    d.text(372,76,L"海 域 绘 卷    /    "+region(g.land()),19,brass,-1,true);
    d.text(1503,73,L"灯芯   "+n(g.save.trip.lamps())+L" / 8      线索   "+n(b.errands())+L" / 3      猎星   "+n(b.done(Secret))+L" / 1",20,brass,1);
    rule(d,90,1506,118);
    d.rect(91,147,835,551,0x13343b,.37f);
    for(int j=0;j<24;j++)d.line(96+35.8f*j,148,96+35.8f*j,696,fog,1,.042f);
    for(int j=0;j<16;j++)d.line(92,155+j*35.6f,926,155+j*35.6f,fog,1,.042f);
    for(float k:{92.f,171.f,255.f})ring(d,510,420,k,brass,1,.075f,48);
    for(float k:{1.f,-1.f})d.line(146,420+211*k,874,420-211*k,brass,1,.08f);
    d.text(126,189,L"北",18,brass);gem(d,126,221,8,brass);
    drawRoute(d,g,false);
    d.text(95,744,L"金线   预览路径",18,brass,-1);d.text(276,744,L"红冠   首领",18,rose,-1);
    d.text(432,744,L"青菱   线索",18,green,-1);d.text(580,744,L"紫星   猎场",18,heather,-1);
    d.text(741,744,L"勾号   已完成",18,fog,-1);
    d.line(986,154,986,826,brass,1,.3f);
    d.text(1051,182,g.task(),22,brass,-1,true);
    d.text(1051,247,siteName(g.land(),i),31,white,-1,true);
    W tag=camp?L"灯火":errand(i)?L"心愿":i==Secret?L"狩猎":i==Throne?L"海主":i<7?L"前湾":L"深湾";
    d.text(1052,303,tag+L"   /   "+trialName(site.trials[i])+L"   ·   "+(!open?L"未开放":b.done(i)?L"已完成":lit?L"已抵达":L"未探索"),19,hue,-1);
    W clue;
    if(!open)clue=L"点亮"+W(i>=Summit&&i<=Throne?L"深湾":L"前湾")+L"的五处地点，其中要有守门人。";
    else if(camp)clue=lit?L"交战结束后，可从绘卷直接回到此处。":L"抵达时恢复生命和药剂，并记录为新的重生点。";
    else if(i==Throne)clue=b.won()?L"海灯已经复燃。靠近场地中央的星盘可换乘。":legend(g.land()).danger;
    else if(errand(i)&&b.done(i))clue=evidence(g.land(),i-Petition);
    else if(i==Secret)clue=L"可选精英挑战。首次获胜可永久提升本轮生命与体力上限。";
    else clue=trialHint(site.trials[i]);
    wrap(d,1051,357,clue,20,21,fog);
    rule(d,1052,1502,462);
    for(int row=0;row<2;row++){
        float y=509+55.f*row;
        d.text(1051,y,row?L"深湾":L"前湾",21,white,-1);
        d.text(1187,y,b.count(row)==6?L"全亮   6 / 6":n(b.count(row))+L" / 5",21,brass,-1);
        d.text(1499,y,b.done(row?LastWarden:FirstWarden)?L"守门人已破":L"守门人尚在",18,b.done(row?LastWarden:FirstWarden)?green:fog,1);
    }
    d.text(1051,630,L"每湾六处选五，须含红冠守门人。",19,fog,-1);
    bool warp=camp&&lit&&g.run.site<0;
    W action=!open?L"尚未开放":g.run.pin==i?L"取消标记":warp?L"传送至灯台":L"标记目的地";
    W route=g.lampHint(i);
    d.text(1052,route.empty()?697.f:680.f,(open?prompt(g):L"")+action,22,brass,-1,true);
    if(!route.empty())d.text(1052,722,route,19,g.lampPath(i)==LampPath::Clear?green:fog,-1);
    strip(d,1050,758,455,66,true,green);
    d.text(1277,790,g.gamepad?L"Y     心愿簿":L"B    /    F1      心愿簿",21,white,0,true);
    d.text(95,825,g.gamepad?L"方向键   选点      A   确认      B   返回":L"方向键   选点      单击或 Enter   确认      M / Esc   返回",20,fog,-1);
}
}
void drawBearings(Canvas& d,const Game& g){
    using namespace ink;
    if(!g.frontier()||!g.save.trip.tracker||g.run.site>=0)return;
    d.rect(1284,500,252,258,dusk,.82f);
    rule(d,1284,1536,500);
    rule(d,1284,1536,758);
    drawRoute(d,g,true);
    int goal=g.recommend();
    W tag=goal>=0?siteName(g.land(),goal):location(g.land());
    if(goal==Throne&&g.log().won())tag=L"场中星盘";
    d.text(1410,721,tag,17,brass);
}
}
