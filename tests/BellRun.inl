// Post-crown inputs are recorded into the same trace as the eight seas.
// This pilot never fills in a quest flag or teleports into a district.
namespace {
using namespace tide;
struct BellRun {
    Pilot& p;
    Game& g;
    int preference=0;
    int battles=0,bells=0,finished=0;
    double active=0,explore=0,choices=0;
    explicit BellRun(Pilot& pilot,int arm):p(pilot),g(pilot.g),preference(arm){}
    [[noreturn]] void stuck(const char* why)const{
        std::fprintf(stderr,"area=%d zone=%d active=%d mode=%d xz=(%.2f,%.2f) hp=%.1f step=%d round=%d tide=%d done=%x seen=%x t=%.1f\n",
            g.save.bells.place,g.pier(),g.echo.active,int(g.mode),g.hero.p.x,g.hero.p.z,g.hero.health,
            g.echo.step,g.echo.round,g.sheet().high,g.sheet().done,g.sheet().seen,p.whole);
        p.stuck(why);
    }
    void send(Input in={}){
        const double start=p.whole;
        bool playing=g.playing(),fighting=g.echo.active>=0;
        int before=g.save.bells.place;
        p.key(in);
        if(!playing)choices+=p.whole-start;
        else if(fighting)active+=p.whole-start;
        else explore+=p.whole-start;
        if(g.below()&&g.playing()&&!g.wharfOpen(g.hero,g.hero.p))stuck("outside play area");
        if(g.below()&&g.echo.active<0&&before==g.save.bells.place&&g.pier()>=0&&g.echo.pin>=BerthLimit)stuck("bad pin");
    }
    void walk(V3 goal){
        for(int i=0;i<16*p.fps;i++){
            if(!g.playing()||g.echo.active>=0)return;
            auto gap=goal-g.hero.p;
            if(length(gap)<.20f&&g.hero.state==Act::Idle&&g.freeze<=0)return;
            send({.move=gap});
        }
        std::fprintf(stderr,"goal: %.2f,%.2f\n",goal.x,goal.z);
        stuck("unreachable");
    }
    void tide(){
        if(g.pier()<0)stuck("bell on water");
        for(int t=0;t<p.fps*4&&(g.echo.cool>0||g.echo.shift>0);t++)send();
        bool was=g.sheet().high;
        send({.use=true});bells++;
        for(int t=0;t<p.fps*3&&g.sheet().high==was;++t)send();
        if(was==g.sheet().high)stuck("no tide change");
    }
    void visit(int next){
        auto& r=g.reachMap();
        int from=r.nearest(g.hero.p);
        walk(r.ports[from].pos());
        if(!g.playing()||g.echo.active>=0)return;
        if(p.verbose)std::printf("  %d -> %d t=%.2f\n",from,next,p.whole);
        if(g.changeNeeded(from,next)){
            if(g.sideDial(from))walk(r.ports[from].pos()+sideBell);
            tide();walk(r.ports[from].pos());
        }
        walk(r.ports[next].pos());
    }
    void battle(){
        int at=g.echo.active;
        const auto& b=g.reachMap().ports[at];
        double began=p.whole;
        for(int tickNo=0;tickNo<p.fps*280;++tickNo){
            if(!g.playing()||g.echo.active<0){
                if(p.verbose||b.boss())std::printf("  %d:%d job=%d score=%d %s in %.2fs HP=%.1f flasks=%d\n",g.save.bells.place,at,
                    int(b.job),b.score,g.playing()||g.mode==Mode::Dusk?"clear":"died",p.whole-began,g.hero.health,g.flasks);
                if(g.playing()){
                    VERIFY(g.sheet().cleared(at));p.checkpoint();battles++;
                }
                return;
            }
            Input in=p.react(true);
            bool enemy=false;
            for(auto& f:g.mobs)if(f.health>0)enemy=true;
            if(g.echo.armed&&!enemy&&g.freeze<=0){
                const bool flip=g.wantTide();
                V3 to=(flip?g.center():g.bellTarget())-g.hero.p;
                if(!in.roll&&!in.parry&&!in.heal){
                    in.move=to;
                    if(length(to)<.4f&&g.hero.state==Act::Idle&&(!flip||g.echo.cool<=0)){
                        if(flip)bells++;
                        in.use=true;
                    }
                }
            }
            send(in);
        }
        stuck("battle timeout");
    }
    void arm(){
        if(g.borrow.on())return;
        if(p.shapes&&g.below())p.equipMask(p.fixedAspect?p.fixedAspect:1+g.save.bells.place%8);
        int target=preference>=0?preference:g.armed(4)?4:g.armed(3)?3:0;
        if(target==g.save.weapon||!g.armed(target)||g.hero.state!=Act::Idle)return;
        send({.armory=true});
        if(g.mode!=Mode::Arsenal)stuck("armory");
        p.pick(target);p.weapon=target;
        VERIFY(g.save.weapon==target);
    }
    int goal(){
        if(!p.completionist)return g.bellGoal();
        auto& r=g.reachMap();
        int preferred=-1,rank=10000;
        auto& book=g.sheet();
        for(int i=0;i<int(r.ports.size());i++){
            auto& b=r.ports[i];
            if(book.cleared(i)||b.job==Job::Ferry||(b.refuge()&&(book.seen&mark(i))))continue;
            int s=r.nearest(g.hero.p),n=0;
            while(s>=0&&s!=i&&n<BerthLimit){s=g.nextPier(s,i);n++;}
            if(s!=i)continue;
            int value=10*n+(b.boss()?55:b.job==Job::Wheel?-2:0);
            if(value<rank){rank=value;preferred=i;}
        }
        return preferred<0?g.bellGoal():preferred;
    }
    void area(){
        const int id=g.save.bells.place;
        double start=p.whole,oldActive=active,oldWalk=explore;
        int kills=g.save.kills,oldBells=bells,oldDeaths=g.save.deaths,oldBattles=battles;
        auto& map=g.reachMap();
        int lastShop=-1;
        for(int action=0;action<170;++action){
            if(g.mode==Mode::Fallen){p.revive();lastShop=-1;continue;}
            if(!g.playing())stuck("unexpected screen");
            if(g.echo.active>=0){
                battle();
                if(p.resume&&g.playing()){p.resumeRun();lastShop=-1;}
                continue;
            }
            int pos=map.nearest(g.hero.p);
            const auto& b=map.ports[pos];
            walk(b.pos());
            if(!g.playing()||g.echo.active>=0)continue;
            arm();
            if(b.refuge()&&pos!=lastShop){
                walk(b.pos()+wardPost(1));send({.use=true});p.shop();lastShop=pos;
                walk(b.pos());p.checkpoint();
            }
            if(!g.sheet().cleared(pos)&&(b.job==Job::Wheel||b.job==Job::Cache)){
                send({.use=true});
                if(g.echo.door>=0)for(int t=0;t<p.fps*2&&g.echo.door>=0;t++)send();
                VERIFY(g.sheet().cleared(pos));p.checkpoint();
                if(p.resume&&b.job==Job::Wheel){p.resumeRun();lastShop=-1;continue;}
            }
            if(p.completionist&&!g.sheet().cleared(pos)&&b.job==Job::Mate){
                send({.use=true});VERIFY(g.mode==Mode::Letter);
                p.pick(p.alternate&&g.rows()>1?1:0);p.checkpoint();
            }
            int dest=goal();
            if(dest==pos&&g.canDepart()&&b.job==Job::Ferry)break;
            int next=g.nextPier(pos,dest);
            if(next==pos||next<0)stuck("no route to objective");
            if(p.lights&&g.sheet().cleared(next)&&!map.ports[next].refuge()){
                send({.journal=true});VERIFY(g.mode==Mode::Waybill);
                if(g.lampPath(next)==LampPath::Clear){
                    V3 q=billPoint(map,next);
                    send({.mouseMoved=true,.x=q.x,.y=q.z});
                    VERIFY(g.cursor==next&&!g.lampHint(next).empty());
                    send({.heavy=true,.x=q.x,.y=q.z,.rightClick=true});
                    VERIFY(g.playing()&&g.pier()==next);++p.bellLights;
                    continue;
                }
                send({.back=true});
            }
            visit(next);
        }
        if(!g.canDepart()||g.pier()!=map.find(Job::Ferry))stuck("no way out");
        if(p.completionist){
            for(int i=0;i<int(map.ports.size());i++){
                if(map.ports[i].refuge()){VERIFY(g.sheet().seen&mark(i));continue;}
                if(map.ports[i].job!=Job::Ferry)VERIFY(g.sheet().cleared(i));
            }
        }
        p.checkpoint();finished++;
        std::printf("  district %d time %.1f travel %.1f encounters %.1f kills %d deaths %d shifts %d trials %d HP %.0f\n",id,
            p.whole-start,explore-oldWalk,active-oldActive,g.save.kills-kills,g.save.deaths-oldDeaths,bells-oldBells,battles-oldBattles,g.hero.health);
    }
#include "NavigationPilot.inl"
    void ashore(){
        double began=p.whole;
        int first=g.save.bells.place;
        auto& map=g.reachMap();
        auto safe=map.ports[g.sheet().rest].pos();
        walk(safe+wardPost(0));send({.use=true});VERIFY(g.mode==Mode::Passage);
        p.pick(0);VERIFY(g.frontier()&&g.mailOpen());
        for(int i=1;i<=SeaCount;i++){
            if(g.land()!=i)p.passage(i);
            auto base=chart(i).sites[Harbour];
            p.approach(base+quaySign);send({.use=true});
            VERIFY(g.mode==Mode::Postcard);
            p.pick(0);VERIFY(g.echo.mail);
            for(int sec=0;sec<90*p.fps&&g.playing();sec++){
                auto in=p.react(false);
                auto gap=g.mailPoint()-g.hero.p;
                if(!in.roll&&!in.parry&&!in.heal){
                    in.move=gap;in.use=length(gap)<.35f;
                }
                send(in);
            }
            VERIFY(g.mode==Mode::Postcard&&(g.save.bells.post&mark(i-1)));
            p.pick(1);sail();p.checkpoint();
        }
        p.passage(1);p.approach(chart(1).sites[Harbour]+seventeenth);
        send({.use=true});VERIFY(g.mode==Mode::Wake);p.pick(0);
        VERIFY(g.below()&&g.save.bells.place==first);
        send({.journal=true});send({.armory=true});VERIFY(g.mode==Mode::Ledger);
        p.pick(p.alternate?9:5);send({.back=true});send({.back=true});
        VERIFY(g.playing()&&g.save.bells.craft==(p.alternate?7:3));
        std::printf("  all eight return cargoes, craft %d, %.2fs\n",g.save.bells.craft,p.whole-began);
    }
#include "TrainPilot.inl"
    void destination(int branch){
        send({.use=true});
        if(g.mode!=Mode::Station)stuck("no terminal");
        p.pick(branch);express();
        VERIFY(g.below()&&g.save.bells.place==Zenith+branch);
    }
    void run(){
        double start=p.whole;
        VERIFY(g.mode==Mode::Victory);
        p.pick(3);
        VERIFY(g.mode==Mode::Wake&&g.land()==1&&g.save.trip.aftermath);
        p.pick(0);
        VERIFY(g.below()&&g.pier()==0);
        for(int i=0;i<=12;++i){
            VERIFY(g.save.bells.place==i);
            if(i==Belfry&&p.completionist)ashore();
            area();
            if(i<12){send({.use=true});if(g.mode==Mode::Charter)sail();express();}
        }
        if(p.completionist){
            destination(p.alternate?2:1);area();
            destination(p.alternate?1:2);area();
        }
        destination(0);area();
        if(p.pictures){
            send({.back=true});VERIFY(g.mode==Mode::Pause);
            const auto saved=g.serialize();
            send({.click=true,.x=1160,.y=475});VERIFY(g.logSheet==0&&g.logRow==5);
            for(int page=0;page<3;page++){
                int startRow=g.logRow;
                for(int i=0;i<(page==2?RailLines:SeaCount);i++){
                    VERIFY(g.logSheet==page&&g.mode==Mode::Pause&&g.cursor==0);
                    send({.down=true});
                }
                VERIFY(g.logRow==startRow);
                send({.right=true});
            }
            send({.click=true,.x=1245,.y=801});VERIFY(g.logSheet==-1&&g.mode==Mode::Pause);
            VERIFY(g.serialize()==saved&&g.slotRequest<0);
            send({.back=true});VERIFY(g.playing());
        }
        for(int i=0;i<5;i++){
            send({.use=true});VERIFY(g.mode==Mode::Coda);p.pick(p.alternate?1:0);
            VERIFY(g.echo.ending==(p.alternate?2:1));battle();
            if(g.mode==Mode::Dusk)break;
            if(g.mode!=Mode::Fallen)stuck("no ending");
            p.revive();area();
        }
        VERIFY(g.mode==Mode::Dusk&&g.save.bells.finish==(p.alternate?2:1));
        VERIFY(g.save.bells.stories()==(p.completionist?3:0));
        if(p.completionist)VERIFY(g.save.bells.post==255&&g.save.bells.defeated(HiddenPort)&&g.save.bells.defeated(LookingGlass));
        p.checkpoint();
        std::printf("  ENDING %d letters %d post %x loaded %d\n",g.save.bells.finish,g.save.bells.stories(),g.save.bells.post,p.restarts);
        VERIFY(rides==(p.completionist?7:5)&&spaces==rides*4&&g.save.tickets.complete()==rides);
        if(p.completionist)VERIFY(g.save.tickets.total()==RailLines*RailStops);
        std::printf("RAIL %.3fs runs=%d stops=%d leaps=%d near=%d obstacles=%d parries=%d deaths=%d parcels=%d\n",
            railway,rides,spaces,changes,dodged,beams,rings,expressDeaths,g.save.tickets.total());
        VERIFY(crossings==(p.completionist?CourseCount:Crossings));
        std::printf("SHIPS %.2fs navigation %.2f battles %.2f legs %d parries %d losses %d flags %d\n",
            sailing,salvaging,duelling,legs,seaParries,g.save.charts.wrecks,g.save.charts.treasures());
        std::printf("BELLS total %.2fs encounters %.2f travel %.2f choices %.2f areas %d battles %d tide switches %d deaths %d kills %d\n",
            p.whole-start,active,explore,choices,finished,battles,bells,g.save.deaths,g.save.kills);
    }
};
}
