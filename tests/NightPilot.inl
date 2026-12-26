// Epilogue pilot. Starts on the vanilla credits and leaves the watch through
// its chart. No spawning, writes to simulated objects or changes to gear.
namespace {
struct NightRunner {
    Pilot& p;
    Game& g;
    int retries=0,seals=0;
    explicit NightRunner(Pilot& pilot):p(pilot),g(pilot.g){}
    void report()const{
        auto& w=g.watch;
        std::fprintf(stderr,"night=%d.%d duty=%d status %d/%d wards %d t %.1f hp=%.1f at=%.1f,%.1f shade=%d %.1f,%.1f first=%.1f,%.1f second=%.1f,%.1f stamina=%.1f enemies=%zu\n",
            w.chapter,w.round,int(w.duty()),w.score,w.goal(),w.wards,w.timer,g.hero.health,
            g.hero.p.x,g.hero.p.z,w.hasShade,w.shade.x,w.shade.z,w.first.x,w.first.z,w.second.x,w.second.z,g.stamina,g.mobs.size());
    }
    Input plan(){
        const auto& w=g.watch;
        if(g.freeze>0||w.quiet>0)return {};
        bool idle=g.hero.state==Act::Idle;
        bool atRisk=false,live=false;
        for(auto& e:g.mobs)if(e.health>0&&!g.tangled(e))live=true;
        for(auto& h:g.run.dangers){
            if(h.life>=-h.linger&&h.life<.18f&&hazardCovers(h,g.hero.p))atRisk=true;
        }
        Input a=live?p.react(true):Input{};
        if(atRisk&&idle&&g.inv<.075f&&g.stamina>=22.f)return {.move={1,0,0},.roll=true};
        if(a.roll||a.parry)return a;
        if(w.duty()==Duty::Defend&&w.score<w.goal()){
            if(!w.hasShade){
                if(length(g.hero.p)>.5f)return {.move=-g.hero.p};
                return {.use=true};
            }
            if(idle){
                for(const auto& star:w.cinders)if(star.life>0&&w.covered(g.hero.p,star.p,w.castingRange()-.35f)){
                    if(length(star.p-g.hero.p)<1.97f&&g.stamina>=10.f)return {.parry=true};
                    if(g.spirit>=g.skillCost()&&w.cinders.size()>1)return {.skill=true};
                    if(g.stamina>=24.f)return {.attack=true};
                }
            }
            if(!live)return {.move=-g.hero.p};
        }
        if(live){
            if(w.duty()!=Duty::Defend&&!w.hasShade&&idle)return {.use=true};
            if(w.duty()!=Duty::Defend&&w.anchorLock<=0&&idle&&length(g.hero.p-w.shade)>5.3f&&!a.heal)return {.use=true};
            return a;
        }
        if(w.wards||((w.duty()==Duty::Couple||w.duty()==Duty::Unbind)&&w.score<w.goal())){
            V3 from=w.first,to=w.second;
            if(!w.hasShade||length(w.shade-from)>.78f){
                if(length(g.hero.p-from)>.32f)return {.move=from-g.hero.p};
                return {.use=idle&&w.anchorLock<=0};
            }
            if(length(to-g.hero.p)>.31f)return {.move=to-g.hero.p};
            return {.attack=idle&&g.stamina>=24};
        }
        return {};
    }
    void one(int chapter,bool hard){
        double began=p.whole;
        int attempt=0;
        for(;;){
            VERIFY(g.watching()&&g.watch.chapter==chapter&&g.playing()&&g.watch.harsh==hard);
            while(g.playing()){
                if(g.watch.timer>205.f||p.whole-began>1500.f){report();p.stuck("night idle");}
                p.key(plan());
                VERIFY(length(g.hero.p)<=platformRadius+.01f);
            }
            VERIFY(g.mode==Mode::NightResult&&g.watch.home);
            p.checkpoint();
            if(g.watch.passed)break;
            report();retries++;
            if(++attempt>4)p.stuck("night losses");
            for(int i=0;i<p.fps;++i)p.key();
            p.pick(0);
        }
        if(hard)VERIFY(g.save.vigil.harsh[chapter]>0);
        VERIFY(g.save.vigil.times[chapter]>0);
        seals+=g.watch.links;
        std::printf("  watch %d %s in %.2fs linked %d hits %d missed %d retries %d\n",
            chapter,hard?"storm":"ordinary",p.whole-began,g.watch.links,g.watch.hits,g.watch.missed,attempt);
        for(int i=0;i<p.fps/2;++i)p.key();
    }
    void play(bool hard){
        VERIFY(g.mode==Mode::Dusk);
        auto purse=g.save.purse,lost=g.save.lost,deaths=g.save.deaths,kills=g.save.kills;
        double begin=p.whole;
        p.pick(3);VERIFY(g.watching()&&g.mode==Mode::NightChart);
        for(int second=0;second<=(hard?1:0);++second){
            for(int n=0;n<Vigils;++n){
                VERIFY(g.mode==Mode::NightChart&&g.save.vigil.open(n));
                for(int i=0;i<Vigils&&g.cursor!=n;i++)p.key({.down=true});
                if(n==1||n==3||n==5)p.key({.journal=true});
                if(!second||n>0)p.key({.right=true});
                if(second&&!g.watch.harsh)p.key({.heavy=true});
                p.weapon=g.watch.weapon;
                p.pick(n);
                if(!n){
                    p.key({.back=true});VERIFY(g.mode==Mode::NightRest);
                    p.pick(1);VERIFY(g.mode==Mode::NightHelp);
                    p.key({.back=true});VERIFY(g.playing());
                }
                one(n,second!=0);
                if(n!=Vigils-1)p.pick(2);
                else{
                    p.pick(0);VERIFY(g.mode==Mode::NightChoice);p.pick(p.alternate?1:0);
                    VERIFY(g.save.vigil.light==(p.alternate?2:1));
                }
            }
        }
        p.key({.back=true});VERIFY(!g.watching()&&g.mode==Mode::Dusk);
        VERIFY(g.save.vigil.complete()==Vigils&&g.save.vigil.valid());
        VERIFY(g.save.kills==kills&&g.save.deaths==deaths&&g.save.lost==lost&&g.save.purse==purse);
        p.checkpoint();
        std::printf("VIGIL chapters=%d hard=%d time=%.3f links=%d retries=%d ending=%d\n",
            Vigils,int(hard),p.whole-begin,seals,retries,g.save.vigil.light);
    }
};
}
