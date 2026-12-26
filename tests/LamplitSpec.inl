#include "../Source/RPG/Core/Navigation.h"
namespace {
void lampChecks(){
    int transfers=0;
    for(int sea=1;sea<=SeaCount;sea++){
        Game g=crownFixture(0);
        g.embark(sea,Harbour);g.log().seen=mark(SiteCount)-1;
        g.log().cleared=g.log().seen&~(mark(Harbour)|mark(Oasis)|mark(Summit));
        const auto& map=chart(sea);
        g.hero.health=44;g.flasks=1;
        g.save.lost=41;g.save.trip.graveSea=sea;g.save.grave=map.sites[Throne];
        const auto before=g.serialize();
        for(int i=1;i<SiteCount;i++)if(!sanctuary(i)){
            tick(g,{.journal=true});
            VERIFY(g.mode==Mode::Journal&&g.lampPath(i)==LampPath::Clear);
            g.run.site=FirstWarden;VERIFY(g.lampPath(i)==LampPath::Busy);g.run.site=-1;
            g.echo.mail=true;VERIFY(g.lampPath(i)==LampPath::Busy);g.echo.mail=false;
            const auto p=projectSite(map,map.sites[i]);
            tick(g,{.heavy=true,.x=p.x,.y=p.z,.rightClick=true});
            VERIFY(g.playing()&&g.seaSite()==i&&length(g.hero.p-g.eye)<.001f);
            VERIFY(g.serialize()==before&&g.hero.health==44&&g.flasks==1);
            ++transfers;
        }
        tick(g,{.journal=true});g.cursor=Throne;
        g.log().cleared&=~mark(Throne);
        tick(g,{.heavy=true});
        VERIFY(g.mode==Mode::Journal&&g.lampPath(Throne)==LampPath::None);
        g.log().cleared=mark(Throne);g.hero.p=map.sites[Harbour];
        VERIFY(g.lampPath(Throne)==LampPath::Blocked);
        VERIFY(g.lampPath(-1)==LampPath::None&&g.lampPath(20)==LampPath::None);
    }
    Game dock=crownFixture(0);
    dock.sheet().seen|=mark(1);dock.sheet().done|=mark(1);
    dock.hero.p=dock.reachMap().ports[0].pos();
    tick(dock,{.journal=true});dock.cursor=1;
    VERIFY(dock.sheet().high&&dock.lampPath(1)==LampPath::Blocked);
    tick(dock,{.heavy=true});VERIFY(dock.mode==Mode::Waybill&&dock.pier()==0);
    dock.sheet().high=false;dock.echo.shift=.31f;
    VERIFY(dock.lampPath(1)==LampPath::Busy);
    dock.echo.shift=0;dock.echo.door=3;VERIFY(dock.lampPath(1)==LampPath::Busy);
    dock.echo.door=-1;dock.hero.p=(dock.hero.p+dock.reachMap().ports[1].pos())*.5f;
    VERIFY(dock.lampPath(1)==LampPath::Bridge);
    dock.hero.p=dock.reachMap().ports[0].pos();
    VERIFY(dock.lampPath(1)==LampPath::Clear);
    const auto before=dock.serialize();
    Input fast;dock.bindPress(fast,10);
    tick(dock,fast);VERIFY(dock.pier()==1&&dock.playing()&&dock.serialize()==before);
    tick(dock,{.journal=true});dock.cursor=1;
    VERIFY(dock.lampPath(1)==LampPath::Here);
    tick(dock,{.heavy=true,.x=24,.y=24,.rightClick=true});VERIFY(dock.mode==Mode::Waybill);
    tick(dock,{.back=true});VERIFY(dock.playing());
    // The original key and the turned wheel can each open this shortcut.
    for(int choice:{0,2,3}){
        auto g=crownFixture(choice);g.enter(Mode::Waybill);
        g.hero.p=g.reachMap().ports[0].pos();
        g.sheet().seen|=mark(9)|mark(10);g.sheet().done|=mark(9)|mark(10);
        for(int j=9;j<11;j++){
            VERIFY((g.lampPath(j)==LampPath::Clear)==(choice==j-7));
        }
        g.sheet().done|=mark(3);g.sheet().seen|=mark(3);
        VERIFY(g.lampPath(9)==LampPath::Clear&&g.lampPath(10)==LampPath::Clear);
    }
    std::printf("Light paths: %d island returns, combat, mail, tide, wheel, cursor, saved progress and ashes passed.\n",transfers);
}
}
