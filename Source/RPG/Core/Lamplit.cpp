#include "Tide.h"

namespace tide {
namespace {
// Flood only through places the player has actually made safe. The regular
// route planner can include hostile rooms and hypothetical changes of tide.
template<class Adjacent>
bool connected(int from,int to,unsigned clear,Adjacent adjacent){
    if(from<0||!(clear&mark(from))||!(clear&mark(to)))return false;
    unsigned reachable=mark(from);
    for(unsigned scan=reachable;scan;){
        int here=0;
        while(!(scan&mark(here)))++here;
        scan&=~mark(here);
        unsigned next=adjacent(here)&clear&~reachable;
        if(next&mark(to))return true;
        reachable|=next;scan|=next;
    }
    return false;
}
}
LampPath Game::lampPath(int to)const{
    if(to<0||inVault()||afloat())return LampPath::None;
    const bool wharf=mode==Mode::Waybill&&below();
    if(!wharf&&(mode!=Mode::Journal||!frontier()||below()))return LampPath::None;
    const int from=wharf?pier():seaSite();
    if(wharf){
        if(to>=int(reachMap().ports.size())||reachMap().ports[to].refuge()||
           !sheet().cleared(to)||!(sheet().seen&mark(to)))return LampPath::None;
    }else if(to>=SiteCount||sanctuary(to)||!log().done(to)||!(log().seen&mark(to)))return LampPath::None;
    if(from==to)return LampPath::Here;
    if(arena||hero.health<=0||hero.state!=Act::Idle||echo.mail||echo.active>=0||run.site>=0||
       echo.ending||echo.door>=0||echo.shift>0||!echo.blasts.empty()||!run.dangers.empty()||!shots.empty())
        return LampPath::Busy;
    if(from<0)return LampPath::Bridge;
    bool available=false;
    if(wharf){
        const auto& map=reachMap();
        const int answer=passageKey();
        unsigned lit=sheet().done;
        for(int i=0;i<int(map.ports.size());++i)if(map.ports[i].refuge())lit|=mark(i);
        available=connected(from,to,lit&sheet().seen,[&](int at){
            unsigned open=0;
            for(auto& link:map.spans){
                int other=link.other(at);
                if(other>=0&&spanOpen(link,sheet(),answer))open|=mark(other);
            }
            return open;
        });
    }else{
        const auto& map=chart(land());
        unsigned lit=log().cleared|mark(Harbour)|mark(Oasis)|mark(Summit);
        for(int i=0;i<SiteCount;++i)if(!log().allows(i))lit&=~mark(i);
        available=connected(from,to,lit&log().seen,[&](int at){return map.links[at];});
    }
    return available?LampPath::Clear:LampPath::Blocked;
}
std::wstring Game::lampHint(int to)const{
    switch(lampPath(to)){
    case LampPath::Here:return L"你已在此处";
    case LampPath::Busy:return L"待战斗、机关与动作结束后可循灯";
    case LampPath::Bridge:return L"踏上已清空的平台后可循灯";
    case LampPath::Blocked:return below()?L"循灯需要已清空且当前可通行的路":L"清空沿途地点后可循灯";
    case LampPath::Clear:return gamepad?L"RT    循灯直达":L"K  /  右键    循灯直达";
    default:return {};
    }
}
void Game::followLights(int to){
    if(lampPath(to)!=LampPath::Clear){cue("warning");return;}
    // No rest, reload or award. Keep the previous beacon, supplies, choices
    // and grave. Arrival at the edge gives the player a moment to orient.
    const V3 target=below()?reachMap().ports[to].pos():chart(land()).sites[to];
    hero.p=target+V3{0,0,2.8f};hero.dir={0,0,-1};
    hero.moving=0;locked=-1;eye=hero.p;
    zone=to;areaTime=2.1f;
    if(below()){if(echo.pin==to)echo.pin=-1;}
    else if(run.pin==to)run.pin=-1;
    enter(Mode::Run);cue("glass");
    wave(hero.p,0x8ce8ef,5.6f,.65f);
    message(L"循灯抵达    ·    仍从上次休整的灯台复生",2.45f);
}
}
