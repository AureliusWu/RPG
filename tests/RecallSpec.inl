// A complete death by ordinary controls in the first room. In the replay
// take over before impact, turn it into a parry, try again and then respawn.
namespace {
void reflection(Game& g,int fps){
    float dt=1.f/fps;
    int frame=0;
    auto send=[&](Input i=Input{}){tick(g,i,dt);++frame;};
    while(g.playing()&&frame<fps*45)send({.move=g.hero.p.z>.19f?V3{0,0,-1}:V3{}});
    VERIFY(g.mode==Mode::Fallen&&g.review.available(g));
    VERIFY(g.review.duration>4.7f&&g.review.duration<5.68f&&g.review.last.kind==Threat::Cut);
    const auto before=g.serialize();int death=frame,down=g.save.deaths;
    auto waitFor=[&](int ms){for(int i=0;i<ms*fps/1000;i++)send();};
    waitFor(1450);
    send({.journal=true});VERIFY(g.review.active());
    int replay=frame;
    waitFor(1730);
    send({.accept=true});VERIFY(g.review.paused);
    send({.left=true});send({.right=true});send({.down=true});VERIFY(g.review.rate==.25f);
    auto held=g.review.head;waitFor(470);VERIFY(g.review.head==held);
    send({.accept=true});
    waitFor(4660);
    VERIFY(g.review.remaining()<.17f);
    int block=frame;
    waitFor(570);
    send({.heavy=true});VERIFY(g.review.trial()&&g.actionInput());
    int last=0,rep=frame;
    while(g.review.trial()){
        const Game& staged=g.visible();VERIFY(staged.playing()&&!staged.review.reel);
        Input input;
        for(const auto& enemy:staged.mobs){
            if(counterFor(staged,enemy)==Counter::Reflect&&staged.hero.state==Act::Idle)input.parry=true;
        }
        send(input);
        VERIFY(++last<fps*9);
    }
    VERIFY(g.review.state==Viewing::Result&&g.review.survived&&g.review.deflected>0);
    int result=frame;
    waitFor(600);send({.heavy=true});
    VERIFY(g.review.trial()&&g.review.retries==2);
    waitFor(210);send({.back=true});
    VERIFY(g.review.state==Viewing::Study&&g.review.paused);
    send({.back=true});VERIFY(!g.review.active()&&g.serialize()==before);
    VERIFY(g.save.deaths==down&&g.hero.health==0);
    send({.accept=true});
    VERIFY(g.playing()&&g.save.deaths==down&&g.hero.health==g.hero.cap&&!g.review.reel);
    std::printf("REWIND %d Hz death=%d study=%d block=%d trial=%d result=%d end=%d. Parry succeeded, campaign unchanged.\n",
        fps,death,replay,block,rep,result,frame);
}
void rewindChecks(){
    for(int hz:{30,60,120,144}){
        Game g;choose(g,0);tick(g,{.accept=true});
        reflection(g,hz);
    }
    auto finish=[](Game& g,Mode target){
        VERIFY(g.playing());
        if(g.afloat())g.boat.safe=0;
        else g.inv=0;
        wait(g,30);
        if(g.afloat()){g.boat.safe=0;g.shipHit(9999,{});}
        else{g.inv=0;g.hurt(nullptr,9999,{},false);}
        VERIFY(g.mode==target);
        g.review.after(g,1.f/60);
        VERIFY(g.review.available(g));
        auto original=g.serialize();
        tick(g,{.journal=true,.pad=true});
        VERIFY(g.review.active()&&g.gamepad);
        tick(g,{.heavy=true,.pad=true});VERIFY(g.review.trial());
        wait(g,5);g.review.focusLost();
        VERIFY(g.review.state==Viewing::Study&&g.review.paused);
        tick(g,{.back=true,.pad=true});
        VERIFY(!g.review.active()&&g.serialize()==original);
        tick(g,{.click=true,.x=800,.y=g.review.promptY(g)});
        VERIFY(g.review.active());
        tick(g,{.click=true,.x=212,.y=772});
        VERIFY(g.review.paused&&g.review.head==0);
        tick(g,{.click=true,.x=1398,.y=777});
        VERIFY(g.review.remaining()==0);
        auto copy=g;
        VERIFY(!copy.review.active()&&!copy.review.reel&&copy.serialize()==original);
        tick(g,{.journal=true});VERIFY(!g.review.active()&&g.serialize()==original);
    };
    Game ship=skipper();finish(ship,Mode::Wreck);
    Game night=homecoming();choose(night,3);choose(night,0);finish(night,Mode::NightResult);
    Game well=homecoming();choose(well,3);choose(well,0);
    well.watch.chapter=1;well.watch.hearts=1;
    VERIFY(well.watch.duty()==Duty::Defend);
    tick(well,{.parry=true});
    for(int n=0;n<480&&well.playing();++n)tick(well,{});
    VERIFY(well.mode==Mode::NightResult&&!well.watch.passed&&well.review.available(well));
    VERIFY(well.review.last.kind==Threat::Extinguish&&well.review.last.damage==0);
    tick(well,{.journal=true});
    float age=0;
    well.review.seek(.18f);
    VERIFY(well.review.pressed(age)==6&&std::abs(age-.18f)<.001f);
    well.review.seek(1.f);VERIFY(well.review.pressed(age)<0);
    Game town=tidePool(2);town.hero.p+=lookingGlass;
    tick(town,{.use=true});choose(town,0);finish(town,Mode::Repeat);
    Game service=inCity(5);
    service.sheet().done|=service.reachMap().required;
    service.sheet().seen|=service.reachMap().required;
    service.chooseTrain(0,true);choose(service,0);finish(service,Mode::Derail);
    Game ordinary;ordinary.reset(true);
    ordinary.hero.health=48;ordinary.save.purse=986;
    // Compare every reconstructed pre-hit pose with the actual live pose.
    struct Image {V3 p,eye,opponent;float hp,stamina,timer;Act act;};
    std::vector<Image> live;
    for(int j=0;ordinary.playing()&&j<3300;j++){
        auto& o=ordinary.mobs[0];
        live.push_back({ordinary.hero.p,ordinary.eye,o.p,ordinary.hero.health,ordinary.stamina,o.elapsed,o.state});
        tick(ordinary,{.move=ordinary.hero.p.z>.38f?V3{0,0,-1}:V3{}});
    }
    auto& r=ordinary.review;
    VERIFY(r.available(ordinary)&&ordinary.save.lost==986&&ordinary.save.purse==0);
    int count=r.sampleCount();
    VERIFY(count>240&&count<345&&count<=int(live.size()));
    tick(ordinary,{.journal=true});
    for(int j=count-1;j>=0;j--){
        r.seek(j/60.f);
        const Image& real=live[live.size()-count+j];
        const auto& tape=ordinary.visible();
        VERIFY(tape.hero.health==real.hp&&tape.stamina==real.stamina&&length(tape.hero.p-real.p)<.00001f);
        VERIFY(length(tape.eye-real.eye)<.00001f&&length(tape.mobs[0].p-real.opponent)<.00001f);
        VERIFY(tape.mobs[0].state==real.act&&tape.mobs[0].elapsed==real.timer);
    }
    VERIFY(r.mark(0)==r.duration&&r.mark(-1)<0);
    const auto unchanged=ordinary.serialize();
    for(int i=0;i<20;i++){
        tick(ordinary,{.heavy=true});VERIFY(r.trial());
        wait(ordinary,16);tick(ordinary,{.back=true});VERIFY(ordinary.serialize()==unchanged);
    }
    std::printf("REWIND %d consecutive frames reconstructed exactly, all defeat menus and twenty takeovers isolated.\n",count);
}
}
