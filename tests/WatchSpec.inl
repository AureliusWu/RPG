// Runtime state never leaks out to the previous shore. Exercise the paths a
// successful pilot will not see: missing seals, lost stars and quitting early.
namespace {
Game homecoming(){
    Game g=inCity(Zenith);
    auto& state=g.sheet();state.seen|=g.reachMap().required;state.done=g.reachMap().required;
    g.save.bells.finish=1;g.save.bells.gifts|=mark(13);
    g.save.purse=16801;g.save.lost=342;g.save.bells.ashes=Zenith;
    g.save.grave=g.reachMap().ports[4].pos();
    g.enter(Mode::Dusk);g.cursor=3;
    return g;
}
void watchChecks(){
    Game g=homecoming(),previous;
    auto now=g.serialize();
    auto v8="ASH8"+now.substr(5,now.find(" WATCH")-5)+" END";
    VERIFY(previous.restore(v8)&&previous.serialize()==now);
    Game missing=previous;missing.save.vigil.times[1]=700;
    VERIFY(!previous.restore(missing.serialize()));
    missing.save.vigil.times[0]=413;
    missing.save.vigil.harsh[2]=500;VERIFY(!previous.restore(missing.serialize()));
    missing.save.vigil.harsh[2]=0;missing.save.vigil.light=1;
    VERIFY(!previous.restore(missing.serialize()));
    missing.save.vigil.light=0;missing.save.bells.finish=0;
    VERIFY(!previous.restore(missing.serialize()));
    VERIFY(!previous.restore(now.substr(0,now.find(" WATCH"))+" END"));
    VERIFY(g.hover(223,764)==3);
    tick(g,{.click=true,.x=234,.y=765});
    VERIFY(g.watching()&&g.mode==Mode::NightChart&&g.watch.home->mode==Mode::Dusk);
    VERIFY(g.soundtrack()==score::Watch);
    g.save.trip.music=false;VERIFY(g.soundtrack()==score::Coast);g.save.trip.music=true;
    VERIFY(g.serialize()==now);
    choose(g,5);VERIFY(g.mode==Mode::NightChart&&!g.watch.harsh);
    tick(g,{.heavy=true});VERIFY(!g.watch.harsh);
    tick(g,{.click=true,.x=1050,.y=526});VERIFY(g.watch.wick==1);
    tick(g,{.click=true,.x=1390,.y=458});VERIFY(g.watch.weapon==1);
    tick(g,{.click=true,.x=185,.y=238});VERIFY(g.playing()&&g.watching());
    VERIFY(g.save.weapon==1&&g.watch.round==0);
    g.inv=0;g.hurt(nullptr,9999,g.hero.p,false);VERIFY(g.mode==Mode::NightResult&&!g.watch.passed);
    VERIFY(g.serialize()==now&&g.save.purse==16801&&g.save.lost==342);
    wait(g,45);choose(g,0);VERIFY(g.playing()&&g.hero.health==g.hero.cap);
    tick(g,{.use=true});VERIFY(g.watch.hasShade&&g.watch.coupled(g.watch.second));
    g.enter(Mode::Pause);VERIFY(g.mode==Mode::NightRest);
    choose(g,1);VERIFY(g.mode==Mode::NightHelp);
    tick(g,{.back=true});VERIFY(g.playing());
    g.watch.chapter=1;g.watchRound(0,true);g.watch.wick=0;g.watch.hearts=4;
    for(int i=0;i<60*15&&g.playing();++i)tick(g);
    VERIFY(g.mode==Mode::NightResult&&g.watch.missed==4&&g.watch.hearts==0);
    wait(g,40);choose(g,2);VERIFY(g.mode==Mode::NightChart);
    tick(g,{.back=true});VERIFY(!g.watching()&&g.mode==Mode::Dusk&&g.save.weapon==0&&g.ashHere());
    VERIFY(g.save.lost==342&&g.save.purse==16801&&g.save.deaths==0);
    choose(g,0);g.openPassage();VERIFY(g.rows()==18&&g.hover(1177,710)==17);
    choose(g,17);VERIFY(g.mode==Mode::NightChart);
    g.save.vigil.times.fill(251);g.cursor=5;
    tick(g,{.heavy=true});choose(g,5);VERIFY(g.watch.harsh&&g.playing());
    g.watchRound(3);
    auto& whale=g.mobs.front();
    g.strike(whale,1e6f,1e3f,{});g.whaleAI(whale,.02f);
    VERIFY(whale.health>0&&whale.phase==2&&g.watch.wards==2);
    float hp=whale.health;g.strike(whale,1e6f,1e3f,{});VERIFY(hp==whale.health);
    g.watchFinish(false);wait(g,40);choose(g,0);VERIFY(g.watch.round==0&&g.watch.harsh);
    g.watchRound(3);g.watchFinish(true);wait(g,40);choose(g,0);
    VERIFY(g.mode==Mode::NightChoice&&g.hover(155,482)==0&&g.hover(762,545)==1);
    VERIFY(g.hover(1102,485)==-1&&g.hover(209,529)==-1);
    tick(g,{.click=true,.x=145,.y=579});
    VERIFY(g.mode==Mode::NightChart&&g.save.vigil.light==2&&previous.restore(g.serialize()));
    tick(g,{.back=true});VERIFY(g.mode==Mode::Passage&&!g.watching());
    VERIFY(g.serialize()==previous.serialize()&&g.save.vigil.light==2&&g.save.lost==342);
    g.enter(Mode::Dusk);choose(g,2);choose(g,1);
    VERIFY(g.save.cycle==2&&!g.save.vigil.complete()&&!g.save.vigil.light);
    std::puts("Vigil: ASH8 import, unavailable nights, KO, fading well, phase protection, exit, cosmetics and NG+ passed.");
}
}
