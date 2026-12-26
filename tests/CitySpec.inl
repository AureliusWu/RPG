// Isolated fixtures exercise mistakes and rare branches not chosen by the route pilot.
namespace {
Game inCity(int id){
    Game game=crownFixture(2);
    game.save.bells.discovered=mark(ReachCount)-1;
    game.sailTo(id);return game;
}
int putAt(Game& g,Job job){
    int index=g.reachMap().find(job);VERIFY(index>=0);
    g.hero.p=g.eye=g.reachMap().ports[index].pos();g.zone=index;
    return index;
}
void earnLetter(Game& g,int who,int answer,bool reverse){
    constexpr int a[]={0,2,5},b[]={6,9,10};
    for(int n=0;n<2;n++){
        g.sailTo((n!=int(reverse))?b[who]:a[who]);
        int slot=putAt(g,Job::Mate);tick(g,{.use=true});
        VERIFY(g.mode==Mode::Letter&&g.echo.dialog%3==who);
        if(n==0){
            VERIFY(g.rows()==3&&g.hover(443,536)<0&&g.hover(1388,715)==2);
            tick(g,{.click=true,.x=443.f,.y=536.f});VERIFY(g.mode==Mode::Letter);
            if(reverse)tick(g,{.click=true,.x=1392.f,.y=715.f});else choose(g,2);
            VERIFY(!g.sheet().cleared(slot));
            tick(g,{.use=true});choose(g,answer-2);VERIFY(!g.save.bells.answered(who));
        }else{
            VERIFY(g.rows()==1);choose(g,0);VERIFY(g.save.bells.answered(who));
        }
        VERIFY(g.sheet().cleared(slot)&&g.save.bells.vows[who]==answer);
        int purse=g.save.purse;
        tick(g,{.use=true});choose(g,0);VERIFY(purse==g.save.purse);
        Game after;VERIFY(after.restore(g.serialize()));choose(after,0);g=after;
        VERIFY(g.save.bells.vows[who]==answer&&g.save.bells.answered(who)==bool(n));
    }
}
void cityChecks(){
    for(int mask=0;mask<8;mask++){
        Game g=inCity(0);
        for(int i=0;i<3;++i)earnLetter(g,i,(mask&mark(i))?3:2,mask%2!=0);
        auto& book=g.save.bells;
        VERIFY(book.stories()==3);
        for(int i=0;i<3;++i){
            int j=(i+1)%3;
            VERIFY(book.relay(i,j)==(book.vows[i]!=book.vows[j]));
            VERIFY(bool(g.passageKey()&mark(i+2))==(book.vows[i]==2));
        }
        g.sailTo(5);g.bellFight(putAt(g,Job::Choir));
        g.hero.p=g.clockTarget();VERIFY(g.tryNote()&&g.echo.step==1);
        VERIFY((g.echo.delay>5.f)==book.relay(1,2));
        g.cityPulse(g.echo.delay+.01f);VERIFY(g.echo.step==0&&g.echo.stumbles==1);
        g.hero.p=g.clockTarget();VERIFY(g.tryNote());
        VERIFY(g.echo.delay>(book.relay(1,2)?6.3f:4.7f));
        g.sailTo(8);g.bellFight(putAt(g,Job::Rescue));
        g.hero.p=g.clockTarget();VERIFY(g.tryNote()&&g.echo.protectedFromChime()==book.relay(0,1));
        g.sailTo(Zenith);g.bellFight(putAt(g,Job::LastBell));
        g.echo.age=5;g.cityConductor(.01f);
        VERIFY((g.echo.helpTime<11.f)==book.relay(2,0));
    }
    {
        Game g=inCity(5);
        int wheel=putAt(g,Job::Wheel);tick(g,{.use=true});
        wait(g,22);VERIFY(!g.sheet().cleared(wheel));
        wait(g,42);VERIFY(g.sheet().cleared(wheel));
        Game restored;VERIFY(restored.restore(g.serialize()));choose(restored,0);
        VERIFY(restored.sheet().cleared(wheel));
        putAt(g,Job::Slipway);tick(g,{.use=true});VERIFY(g.below()&&g.save.bells.place==0);
        tick(g,{.use=true});VERIFY(g.save.bells.place==5);
        int at=putAt(g,Job::Orrery);g.bellFight(at);
        g.hero.p=g.notePos(2);VERIFY(g.tryNote()&&g.echo.step==0&&g.echo.blasts.size()==1);
        g.echo.blasts.clear();
        for(int i=0;i<4;i++){g.hero.p=g.clockTarget();VERIFY(g.tryNote());}
        VERIFY(g.echo.notes==15u&&!g.echo.armed);
    }
    {
        Game g=inCity(6);
        g.bellFight(putAt(g,Job::Carillon));
        int n=g.stationCount();VERIFY(n>=4&&n<=6);
        for(int i=0;i<n;i++){
            int note=g.noteAt(i);
            g.hero.p=g.notePos((note+1)%4);
            VERIFY(g.tryNote()&&g.echo.step==i);
            g.hero.p=g.notePos(note);
            VERIFY(g.tryNote()&&g.echo.step==i+1);
        }
        VERIFY(!g.echo.armed);
    }
    {
        Game g=inCity(LookingGlass);
        g.bellFight(putAt(g,Job::Duel));
        g.mobs[0].phase=2;
        g.hero.p=g.center()+mirrorStone(1);g.hero.act(Act::Attack,.5f);g.echoSwing();
        VERIFY(g.echo.notes==mark(1)&&g.echo.blasts.size()==2&&g.echo.shieldTime>0);
        g.echo.respite=0;g.echoSwing();VERIFY(g.echo.blasts.size()==3);
        g.echo.blasts.clear();
        g.inv=0;g.echoMark(g.hero.p,.43f,3.1f,2);g.strikingClock(.31f);
        VERIFY(g.hero.health==g.hero.cap&&g.echo.shieldTime>0);
        g.strikingClock(.13f);VERIFY(g.hero.health==g.hero.cap&&g.echo.shieldTime==0);
        g.echoMark(g.hero.p+V3{3.015f,0,0},.2f,3.f,2);g.strikingClock(.21f);VERIFY(g.hero.health==g.hero.cap);
        g.echoMark(g.hero.p+V3{2.99f,0,0},.2f,3.f,2);g.strikingClock(.21f);VERIFY(g.hero.health<g.hero.cap);
    }
    {
        Game g=inCity(HiddenPort);
        for(int i=0;i<int(g.reachMap().ports.size());i++)if(g.reachMap().required&mark(i))g.pierClear(i);
        VERIFY(g.canDepart()&&(g.save.bells.gifts&mark(16)));
        g.sailTo(Zenith);
        auto& map=g.reachMap();
        int gate=map.find(Job::Choir);
        g.pierClear(2);g.pierClear(5);
        VERIFY(g.nextPier(5,gate)<0);
        g.pierClear(4);VERIFY(g.nextPier(5,gate)>=0);
        g.pierClear(gate);g.pierClear(map.find(Job::LastBell));
        for(int path:{1,2}){
            for(int rep=0;rep<2;rep++){
                int purse=g.save.purse;
                g.beginFarewell(path);VERIFY(g.echo.ward);
                g.inv=0;g.hurt(nullptr,37,{},false);VERIFY(!g.echo.ward&&g.hero.health==g.hero.cap);
                g.inv=0;g.hurt(nullptr,37,{},false);VERIFY(g.hero.health<g.hero.cap);
                g.finishStory();
                VERIFY(g.mode==Mode::Dusk&&g.save.bells.finish==path&&g.save.purse==purse+(rep?0:800));
                VERIFY(g.hover(190,718)==2&&g.hover(1077,718)<0);
                tick(g,{.click=true,.x=190.f,.y=718.f});VERIFY(g.mode==Mode::Cycle);
                tick(g,{.back=true});VERIFY(g.mode==Mode::Dusk);
                choose(g,2);choose(g,0);VERIFY(g.mode==Mode::Dusk);
                Game restore;VERIFY(restore.restore(g.serialize()));choose(restore,0);
                VERIFY(restore.below()&&restore.save.bells.finish==path&&restore.playing());
                if(path==2&&rep==1){
                    choose(g,2);choose(g,1);VERIFY(g.save.cycle==2&&g.playing()&&!g.below()&&!g.save.bells.discovered);
                }else choose(g,0);
            }
        }
    }
    std::puts("City: all 8 crew choices, both meeting orders, lift, melody errors, mirror, timings, ward, endings, repeat payouts and NG+ passed.");
}
}
