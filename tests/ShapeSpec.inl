namespace {
Game figure(int id){
    Game g=companionSetup(1,false);g.save.house={};
    g.save.aspect=id;g.save.trip.islands[id-1].cleared|=mark(Throne);
    g.spirit=100;
    g.mobs[0].cool=60;g.mobs[0].resist=250;
    tick(g,{.skill=true});wait(g,58);
    VERIFY(g.spirit==0&&g.borrow.active==id);
    return g;
}
void borrowedSpec(){
    Game origin=homecoming();origin.enter(Mode::Run);origin.reset(false);
    auto record=origin.serialize();Game reload;
    VERIFY(record.starts_with("ASH14 ")&&reload.restore(record));
    const auto v13="ASH13"+record.substr(5,record.find(" RAIL")-5)+" END";
    VERIFY(reload.restore(v13)&&record==reload.serialize());
    const auto v12="ASH12"+record.substr(5,record.find(" TALES")-5)+" END";
    VERIFY(reload.restore(v12)&&record==reload.serialize());
    const auto v11="ASH11"+record.substr(5,record.find(" FORM")-5)+" END";
    VERIFY(reload.restore(v11)&&record==reload.serialize());
    for(auto tail:{" FORM 9 END"," FORM -1 END"," FORM 7", " FORM 0 END ."," END"}){
        VERIFY(!reload.restore(record.substr(0,record.find(" FORM"))+tail)&&reload.serialize()==record);
    }
    Game watch=homecoming();
    watch.save.aspect=4;
    watch.become(4);watch.borrow.left=3.15f;
    const auto ashore=watch.serialize();
    watch.openWatch();VERIFY(watch.watching()&&!watch.borrow.on()&&!watch.save.aspect);
    VERIFY(watch.serialize()==ashore);
    watch.prepareWatch(0);
    watch.spirit=100;
    tick(watch,{.skill=true});wait(watch,53);
    VERIFY(!watch.borrow.on()&&watch.save.aspect==0);
    watch.leaveWatch();VERIFY(watch.save.aspect==4&&watch.borrow.active==4&&watch.borrow.left==3.15f);
    Game novice;choose(novice,0);
    tick(novice,{.armory=true});tick(novice,{.click=true,.x=223,.y=701});
    VERIFY(novice.mode==Mode::Faces&&novice.rows()==9);
    auto clean=novice.serialize();
    for(int id=1;id<=8;id++){
        tick(novice,{.click=true,.x=461,.y=185.f+66*id});
        VERIFY(novice.mode==Mode::Faces&&novice.cursor==id&&!novice.save.aspect);
        tick(novice,{.heavy=true});VERIFY(novice.practicing()&&novice.school.aspect==id&&novice.spirit==100);
        tick(novice,{.skill=true});wait(novice,43);
        VERIFY(novice.borrow.active==id&&novice.serialize()==clean);
        tick(novice,{.back=true});choose(novice,3);
        VERIFY(!novice.practicing()&&novice.mode==Mode::Faces&&novice.cursor==id&&novice.serialize()==clean);
        Game pick=origin;
        tick(pick,{.armory=true});tick(pick,{.left=true});choose(pick,id);
        VERIFY(pick.playing()&&pick.save.aspect==id&&reload.restore(pick.serialize()));
        VERIFY(reload.save.aspect==id&&!reload.borrow.on());
        Game active=figure(id);auto w=active.save.weapon;
        tick(active,{.switchArm=true});tick(active,{.armory=true});VERIFY(active.playing()&&active.save.weapon==w);
        tick(active,{.back=true});float left=active.borrow.left;wait(active,26);
        VERIFY(active.borrow.left==left);choose(active,0);
        tick(active,{.skill=true});wait(active,59);
        VERIFY(!active.borrow.on()&&!active.save.scraps.rune&&active.spirit==0);
        Game s=figure(id);
        s.mobs.clear();s.locked=-1;wait(s,530);
        VERIFY(!s.borrow.on()&&s.save.aspect==id);
        for(bool heavy:{false,true}){
            Game body=figure(id);
            if(id==6){body.borrow.paired=true;body.borrow.post=body.hero.p;}
            body.hero.health=66;body.mobs[0].stagger=0;body.mobs[0].health=959;
            if(id==1&&!heavy)body.mobs[0].p.z=-7.4f;
            if(id==2||id==8){
                body.shots.push_back({{0,0,-1.9f},{0,0,3},1.5f,15,false});
                body.shots.push_back({{0,0,1.9f},{0,0,3},1.5f,15,false});
                body.shots.push_back({{0,0,-1.9f},{0,0,-3},1.5f,15,true});
            }
            body.hero.act(heavy?Act::Heavy:Act::Attack,1);body.hero.hit=true;
            body.swing();
            const auto first=body.mobs[0].health;
            VERIFY(first<959&&body.spirit==7&&!body.borrow.traces.empty());
            if(id==1&&!heavy)VERIFY(length(body.mobs[0].p)<2.19f);
            if((id==2&&heavy)||(id==8&&!heavy))VERIFY(body.shots[0].life==0&&body.shots[1].life>0&&body.shots[2].life>0);
            if(id==3&&heavy)VERIFY(body.hero.health==74);
            if((id==5||id==8)&&!heavy)VERIFY(body.borrow.heat==1);
            if(id==4||id==6||(id==7&&heavy)){
                body.wearTick(1.f);VERIFY(body.mobs[0].health<first);
                const auto repeats=body.mobs[0].health;
                body.wearTick(1.f);VERIFY(body.mobs[0].health==repeats);
            }
            auto& e=body.borrow;
            e.left=.03f;body.hero.hit=false;body.wearTick(.04f);VERIFY(e.on());
            body.hero.hit=true;body.wearTick(.04f);VERIFY(!e.on());
        }
    }
    Game smith=figure(5);smith.borrow.heat=2;
    smith.hero.act(Act::Heavy,.91f);smith.hurt(nullptr,70,{0,0,1},false);
    VERIFY(smith.borrow.heat==1&&std::abs(smith.hero.health-85.f)<.01f);
    Game beast=figure(8);
    beast.hero.act(Act::Attack,.49f);beast.hurt(nullptr,70,{0,0,-1},true);
    VERIFY(beast.borrow.heat==1&&beast.hero.health>82.f);
    Game rear=figure(8);
    rear.hero.act(Act::Attack,.49f);rear.hurt(nullptr,70,{0,0,1},true);
    VERIFY(rear.borrow.heat==0&&std::abs(rear.hero.health-50.f)<.01f);
    Game g=figure(4);g.save.purse=67;g.inv=0;g.hurt(nullptr,2048,g.hero.p,false);
    VERIFY(g.mode==Mode::Fallen);wait(g,61);choose(g,0);
    VERIFY(!g.borrow.on()&&g.save.lost==67&&g.save.aspect==4);
    std::puts("Borrow: eight trials, full and partial forms, boundaries, echo hit counts, surrender, death, persistence and ASH11 import passed.");
}
}
