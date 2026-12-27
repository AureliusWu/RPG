// Targeted state tests. These fixtures are never used to record a route.
#include "../Source/RPG/Core/SaveDesk.h"
namespace {
using namespace tide;
Game crownFixture(int answer){
    Game g;
    auto& p=g.save;
    p.seals=3;p.choice=5;p.won=true;p.checkpoint=1;
    p.stats={6,8,5};p.unlocked=true;p.loot=7;p.purse=747;
    for(auto& sea:p.trip.islands){
        for(int wing=0;wing<2;wing++)clearWing(sea,wing);
        sea.cleared|=mark(Throne);sea.seen|=sea.cleared|mark(Summit);
    }
    auto& port=p.trip.islands[0];
    if(answer>=2){
        port.cleared|=7u<<Petition;
        port.seen|=port.cleared;
        p.trip.charm=1;
    }
    port.request=answer;
    Game old;
    auto data=g.serialize();
    std::string v5="ASH5"+data.substr(5,data.find(" BELLS")-5)+" END";
    VERIFY(old.restore(v5));choose(old,0);
    VERIFY(old.mode==Mode::Victory&&old.save.unlocked);
    choose(old,3);
    VERIFY(old.mode==Mode::Wake&&old.saltChoice()==answer);
    VERIFY(old.hover(250,512)==0&&old.hover(1130,512)<0);
    if(answer==2)tick(old,{.click=true,.x=225.f,.y=526.f});else choose(old,0);
    VERIFY(old.below()&&old.save.trip.aftermath&&old.save.trip.lamps()==8);
    return old;
}
void testRouteLocks(){
    for(int d=0;d<=maxDistrict;d++){
        auto& r=tide::reach(d);
        // A route marker on a narrow bridge must itself be reachable
        // along a straight line. Test both edges and both directions.
        Game nav=crownFixture(0);nav.save.bells.place=d;
        nav.sheet().done=mark(int(r.ports.size()))-1;
        for(auto& edge:r.spans)for(bool high:{false,true}){
            nav.sheet().high=high;
            if(!spanOpen(edge,nav.sheet(),nav.passageKey()))continue;
            const auto a=r.ports[edge.a].pos(),b=r.ports[edge.b].pos();
            V3 tangent=unit(cross(V3{0,1,0},b-a));
            for(int goal=0;goal<int(r.ports.size());++goal){
                nav.echo.pin=goal;
                for(float u:{.46f,.52f})for(float off:{-3.f,0.f,3.f}){
                    nav.hero.p=a+(b-a)*u+tangent*off;
                    auto point=nav.routeMark();
                    for(int j=0;j<17;j++)
                        VERIFY(nav.wharfOpen(nav.hero,nav.hero.p+(point-nav.hero.p)*(j/16.f)));
                }
            }
        }
        VERIFY(r.ports.size()<=BerthLimit&&r.ports[0].refuge());
        VERIFY(r.find(Job::Ferry)>=0);
        VERIFY((r.required>>r.ports.size())==0);
        for(auto& span:r.spans){
            VERIFY(std::count_if(r.spans.begin(),r.spans.end(),[&](const auto& k){
                return k.other(span.a)==span.b;})==1);
            VERIFY(span.a>=0&&span.b>=0&&size_t(span.a)<r.ports.size()&&size_t(span.b)<r.ports.size());
            VERIFY(span.latch<int(r.ports.size()));
            VERIFY(std::abs(length(r.ports[span.a].pos()-r.ports[span.b].pos())-PierSpacing)<.1f);
        }
        for(int answer=0;answer<=3;answer++){
            PierRecord page;
            for(size_t n=0;n<r.ports.size();n++){
                for(int i=0;i<int(r.ports.size());i++){
                    if(shortestPier(r,page,answer,0,i,true)>=0)page.done|=mark(i);
                }
            }
            if(page.done!=mark(int(r.ports.size()))-1)std::fprintf(stderr,"Unreachable %d %d %x\n",d,answer,page.done);
            VERIFY(page.done==mark(int(r.ports.size()))-1);
            for(bool high:{true,false}){
                page.high=high;
                for(auto& link:r.spans){
                    if(!spanOpen(link,page,answer))continue;
                    for(int t=0;t<=100;++t){
                        V3 a=r.ports[link.a].pos(),b=r.ports[link.b].pos(),at=a+(b-a)*(t*.01f);
                        VERIFY(pierFloor(r,page,answer,at)&&std::isfinite(pierHeight(r,page,at)));
                    }
                }
            }
        }
        for(auto& b:r.ports)VERIFY(r.locate(b.pos())>=0&&r.ports[r.nearest(b.pos())].name==b.name);
    }
}
void bellChecks(){
    testRouteLocks();
    for(int answer=0;answer<=3;answer++){
        Game g=crownFixture(answer);
        auto& r=g.reachMap();
        VERIFY(g.sheet().high&&g.ashHere()==false);
        auto west=(r.ports[9].pos()+r.ports[0].pos())*.5f;
        auto east=(r.ports[10].pos()+r.ports[0].pos())*.5f;
        VERIFY(g.wharfOpen(g.hero,west)==(answer==2));
        VERIFY(g.wharfOpen(g.hero,east)==(answer==3));
        V3 bridge=(r.ports[1].pos()+r.ports[0].pos())*.5f;
        VERIFY(!g.wharfOpen(g.hero,bridge));
        tick(g,{.use=true});g.inv=0;g.hurt(nullptr,8,{},false);
        wait(g,111);VERIFY(!g.sheet().high&&g.wharfOpen(g.hero,bridge));
        g.hero.p=r.ports[0].pos();tick(g,{.use=true});g.hero.p=bridge;
        wait(g,111);
        VERIFY(g.sheet().high&&g.pier()>=0&&g.wharfOpen(g.hero,g.hero.p));
        g.hero.p=r.ports[3].pos();tick(g,{.use=true});
        V3 latch=(r.ports[1].pos()+r.ports[4].pos())*.5f;
        VERIFY(g.sheet().cleared(3)&&g.wharfOpen(g.hero,latch));
        tick(g,{.back=true});choose(g,3);
        Game loaded;
        VERIFY(loaded.restore(g.serialize()));choose(loaded,0);
        VERIFY(loaded.wharfOpen(loaded.hero,latch)&&loaded.saltChoice()==answer);
        const int purse=loaded.save.purse;
        loaded.hero.p=r.ports[1].pos();loaded.inv=0;loaded.hurt(nullptr,9000,{},false);
        VERIFY(loaded.mode==Mode::Fallen&&loaded.ashHere());
        auto bytes=loaded.serialize();Game respawned;
        VERIFY(respawned.restore(bytes));choose(respawned,0);
        respawned.hero.p=respawned.save.grave;tick(respawned);
        VERIFY(respawned.save.purse==purse&&!respawned.save.lost);
        for(int port:{5,8}){
            Game foreign=crownFixture(answer);foreign.hero.p=r.ports[port].pos()+sideBell;
            VERIFY(foreign.sideDial(port)&&!foreign.bellPrompt().empty());
            bool initial=foreign.sheet().high;tick(foreign,{.use=true});wait(foreign,100);
            VERIFY(foreign.playing()&&foreign.sheet().high!=initial);
        }
        Game broken=g;
        broken.save.bells.maps[0].rest=12;VERIFY(!respawned.restore(broken.serialize()));
        broken=g;broken.save.bells.place=100;VERIFY(!respawned.restore(broken.serialize()));
        broken=g;broken.keys[1]=broken.keys[0];VERIFY(!respawned.restore(broken.serialize()));
        broken=g;broken.save.weapon=3;VERIFY(!respawned.restore(broken.serialize()));
    }
    Game g=crownFixture(0);
    g.save.bells.discovered|=mark(Breakwater);
    g.sailTo(Breakwater);
    g.hero.p=g.reachMap().ports[7].pos();tick(g);
    VERIFY(g.arena&&g.mobs.size()==1);
    auto& boss=g.mobs[0];
    boss.phase=2;boss.pattern=Pattern::Charge;
    for(bool high:{false,true}){
        g.sheet().high=high;
        boss.p=g.center();boss.dir=unit(catchPoint(2,high));boss.act(Act::Attack,1);
        g.bellBlow(boss);VERIFY(boss.broken&&boss.state==Act::Stun);
    }
    g.strike(boss,1.e5f,500,{0,0,1});wait(g,18);
    VERIFY(g.armed(4)&&!g.arena);
    int purse=g.save.purse;
    g.hero.p=g.reachMap().ports[7].pos()+wardPost(0);tick(g,{.use=true});
    VERIFY(g.arena&&g.echo.rematch);g.strike(g.mobs[0],1.e5f,500,{0,0,1});wait(g,18);
    VERIFY(!g.arena&&g.save.purse==purse);
    std::puts("Bells: ASH5 import, both favours, no favour, tide in hitstun, rescue, latch, ashes, reef and boat counters, rematch and invalid saves passed.");
}
int fileChecks(const std::filesystem::path& root){
    namespace fs=std::filesystem;
    VERIFY(!fs::exists(root));
    fs::create_directories(root);
    auto seeded=crownFixture(2);
    seeded.save.bells={};seeded.save.trip.aftermath=false;seeded.save.won=true;
    auto data=seeded.serialize();
    std::string old="ASH5"+data.substr(5,data.find(" BELLS")-5)+" END";
    std::ofstream(root/"eight-seas.sav",std::ios::binary)<<old;
    auto target=root/"bell-01.sav";
    SaveDesk desk;
    Game player;desk.open(player,root);
    VERIFY(player.hasSave&&!fs::exists(target)&&player.slot==0);
    choose(player,0);desk.sync(player,1.f);
    VERIFY(!player.dirty&&fs::exists(target)&&player.mode==Mode::Victory);
    choose(player,3);choose(player,0);desk.sync(player,1.f);
    VERIFY(!player.dirty&&fs::exists(root/"bell-01.sav.prev"));
    auto read=[&](const fs::path& name){
        std::ifstream f(name,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});
    };
    VERIFY(old==read(root/"eight-seas.sav"));
    std::string fresh=read(target);
    const std::string previous=read(root/"bell-01.sav.prev");
    // All proper byte prefixes of a current save are interrupted records.
    // Reject them without touching any fields in an already loaded profile.
    Game unchanged;
    VERIFY(unchanged.restore(previous)&&fresh!=previous);
    for(size_t cut=0;cut<fresh.size();++cut){
        VERIFY(!unchanged.restore(fresh.substr(0,cut)));
        VERIFY(unchanged.hasSave&&unchanged.serialize()==previous);
    }
    VERIFY(!unchanged.restore(fresh+" extra")&&unchanged.serialize()==previous);
    VERIFY(unchanged.restore(fresh)&&unchanged.serialize()==fresh);
    std::printf("Rejected %zu interrupted prefixes and trailing fields without replacing the loaded slot.\n",fresh.size());
    tick(player,{.help=true});tick(player,{.heavy=true});choose(player,int(Drill::Lock));
    VERIFY(player.practicing());wait(player,45);
    player.dirty=true;player.hasSave=true;
    desk.sync(player,1,true);
    VERIFY(read(target)==fresh&&read(root/"bell-01.sav.prev")==previous);
    tick(player,{.back=true});choose(player,3);
    VERIFY(!player.practicing()&&player.serialize()==fresh);
    std::ofstream(root/"bell-01.sav.part")<<"partial";
    desk.open(player,root);VERIFY(player.below()&&player.hasSave&&read(target)==fresh);
    std::ofstream(target)<<"invalid";
    desk.open(player,root);VERIFY(player.hasSave&&player.save.won&&!player.slotNote.empty());
    choose(player,0);desk.sync(player,1.f);
    VERIFY(read(root/"bell-01.sav.bad")=="invalid"&&old==read(root/"eight-seas.sav"));
    player.enter(Mode::Title);tick(player,{.right=true});desk.sync(player,1.f);
    VERIFY(player.slot==1&&!player.hasSave);choose(player,0);desk.sync(player,1.f);
    VERIFY(fs::exists(root/"bell-02.sav")&&old==read(root/"eight-seas.sav"));
    // Switching on a parry must not write a backup mid-combat. Flushing at
    // the next pause and closing directly both preserve the chosen pair.
    auto rack=root/"relay";
    Game dual;dual.reset(true);dual.save.choice=5;dual.save.seals=3;
    fs::create_directories(rack);
    std::ofstream(rack/"bell-01.sav",std::ios::binary)<<dual.serialize();
    SaveDesk shelf;shelf.open(dual,rack);choose(dual,0);shelf.sync(dual,.1f);
    auto before=read(rack/"bell-01.sav");
    tick(dual,{.switchArm=true});shelf.sync(dual,.1f);
    VERIFY(dual.save.weapon==1&&dual.changedArms&&read(rack/"bell-01.sav")==before);
    tick(dual,{.back=true});shelf.sync(dual,0);
    VERIFY(!dual.changedArms&&read(rack/"bell-01.sav")==dual.serialize()&&
           read(rack/"bell-01.sav.prev")==before);
    tick(dual,{.back=true});tick(dual,{.switchArm=true});shelf.sync(dual,0,true);
    VERIFY(read(rack/"bell-01.sav")==dual.serialize()&&dual.save.weapon==0);
    // A stale title must not silently reset an occupied slot. Confirming
    // the start of a new game archives the rejected file under a new name.
    auto broken=root/"rebuild";
    fs::create_directories(broken);
    std::ofstream(broken/"bell-01.sav")<<"unreadable";
    std::ofstream(broken/"bell-01.sav.bad")<<"keep";
    SaveDesk repair;
    repair.open(player,broken);
    VERIFY(player.slotDamaged&&!player.hasSave);
    choose(player,0);VERIFY(player.mode==Mode::Confirm);
    choose(player,0);VERIFY(player.mode==Mode::Title);
    repair.sync(player,1.f);VERIFY(read(broken/"bell-01.sav")=="unreadable");
    choose(player,0);choose(player,1);repair.sync(player,1.f);
    VERIFY(read(broken/"bell-01.sav.bad1")=="unreadable"&&read(broken/"bell-01.sav.bad")=="keep");
    VERIFY(!player.slotDamaged&&!player.dirty&&read(broken/"bell-01.sav")==player.serialize());
    auto interrupted=root/"partial";
    fs::create_directories(interrupted);
    std::ofstream(interrupted/"bell-01.sav.part",std::ios::binary)<<fresh;
    std::ofstream(interrupted/"bell-01.sav.prev",std::ios::binary)<<"incomplete";
    SaveDesk salvage;
    salvage.open(player,interrupted);
    VERIFY(!player.slotDamaged&&player.hasSave&&player.serialize()==fresh);
    choose(player,0);player.save.purse+=11;salvage.sync(player,1.f);
    VERIFY(!player.dirty&&read(interrupted/"bell-01.sav")==player.serialize());
    VERIFY(read(interrupted/"bell-01.sav.prev")==fresh&&read(interrupted/"bell-01.sav.prev.bad")=="incomplete");
    auto blocked=root/"blocked";
    fs::create_directories(blocked/"bell-01.sav.prev.part");
    std::ofstream(blocked/"bell-01.sav.part",std::ios::binary)<<fresh;
    SaveDesk stranded;
    stranded.open(player,blocked);choose(player,0);
    player.save.purse+=51;stranded.sync(player,1.f,true);
    VERIFY(player.dirty&&read(blocked/"bell-01.sav.part")==fresh&&!fs::exists(blocked/"bell-01.sav"));
    Game rescued;stranded.open(rescued,blocked);VERIFY(rescued.hasSave&&rescued.serialize()==fresh);
    // Losing write permission just before replacing a valid main file must
    // keep the pending edit in memory, even if a slot switch was requested.
    auto retryDir=root/"retry";
    VERIFY(fs::create_directories(retryDir/"bell-01.sav.part"));
    std::ofstream(retryDir/"bell-01.sav",std::ios::binary)<<fresh;
    SaveDesk retryDesk;
    Game current;
    retryDesk.open(current,retryDir);
    VERIFY(current.hasSave&&current.serialize()==fresh);
    current.save.purse+=17;current.dirty=true;current.slotRequest=1;
    retryDesk.sync(current,.1f);
    VERIFY(current.dirty&&current.slot==0&&current.slotRequest<0&&!current.slotNote.empty());
    const std::string edited=current.serialize();
    VERIFY(edited!=fresh&&read(retryDir/"bell-01.sav")==fresh);
    fs::rename(retryDir/"bell-01.sav.part",retryDir/"cleared-blocker");
    current.slotRequest=2;
    retryDesk.sync(current,.2f);
    VERIFY(current.dirty&&current.slotRequest<0&&current.serialize()==edited&&read(retryDir/"bell-01.sav")==fresh);
    retryDesk.sync(current,2.f);
    VERIFY(!current.dirty&&current.slotNote.empty()&&current.slot==0);
    VERIFY(read(retryDir/"bell-01.sav")==edited&&read(retryDir/"bell-01.sav.prev")==fresh);
    VERIFY(!fs::exists(retryDir/"bell-02.sav")&&!fs::exists(retryDir/"bell-03.sav"));
    Game restarted;
    retryDesk.open(restarted,retryDir);
    VERIFY(restarted.hasSave&&restarted.serialize()==edited);
    std::puts("Blocked replacement, pending slot switch, automatic retry and restart kept both generations.");
    auto header=root/"demo";
    fs::create_directories(header);
    std::string bom=std::string("\xef\xbb\xbf")+old;
    std::ofstream(header/"voyage.sav",std::ios::binary)<<bom;
    SaveDesk previousVersion;
    previousVersion.open(player,header);
    VERIFY(player.hasSave&&player.save.won);
    choose(player,0);previousVersion.sync(player,1.f);
    VERIFY(read(header/"voyage.sav")==bom&&read(header/"bell-01.sav")==player.serialize());
    std::puts("Save desk: slot import, BOM, interrupted first/second writes, read-back, damage prompt and recovery passed.");
    return 0;
}
}
