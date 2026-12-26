namespace {
void schoolChecks(){
    Game g=crownFixture(2);
    g.save.bells.discovered|=mark(Breakwater);g.sailTo(Breakwater);
    g.hero.p=g.reachMap().ports[7].pos();tick(g);
    VERIFY(g.arena&&g.mobs.size()==1);
    g.mobs.front().act(Act::Windup,1.12f);g.mobs.front().elapsed=.57f;
    g.mobs.front().pattern=Pattern::Charge;g.mobs.front().phase=2;
    g.mobs.front().health=404;g.hero.health=93;
    g.locked=0;g.flasks=1;g.inv=.3f;
    g.save.lost=195;g.save.bells.ashes=Breakwater;g.save.grave=g.reachMap().ports[1].pos();
    g.echo.shift=.33f;g.echo.crest=.48f;
    g.warned(HazardKind::Pool,g.hero.p,{},3,0,.83f,35);
    g.shots.push_back({g.hero.p+V3{0,0,4},V3{0,0,-1},1.7f,25,false});
    std::string data=g.serialize();V3 spot=g.hero.p;
    tick(g,{.help=true});VERIFY(g.mode==Mode::Guide);
    tick(g,{.click=true,.x=805,.y=157});VERIFY(g.bookPage==2);
    tick(g,{.click=true,.x=920,.y=789});VERIFY(g.mode==Mode::School&&g.practicing());
    tick(g,{.click=true,.x=1420,.y=326});VERIFY(g.school.weapon==1);
    tick(g,{.click=true,.x=271,.y=470});VERIFY(g.playing()&&g.school.lesson==Drill::Surge);
    tick(g,{.back=true});VERIFY(g.mode==Mode::Interlude);
    choose(g,1);VERIFY(g.school.elapsed==0&&g.playing());
    for(int i=0;i<1900&&g.playing();++i)tick(g);
    VERIFY(g.mode==Mode::Report&&!g.school.passed&&g.school.hits==7&&g.serialize()==data);
    choose(g,0);VERIFY(g.playing()&&g.hero.health==g.hero.cap&&g.school.hits==0);
    g.enter(Mode::Pause);
    VERIFY(g.mode==Mode::Interlude);choose(g,3);
    VERIFY(!g.practicing()&&g.mode==Mode::Pause&&g.locked==0&&g.hero.health==93&&g.flasks==1);
    VERIFY(length(spot-g.hero.p)==0&&g.shots.size()==1&&g.run.dangers.size()==1&&g.inv==.3f);
    VERIFY(g.mobs.size()==1&&g.mobs.front().health==404&&g.mobs.front().phase==2);
    VERIFY(g.mobs.front().elapsed==.57f&&g.echo.shift==.33f&&g.echo.crest==.48f);
    VERIFY(data==g.serialize()&&g.save.lost==195&&g.ashHere());
    choose(g,0);tick(g);VERIFY(g.playing()&&g.arena&&g.echo.shift<.33f);
    for(int weapon=0;weapon<5;weapon++){
        Game h;choose(h,1);tick(h,{.heavy=true,.pad=true});VERIFY(h.mode==Mode::School);
        for(int i=0;i<weapon;i++)tick(h,{.right=true});
        choose(h,0);VERIFY(h.save.weapon==weapon);
        wait(h,66);tick(h,{.parry=true});wait(h,38);
        VERIFY(h.school.hits==1&&h.school.feedback.find(L"早")!=std::wstring::npos);
        tick(h,{.back=true});choose(h,2);tick(h,{.back=true});
        VERIFY(h.mode==Mode::Title&&!h.hasSave&&!h.practicing());
    }
    std::puts("School: death, retry, early parry, focus loss, inventory and frozen phase-two boss state passed.");
}
}
