// Part of BellRun. The night train uses only movement, combat inputs,
// interact, tab and the same menu controls as a regular passenger.
    int rides=0,spaces=0,changes=0,dodged=0,expressDeaths=0,beams=0,rings=0;
    double railway=0;
    Input onCoach(){
        const auto& r=g.train;
        if(r.commuting()||g.freeze>0)return {};
        const V3 at=g.hero.p;
        const int side=railSide(at);
        bool parcel=p.completionist&&!r.wasClear;
        auto go=[&](V3 dest){
            Input in;
            if(side!=railSide(dest)){
                if(r.cool<=0&&r.request<=0)in.use=true;
                else in.move={dest.x-at.x,0,0};
            }else in.move=dest-at;
            return in;
        };
        if(r.beam==side&&r.alarm<.42f&&r.cool<=.03f&&!r.cleared&&r.request<=0){
            return {.use=true};
        }
        if(r.beam==side&&r.alarm<.14f&&r.cool>.12f&&g.inv<.04f&&g.hero.state==Act::Idle&&g.stamina>=22)
            return {.move={1,0,0},.roll=true};
        if(parcel&&r.dropped){
            if(length(r.bag-at)>.62f)return go(r.bag);
            if(r.grace>0&&r.cleared)return {};
        }
        if(parcel&&!r.car&&!r.picked)return go(r.bag);
        if(r.cleared)return {.move={1,0,0}};
        if(r.needed()){
            V3 where=r.objective();
            if(r.job()==Freight::Luggage&&length(where-at)<1.7f){
                if(g.hero.state==Act::Idle&&g.stamina>42.f)return {.attack=r.signal==0,.heavy=r.signal==1};
                return {};
            }
            return go(where);
        }
        Input fight=p.react(true);
        float close=100.f;
        int opponent=-1;
        for(int i=0;i<int(g.mobs.size());i++){
            const auto& enemy=g.mobs[i];
            if(enemy.health<=0)continue;
            float cost=length(enemy.p-at)+(railSide(enemy.p)!=side?17.f:0.f);
            if(cost<close){close=cost;opponent=i;}
        }
        if(opponent<0)return {};
        const auto& foe=g.mobs[opponent];
        if(railSide(foe.p)!=side){
            if(r.beam&&r.beam!=side&&r.alarm<.84f)return fight;
            if(fight.heal||fight.parry||fight.roll)return fight;
            return go(foe.p);
        }
        if(fight.parry||fight.roll||fight.heal)return fight;
        if(g.hero.state==Act::Idle&&g.stamina>=40&&
           length(foe.p-at)<2.15f&&!fight.attack&&!fight.skill&&foe.state==Act::Idle)fight.heavy=true;
        return fight;
    }
    void express(){
        if(g.mode!=Mode::TrainDoor)return;
        int service=g.train.line;
        const int arrival=g.train.path().to;
        double start=p.whole;
        p.pick(2);VERIFY(g.mode==Mode::RailGuide);send({.back=true});
        p.pick(0);VERIFY(g.riding());
        if(!service){
            send({.journal=true});VERIFY(g.mode==Mode::RailGuide);
            send({.back=true});VERIFY(g.mode==Mode::RailPause);p.pick(0);
        }
        int redeliveries=0;
        for(int n=0;n<RailStops;n++){
            int lives=0,seen=-1;
            while(g.riding()&&g.playing()){
                auto& r=g.train;
                if(r.age>125||p.whole-start>1440){
                    std::fprintf(stderr,"rail %d.%d.%d task %d, phase %d, side %d, alcove=(%.2f,%.2f) hero=(%.2f,%.2f) act=%d cargo=%d:%d:%d %f\n",
                        r.line,r.stop,r.car,int(r.job()),r.signal,r.rail,r.objective().x,r.objective().z,
                        g.hero.p.x,g.hero.p.z,int(g.hero.state),int(r.parcel),int(r.dropped),int(r.cleared),r.grace);
                    for(auto& f:g.mobs)std::fprintf(stderr,"   mob %d at %.2f %.2f hp=%.2f act=%d\n",int(f.role),f.p.x,f.p.z,f.health,int(f.state));
                    stuck("train stalled");
                }
                if(seen!=r.car){
                    if(p.verbose)std::printf("    car %d:%d:%d HP %.1f parcel %d time=%.2f\n",service,n,r.car,g.hero.health,int(r.parcel),p.whole-start);
                    seen=r.car;
                    Game after;
                    auto base=g.serialize();
                    VERIFY(after.restore(base)&&after.serialize()==base);
                    choose(after,0);
                    VERIFY(after.mode==Mode::TrainDoor&&after.train.line==service&&after.train.route==arrival);
                }
                if(!r.commuting()&&!r.onRoof(g.hero.p))stuck("rail bounds");
                int was=r.hazards;
                send(onCoach());
                if(g.train.hazards>was)++beams;
                if(g.mode==Mode::Derail){
                    ++expressDeaths;
                    if(++lives>8)stuck("rail casualties");
                    p.pick(0);VERIFY(g.riding()&&g.playing());
                }
            }
            if(!g.riding()||g.mode!=(n+1==RailStops?Mode::Stamp:Mode::Transfer))stuck("train missed stop");
            if(p.completionist&&!g.ticket().delivered(n)){
                if(++redeliveries>2)stuck("lost cargo");
                p.pick(n+1==RailStops?2:1);--n;continue;
            }
            if(g.mode==Mode::Stamp){
                Game resumed;
                VERIFY(resumed.restore(g.serialize()));
                choose(resumed,0);
                VERIFY(resumed.below()&&resumed.save.bells.place==arrival);
                VERIFY(resumed.save.tickets.pending==-1&&!resumed.save.tickets.through);
            }
            changes+=g.train.leaps;dodged+=g.train.shifts;rings+=g.train.parries;
            ++spaces;
            if(g.mode==Mode::Stamp&&p.completionist){
                p.pick(1);VERIFY(g.save.tickets.benefit==service+1);
                if(p.alternate){p.pick(1);VERIFY(!g.save.tickets.benefit);}
            }
            p.pick(0);
        }
        VERIFY(g.below()&&g.save.bells.place==arrival&&g.save.tickets.lines[service].arrived());
        ++rides;railway+=p.whole-start;
        std::printf("TRAIN %d destination %d: %.2fs, parcels %d, leaps %d, narrow %d, total deaths %d\n",
            service,arrival,p.whole-start,g.save.tickets.lines[service].parcels(),changes,dodged,expressDeaths);
        p.checkpoint();
    }
