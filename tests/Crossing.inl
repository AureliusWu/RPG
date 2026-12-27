// End-to-end checks. The pilot can inspect a Game, but advances it only by
// sending the same Input as the player. No changes to maps, timers, AI or HP.
#include <algorithm>
#include <array>
#include <fstream>
#include <sstream>
#include <string>
#include "../Source/RPG/Core/Navigation.h"

namespace {
using namespace tide;

void verifyCharts(){
    for(int sea=1;sea<=SeaCount;sea++){
        auto& map=chart(sea);
        TravelLog progress;
        for(int i=0;i<SiteCount;i++){
            VERIFY(map.nearest(map.sites[i])==i);
            VERIFY(map.inside(map.sites[i])==i);
            VERIFY(map.links[i]);
            VERIFY(sanctuary(i)==(map.trials[i]==Trial::Rest));
            VERIFY(map.trials[i]!=(Trial::Sovereign)||i==Throne);
            if(map.trials[i]==Trial::Reliquary){
                Dial dial;dial.prepare(sea,i);VERIFY(!dial.solved());
            }
        }
        for(int phase=0;phase<3;phase++){
            for(int i=0;i<SiteCount;++i){
                if(!progress.allows(i))continue;
                VERIFY(map.towards(0,i,progress)>=0);
                for(int j=0;j<SiteCount;j++)if(map.adjacent(i,j)){
                    VERIFY(map.adjacent(j,i));
                    for(int k=0;k<=50;k++){
                        V3 d=(map.sites[j]-map.sites[i])*float(k)/50;
                        if(progress.allows(j))VERIFY(map.walkable(map.sites[i]+d,progress));
                        else if(k==25)VERIFY(!map.walkable(map.sites[i]+d,progress));
                    }
                }
            }
            if(phase<2)for(int i=0;i<SiteCount;i++)if(district(i,phase))progress.cleared|=mark(i);
        }
    }
}

struct Pilot : Route {
    bool completionist=false,verbose=false,brute=false,alternate=false,gentle=false,jitter=false;
    bool resume=false,legacy=false,lights=false;
    int islandLights=0,bellLights=0;
    bool relay=false,shapes=false,tryMasks=false,pictures=false;
    int fixedAspect=0;
    std::array<int,9> borrowings{},quickForms{},strongForms{};
    void equipMask(int id){
        if(!shapes||g.save.aspect==id||!g.save.ownsAspect(id))return;
        if(g.borrow.on()||!g.playing()||g.hero.state!=Act::Idle)return;
        key({.armory=true});VERIFY(g.mode==Mode::Arsenal);
        key({.left=true});VERIFY(g.mode==Mode::Faces);
        pick(id);VERIFY(g.save.aspect==id&&g.playing());checkpoint();
    }
    void masks(){
        key({.armory=true});key({.left=true});VERIFY(g.mode==Mode::Faces);
        const auto before=g.serialize();
        for(int id=1;id<=8;id++){
            key({.down=true});VERIFY(g.cursor==id);
            key({.heavy=true});VERIFY(g.playing()&&g.practicing());
            for(int i=0;i<fps*122&&g.playing();i++)key(react(true));
            if(g.mode!=Mode::Report||!g.school.passed||g.school.defeats!=6){
                std::fprintf(stderr,"School %d stopped at wave %d, kills %d, mode %d\n",id,g.school.round,g.school.defeats,int(g.mode));
                stuck("shape drill");
            }
            key({.back=true});VERIFY(g.mode==Mode::Faces&&g.serialize()==before);
        }
        key({.back=true});key({.back=true});VERIFY(g.playing());
    }
    void reportMasks(){
        for(int i=1;i<=8;++i){
            std::printf("MASK %d activations %d light %d heavy %d\n",i,borrowings[i],quickForms[i],strongForms[i]);
            if(!fixedAspect)VERIFY(borrowings[i]&&quickForms[i]+strongForms[i]>0);
        }
    }
    int handoffs=0,hitsAfterSwitch=0;
    int restarts=0;
    int weapon=0,decisionMs=0;
    double walking=0,battle=0,menuTime=0,fallTime=0,whole=0;
    double fightingBoss=0;
    int dangers=0,wins=0;
    int64_t updates=0;
    explicit Pilot(int rate,bool all):Route(rate),completionist(all){}
    [[noreturn]] void stuck(const char* event)const{
        std::fprintf(stderr,"sea %d at %d, active %d step %d, state %d, mode %d, lost %d, defeats %d, left %d flasks. time %.2f\n",
            g.land(),g.seaSite(),g.run.site,g.run.step,int(g.hero.state),int(g.mode),g.save.lost,g.save.deaths,g.flasks,whole);
        if(g.frontier())std::fprintf(stderr,"cleared=%05x seen=%05x camp=%d pin=%d\n",g.log().cleared,g.log().seen,g.log().camp,g.run.pin);
        report(event);
    }
    void key(Input input={}){
        // Replay a repeatable uneven presentation cadence, with an occasional
        // long frame to exercise substepping and buffered action edges.
        const double ratio=!jitter?1.:updates%187==186?3.:.71+.58*((updates*73)%101)/100.;
        const double dt=std::clamp(ratio/fps,.002,.1);
        whole+=dt;
        int was=g.run.site;
        if(g.playing()){
            if(was>=0||g.arena||g.delve.room>=0){
                battle+=dt;
                if(g.arena)fightingBoss+=dt;
            }else walking+=dt;
        }else if(g.mode==Mode::Fallen)fallTime+=dt;
        else menuTime+=dt;
        const int hand=g.save.weapon;
        bool changing=relay&&g.playing()&&g.paired()&&!g.practicing()&&g.exchange.offer>0&&g.exchange.primed<=0;
        if(changing&&updates%std::max(1,decisionMs*fps/1000)==0&&!input.roll&&!input.parry&&!input.heal&&!input.use)input.switchArm=true;
        const auto countPet=g.pet.activations,contacts=g.pet.contacts;
        bool held=g.borrow.on();
        Act actionBefore=g.hero.state;
        tick(g,input,float(dt));
        if(shapes&&g.borrow.on()&&!g.practicing()){
            if(!held)++borrowings[g.borrow.active];
            if(g.hero.state!=actionBefore){
                if(g.hero.state==Act::Attack)++quickForms[g.borrow.active];
                if(g.hero.state==Act::Heavy)++strongForms[g.borrow.active];
            }
        }
        if(g.save.house.friendId&&g.mode==Mode::Run&&!g.watching()&&!g.practicing()){
            if(g.pet.activations>countPet)actions[g.save.house.friendId]+=int(g.pet.activations-countPet);
            if(g.pet.contacts>contacts)reached[g.save.house.friendId]+=int(g.pet.contacts-contacts);
        }
        // A buffered attack can consume the counter in this same tick. Count
        // the actual in-combat change even when the primed timer is already 0.
        if(relay&&g.save.weapon!=hand&&g.playing()&&g.paired()&&!g.practicing()&&
           (g.exchange.primed>0||g.exchange.special))++handoffs;
        if(relay&&g.playing()&&g.paired()&&!g.practicing()&&g.exchange.flash>.34f&&
           std::find(g.sounds.begin(),g.sounds.end(),"peal")!=g.sounds.end())++hitsAfterSwitch;
        updates++;
        if(whole>36000||g.save.deaths>30)stuck("timeout");
        if(g.mode==Mode::Victory)wins++;
        if(was>=0&&g.run.site<0&&g.frontier()&&g.log().done(was)){
            if(verbose)std::printf("   site %c clear, HP %.1f/%.1f, bottles %d at %.2f\n",'A'+was,g.hero.health,g.hero.cap,g.flasks,whole);
            checkpoint();
        }
        for(auto& s:g.sounds){
            if(s=="parry")parries++;
            if(s=="wave")dangers++;
        }
    }
    void checkpoint()const{
        auto data=g.serialize();
        Game copy;
        if(!copy.restore(data)||copy.serialize()!=data)stuck("save rejected");
        choose(copy,0);
        VERIFY(copy.land()==g.land()&&copy.save.kills==g.save.kills);
        if(copy.frontier())VERIFY(copy.inBounds(copy.hero,copy.hero.p));
        VERIFY(copy.save.scraps.inside==g.save.scraps.inside&&copy.save.scraps.rune==g.save.scraps.rune);
    }
    void pick(int id){
        if(g.playing()||id>=g.rows())stuck("invalid choice");
        for(int i=0;i<32&&g.cursor!=id;i++)key({.down=true});
        if(g.cursor!=id)stuck("bad menu cursor");
        key({.accept=true});
    }
    void resumeRun(){
        // Use the pause menu and a fresh Game object. A record-only run
        // cannot carry a disk load, so it rejects this option up front.
        VERIFY(g.playing()&&!g.arena&&g.run.site<0);
        key({.back=true});VERIFY(g.mode==Mode::Pause);
        pick(3);VERIFY(g.mode==Mode::Title&&g.dirty);
        const auto bytes=g.serialize();
        Game fresh;
        VERIFY(fresh.restore(bytes)&&fresh.serialize()==bytes);
        g=std::move(fresh);
        pick(0);
        VERIFY(g.playing()&&length(g.hero.p-g.homePoint())<.25f&&g.serialize()==bytes);
        ++restarts;
    }
    void revive(){
        if(verbose)std::printf("   died, sea %d site %d. t=%.2f\n",g.land(),g.run.site,whole);
        checkpoint();
        for(int i=0;i<fps*2&&g.mode==Mode::Fallen;i++)key({.accept=true});
        VERIFY(g.playing());
    }
    void approach(V3 goal){
        for(int i=0;i<fps*19;i++){
            if(!g.playing()||g.run.site>=0||g.arena)return;
            V3 d=goal-g.hero.p;
            if(length(d)<.24f&&g.hero.state==Act::Idle&&g.freeze<=0)return;
            key({.move=d});
        }
        std::fprintf(stderr,"target xz %.2f %.2f\n",goal.x,goal.z);
        stuck("blocked");
    }
#include "DeckPilot.inl"
    void shop(){
        if(g.mode!=Mode::Rest)stuck("missing rest");
        fitOut(true);
        constexpr int budget[]={0,1,0,2,1,0,1,2,0,1,0,2,0,1,0,2,1,0,1,2,2,2,2,1};
        while(g.save.purse>=g.cost()){
            int k=g.save.stats[0]+g.save.stats[1]+g.save.stats[2];
            if(k>=24)break;
            int which=budget[k];
            for(int tries=0;tries<3&&g.save.stats[which]==8;tries++)which=(which+1)%3;
            pick(which);
        }
        fitOut(false);pick(3);VERIFY(g.playing());
    }
    void seaMenu(int sea,int target=0){
        if(g.mode!=Mode::Atlas)stuck("not on atlas");
        while(g.cursor!=sea)key({.down=true});
        if(sea)for(int i=0;i<4&&g.dockChoice!=target;i++)key({.right=true});
        key({.accept=true});if(!g.playing()||g.land()!=sea)stuck("boarded wrong island");
        checkpoint();
    }
    void passage(int sea){
        if(g.frontier()){
            int here=g.seaSite();
            if(here==Throne){approach(chart(g.land()).sites[Throne]);key({.use=true});}
            else{
                if(!sanctuary(here))stuck("no camp");
                approach(chart(g.land()).sites[here]);key({.use=true});
                if(g.mode!=Mode::Rest)stuck("no lamp");
                pick(5);
            }
        }else{approach(chartStone);key({.use=true});}
        seaMenu(sea);
    }
    void checkSave()const{
        checkpoint();
        Game copy;
        VERIFY(!copy.restore(g.serialize()+" bad"));
        VERIFY(!copy.restore(g.serialize().substr(0,g.serialize().size()-3)));
        VERIFY(!copy.restore("ASH5"));
    }
    bool solve(Dial puzzle,std::vector<int>& solution,int left=23)const{
        if(puzzle.solved())return true;
        if(left<=0)return false;
        if(puzzle.type==Puzzle::Lights||puzzle.type==Puzzle::Mirrors){
            // Search the 16 legal tiles, then apply the solution through input.
            for(unsigned mask=1;mask<65536;mask++){
                Dial check=puzzle;
                for(int i=0;i<16;i++)if(mask&mark(i))
                    check.tiles^=check.type==Puzzle::Lights?Dial::toggle(i):mark(i);
                if(check.solved()){
                    for(int i=0;i<16;i++)if(mask&mark(i))solution.push_back(10+i);
                    return true;
                }
            }
            return false;
        }
        for(int d=0;d<4;d++){
            Dial next=puzzle;next.turn(d);
            if(next.stone==puzzle.stone)continue;
            if(puzzle.type==Puzzle::Ice&&std::find(solution.begin(),solution.end(),next.stone+100)!=solution.end())continue;
            solution.push_back(d);
            if(puzzle.type==Puzzle::Ice)solution.push_back(next.stone+100);
            if(solve(next,solution,left-1))return true;
            if(puzzle.type==Puzzle::Ice)solution.pop_back();
            solution.pop_back();
        }
        return false;
    }
    void puzzle(){
        if(brute){key({.armory=true});return;}
        std::vector<int> directions;
        if(!solve(g.run.dial,directions))stuck("unsolvable board");
        for(int step:directions){
            if(step>=100)continue;
            if(step>=10){
                V3 tile=dialTile(step-10);
                key({.click=true,.x=tile.x,.y=tile.z});
            }else key({.up=step==0,.down=step==2,.left=step==3,.right=step==1});
        }
        if(!g.playing()||g.run.site!=-1)stuck("failed puzzle");
    }
    Input react(bool fightKing){
        Input action=plan(fightKing);
        if(decisionMs>0){
            int interval=std::max(1,decisionMs*fps/1000);
            if(updates%interval!=0&&!(g.run.site>=0&&chart(g.land()).trials[g.run.site]==Trial::Reliquary)){
                action.attack=action.heavy=action.parry=action.roll=action.skill=action.heal=false;
            }
        }
        return action;
    }
    Input plan(bool fightKing){
        Input action{};
        const Fighter& hero=g.hero;
        V3 point=hero.p;
        float dist=1e6f;int closest=-1;
        bool parry=false,dodge=false,risky=false;
        for(int j=0;j<int(g.mobs.size());j++){
            const auto& f=g.mobs[j];
            if(!f.alert||f.health<=0)continue;
            float d=length(f.p-point);
            if(d<dist){dist=d;closest=j;}
            if(f.state==Act::Windup||(f.state==Act::Attack&&!f.hit)){
                float remaining=(f.state==Act::Attack?0:f.duration)-f.elapsed+.084f;
                bool line=f.pattern==Pattern::Charge;
                if(d<(line?9.f:f.major()?5.45f:4.f)){
                    if(f.pattern==Pattern::Wheel){
                        if(remaining<.225f)dodge=true;
                        if(remaining<.55f)risky=true;
                    }else if(line||f.pattern==Pattern::Slash||f.pattern==Pattern::Sweep||f.pattern==Pattern::Sickle){
                        if(remaining<.165f)parry=true;
                        if(remaining<.49f)risky=true;
                    }
                }
            }
        }
        for(const auto& shot:g.shots){
            if(shot.friendly||dot(shot.velocity,point-shot.p)<=0)continue;
            float gap=length(shot.p-point);
            if(gap<1.57f)parry=true;
            if(gap<3.15f)risky=true;
        }
        for(const auto& h:g.run.dangers){
            if(h.life<-h.linger||h.life>.52f)continue;
            if(hazardCovers(h,point)){
                risky=true;
                if(h.life<=.18f)dodge=true;
            }
        }
        for(const auto& ring:g.echo.blasts){
            if(ring.kind==1||length(point-ring.where)>ring.radius||ring.left>.43f)continue;
            risky=true;
            if(ring.left<.18f)dodge=true;
        }
        const Fighter* foe=closest<0?nullptr:&g.mobs[closest];
        V3 to=foe?foe->p-point:V3{};
        const int equipped=relay?g.save.weapon:weapon;
        if(dist>(equipped==2?1.64f:2.f))action.move=unit(to);
        bool idle=hero.state==Act::Idle;
        bool cancel=hero.state==Act::Attack&&hero.pct()>.60f;
        if(g.freeze>0)return {};
        // These inputs use the ordinary stamina/invincibility/cancel tests.
        // A deliberate input-only safety exercise. Miss the first few
        // defenses while testing the spring and the rescue at low health.
        bool testingHerbs=emergency&&g.save.house.friendId==3&&reached[3]==0;
        bool testingRescue=emergency&&g.save.house.friendId==8&&reached[8]==0;
        if(testingRescue&&foe){action.move=unit(to);return action;}
        if(testingHerbs&&foe&&hero.health>=hero.cap*.82f){action.move=unit(to);return action;}
        if(testingHerbs&&hero.health<hero.cap*.82f&&g.flasks&&idle){action.heal=true;action.move={};return action;}
        if(g.inv<.095f&&(idle||cancel)){
            if(dodge&&g.stamina>=22){
                action.roll=true;action.move=length(to)>0?unit(to):V3{1,0,0};return action;
            }
            if(parry&&g.stamina>=10){action.parry=true;return action;}
        }
        if(!idle)return action;
        if(hero.health<hero.cap*.48f&&g.flasks>0&&!risky&&(!foe||foe->broken||dist>3.75f||foe->cool>0)){
            action.heal=true;return action;
        }
        if(!fightKing&&g.run.site>=0){
            Trial t=chart(g.land()).trials[g.run.site];
            if(t==Trial::Reliquary&&!g.run.challenged){
                action.move=chart(g.land()).sites[g.run.site]-point;
                if(g.nearby()==10)action.use=true;
                return action;
            }
            if((t==Trial::Lanterns||t==Trial::Circuit)&&(!foe||dist>4.25f)){
                action.move=g.lightPoint()-point;
                if(g.nearby()==11)action.use=true;
                return action;
            }
        }
        if(!foe)return action;
        if(g.borrow.on()){
            int id=g.borrow.active;
            bool useForce=foe->broken||foe->structure()||foe->role==Role::Bulwark||
                g.borrow.heat==2||g.borrow.paired||((id==3||id==4||id==7)&&dist>3.4f);
            const auto& face=aspectOf(id);
            if(!risky&&g.stamina>=28&&useForce&&dist<face.force.span+.62f)action.heavy=true;
            else if(!risky&&g.stamina>=13&&dist<face.quick.span+.28f)action.attack=true;
            return action;
        }
        if(g.spirit>=g.skillCost()&&dist<5.8f){action.skill=true;return action;}
        if(foe->broken&&dist<(equipped==2?2.78f:3.12f)&&g.stamina>=(equipped==1?40:31)){action.heavy=true;return action;}
        if(!risky){
            if(dist<3.f&&(foe->structure()||foe->role==Role::Bulwark)&&g.stamina>=42)action.heavy=true;
            else if(dist<(equipped==2?2.21f:2.61f)&&g.stamina>=(foe->structure()&&equipped!=1?16.f:30.f))action.attack=true;
            else if(dist>2.6f)action.move=unit(to);
        }
        return action;
    }
    void battleSite(){
        int i=g.run.site;
        const auto& map=chart(g.land());
        if(verbose)std::printf("   engage %c type %d\n",'A'+i,int(map.trials[i]));
        for(int n=0;n<fps*250;++n){
            if(g.mode==Mode::Riddle){puzzle();continue;}
            if(!g.playing()||g.run.site<0)return;
            key(react(false));
        }
        stuck("battle timeout");
    }
    void speak(){
        approach(chart(g.land()).sites[0]+passenger);key({.use=true});
        if(g.mode!=Mode::Request)stuck("NPC not here");
        bool promise=g.log().errands()==3;
        int choice=promise?(g.land()%2)^int(pictures&&alternate):0;
        if(pictures){
            const auto before=g.serialize();
            const int row=g.cursor;
            if(promise){
                key({.heavy=true});
                VERIFY(g.viewingWish()&&g.run.pavilion==row);
                for(int j=0;j<fps*2;++j)key();
                key({.right=true});VERIFY(g.run.pavilion==1-row);
                for(int j=0;j<fps*2;++j)key();
                key({.back=true});VERIFY(!g.viewingWish()&&g.mode==Mode::Request);
            }else{
                key({.heavy=true});key({.left=true});key({.accept=true});
                VERIFY(!g.viewingWish()&&g.mode==Mode::Request);
            }
            VERIFY(g.cursor==row&&before==g.serialize());
        }
        pick(choice);
        if(pictures&&promise){
            int pay=g.save.purse;
            VERIFY(g.log().request==choice+2);
            key({.use=true});VERIFY(g.mode==Mode::Request);
            key({.heavy=true});VERIFY(g.viewingWish()&&g.run.pavilion==choice);
            for(int j=0;j<fps/2;++j)key();
            key({.back=true});key({.back=true});
            VERIFY(!g.viewingWish()&&g.save.purse==pay&&g.log().request==choice+2);
            VERIFY(g.run.pavilion==-1&&g.mode==Mode::Run);
            std::printf("LANTERN sea=%d choice=%d two previews, original reply persisted.\n",g.land(),choice);
        }
        VERIFY(g.playing());
        if(g.log().request>=2){
            VERIFY(g.save.trip.owns(g.land()));
            key({.armory=true});key({.right=true});VERIFY(g.mode==Mode::Relics);
            pick(g.land());VERIFY(g.save.trip.charm==g.land());
            checkpoint();
        }
        approach(chart(g.land()).sites[0]);
    }
    int allSites()const{
        const auto& map=chart(g.land());int here=map.nearest(g.hero.p);
        const auto& book=g.log();
        int best=-1;float value=1.e8f;
        for(int i=1;i<SiteCount;i++){
            if(!book.allows(i)||book.done(i)||(sanctuary(i)&&(book.seen&mark(i)))||i==Throne)continue;
            int j=here,n=0;
            while(j!=i&&j>=0&&n<=SiteCount){j=map.towards(j,i,book);++n;}
            float rank=n*200.f+length(map.sites[i]-g.hero.p);
            if(j>=0&&rank<value){value=rank;best=i;}
        }
        return best<0?Throne:best;
    }
#include "DelvePilot.inl"
#include "TownPilot.inl"
    void region(int sea){
        const auto& map=chart(sea);
        if(completionist)speak();
        int camp=-1;
        double began=whole,oldBattle=battle,oldWalk=walking,oldBoss=fightingBoss;
        int oldKills=g.save.kills,oldDeaths=g.save.deaths;
        for(int steps=0;steps<190;steps++){
            if(g.mode==Mode::Fallen){revive();camp=-1;continue;}
            if(!g.playing())stuck("unexpected menu");
            if(g.run.site>=0){
                int active=g.run.site;
                battleSite();
                if(resume&&g.playing()&&g.run.site<0&&g.log().done(active)){
                    resumeRun();
                    camp=-1;
                }
                continue;
            }
            int here=map.nearest(g.hero.p);
            approach(map.sites[here]);
            if(g.run.site>=0)continue;
            if(g.log().won())break;
            if(sanctuary(here)&&camp!=here){
                key({.use=true});shop();camp=here;
                if(here==Summit&&dreams&&!g.past().decree)oldCourt();
                if(here==Oasis&&exploreVaults&&!g.save.scraps.unlocked(sea)){
                    belowLamp();camp=-1;continue;
                }
            }
            int dest=completionist?allSites():g.recommend();
            int to=map.towards(here,dest,g.log());
            if(to<0||to==here)stuck("route broken");
            if(verbose)std::printf("   from %c to %c via %c\n",'A'+here,'A'+dest,'A'+to);
            if(lights&&g.log().done(to)&&!sanctuary(to)){
                key({.journal=true});
                VERIFY(g.mode==Mode::Journal);
                if(g.lampPath(to)==LampPath::Clear){
                    V3 at=projectSite(map,map.sites[to]);
                    key({.mouseMoved=true,.x=at.x,.y=at.z});
                    VERIFY(g.cursor==to&&!g.lampHint(to).empty());
                    key({.heavy=true,.x=at.x,.y=at.z,.rightClick=true});
                    VERIFY(g.playing()&&g.seaSite()==to);++islandLights;
                    continue;
                }
                key({.back=true});
            }
            approach(map.sites[to]);
        }
        if(!g.log().won())stuck("failed to win");
        if(completionist){
            for(int i=0;i<SiteCount;i++)VERIFY(sanctuary(i)||g.log().done(i));
            passage(sea);speak();
        }
        checkSave();
        std::printf("   sea %d %.1fs    movement %.1f    encounters %.1f (ruler %.1f)   kills %d  deaths %d, stats %d %d %d\n",sea,
            whole-began,walking-oldWalk,battle-oldBattle,fightingBoss-oldBoss,g.save.kills-oldKills,g.save.deaths-oldDeaths,g.save.stats[0],g.save.stats[1],g.save.stats[2]);
    }
    void king(){
        for(int times=0;times<10;times++){
            approach(beacons[1]);key({.use=true});shop();
            approach({0,0,-20});if(!g.arena)stuck("no final arena");
            double start=whole;
            for(int j=0;j<fps*300&&g.playing();j++)key(react(true));
            if(g.mode==Mode::Fallen){revive();continue;}
            VERIFY(g.mode==Mode::Victory&&g.save.won&&g.seaComplete());
            VERIFY(g.mobs.back().phase==3&&wins==1);
            std::printf("   crown %.1fs\n",whole-start);return;
        }
        stuck("unable to defeat king");
    }
    void play(){
        std::printf("%d Hz, %s route. %s\n",fps,completionist?"all":"main",brute?"Fight seals":"Solve seals");
        if(legacy){
            // Synthetic v0.2 clear at the north lamp, all three old
            // pickups, the ferryman's first answer and no active vow.
            VERIFY(g.restore("ASH4 1 3 10 1 65 0 1 7 10 1 2 0 0 0 108 1 0.75 0 1 0 3 0"));
            choose(g,0);
            VERIFY(g.playing()&&!g.save.won&&g.save.checkpoint==1&&g.land()==0);
        }else run(completionist,dreams||!completionist,dreams&&!interrupted);
        if(tryMasks)masks();
        double prelude=g.clock;
        for(int i=1;i<=SeaCount;i++){
            constexpr int secondRoute[]={2,1,5,4,3,7,6,8};
            int sea=alternate?secondRoute[i-1]:i;
            passage(sea);
            if(i>1)equipMask(fixedAspect?fixedAspect:alternate?secondRoute[i-2]:i-1);
            if(i==1&&weapon){key({.armory=true});pick(weapon);VERIFY(g.save.weapon==weapon);}
            if(i==1&&gentle){key({.back=true});pick(4);pick(0);VERIFY(g.save.trip.gentle);}
            region(sea);VERIFY(g.save.trip.lamps()==i);
        }
        if(resume){
            VERIFY(restarts>=SeaCount*11);
            std::printf("%d pause, save, reload and continue checks.\n",restarts);
        }
        passage(0);equipMask(fixedAspect?fixedAspect:8);king();checkSave();
        if(completionist)VERIFY(g.save.trip.returned()==SeaCount&&g.save.trip.stars()==SeaCount&&g.save.quest>=3);
        VERIFY(g.save.loot==7);
        std::printf("COMPLETE %.2fs, active %.2fs, prelude %.2f, travel %.2f, encounters %.2f (boss %.2f), menus %.2f, falls %.2f. kills %d parries %d deaths %d.\n",
            whole+prelude,g.save.seconds,prelude,walking,battle,fightingBoss,menuTime,fallTime,g.save.kills,parries,g.save.deaths);
        Game winner;
        VERIFY(winner.restore(g.serialize()));
        choose(winner,0);
        VERIFY(winner.mode==Mode::Victory);
        choose(winner,1);VERIFY(winner.mode==Mode::Cycle);
        choose(winner,1);
        VERIFY(winner.playing()&&winner.save.cycle==2&&!winner.save.won);
        VERIFY(winner.save.stats==g.save.stats&&!winner.save.seals&&!winner.save.loot);
        VERIFY(winner.save.trip.lamps()==0&&winner.mobs[0].cap>68);
    }
};
}
#include "BellRun.inl"
#include "../Source/RPG/Core/Impact.h"
#include "Drills.inl"
#include "NightPilot.inl"
// Inspect a recording without changing inputs. Index 1 is the frame just
// after the first control sample, matching editor captures in -ProofCuts.
int inspectTrack(const char* file){
    std::ifstream source(file,std::ios::binary);
    if(!source)return 2;
    std::string data((std::istreambuf_iterator<char>(source)),std::istreambuf_iterator<char>());
    proof::Playback track;
    VERIFY(track.read(data.data(),data.size()));
    Game g;
    std::puts("frame,seconds,sea,zone,site,trial,mode,cursor,act,hp,arena,phase,pattern,enemy,tells,shots,course,leg,task,progress,hull,raiders,high,skill,rig,vault,inTrial,alert,onReturn,hook,rune,post,clock,notice,x,z,weapon,watch,round,duty,shade,links,embers,chain,purse,rooms,tuned,mate,workshop,assist,contact,score,mask,aspect,heat,strokes,paired,trialMask,after,oldSea,oldRoom,lockStep,lockPart,locks,wall,banks,decree,retries,gate,intro,answered,railLine,railStop,railCar,taskCar,side,signalLevel,horizontal,remaining,jumpRail,freed,luggage,flown,derail,leap,catches,punches,blink,conduct,reel,head,remainingReel,attempt,deflect,pavilion,request,finds,logSheet,logRow,cues");
    while(!track.done()){
        VERIFY(track.step(g));
        const Fighter* lord=nullptr;
        for(const auto& f:g.mobs)if(f.major()&&f.health>0&&f.alert){lord=&f;break;}
        const int trial=g.frontier()&&g.run.site>=0?int(chart(g.land()).trials[g.run.site]):-1;
        std::printf("%zu,%.5f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%zu,%zu,",track.index,track.elapsed,
            g.stage(),g.dreaming()?g.town().locate(g.hero.p):g.zone,g.below()?g.echo.active:g.run.site,trial,int(g.mode),g.cursor,int(g.hero.state),int(g.hero.health),int(g.arena),
            lord?lord->phase:0,lord?int(lord->pattern):-1,lord?int(lord->state):-1,g.run.dangers.size(),g.shots.size());
        bool atSea=g.afloat();
        auto& s=g.boat;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,",s.route,s.leg,atSea?int(s.now().type):-1,
            s.step,int(s.hp),atSea?s.standing():0,int(atSea?s.high:g.below()&&g.sheet().high),
            int(s.spirit),s.rig);
        bool alert=false;
        for(auto& e:g.mobs)if(e.alert&&e.health>0)alert=true;
        // Revisit counts only when physically standing on a previously cleared
        // platform with no live quest, threat, interaction or current boss.
        int here=g.dreaming()?g.town().locate(g.hero.p):g.inVault()?g.cave().nearRoom(g.hero.p):g.below()?g.pier():g.frontier()?g.seaSite():-1;
        bool localTrial=g.dream.room>=0||g.delve.room>=0||g.echo.mail||g.cryptActive;
        bool backtrack=false;
        if(here>=0&&!localTrial&&!alert&&!atSea&&!g.arena){
            if(g.dreaming())backtrack=g.past().remembers(here)&&here!=g.past().camp;
            else if(g.inVault())backtrack=g.carved().cleared(here)&&g.cliffPrompt().empty();
            else if(g.below())backtrack=g.sheet().cleared(here)&&g.bellPrompt().empty();
            else if(g.frontier())backtrack=g.log().done(here)&&g.nearby()<0;
        }
        std::printf("%d,%d,%d,%d,%d,%d,",g.save.scraps.inside,int(localTrial),int(alert),int(backtrack),int(g.delve.flying()),g.save.scraps.rune);
        int post=-1,notice=0;
        if(g.playing()&&!atSea){
            for(const auto& f:g.mobs){
                if(f.role==Role::Mariner&&f.state==Act::Windup&&f.pct()>.45f)
                    post=blockedAnchor(g,f,contactTide(g,f));
                notice=std::max(notice,int(counterFor(g,f)));
            }
        }
        float next=0;
        if(g.arena&&g.below())for(const auto& sfx:g.echo.blasts){
            if(sfx.kind!=1&&sfx.left>0&&(next==0||sfx.left<next)&&length(sfx.where-g.hero.p)<=sfx.radius)
                next=sfx.left;
        }
        std::printf("%d,%.3f,%d,%.2f,%.2f,%d,",post,next,notice,g.hero.p.x,g.hero.p.z,g.save.weapon);
        const auto& w=g.watch;
        std::printf("%d,%d,%d,%d,%d,%zu,%d,",g.watching()?w.chapter:-1,w.round,g.watching()?int(w.duty()):-1,
            int(w.hasShade),w.links,w.cinders.size(),w.wards);
        std::printf("%d,%u,%u,%d,%d,%u,%u,%d,",g.save.purse,g.save.house.berths,g.save.house.brass,
            g.save.house.friendId,g.aboard()?g.houseboat.station:0,g.pet.activations,g.pet.contacts,g.soundtrack());
        std::printf("%d,%d,%d,%zu,%d,%d,%.3f,",g.save.aspect,g.borrow.active,g.borrow.heat,
                    g.borrow.traces.size(),int(g.borrow.paired),g.school.aspect,g.borrow.left);
        auto& d=g.dream;
        std::printf("%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,",g.dreaming()?g.land():0,d.room,d.step,d.part,d.locks,
                    int(d.wall),g.past().visited,g.past().decree,d.failed,int(g.cooperate()));
        std::printf("%.3f,%d,",g.film.active?g.film.at:-1.f,int(g.film.reply>=0));
        const auto& tr=g.train;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%d,%d,%d,%d,%d,%d,%d,%.3f,%d,",
            g.riding()||g.railMenu()?tr.line:-1,tr.stop,tr.car,int(tr.job()),tr.rail,tr.signal,tr.beam,
            tr.alarm,tr.jump,tr.cleared,int(tr.parcel),int(tr.dropped),g.save.tickets.mishaps,tr.leaps,tr.shifts,
            g.save.tickets.total(),tr.flare,tr.sequence);
        std::printf("%d,%.3f,%.3f,%d,%d,",int(g.review.state),g.review.head,g.review.remaining(),g.review.retries,g.review.deflected);
        std::printf("%d,%d,%d,",g.viewingWish()?g.run.pavilion:-1,g.frontier()?g.log().request:0,g.frontier()?g.log().errands():0);
        std::printf("%d,%d,",g.logSheet,g.logRow);
        for(const auto& cue:g.sounds)std::printf("%s ",cue.c_str());
        std::putchar('\n');
    }
    VERIFY(g.mode==Mode::Victory||g.below());
    return 0;
}

