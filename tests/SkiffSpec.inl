// Targeted mechanics. End-to-end routes use only NavigationPilot.inl.
namespace {
Game skipper(){
    Game g=crownFixture(0);
    g.sheet().seen|=g.reachMap().required;
    g.sheet().done|=g.reachMap().required;
    g.hero.p=g.reachMap().ports[g.reachMap().find(Job::Ferry)].pos();
    g.castOff();
    VERIFY(g.mode==Mode::Charter&&g.rows()==4&&g.hover(1248,460)==-1&&g.hover(588,690)==3);
    choose(g,0);
    VERIFY(g.afloat()&&g.stage()==WaterStage);
    return g;
}
void skiffChecks(){
    using namespace tide;
    Game g=skipper();
    const int start=g.save.purse;
    const int oldLoss=g.save.lost;
    g.endLeg();g.endLeg();VERIFY(g.mode==Mode::Refit);
    int upgrade=g.boat.pick(0);
    tick(g,{.back=true});VERIFY(g.mode==Mode::Refit);
    choose(g,0);VERIFY(g.boat.boon(upgrade));
    g.boat.safe=0;g.shipHit(3000,{});
    VERIFY(g.mode==Mode::Wreck&&g.save.charts.wrecks==1&&g.save.charts.log[0]==2);
    VERIFY(g.save.purse==start&&g.save.lost==oldLoss);
    choose(g,1);choose(g,0);VERIFY(g.boat.rig==1&&g.boat.hp==g.boat.hpMax&&g.boat.leg==2);
    tick(g,{.journal=true});VERIFY(g.mode==Mode::Pilot);
    choose(g,1);VERIFY(g.save.trip.gentle);choose(g,1);
    choose(g,2);VERIFY(g.playing()&&!g.afloat()&&g.save.charts.log[0]==2);
    Game loaded;
    auto data=g.serialize();VERIFY(loaded.restore(data)&&loaded.serialize()==data);
    choose(loaded,0);loaded.castOff();choose(loaded,0);
    VERIFY(loaded.playing()&&loaded.boat.leg==2&&loaded.boat.boon(upgrade)&&loaded.boat.rig==1);
    loaded.endLeg();loaded.endLeg();VERIFY(loaded.mode==Mode::Refit);choose(loaded,1);
    loaded.endLeg();VERIFY(loaded.mode==Mode::Landfall&&loaded.save.purse==start+180);
    int total=loaded.save.purse;loaded.endLeg();VERIFY(loaded.save.purse==total);
    choose(loaded,0);VERIFY(loaded.below()&&loaded.save.bells.place==1);
    Game old;const std::string v6="ASH6"+data.substr(4,data.find(" KEEL")-4)+" END";
    VERIFY(old.restore(v6)&&old.save.charts.log[0]==0&&old.saltChoice()==0);
    VERIFY(!old.restore(data.substr(0,data.size()-6)));
    for(auto bad:{0u,3u,4u,7u,22u,67u}){
        Game corrupt=g;corrupt.save.charts.log[0]=3;
        corrupt.save.charts.upgrades[0]=bad;
        VERIFY(old.restore(corrupt.serialize())==(bad==4u));
    }
    Game foreign=g;foreign.save.charts.pennant=1;VERIFY(!old.restore(foreign.serialize()));
    foreign=g;foreign.save.charts.log[Crossings]=1;VERIFY(!old.restore(foreign.serialize()));

    Game a=skipper();
    auto& s=a.boat;
    s.p={};s.safe=0;
    a.bolt({0,0,-1.41f},{},8,56);tick(a,{.parry=true});
    VERIFY(s.parries==1&&s.hp==s.hpMax&&!s.darts.empty()&&s.darts[0].type==3);
    s.brace=0;s.safe=0;
    a.bolt({0,0,-1.29f},{},8,56);tick(a);VERIFY(s.hp==s.hpMax-56);
    tick(a,{.heal=true});VERIFY(s.hp==s.hpMax&&s.patches==1);
    s.safe=0;s.fury=1;a.shipHit(84,{});VERIFY(s.hp==s.hpMax&&!s.fury);
    s.rocks.push_back({{2.46f,0,0},1.35f,true});
    tick(a,{.move={1,0,0},.roll=true});VERIFY(!s.rocks[0].r&&s.wind<100);
    const bool oldTide=s.high;
    tick(a,{.use=true});VERIFY(oldTide==s.high&&s.change>0);wait(a,65);
    VERIFY(oldTide!=s.high&&s.bell>0);
    s.spirit=100;a.swell(s.p,{},4,0,1,30,0);tick(a,{.skill=true});
    VERIFY(s.swells.empty()&&s.darts.empty()&&s.spirit==0);
    Chop line{{},{0,0,1},2.6f,8,1,1,45,1};
    VERIFY(line.hits({2.6f,0,8})&&!line.hits({2.61f,0,8})&&!line.hits({0,0,8.01f}));
    line.kind=2;line.radius=10;
    VERIFY(!line.hits({0,0,7.99f})&&line.hits({8,0,0})&&line.hits({10,0,0})&&!line.hits({10.01f,0,0}));
    int count=0;
    for(int id=0;id<CourseCount;++id){
        auto& area=course(id);
        if(id<Crossings)VERIFY(crossingAt(area.pier)==id);
        a.boat.route=id;
        for(int leg=0;leg<int(area.legs.size());++leg){
            ++count;a.startLeg(leg);
            if(a.mode==Mode::Refit)choose(a,0);
            VERIFY(s.leg==leg&&s.route==id&&a.playing()&&(!s.enemies.empty()||!s.marks.empty()));
            if(s.now().lord())VERIFY(s.enemies.front().boss());
            for(auto& m:s.marks){
                VERIFY(length(m.p)+m.reach<OpenRadius);
                for(auto& reef:s.rocks)VERIFY(length(m.p-reef.p)>reef.r+m.reach+.69f);
            }
            if(s.now().type==ReachTask::Chain){
                for(int j=0;j<3;j++){
                    VERIFY(s.enemies[j].guard>0);s.p=s.marks[j].p;a.salvage(.01f);
                    VERIFY(s.enemies[j].guard==0&&s.marks[j].done);
                }
            }
            if(s.now().type==ReachTask::Beacons){
                s.p=s.marks[0].p;s.high=!bool(s.marks[0].code);a.salvage(.01f);
                VERIFY(!s.step&&s.wantsBell());a.helmRing();a.salvage(.01f);VERIFY(s.step==1);
            }
        }
    }
    VERIFY(count==81);
    std::puts("Open sea: 14 voyages, 81 legs, handoff, shatter, reflect, wreck, save/restore, upgrade validation, ASH6 passed.");
}
}
