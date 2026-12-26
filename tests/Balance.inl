// Fixed-condition encounters. This does not create or contribute to campaign replays.
// Identical positions, equipment, stats, decision cadence and cooldown on each matchup.
// A decision interval gates button edges only. Movement/aim still track every tick.
namespace {
int compareArms(bool pair=false,bool shapes=false){
    if(shapes)std::printf("aspect,");
    std::puts("district,score,weapon,decision_ms,offset,ring,clear,seconds,lastHp,lastFlasks,light,heavy,parries,rolls,casts,hits,breaks,followups,tides,heals,interrupted,reserve,switches,relay_hits");
    int failures=0;
    for(int face=shapes?1:0;face<=(shapes?8:0);++face)
    for(int region:{Breakwater,LookingGlass,Zenith})for(int cadence:{0,100,150,200})for(int arm=0;arm<5;arm++)
    for(int spare=pair?0:-1;spare<(pair?5:0);++spare)
    for(int bells=0;bells<=(region>=Belfry?2:0);bells++)for(int delay=0;delay<std::max(1,60*cadence/1000);++delay){
        if(spare==arm)continue;
        Pilot pilot(60,false);
        pilot.relay=pair;
        Game& g=pilot.g;
        g=crownFixture(0);
        g.save.bells.gifts=3;
        g.save.bells.discovered|=mark(region);
        g.save.stats={8,8,8};
        g.save.weapon=pilot.weapon=arm;g.save.reserve=spare;
        g.sailTo(region);
        VERIFY(g.save.ownsAspect(face));g.save.aspect=face;
        int arena=-1;
        auto& r=g.reachMap();
        for(int i=0;i<int(r.ports.size());i++)if(r.ports[i].boss())arena=i;
        VERIFY(arena>=0&&g.armed(arm)&&g.save.weapon==arm);
        g.hero.p=g.eye=r.ports[arena].pos()+V3{0,0,5.36f};
        g.zone=arena;
        g.bellFight(arena);
        VERIFY(g.arena&&g.echo.active==arena&&g.mobs.size()==1&&g.mobs.front().lord());
        VERIFY(g.hero.health==g.hero.cap&&g.hero.cap==312&&g.flasks==4);
        pilot.decisionMs=cadence;pilot.updates=delay;
        int tides=0,heals=0,interrupted=0,lastFlasks=0;
        float lastHP=0;
        int rolls=0,hits=0,breaks=0,casts=0,light=0,heavy=0,counters=0;
        for(int t=0;t<60*280&&g.playing()&&g.echo.active>=0;++t){
            lastHP=g.hero.health;lastFlasks=g.flasks;
            bool drinking=g.hero.state==Act::Heal&&!g.hero.hit;
            const Act before=g.hero.state;
            auto action=pilot.react(true);
            // 0: don't ring. 1: ring as soon as possible. 2: time it to catch a delayed echo.
            bool chime=bells==1;
            if(bells==2)for(const auto& note:g.echo.blasts){
                if(note.kind!=1&&note.left>=1.21f&&length(g.hero.p-note.where)<note.radius)
                    chime=true;
            }
            if(chime&&pilot.updates%std::max(1,60*cadence/1000)==0&&!action.heal&&!action.roll&&!action.parry&&
               g.hero.state==Act::Idle&&g.echo.cool<=0&&g.echo.shieldTime<=0&&!g.bellPrompt().empty()){
                action={.use=true};
            }
            bool high=g.sheet().high;
            pilot.key(action);
            tides+=g.sheet().high!=high;
            light+=g.hero.state==Act::Attack&&before!=Act::Attack;
            heavy+=g.hero.state==Act::Heavy&&before!=Act::Heavy;
            if(!g.playing()){lastHP=g.hero.health;lastFlasks=g.flasks;}
            for(const auto& s:g.sounds){
                heals+=s=="heal";interrupted+=s=="hurt"&&drinking;
                rolls+=s=="roll";hits+=s=="hurt";breaks+=s=="break";casts+=s=="cast";
                counters+=s=="fan"||s=="lance";
            }
        }
        VERIFY(g.echo.active<0||!g.playing());
        bool win=g.sheet().cleared(arena);
        if(shapes)std::printf("%d,",face);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%.3f,%.1f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",region,
            r.ports[arena].score,arm,cadence,delay,bells,int(win),pilot.whole,lastHP,lastFlasks,
            light,heavy,pilot.parries,rolls,casts,hits,breaks,counters,tides,heals,interrupted,spare,pilot.handoffs,pilot.hitsAfterSwitch);
        if(!shapes&&!win&&cadence==0&&!bells)failures++;
    }
    return failures!=0;
}
}