int campaign(int argc,char** argv){
    verifyCharts();
    int rate=argc>2?std::atoi(argv[2]):60;
    if(rate<10||rate>360)return 2;
    Pilot pilot(rate,std::string(argv[1])=="all");
    std::string filename;
    bool bells=false,school=false,vigil=false,hard=false;
    int weaponPlan=-1;
    for(int i=3;i<argc;i++){
        if(std::string(argv[i])=="bells")bells=true;
        if(std::string(argv[i])=="school")school=true;
        if(std::string(argv[i])=="relay")pilot.relay=true;
        if(std::string(argv[i])=="home")pilot.homestead=true;
        if(std::string(argv[i])=="pictures")pilot.pictures=true;
        if(std::string(argv[i])=="dream")pilot.dreams=true;
        if(std::string(argv[i])=="waking")pilot.dreams=pilot.interrupted=true;
        if(std::string(argv[i])=="masks")pilot.shapes=true;
        if(std::string(argv[i])=="trymasks")pilot.tryMasks=pilot.shapes=true;
        if(std::string(argv[i])=="mask"&&i+1<argc){
            pilot.fixedAspect=std::clamp(std::atoi(argv[++i]),1,8);pilot.shapes=true;
        }
        if(std::string(argv[i])=="emergency")pilot.emergency=pilot.homestead=true;
        if(std::string(argv[i])=="vigil")vigil=bells=true;
        if(std::string(argv[i])=="nightplus")hard=vigil=bells=true;
        if(std::string(argv[i])=="arm"&&i+1<argc)weaponPlan=std::clamp(std::atoi(argv[++i]),0,4);
        if(std::string(argv[i])=="verbose")pilot.verbose=true;
        if(std::string(argv[i])=="jitter")pilot.jitter=true;
        if(std::string(argv[i])=="alternate")pilot.alternate=true;
        if(std::string(argv[i])=="resume")pilot.resume=true;
        if(std::string(argv[i])=="lights")pilot.lights=true;
        if(std::string(argv[i])=="study")pilot.study=true;
        if(std::string(argv[i])=="legacy")pilot.legacy=true;
        if(std::string(argv[i])=="gentle")pilot.gentle=true;
        if(std::string(argv[i])=="hammer")pilot.weapon=1;
        if(std::string(argv[i])=="twins")pilot.weapon=2;
        if(std::string(argv[i])=="pace"&&i+1<argc)pilot.decisionMs=std::clamp(std::atoi(argv[++i]),0,500);
        if(std::string(argv[i])=="fight")pilot.brute=true;
        if(std::string(argv[i])=="record"&&i+1<argc){recorded=&pilot.g;filename=argv[++i];}
    }
    if(recorded&&(pilot.resume||pilot.legacy)){
        std::fputs("Recording requires a new game without external loads.\n",stderr);
        return 2;
    }
    pilot.exploreVaults=bells&&pilot.completionist;
    if(school)drills(pilot);
    pilot.play();
    if(pilot.exploreVaults){VERIFY(pilot.g.save.scraps.total()==SeaCount);std::printf("VAULTS 8 time %.1f ropes %d\n",pilot.underground,pilot.ropes);}
    if(bells){BellRun route(pilot,weaponPlan);route.run();}
    if(vigil)NightRunner(pilot).play(hard);
    if(pilot.dreams){
        VERIFY(pilot.memories==SeaCount);
        std::printf("OLD DREAMS %.3fs for %d records, %d seals.\n",pilot.dreamTime,pilot.memories,pilot.dreamShrines);
    }
    if(pilot.homestead)pilot.reportDeck();
    if(pilot.shapes)pilot.reportMasks();
    if(pilot.relay){
        std::printf("RELAY combat switches=%d strikes=%d\n",pilot.handoffs,pilot.hitsAfterSwitch);
        VERIFY(pilot.handoffs>=25&&pilot.hitsAfterSwitch>=4&&pilot.hitsAfterSwitch<=pilot.handoffs);
    }
    if(pilot.lights){
        VERIFY(pilot.islandLights>0&&(!bells||pilot.bellLights>0));
        std::printf("LAMPS %d island and %d bell transfers\n",pilot.islandLights,pilot.bellLights);
    }
    if(!filename.empty()){
        recorded=nullptr;
        std::ofstream out(filename,std::ios::binary);
        out.write(proof::signature,sizeof(proof::signature));
        out.write(reinterpret_cast<const char*>(recording.data()),std::streamsize(recording.size()*sizeof(proof::Frame)));
        out.close();VERIFY(out.good());
        std::ifstream f(filename,std::ios::binary);
        std::string blob((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
        proof::Playback track;
        VERIFY(track.read(blob.data(),blob.size()));
        Game playback;
        while(!track.done())VERIFY(track.step(playback));
        VERIFY(playback.serialize()==pilot.g.serialize()&&playback.mode==pilot.g.mode);
        std::printf("Verified %zu frames replayed through Game::update in %.3f game seconds.\n",track.index,track.elapsed);
    }
    return 0;
}
