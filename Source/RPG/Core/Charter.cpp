#include "Tide.h"

namespace tide {
namespace {
using W=std::wstring;
bool optionalRoute(const Game& g,int id){
    return id>=Crossings&&g.mailOpen()&&g.land()==id-Crossings+1&&
        (g.save.bells.post&mark(g.land()-1))&&g.seaSite()==Harbour;
}
bool readyToRefit(int leg,unsigned inventory){
    return (leg==2&&!(inventory&7u))||(leg==4&&!(inventory&56u));
}
}
int Tender::pick(int option)const{
    return (leg==2?0:3)+(option+route+leg)%3;
}
void Game::offerCrossing(int id){
    if(id<0||id>=CourseCount||afloat())return;
    if(id<Crossings){
        if(!below()||!canDepart()||save.bells.place!=course(id).pier)return;
    }else if(!optionalRoute(*this,id))return;
    boat={};boat.route=id;
    boat.repeat=save.charts.finished(id);
    boat.leg=boat.repeat?0:save.charts.log[id];
    boat.tactics=boat.repeat?0:save.charts.upgrades[id];
    enter(Mode::Charter);cue("glass");
}
void Game::startLeg(int leg){
    const Tender& prior=boat;
    Tender launch;
    launch.active=true;launch.route=prior.route;launch.leg=leg;
    launch.repeat=prior.repeat;launch.parries=prior.parries;launch.score=prior.score;
    launch.tactics=prior.tactics;
    auto& charts=save.charts;
    launch.rig=charts.rig;launch.flag=charts.pennant;
    launch.hpMax=launch.hp=(launch.rig==1?179.f:launch.rig==2?138.f:145.f)+(launch.boon(2)?45.f:0.f);
    launch.patches=2+(launch.flag==1?1:0);launch.spirit=launch.flag==7?50.f:0.f;
    launch.safe=1.21f;
    launch.p={0.f,0.f,13.4f};
    launch.lastFoam=launch.p;
    launch.high=(leg+launch.route)%2==1;
    launch.storm=3.82f;launch.gun=.74f;
    boat=std::move(launch);
    msgTime=areaTime=0;enter(Mode::Run);
    rigDeck();spawnBoats(0);cue("flood");
    if(readyToRefit(leg,boat.tactics)){enter(Mode::Refit);cue("level");}
}
void Game::bankWindfall(int choice){
    if(!afloat()||!readyToRefit(boat.leg,boat.tactics)||choice<0||choice>=3)return;
    const int upgrade=boat.pick(choice);
    boat.tactics|=mark(upgrade);
    if(!boat.repeat){save.charts.upgrades[boat.route]=boat.tactics;dirty=true;}
    if(upgrade==2){boat.hpMax+=45.f;boat.hp=boat.hpMax;}
    enter(Mode::Run);message(windfall(upgrade),2.27f);cue("level");
}
void Game::endLeg(){
    if(!afloat()||!playing())return;
    const int route=boat.route;
    const int next=boat.leg+1;
    auto& charts=save.charts;
    if(!boat.repeat&&charts.log[route]<next){
        charts.log[route]=next;dirty=true;
    }
    if(next<int(boat.area().legs.size())){
        startLeg(next);cue("seal");return;
    }
    if(!boat.repeat){
        if(boat.offShore()&&!charts.pennant)charts.pennant=route-Crossings+1;
        grant((boat.offShore()?420:180)*save.cycle);
    }
    enter(Mode::Landfall);cue("win");
}
void Game::returnToPier(bool arrived){
    int id=boat.route;
    bool main=id>=0&&id<Crossings;
    bool repeat=boat.repeat;
    boat={};
    enter(Mode::Run);inv=1.35f;msgTime=0;cue("click");
    if(main&&arrived&&below()&&save.charts.finished(id)){
        sailTo(reachMap().next);return;
    }
    if(arrived&&!repeat){
        message(W(L"收到船旗   ·   ")+course(id).token+L"    /    下次起航前可更换",3.41f);
    }else if(!arrived)message(L"已回到出发处   ·   已通过的水道会保留",2.15f);
}
void Game::changeSail(int direction){
    int next=save.charts.pennant;
    for(int j=0;j<=SeaCount;j++){
        next=(next+direction+SeaCount+1)%(SeaCount+1);
        if(!next||save.charts.finished(Crossings+next-1))break;
    }
    if(next==save.charts.pennant){cue("warning");return;}
    save.charts.pennant=next;dirty=true;cue("pawl");
}
int Game::boatRows()const{
    switch(mode){
    case Mode::Charter:case Mode::Wreck:return 4;
    case Mode::Pilot:case Mode::Refit:return 3;
    default:return 1;
    }
}
int Game::boatHit(float x,float y)const{
    if(x<352||x>=1248||y<436||y>=436+80*boatRows())return -1;
    return int((y-436)/80);
}
void Game::boatMenu(Input in){
    if(in.back&&mode!=Mode::Refit){
        if(mode==Mode::Pilot){enter(Mode::Run);cue("click");return;}
        returnToPier(mode==Mode::Landfall);return;
    }
    if(mode==Mode::Pilot&&(in.journal||in.armory||in.help)){enter(Mode::Run);cue("click");return;}
    int old=cursor;
    int hit=boatHit(in.x,in.y);
    if((in.click||in.mouseMoved)&&hit>=0)cursor=hit;
    if(in.up)cursor=(cursor+rows()-1)%rows();
    if(in.down)cursor=(cursor+1)%rows();
    if(old!=cursor)cue("click");
    bool accept=in.accept||in.use||(in.click&&hit>=0);
    if(mode==Mode::Charter||mode==Mode::Wreck){
        int dir=in.left?-1:1;
        if(!accept&&!in.left&&!in.right)return;
        if(cursor==1||(!accept&&cursor==0)){
            save.charts.rig=(save.charts.rig+dir+3)%3;dirty=true;cue("pawl");
        }else if(cursor==2&&mode==Mode::Wreck){
            save.trip.gentle=!save.trip.gentle;dirty=true;cue("glass");
        }else if(cursor==2)changeSail(dir);
        else if(accept&&cursor==0)startLeg(boat.leg);
        else if(accept)returnToPier(false);
        return;
    }
    if(!accept)return;
    if(mode==Mode::Landfall){returnToPier(true);return;}
    if(mode==Mode::Refit){bankWindfall(cursor);return;}
    if(mode==Mode::Pilot){
        if(!cursor){enter(Mode::Run);cue("click");}
        else if(cursor==1){
            save.trip.gentle=!save.trip.gentle;dirty=true;cue("click");
        }else returnToPier(false);
    }
}
}
