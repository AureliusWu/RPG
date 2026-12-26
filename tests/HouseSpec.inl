namespace {
using namespace tide;
Game companionSetup(int id,bool tuned){
    Game g;g.reset(true);g.save.seals=3;g.save.choice=5;
    g.save.house={mark(id-1),tuned?mark(id-1):0,id};
    g.mobs.clear();g.inv=0;
    g.hero.p={};g.hero.dir={0,0,-1};
    Fighter f;f.kind=Kind::Guard;f.p=f.home={0,0,-1.9f};
    f.health=f.cap=990;f.alert=true;f.resist=135;
    g.mobs.push_back(f);g.locked=0;
    return g;
}
void companionChecks(){
    for(bool better:{false,true}){
        Game gull=companionSetup(1,better);
        tick(gull,{.parry=true});gull.hurt(&gull.mobs[0],30,{0,0,-2},true);
        VERIFY(gull.pet.activations==1&&gull.mobs[0].broken);
        wait(gull,58);
        VERIFY(gull.mobs[0].broken&&gull.mobs[0].health<990);
        VERIFY(gull.pet.contacts==(better?2u:1u)&&gull.spirit==46.f);
        Game moth=companionSetup(2,better);
        tick(moth,{.roll=true});moth.hurt(nullptr,30,{0,0,0},false);
        VERIFY(moth.pet.remaining>.6f);moth.petStep(.71f);
        VERIFY(moth.pet.contacts==1&&moth.mobs[0].stagger==(better?74:32));
        moth.helpPet(Pet::Moth);VERIFY(moth.pet.activations==1);
        Game doe=companionSetup(3,better);
        doe.hero.health=11;doe.mobs.clear();doe.locked=-1;tick(doe,{.heal=true});wait(doe,51);
        VERIFY(doe.pet.activations==1&&doe.hero.health>76);
        const float hp=doe.hero.health;
        doe.hero.p={5,0,0};doe.petStep(1);VERIFY(doe.hero.health==hp);
        doe.hero.p={};doe.stamina=0;doe.petStep(1);
        VERIFY(doe.hero.health>hp+8.9f&&doe.stamina==(better?19:0));
        Game carp=companionSetup(4,better);
        carp.hero.act(Act::Heavy,1);carp.swing();
        for(int i=0;i<4;i++)carp.shots.push_back({{0,0,-1.4f},{0,0,6},2,25,false});
        carp.shots.push_back({{0,0,1.5f},{0,0,6},2,25,false});carp.petStep(.02f);
        VERIFY(carp.pet.contacts==(better?3u:1u)&&carp.shots[0].friendly&&!carp.shots[4].friendly);
        Game crab=companionSetup(5,better);
        crab.mobs.push_back(crab.mobs[0]);crab.mobs[1].p.z=-7;
        crab.hero.act(Act::Attack,1);crab.combo=2;crab.swing();crab.petStep(.4f);
        VERIFY(crab.pet.contacts==(better?2u:1u)&&crab.mobs[0].stagger>85);
        Game heron=companionSetup(6,better);
        heron.mobs.push_back(heron.mobs[0]);heron.mobs[1].p.z=2.8f;
        heron.hero.act(Act::Attack,1);heron.exchange.special=true;heron.swing();heron.petStep(.56f);
        VERIFY(heron.pet.contacts==(better?2u:1u));
        Game ray=companionSetup(7,better);
        ray.hero.act(Act::Skill,1);ray.swing();ray.shots.push_back({{0,0,-1.5f},{0,0,6},2,25,false});
        ray.petStep(1.12f);
        VERIFY(ray.pet.contacts==1&&ray.shots[0].life<=0&&ray.spirit==(better?25:0));
        Game calf=companionSetup(8,better);
        calf.hurt(nullptr,90,{0,0,2},false);
        VERIFY(calf.hero.health>0&&calf.pet.contacts==1&&calf.inv==2.f);
        VERIFY((calf.hero.health>30)==better);
        calf.hurt(nullptr,999,{0,0,2},false);VERIFY(calf.playing());
        calf.inv=0;calf.hurt(nullptr,999,{0,0,2},false);VERIFY(calf.mode==Mode::Fallen);
    }
    std::puts("Companions: 16 combat behaviours, riposte protection, shot direction, cooldown, lethal damage passed.");
}
void houseChecks(){
    Game old=atPier();
    old.enter(Mode::Rest);
    tick(old,{.journal=true});VERIFY(old.mode==Mode::Deck&&old.stage()==HomeStage);
    tick(old,{.journal=true});VERIFY(old.mode==Mode::Manifest);
    tick(old,{.click=true,.x=263,.y=246});tick(old,{.use=true});
    VERIFY(old.mode==Mode::Cabinet&&old.houseboat.station==1);
    choose(old,0);VERIFY(old.mode==Mode::Cabinet&&!old.save.house.berths);
    old.save.purse=360;choose(old,0);VERIFY(old.mode==Mode::Order);
    choose(old,0);VERIFY(old.save.purse==360);
    choose(old,0);choose(old,1);VERIFY(old.save.purse==0&&old.save.house.friendId==1);
    old.save.purse=5000;choose(old,0);VERIFY(old.mode==Mode::Cabinet&&!old.canOrder());
    tick(old,{.journal=true});tick(old,{.up=true});tick(old,{.accept=true,.right=true});
    tick(old,{.use=true});VERIFY(old.houseboat.station==8&&!old.canOrder());
    Game read;
    const auto good=old.serialize();VERIFY(read.restore(good));
    for(auto suffix:{" HOME 0 1 0 END"," HOME 1 0 3 END"," HOME 1 1 0 END"," HOME 128 0 0 END"," HOME 0 0 -1 END",
                     " HOME 256 0 0 END"," HOME 1 0"," HOME 0 0 0 END extra"," END"}){
        VERIFY(!read.restore(good.substr(0,good.find(" HOME"))+suffix)&&read.serialize()==good);
    }
    Game g=homecoming();
    for(int i=1;i<=SeaCount;i++){
        auto& page=g.save.trip.islands[i-1];
        page.cleared|=7u<<Petition;page.seen|=page.cleared;
        page.request=2+(i%2);
    }
    g.save.purse=50000;
    g.reset(false);g.enter(Mode::Rest);g.cursor=3;
    auto centre=g.hero.p;int lamp=g.sheet().rest;
    tick(g,{.click=true,.x=1180,.y=467});VERIFY(g.mode==Mode::Deck);
    int cost=0;
    for(int i=1;i<=SeaCount;i++){
        tick(g,{.journal=true});
        tick(g,{.click=true,.x=342.f+593*((i-1)%2),.y=247.f+127*((i-1)/2)});
        VERIFY(g.houseboat.nearby()==i&&g.mode==Mode::Deck);
        tick(g,{.click=true,.x=650,.y=756});
        VERIFY(g.mode==Mode::Cabinet&&g.houseboat.station==i);
        choose(g,0);VERIFY(g.mode==Mode::Order);choose(g,0);
        VERIFY(g.save.purse==50000-cost&&!g.save.house.built(i));
        choose(g,0);choose(g,1);
        VERIFY(g.save.house.built(i)&&g.mode==Mode::Cabinet);
        choose(g,0);choose(g,1);VERIFY(g.save.house.tuned(i));
        cost+=cabin(i).price+cabin(i).refit;
        VERIFY(g.save.purse==50000-cost);
        choose(g,0);VERIFY(!g.canOrder()&&g.mode==Mode::Cabinet);
        if(i!=1)choose(g,1);
        VERIFY(g.save.house.friendId==i);
        auto record=g.serialize();Game fresh;
        VERIFY(fresh.restore(record)&&fresh.serialize()==record);choose(fresh,0);
        VERIFY(fresh.sheet().rest==lamp&&fresh.save.house.friendId==i&&fresh.save.lost==342);
        choose(g,3);
    }
    tick(g,{.heavy=true});VERIFY(g.soundtrack()==score::Harbor);
    tick(g,{.back=true});VERIFY(g.mode==Mode::Rest&&g.cursor==3&&length(g.hero.p-centre)==0);
    VERIFY(g.save.lost==342&&g.save.bells.ashes==Zenith&&g.sheet().rest==lamp);
    tick(g,{.journal=true});g.enter(Mode::Pause);VERIFY(g.mode==Mode::Rest);
    tick(g,{.journal=true});
    for(int i=0;i<120;i++)tick(g,{.move={0,0,-1}},.05f);
    VERIFY(g.houseboat.p.z>=-15.9f&&g.houseboat.p.z<-15.f);
    tick(g,{.back=true});choose(g,3);
    VERIFY(g.attend());g.openPassage();choose(g,17);VERIFY(g.watching()&&!g.attend());
    std::printf("House: eight rooms, eight refits for %d ash, all restarts, lost ash and exit verified.\n",cost);
}
}
