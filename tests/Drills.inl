// Includes an optional route on the title screen, recorded with the same
// button stream as the main campaign. No practice state enters a user slot.
namespace {
void drills(Pilot& p){
    auto& g=p.g;
    const auto start=g.serialize();
    p.key({.help=true});VERIFY(g.mode==Mode::Guide);
    for(int i=0;i<bookSheets;++i){
        VERIFY(g.bookPage==i);p.key({.right=true});
    }
    p.key({.heavy=true});VERIFY(g.practicing()&&g.mode==Mode::School);
    constexpr int loadout[]={0,1,3,4,2,0,3};
    int before=p.weapon;
    for(int index=0;index<drillCount;index++){
        p.weapon=loadout[index];
        for(int n=0;n<5&&g.school.weapon!=p.weapon;++n)p.key({.right=true});
        p.pick(index);
        VERIFY(g.playing()&&g.save.weapon==p.weapon&&g.practicing());
        Drill lesson=Drill(index);
        if(lesson==Drill::Lock){
            p.key({.lock=true});
            int id=g.locked;
            VERIFY(id>=0);
            p.key({.move=unit(g.mobs[id==0?1:0].p-g.hero.p),.lock=true});
            VERIFY(g.school.retargets==1&&g.locked>=0&&g.locked!=id);
            p.key({.lock=true});VERIFY(g.locked<0);
        }
        if(lesson==Drill::Archer){
            p.key({.back=true});VERIFY(g.mode==Mode::Interlude);
            p.pick(0);VERIFY(g.playing());
        }
        for(int j=0;j<120*p.fps&&g.playing();j++){
            auto response=p.plan(false);
            if(lesson==Drill::Guard||lesson==Drill::Archer)response=Input{.parry=response.parry};
            if(lesson==Drill::Relay){
                response=Input{.attack=g.exchange.primed>0&&g.hero.state==Act::Idle,
                    .parry=response.parry&&g.exchange.primed<=0&&g.exchange.offer<=0,
                    .switchArm=g.exchange.offer>0&&g.exchange.primed<=0};
            }
            if(lesson==Drill::Counter){
                bool ready=!g.mobs.empty()&&g.mobs.front().broken&&g.hero.state==Act::Idle;
                response=Input{.heavy=ready,.parry=response.parry};
            }
            if(lesson==Drill::Surge){
                V3 here={0,0,56};
                response=Input{.move=unit(here-g.hero.p),.roll=response.roll};
            }
            p.key(response);
        }
        if(g.mode!=Mode::Report||!g.school.passed){
            std::fprintf(stderr,"Drill %d result %d/%d parries=%d, hits=%d, hp=%.1f, time=%.1f\n",index,
                g.school.result(),g.school.goal(),g.school.parries,g.school.hits,g.hero.health,g.school.elapsed);
            p.stuck("practice");
        }
        VERIFY(g.school.result()>=g.school.goal()&&g.school.best[index]>0&&g.serialize()==start);
        p.key({.accept=true});VERIFY(g.mode==Mode::School&&g.cursor==(index+1)%drillCount);
    }
    p.key({.back=true});p.weapon=before;
    VERIFY(g.mode==Mode::Title&&!g.practicing()&&!g.hasSave&&!g.dirty&&g.serialize()==start);
    std::puts("SCHOOL 7 lessons and 5 weapons passed through normal input; the campaign stayed clean.");
}
}
