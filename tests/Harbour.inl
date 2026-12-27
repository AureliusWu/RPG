// Small isolated scenarios complement the long input-only campaigns.
namespace {
using namespace tide;

Game atPier(int sea=1){
    Game g;
    g.save.seals=3;g.save.choice=5;
    g.embark(sea,0);
    VERIFY(g.land()==sea&&g.playing()&&g.log().camp==0);
    return g;
}
void reach(Game& g,int i){
    g.hero.p=chart(g.land()).sites[i];g.eye=g.hero.p;
    tick(g);
}
void clearWing(TravelLog& log,int row){
    for(int i=0;i<SiteCount;i++)if(district(i,row)){
        log.seen|=mark(i);log.cleared|=mark(i);
    }
}
void safeProfiles(){
    const std::string old3="ASH3 1 0 0 0 32 32 1 0 2 0 0 0 6 1 62 0 0.75 0 0 0";
    const std::string old4="ASH4 1 3 5 1 65 0 1 3 7 2 2 0 0 0 108 1 0.75 1 1 1 3 1";
    Game g;
    tick(g,{.heavy=true});VERIFY(g.logSheet==-1&&g.mode==Mode::Title&&!g.hasSave);
    VERIFY(g.restore(old3)&&g.save.lost==32&&!g.save.won);
    {
        const auto data=g.serialize();const bool dirty=g.dirty;g.cursor=1;
        tick(g,{.click=true,.x=266,.y=785});VERIFY(g.logSheet==0&&g.logRow==0);
        tick(g,{.left=true,.pad=true});VERIFY(g.gamepad&&g.logSheet==2&&g.slotRequest<0);
        tick(g,{.up=true,.pad=true});VERIFY(g.logRow==RailLines-1);
        tick(g,{.click=true,.x=950,.y=110});VERIFY(g.logSheet==1&&g.logRow==0);
        tick(g,{.mouseMoved=true,.x=700,.y=670});VERIFY(g.logRow==7);
        tick(g,{.accept=true});VERIFY(g.logSheet==-1&&g.cursor==1&&g.slotRequest<0);
        VERIFY(g.mode==Mode::Title&&data==g.serialize()&&g.dirty==dirty);
        g.cursor=0;
    }
    VERIFY(g.restore(old4)&&!g.save.won&&g.save.checkpoint==1&&g.save.weapon==1&&g.save.quest==3);
    auto data=g.serialize();VERIFY(data.rfind("ASH14 ",0)==0&&g.restore(data));
    auto reject=[&](const Game& invalid){
        VERIFY(!g.restore(invalid.serialize()));
        VERIFY(g.serialize()==data);
    };
    Game invalid=g;invalid.save.trip.sea=9;reject(invalid);
    invalid=g;invalid.save.trip.charm=2;reject(invalid);
    invalid=g;invalid.save.trip.sea=8;reject(invalid);
    invalid=g;invalid.save.trip.islands[0].camp=Summit;reject(invalid);
    invalid=g;invalid.save.trip.islands[0].request=3;reject(invalid);
    invalid=g;invalid.save.trip.islands[0].cleared=mark(Throne);reject(invalid);
    invalid=g;invalid.save.won=true;reject(invalid);
    invalid=g;invalid.save.trip.graveSea=1;invalid.save.grave={-10,0,-10};reject(invalid);
    invalid=g;invalid.save.trip.islands[0].seen=0;reject(invalid);
    invalid=g;invalid.save.trip.islands[6].request=1;reject(invalid);
    invalid=g;invalid.save.trip.islands[0].seen|=mark(Summit);reject(invalid);
    invalid=g;invalid.save.seconds=1.e14;reject(invalid);
    invalid=Game{};invalid.save.trip.islands[0].request=1;reject(invalid);
    invalid=g;invalid.save.weapon=99;reject(invalid);
    invalid=g;invalid.save.stats[2]=-5;reject(invalid);
    for(size_t i=0;i<data.size();i++)VERIFY(!g.restore(data.substr(0,i)));
    VERIFY(g.serialize()==data);
}
void gateChecks(){
    for(int id=1;id<=SeaCount;++id){
        TravelLog book;
        for(int wing=0;wing<=1;wing++){
            int guard=wing?LastWarden:FirstWarden;
            for(int i=1;i<SiteCount;i++)if(district(i,wing)&&i!=guard)book.cleared|=mark(i);
            VERIFY(book.count(wing)==5&&!book.opens(wing));
            VERIFY(!book.allows(wing?Throne:Oasis));
            book.cleared|=mark(guard);book.cleared&=~mark(guard-1);
            VERIFY(book.opens(wing)&&book.allows(wing?Throne:Oasis));
        }
        const auto& map=chart(id);
        for(int i=0;i<SiteCount;i++){
            V3 p=projectSite(map,map.sites[i]);
            VERIFY(p.x>110&&p.x<930&&p.z>145&&p.z<700);
            for(int j=0;j<i;j++)VERIFY(length(p-projectSite(map,map.sites[j]))>66);
        }
    }
}
void navigationChecks(){
    Game g=atPier();
    tick(g,{.journal=true});VERIFY(g.mode==Mode::Journal);
    const auto& map=chart(1);
    auto hit=[&](float x,float y){tick(g,{.click=true,.x=x,.y=y});};
    for(int i=0;i<SiteCount;i++){
        V3 p=projectSite(map,map.sites[i]);
        VERIFY(g.hover(p.x,p.z)==i);
    }
    V3 boss=projectSite(map,map.sites[Throne]);
    hit(boss.x,boss.z);VERIFY(g.mode==Mode::Journal&&g.cursor==Throne&&g.run.pin<0);
    hit(1200,800);VERIFY(g.mode==Mode::Log&&g.cursor==1);
    tick(g,{.accept=true});VERIFY(g.mode==Mode::Journal);
    V3 err=projectSite(map,map.sites[Petition]);hit(err.x,err.z);
    VERIFY(g.playing()&&g.run.pin==Petition&&g.recommend()==Petition);
    tick(g,{.journal=true});hit(err.x,err.z);VERIFY(g.run.pin<0);
    clearWing(g.log(),0);reach(g,Oasis);
    VERIFY(g.log().camp==Oasis&&g.log().seen&mark(Oasis));
    tick(g,{.use=true});VERIFY(g.mode==Mode::Rest);
    choose(g,5);VERIFY(g.mode==Mode::Atlas&&g.cursor==1&&g.dockChoice==1);
    hit(1350,592);VERIFY(g.mode==Mode::Atlas&&g.dockChoice==1);
    hit(860,596);VERIFY(g.mode==Mode::Atlas&&g.dockChoice==0);
    hit(1022,705);VERIFY(g.playing()&&g.log().camp==0);
    tick(g,{.journal=true});V3 mid=projectSite(map,map.sites[Oasis]);hit(mid.x,mid.z);
    VERIFY(g.playing()&&g.log().camp==Oasis);
    tick(g,{.use=true});choose(g,5);hit(400,733);
    VERIFY(g.mode==Mode::Atlas&&g.land()==1&&!g.save.trip.unlocked(8));
    tick(g,{.back=true});tick(g,{.armory=true});tick(g,{.left=true});
    VERIFY(g.mode==Mode::Faces);tick(g,{.back=true});VERIFY(g.mode==Mode::Arsenal);
    tick(g,{.right=true});
    VERIFY(g.mode==Mode::Relics);choose(g,3);VERIFY(!g.save.trip.charm&&g.mode==Mode::Relics);
    tick(g,{.right=true});VERIFY(g.mode==Mode::Arsenal);tick(g,{.back=true});
    tick(g,{.back=true});choose(g,4);choose(g,5);
    for(int i=0;i<g.rows();++i)VERIFY(g.hover(800,pauseRow(i)+27.f)==i);
    hit(810,pauseRow(7)+30.f);VERIFY(g.save.trip.steady);
    choose(g,0);
    VERIFY(g.save.trip.gentle&&!g.save.trip.tracker);
    g.inv=0;g.hurt(nullptr,50,g.hero.p,false);VERIFY(std::abs(g.hero.health-91)<.01f);
    Game again;VERIFY(again.restore(g.serialize())&&again.save.trip.gentle&&!again.save.trip.tracker&&again.save.trip.steady);
}
void merchantChecks(){
    for(int decision=0;decision<2;decision++){
        Game g=atPier();
        clearWing(g.log(),0);
        if(!decision){
            g.hero.p=chart(1).sites[0]+passenger;tick(g,{.use=true});choose(g,0);
            VERIFY(g.log().request==1&&errand(g.run.pin));
        }
        for(int i=Petition;i<Secret;++i){
            reach(g,i);VERIFY(g.run.site==i);g.complete();VERIFY(g.log().done(i));
        }
        g.hero.p=chart(1).sites[0]+passenger;
        tick(g,{.use=true});VERIFY(g.mode==Mode::Request);
        auto before=g.serialize();
        tick(g,{.click=true,.x=1100,.y=816});VERIFY(g.viewingWish()&&g.run.pavilion==0);
        tick(g,{.click=true,.x=1487,.y=442});VERIFY(g.viewingWish()&&g.run.pavilion==1);
        tick(g,{.back=true,.pad=true});VERIFY(!g.viewingWish()&&g.gamepad&&g.mode==Mode::Request);
        tick(g,{.heavy=true,.pad=true});VERIFY(g.viewingWish());
        tick(g,{.accept=true,.pad=true});VERIFY(!g.viewingWish()&&g.mode==Mode::Request);
        VERIFY(before==g.serialize()&&g.cursor==0);
        choose(g,decision);VERIFY(g.log().request==2+decision&&g.save.trip.charm==1);
        int purse=g.save.purse;
        tick(g,{.use=true});choose(g,0);VERIFY(g.save.purse==purse&&g.log().request==2+decision);
        Game copy;VERIFY(copy.restore(g.serialize()));
        choose(copy,0);VERIFY(copy.land()==1&&copy.log().request==2+decision&&copy.save.trip.owns(1));
    }
}
void droppedAsh(){
    Game g=atPier();g.save.purse=57;g.inv=0;
    g.hurt(nullptr,999,g.hero.p,false);
    VERIFY(g.mode==Mode::Fallen&&g.save.lost==57&&g.save.trip.graveSea==1);
    Game copy;VERIFY(copy.restore(g.serialize()));choose(copy,0);
    copy.embark(2,0);copy.hero.p=copy.save.grave;tick(copy);
    VERIFY(copy.save.lost==57&&copy.save.purse==0);
    copy.embark(1,0);tick(copy);VERIFY(copy.save.lost==0&&copy.save.purse==57);
    wait(copy,3);VERIFY(copy.save.purse==57);
}
void safetyCheck(){
    // A red zone must never reach beyond the rendered ends or inside a ring.
    Hazard h;h.dir={1,0,0};h.radius=1;h.span=7;h.kind=HazardKind::Spokes;
    VERIFY(hazardCovers(h,{.5f,0,6.5f})&&hazardCovers(h,{6.5f,0,.5f}));
    VERIFY(!hazardCovers(h,{8,0,0})&&!hazardCovers(h,{2,0,2}));
    h.kind=HazardKind::Beam;
    VERIFY(!hazardCovers(h,{-1,0,0})&&!hazardCovers(h,{5,0,2})&&hazardCovers(h,{5,0,0}));
    h.kind=HazardKind::Halo;h.radius=8;h.span=5;
    VERIFY(!hazardCovers(h,{0,0,4})&&hazardCovers(h,{0,0,6})&&!hazardCovers(h,{0,0,9}));
}
void crossingReturn(){
    Game g=atPier();
    for(auto& b:g.save.trip.islands){
        clearWing(b,0);clearWing(b,1);
        b.cleared|=mark(Throne);b.seen|=mark(Throne)|mark(Summit)|mark(Oasis);
        b.camp=Summit;
    }
    g.embark(0,0);
    g.save.won=true;g.enter(Mode::Victory);
    choose(g,1);VERIFY(g.mode==Mode::Cycle);tick(g,{.back=true});VERIFY(g.mode==Mode::Victory);
    choose(g,0);VERIFY(!g.save.won&&g.save.trip.aftermath&&g.playing()&&!g.arena);
    tick(g,{.back=true});choose(g,6);choose(g,7);choose(g,0);VERIFY(!g.save.trip.music&&g.save.trip.steady);
    g.hero.p=chartStone;tick(g,{.use=true});VERIFY(g.mode==Mode::Atlas);
    tick(g,{.down=true});VERIFY(g.cursor==1&&g.dockChoice==2);
    tick(g,{.right=true});VERIFY(g.dockChoice==3);
    tick(g,{.accept=true});
    VERIFY(g.run.rematch&&g.run.site==Throne&&g.land()==1&&g.arena&&!g.duelMusic());
    int purse=g.save.purse;
    g.strike(g.mobs[0],999999,0,{0,0,1});wait(g,10);
    VERIFY(g.log().won()&&!g.arena&&g.run.site<0&&g.save.purse==purse&&g.save.trip.lamps()==8);
    Game copy;VERIFY(copy.restore(g.serialize())&&!copy.save.trip.music);choose(copy,0);
    VERIFY(copy.save.trip.aftermath&&copy.playing()&&copy.land()==1);
    copy.embark(0,0);copy.hero.p=crownStone;
    tick(copy,{.use=true});VERIFY(copy.mode==Mode::Victory&&copy.save.won);
    choose(copy,1);choose(copy,1);VERIFY(!copy.save.trip.aftermath&&!copy.save.trip.music&&copy.save.trip.steady&&copy.save.cycle==2);
}
int checkOldSave(const char* file){
    std::ifstream f(file,std::ios::binary);
    VERIFY(f.good());
    std::string bytes((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
    if(bytes.rfind("\xEF\xBB\xBF",0)==0)bytes.erase(0,3);
    Game original;
    VERIFY(bytes.size()>5&&bytes.starts_with("ASH")&&((bytes[3]>='3'&&bytes[3]<='9'&&bytes[4]==' ')||bytes.starts_with("ASH10 ")||bytes.starts_with("ASH11 ")||bytes.starts_with("ASH12 ")||bytes.starts_with("ASH13 ")||bytes.starts_with("ASH14 ")));
    VERIFY(original.restore(bytes)&&original.hasSave);
    std::string after=original.serialize();
    VERIFY(after.rfind("ASH14 ",0)==0);
    Game copy;VERIFY(copy.restore(after)&&copy.serialize()==after);
    choose(copy,0);choose(original,0);
    VERIFY(original.mode!=Mode::Title&&original.mode==copy.mode&&original.serialize()==copy.serialize());
    VERIFY(original.save.stats==copy.save.stats&&copy.save.cycle==original.save.cycle);
    std::printf("Imported %.5s into ASH14, reload and continue OK. No files written.\n",bytes.c_str());
    return 0;
}
void keyTravelChecks(){
    // Walk the UI graph, including locked icons. Test connectivity in both
    // directions so no cursor can become trapped at an edge of the chart.
    for(int sea=1;sea<=SeaCount;sea++){
        Game g=atPier();g.save.trip.sea=sea;g.enter(Mode::Journal);
        unsigned links[SiteCount]{};
        for(int i=0;i<SiteCount;i++){
            for(auto keys:{Input{.up=true},Input{.down=true},Input{.left=true},Input{.right=true}}){
                g.cursor=i;tick(g,keys);
                VERIFY(g.mode==Mode::Journal&&g.cursor>=0&&g.cursor<SiteCount);
                links[i]|=mark(g.cursor);
            }
        }
        for(int k=0;k<SiteCount;++k)for(auto& line:links)if(line&mark(k))line|=links[k];
        for(auto line:links)VERIFY(line==mark(SiteCount)-1);
    }
}
void wishesAndRetries(){
    Game g;choose(g,0);g.arena=true;
    g.save.trip.islands[0].request=2;
    g.save.trip.islands[2].request=3;
    g.hero.p=wishPoint(0);g.stamina=26;
    g.collectWishes();
    VERIFY(g.wishLight(0)==1&&g.wishLight(1)==0&&g.wishLight(2)==0);
    g.hero.health=25;g.collectWishes();g.collectWishes();
    VERIFY(g.hero.health==70&&g.stamina==50&&g.wishLight(0)==0);
    g.mobs.back().phase=3;g.hero.p=wishPoint(2);g.spirit=100;g.collectWishes();
    VERIFY(g.wishLight(2)==2);
    g.spirit=0;g.collectWishes();g.collectWishes();
    VERIFY(g.spirit==55&&g.wishLight(2)==0);
    Game fall=atPier();fall.save.deaths=1;fall.inv=0;
    fall.hurt(nullptr,999,fall.hero.p,false);
    VERIFY(fall.mode==Mode::Fallen&&!fall.lesson.empty()&&!fall.save.trip.gentle&&fall.rows()==2);
    wait(fall,90);choose(fall,1);
    VERIFY(fall.playing()&&fall.save.trip.gentle&&fall.save.deaths==2);
}
void harbourChecks(){
    keyTravelChecks();wishesAndRetries();
    crossingReturn();
    safeProfiles();gateChecks();navigationChecks();merchantChecks();droppedAsh();safetyCheck();
    std::puts("Legacy profiles, gates, map clicks, transport, choices, recovery and hazards passed.");
}
}
