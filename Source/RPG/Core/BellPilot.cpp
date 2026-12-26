#include "Tide.h"

namespace tide {
namespace {
using W=std::wstring;
bool near(V3 p,V3 q){return length(p-q)<2.38f;}
bool hasOrder(const Game& g,int i){
    const auto& b=g.reachMap().ports[i];
    return b.job==Job::Mate||b.job==Job::Ferry||b.job==Job::Slipway||
       (!g.sheet().cleared(i)&&(b.job==Job::Cache||b.job==Job::Wheel));
}
}
bool Game::sideDial(int id)const{return hasOrder(*this,id);}
void Game::meetShip(){
    if(!seaComplete())return;
    save.won=false;save.trip.aftermath=true;
    embark(1,Harbour);
    hero.p=chart(1).sites[Harbour]+seventeenth+V3{0,0,-1.25f};
    eye=hero.p;areaTime=msgTime=0;
    enter(Mode::Wake);cue("seal");
}
void Game::sailTo(int id){
    auto& book=save.bells;
    if(!save.trip.aftermath||id<0||id>maxDistrict)return;
    if(!book.opened(id)&&id!=0&&!(below()&&reachMap().next==id&&canDepart()))return;
    const bool first=!book.opened(id);
    save.won=false;save.trip.sea=0;
    book.last=book.place=id;book.discovered|=mark(id);
    reset(false);
    message(first?reachMap().arrival:reachMap().hint,4.8f);cue("start");
}
void Game::castOff(){
    if(!canDepart()){message(reachMap().hint,4.f);cue("warning");return;}
    if(reachMap().next>maxDistrict||reachMap().next<0){openPassage();return;}
    sailTo(reachMap().next);
}
void Game::ringBell(){
    if(echo.shift>0||echo.cool>0||pier()<0)return;
    echo.shift=save.bells.place>=Belfry?1.16f:.69f;
    echo.cool=echo.shift+.38f;
    wave(hero.p,0xff7befeb,6.4f,.72f);
    cue(sheet().high?"ebb":"flood");
}
bool Game::wharfOpen(const Fighter& f,V3 p)const{
    const auto& r=reachMap();
    if(echo.active>=0){
        const auto& berth=r.ports[echo.active];
        auto d=p-berth.pos();
        if(std::max(std::abs(d.x),std::abs(d.z))>berth.size()-.16f)return false;
        return true;
    }
    if(&f!=&hero)return false;
    return pierFloor(r,sheet(),saltChoice(),p);
}
int Game::nextPier(int start,int goal)const{
    return shortestPier(reachMap(),sheet(),saltChoice(),start,goal,true);
}
bool Game::changeNeeded(int start,int to)const{
    if(to<0||to==start)return false;
    for(const auto& s:reachMap().spans)
        if(s.other(start)==to&&spanOpen(s,sheet(),saltChoice()))return false;
    return true;
}
int Game::bellGoal()const{
    const auto& map=reachMap();
    const auto& progress=sheet();
    if(echo.active>=0)return echo.active;
    if(echo.pin>=0)return echo.pin;
    const int start=map.nearest(hero.p);
    int goal=-1,rank=9999;
    for(int i=0;i<int(map.ports.size());++i){
        if(progress.cleared(i)||!(map.required&mark(i)))continue;
        int cost=0,k=start;
        while(k>=0&&k!=i&&cost<BerthLimit){k=nextPier(k,i);++cost;}
        if(k==i&&cost<rank){rank=cost;goal=i;}
    }
    if(goal<0){
        int ferry=map.find(Job::Ferry);
        if(ferry>=0&&canDepart())return ferry;
        for(int i=0;i<int(map.ports.size());++i){
            const auto& b=map.ports[i];
            if(!progress.cleared(i)&&!b.refuge()&&(b.fight()||b.job==Job::Wheel)&&nextPier(start,i)>=0)return i;
        }
        return std::max(ferry,0);
    }
    return goal;
}
V3 Game::routeMark()const{
    const auto& r=reachMap();
    if(echo.active>=0)return bellTarget();
    int home=r.nearest(hero.p);
    int dest=bellGoal(),to=nextPier(home,dest);
    V3 at=r.ports[home].pos();
    if(to<0||home==dest)return at;
    if(changeNeeded(home,to)||echo.shift>0)return sideDial(home)?at+sideBell:at;
    V3 end=r.ports[to].pos(),dir=unit(end-at);
    float off=std::abs(dot(hero.p-at,V3{dir.z,0,-dir.x}));
    // Approach the middle of the near lip before turning onto a narrow plank.
    if(off>2.8f)return at+dir*(r.ports[home].size()-1.25f);
    return end;
}
std::wstring Game::objective()const{
    auto& map=reachMap();
    if(echo.active>=0)return map.ports[echo.active].name;
    int from=map.nearest(hero.p),goal=bellGoal(),step=nextPier(from,goal);
    if(echo.shift>0)return sheet().high?L"退潮中  ·  海床将显露":L"涨潮中  ·  浮船将接桥";
    if(changeNeeded(from,step))return W(sideDial(from)?L"在南侧鸣钟":L"在台心鸣钟")+(sheet().high?L"  ·  退潮":L"  ·  涨潮");
    if(step<0)return L"闸门未开   ·   M 查看路径";
    return (echo.pin>=0?W(L"标记   "):W(L"前往   "))+map.ports[goal].name;
}
std::wstring Game::bellPrompt()const{
    const auto& r=reachMap();int here=pier();
    if(here<0)return L"";
    auto& b=r.ports[here];
    V3 p=hero.p-b.pos();
    if(echo.active>=0){
        if(echo.armed&&!wantTide()&&near(hero.p,bellTarget()))return L"响应钟声";
        if(!near(p,{})&&!near(p,{0,0,7.f})&&!near(p,{0,0,-7.f}))return L"";
    }else if(b.refuge()){
        if(near(p,wardPost(0)))return L"换乘  /  返回盐港";
        if(near(p,wardPost(1)))return L"灯台休整  /  升级";
    }
    if(echo.active<0&&near(p,{})&&hasOrder(*this,here)){
        switch(b.job){
        case Job::Ferry:return canDepart()?L"登船  ·  继续前行":L"查看封航缘由";
        case Job::Wheel:return L"斩断主缆  ·  放下捷径";
        case Job::Mate:return L"与旅人交谈";
        case Job::Slipway:return L"查看渡口";
        default:return L"拾取船中遗物";
        }
    }
    if(echo.active<0&&b.boss()&&sheet().cleared(here)&&near(p,wardPost(0)))return L"再战  ·  无重复奖励";
    if(echo.active<0&&!near(p,sideDial(here)?sideBell:V3{}))return L"";
    if(echo.shift>0)return sheet().high?L"正在退潮":L"正在涨潮";
    return sheet().high?L"鸣钟退潮  /  露出海床":L"鸣钟涨潮  /  浮船架桥";
}
void Game::pierClear(int id){
    auto& progress=sheet();
    if(progress.cleared(id))return;
    const auto& b=reachMap().ports[id];
    progress.done|=mark(id);progress.seen|=mark(id);
    if(echo.pin==id)echo.pin=-1;
    grant((b.boss()?580:b.job==Job::Cache?255:115)*save.cycle);
    wave(b.pos(),0xff96fdeb,7,.71f);cue(b.boss()?"win":"level");
    if(b.job==Job::Wheel)message(L"锁链已断   ·   回程捷径永久开放",3.2f);
    else if(b.job==Job::Hull){
        save.bells.gifts|=1;
        message(L"获得引潮枪   ·   在武库装备，弹反后轻击牵引，重击突进",5.3f);
    }else if(b.job==Job::Cache){
        save.bells.gifts|=mark(2+b.score);
        message(W(b.name)+L"   ·   找到一枚船印，恢复药剂",3.9f);flasks=maxFlasks();
    }else message(W(b.name)+L"   ·   航道已通",2.4f);
}
bool Game::tryStation(int i){
    const auto& b=reachMap().ports[i];V3 p=hero.p-b.pos();
    if(b.refuge()&&near(p,wardPost(0))){openPassage();return true;}
    if(b.refuge()&&near(p,wardPost(1))){
        sheet().rest=i;reset(false);enter(Mode::Rest);cue("shrine");return true;
    }
    if(b.boss()&&sheet().cleared(i)&&near(p,wardPost(0))){
        bellFight(i,true);return true;
    }
    if(sideDial(i)&&near(p,sideBell)){ringBell();return true;}
    if(!near(p,{}))return false;
    if(hasOrder(*this,i)){
        if(b.job==Job::Ferry)castOff();
        else if(b.job==Job::Mate)ledgerOffer(b.score);
        else if(b.job==Job::Slipway)openPassage();
        else pierClear(i);
    }else ringBell();
    return true;
}
void Game::belowStep(float dt,Input in){
    auto& page=sheet();
    const auto& r=reachMap();
    echo.cool=std::max(0.f,echo.cool-dt);
    echo.pulse=std::max(0.f,echo.pulse-dt);
    if(echo.shift>0){
        echo.shift-=dt;
        if(echo.shift<=0){
            page.high=!page.high;dirty=true;echo.pulse=1.5f;
            cue("wave");
            if(!pierFloor(r,page,saltChoice(),hero.p)){
                int nearest=r.nearest(hero.p);
                hero.p=r.ports[nearest].pos();
                hero.act(Act::Idle,1);inv=1.24f;buffer=0;
                message(L"潮水托你回到最近的岸边",2.3f);
            }
            if(echo.active>=0){
                for(auto& e:mobs)if(e.health>0&&!e.lord()){
                    e.cool+=.52f;e.stagger+=32;
                }
                if(page.high)warned(HazardKind::Beam,center()+V3{-12,0,0},{1,0,0},1.16f,24,1.22f,28);
                if(save.bells.place>=Belfry)echo.shieldTime=2.35f;
            }
        }
    }
    float level=page.high?1.f:0.f;
    echo.crest+=std::clamp(level-echo.crest,-dt*1.9f,dt*1.9f);
    int id=pier();
    if(id<0)return;
    const auto& b=r.ports[id];
    if(zone!=id){
        zone=id;areaTime=2.3f;
        if(echo.pin==id&&page.cleared(id))echo.pin=-1;
        if(!(page.seen&mark(id))){
            page.seen|=mark(id);dirty=true;
            if(b.refuge()){
                page.rest=id;hero.health=hero.cap;flasks=maxFlasks();stamina=maxStamina();
                message(L"灯台已记录   ·   药剂与生命恢复",2.75f);cue("shrine");
            }
        }
    }
    if(echo.active<0&&b.fight()&&!page.cleared(id)&&r.locate(hero.p,1.35f)==id)bellFight(id);
    if(echo.active>=0)bellTrial(dt,in);
    else if(in.use&&hero.state==Act::Idle)tryStation(id);
}
}
