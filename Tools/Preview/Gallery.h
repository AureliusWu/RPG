#pragma once
// Reproducible rendering fixtures. --capture exits before loading any profile.
namespace preview {
template<class SaveImage> void gallery(Game& g,SaveImage take){
    g.reset(true);
    g.enter(Mode::Title);take(L"directory-tab.png");
    g.update(.02f,{.heavy=true});take(L"directory-start.png");
    g.update(.02f,{.right=true});take(L"directory-coast.png");
    g.update(.02f,{.right=true});take(L"directory-train.png");
    g.update(.02f,{.back=true});
    g.reset(true);
    for(int i=0;i<2700&&g.playing();i++){
        Input walk;if(g.hero.p.z>.19f)walk.move={0,0,-1};
        g.update(1.f/60,walk);
    }
    if(g.review.available(g)){
        for(int i=0;i<83;i++)g.update(1.f/60,{});
        take(L"fallen.png");
        g.update(1.f/60,{.journal=true});take(L"review.png");
        g.review.seek(g.review.duration-.123f);g.review.paused=true;take(L"review-cut.png");
        g.update(1.f/60,{.heavy=true});take(L"review-live.png");
        for(int i=0;i<390&&g.review.trial();i++){
            Input press;if(std::abs(g.review.elapsed-1.5f)<.008f)press.parry=true;
            g.update(1.f/60,press);
            if(i==101)take(L"review-turn.png");
        }
        take(L"review-score.png");
    }
    for(int line=0;line<RailLines;line++){
        auto takeRail=[&](const wchar_t* tag){take((std::wstring(tag)+std::to_wstring(1+line)+L".png").c_str());};
        g.reset(true);
        g.save.seals=3;g.save.choice=5;
        auto& book=g.save.bells;
        book.place=nightLine(line).pier;book.last=book.place;book.discovered=mark(ReachCount)-1;
        for(int n=0;n<ReachCount;n++)book.maps[n].done=reach(n).required;
        g.save.trip.aftermath=true;
        g.reset(false);
        if(!line){
            g.enter(Mode::Pause);take(L"directory-pause.png");
            g.update(.02f,{.heavy=true});
            for(int k=0;k<3;k++){
                for(int j=0;j<(k==2?RailLines:SeaCount);j++){
                    take((L"directory-"+std::to_wstring(k)+L"-"+std::to_wstring(g.logRow)+L".png").c_str());
                    g.update(.02f,{.down=true});
                }
                g.update(.02f,{.right=true});
            }
            g.update(.02f,{.back=true});g.update(.02f,{.back=true});
        }
        g.openPassage();takeRail(L"trains-");
        g.enter(Mode::Timetable);g.cursor=line;takeRail(L"table-");
        g.chooseTrain(line,false);takeRail(L"rail-door-");
        g.enter(Mode::RailGuide);takeRail(L"rail-book-");g.enter(Mode::TrainDoor);
        g.board(0,0);takeRail(L"rail-city-");g.crossTrains();g.switchRail(.19f,{});
        takeRail(L"rail-jump-");g.switchRail(.185f,{});
        g.train.alarm=.56f;g.train.duration=1.73f;g.train.beam=-1;g.msgTime=0;
        takeRail(L"rail-bar-");g.enter(Mode::RailPause);takeRail(L"rail-wait-");
        g.ticket().progress=19;g.ticket().punched=7;
        g.board(3,4);g.msgTime=0;g.train.time=1.f+line*.599f;
        takeRail(L"rail-duel-");g.train.alarm=.82f;g.train.duration=1.67f;g.train.beam=1;
        takeRail(L"rail-end-");g.train.beam=0;g.train.sequence=1;takeRail(L"rail-seal-");
        g.train.sequence=2;
        auto& conductor=g.mobs.front();conductor.phase=2;conductor.aim=g.hero.p;
        conductor.variant=2;conductor.pattern=Pattern::Dispatch;
        conductor.act(Act::Attack,.87f);conductor.elapsed=.27f;g.dispatchOrder(conductor);
        g.hazards(.45f);takeRail(L"rail-order-");
        g.enter(Mode::Derail);takeRail(L"rail-retry-");
        g.ticket().progress=20;g.ticket().punched=15;
        g.enter(Mode::Stamp);takeRail(L"rail-stamp-");g.leaveTrain();
    }
    g.beginVoyage(true);
    int opening=0;
    for(float at:{1.1f,3.8f,5.95f,7.9f,9.42f,10.77f,11.63f,13.9f,16.f,18.77f,21.35f,22.93f,24.2f,25.37f,27.87f,30.32f}){
        g.film.at=at;
        if(at>25)g.film.reply=25.1f;
        take((L"film-"+std::to_wstring(++opening)+L".png").c_str());
    }
    for(int i=1;i<=SeaCount;i++){
        g.reset(true);g.save.seals=3;g.save.choice=5;g.save.trip.sea=i;
        g.log().cleared=0x3f7eu;g.log().seen|=mark(Summit)|0x3ffeu;g.log().camp=Summit;
        g.reset(false);g.msgTime=g.areaTime=0;
        auto scene=[&](const wchar_t* name){take((std::wstring(name)+std::to_wstring(i)+L".png").c_str());};
        scene(L"reflection-");
        g.enter(Mode::Rest);scene(L"old-invite-");g.openDream();scene(L"old-order-");
        g.dreamMenu({.accept=true});g.msgTime=0;scene(L"old-begin-");
        g.hero.p=g.eye=g.town().sites[1]+V3{.16f,0,4.27f};
        g.approach(1);g.hero.dir={0,0,-1};
        scene(L"old-step-");
        g.past().visited=mark(9)-1;g.past().camp=8;
        g.dream.room=-1;g.dream.last=8;g.enter(Mode::TownPlan);g.cursor=8;scene(L"old-map-");
        g.enter(Mode::Run);
        g.hero.p=g.eye=g.town().sites[9]+V3{0,0,5.54f};
        g.approach(9);g.mobs.front().health=g.mobs.front().cap*.47f;
        g.levy(.01f);g.msgTime=0;scene(L"old-siege-");
        g.enter(Mode::Abandon);scene(L"old-rest-");
        g.enter(Mode::Repeat);scene(L"old-retry-");
        g.past().visited|=mark(9);g.enter(Mode::Verdict);scene(L"old-judge-");
        g.leaveDream();
    }
    g.reset(true);g.enter(Mode::Faces);take(L"keeper.png");
    for(int i=1;i<=8;i++){
        g.cursor=i;
        auto scene=[&](const wchar_t* name){take((std::wstring(name)+std::to_wstring(i)+L".png").c_str());};
        scene(L"face-");
        g.tryShape(i);g.update(.02f,{.skill=true});
        for(int j=0;j<57;j++)g.update(.016f,{});
        g.hero.act(Act::Heavy,.92f);g.hero.elapsed=.5f;g.hero.hit=true;
        if(i==6){g.borrow.paired=true;g.borrow.post=g.hero.p+V3{4,0,-4};}
        g.shapeSwing();g.wearTick(.137f);
        scene(L"try-");
        if(i==4){g.enter(Mode::Interlude);scene(L"frozen-");}
        g.closeSchool();
        g.save.trip.islands[i-1].cleared|=mark(Throne);g.save.aspect=i;
        scene(L"aspect-");g.enter(Mode::Run);
        g.hero.p=g.eye={0,0,5.7f};g.areaTime=0;
        g.become(i);g.wearTick(.69f);g.hero.dir={-.46f,0,-.888f};
        if(i==6){g.borrow.paired=true;g.borrow.post=g.hero.p+V3{3.5f,0,-1.85f};}
        scene(L"guise-");
        g.borrow={};g.enter(Mode::Faces);
    }
    g.reset(true);g.save.choice=5;g.save.seals=3;g.save.purse=39579;
    g.enter(Mode::Rest);take(L"call.png");g.boardHome();take(L"empty-deck.png");
    g.houseboat.p=visiting(1);g.houseboat.eye=g.houseboat.p;
    g.update(.02f,{.use=true});take(L"preview-pet.png");
    g.update(.02f,{.accept=true});take(L"price.png");
    g.update(.02f,{.down=true,.accept=true});take(L"bought.png");
    g.update(.02f,{.journal=true});take(L"berths.png");
    for(int i=1;i<=8;i++){
        auto& c=g.save.trip.islands[i-1];c.request=2+(i%2);c.cleared|=mark(Throne);
        g.save.past[i-1]={2047,9,i%2+1};
    }
    g.save.house={255,255,7};g.enter(Mode::Deck);g.houseboat={};
    for(int i=1;i<=8;i++){
        g.houseboat.p=visiting(i);g.houseboat.eye=g.houseboat.p*.68f;
        if(i%2)take((std::wstring(L"house-")+std::to_wstring(i)+L".png").c_str());
        g.update(.02f,{.use=true});take((std::wstring(L"pet-")+std::to_wstring(i)+L".png").c_str());
        g.update(.02f,{.back=true});
    }
    g.update(.02f,{.journal=true});take(L"manifest.png");
    g.update(.02f,{.back=true});g.update(.02f,{.back=true});g.update(.02f,{.back=true});
    g.hero.p=g.eye={0,0,6};g.zone=0;g.areaTime=0;take(L"ray.png");
    g.save.house.friendId=3;g.helpPet(Pet::Doe);take(L"garden.png");
    g.reset(true);g.save.choice=5;g.save.seals=3;
    g.save.bells.gifts=mark(0)|mark(1);
    for(int i=0;i<5;i++){
        g.enter(Mode::Arsenal);g.cursor=i;
        take((std::wstring(L"steel-")+std::to_wstring(i)+L".png").c_str());
    }
    g.save.bells.gifts=0;g.enter(Mode::Arsenal);g.cursor=4;take(L"sealed.png");
    g.enter(Mode::Controls);g.cursor=17;take(L"swap-keys.png");
    g.openSchool(); // No-op outside a guide or the armory.
    g.enter(Mode::Arsenal);g.cursor=3;g.openSchool();take(L"relay-page.png");
    g.beginDrill(int(Drill::Relay));g.offerEdge();g.update(.016f,{.switchArm=true});
    take(L"relay-skill.png");g.closeSchool();
    g.reset(true);g.save.seals=3;g.save.choice=5;
    g.hero.act(Act::Idle,1);g.areaTime=0;g.offerEdge();take(L"switching.png");
    g.update(.016f,{.switchArm=true});take(L"reaping.png");
    g.reset(true);g.previous=Mode::Pause;g.enter(Mode::Guide);
    for(int page=0;page<bookSheets;page++){
        g.bookPage=page;
        take((std::wstring(L"handbook")+std::to_wstring(page)+L".png").c_str());
    }
    g.openSchool();g.school.weapon=3;take(L"school.png");
    g.beginDrill(0);
    for(int k=0;k<78;k++)g.update(1.f/60.f,{});
    take(L"timing.png");
    g.update(1.f/60.f,{.parry=true});
    for(int k=0;k<39;k++)g.update(1.f/60.f,{});
    take(L"parried.png");
    g.enter(Mode::Pause);take(L"interval.png");
    g.school.parries=3;g.endDrill(true);take(L"marks.png");
    g.beginDrill(3);
    for(int k=0;k<75;k++)g.update(1.f/60.f,{});
    take(L"breaker.png");
    g.beginDrill(4);g.update(.05f,{.lock=true});take(L"retarget.png");
    g.closeSchool();g.bookPage=0;
    g.reset(true);
    g.save.seals=3;g.save.choice=9;g.save.checkpoint=1;g.save.purse=413;g.save.loot=7;
    g.save.stats={3,3,1};g.save.quest=4;g.save.weapon=2;g.save.unlocked=true;
    g.reset(false);g.areaTime=0;g.worldTime=4.37f;g.eye=chartStone;
    take(L"bridge.png");
    g.enter(Mode::Rest);g.cursor=5;take(L"rest.png");
    g.enter(Mode::Pause);g.cursor=4;take(L"pause.png");
    g.cursor=7;g.save.trip.steady=true;take(L"steady.png");g.save.trip.steady=false;
    g.enter(Mode::Atlas);g.cursor=2;take(L"atlas.png");
    g.cursor=7;take(L"locked.png");
    for(int sea=1;sea<=SeaCount;++sea){
        auto named=[&](const wchar_t* base){take((std::wstring(base)+std::to_wstring(sea)+L".png").c_str());};
        g.embark(sea,Harbour);
        g.msgTime=0;g.areaTime=1.1f;g.worldTime=7.52f;
        g.hero.p+=V3{1.2f,0,3.6f};g.eye=g.hero.p;
        named(L"isle");
        {
            Game keep=g;
            g.enter(Mode::Request);
            g.update(1.f/60,{.heavy=true});
            named(L"votive-a");
            g.update(1.f/60,{.right=true});
            named(L"votive-b");
            g=keep;
        }
        if(sea==2){
            g.enter(Mode::Request);take(L"letter.png");
            g.enter(Mode::Log);g.cursor=1;take(L"log.png");
            g.enter(Mode::Relics);g.cursor=8;take(L"charms.png");
        }
        auto& b=g.log();
        const auto& map=chart(sea);
        auto place=[&](int i){
            g.enter(Mode::Run);g.zone=i;g.areaTime=0;g.msgTime=0;
            g.hero.p=map.sites[i]+V3{1.9f,0,3.58f};g.eye=map.sites[i];
            g.engage(i);g.msgTime=0;
        };
        b.seen=b.cleared=0x7e;b.seen|=1u|mark(Oasis);
        g.enter(Mode::Journal);g.cursor=LastWarden;named(L"chart");
        for(int i=0;i<SiteCount;++i){
            if(map.trials[i]==Trial::Reliquary){
                place(i);g.enter(Mode::Riddle);named(L"seal");break;
            }
        }
        if(sea==1||sea==4||sea==7){
            place(1);g.msgTime=1;
            named(L"picket");
            place(FirstWarden);g.mobs[0].act(Act::Windup,1);g.mobs[0].elapsed=.59f;
            named(L"warden");
        }
        b.seen=mark(SiteCount)-1;b.cleared=b.seen&~(1u|mark(Throne)|mark(Oasis)|mark(Summit));
        b.request=1;
        if(sea==3){
            g.enter(Mode::Request);g.cursor=1;take(L"promise.png");
        }
        b.request=sea%2?2:3;g.save.trip.charm=sea;
        place(Throne);
        auto& boss=g.mobs[0];boss.phase=2;boss.dir=unit(g.hero.p-boss.p);
        boss.health=std::round(boss.cap*.57f);boss.p=map.sites[Throne]+V3{-1.2f,0,-.98f};
        g.hero.p=map.sites[Throne]+V3{1.62f,0,2.95f};g.hero.dir=unit(boss.p-g.hero.p);
        boss.dir=-g.hero.dir;boss.aim=g.hero.p;g.locked=0;g.spirit=83;g.stamina=77;
        g.hero.health=g.hero.cap-45;g.rally=15;
        g.hero.act(Act::Attack,.5f);g.hero.elapsed=.14f;
        boss.act(Act::Windup,1);boss.elapsed=.61f;
        boss.pattern=sea%2?Pattern::Sweep:Pattern::Charge;
        named(L"ruler");
        boss.pattern=static_cast<Pattern>(int(Pattern::Corsair)+sea-1);
        boss.act(Act::Attack,1);boss.elapsed=.33f;g.attackPattern(boss);
        for(auto& h:g.run.dangers)h.life*=.56f;
        named(L"magic");
        if(sea==5||sea==8){
            g.hero.p=boss.p+V3{.11f,0,-1.62f};
            g.eye=boss.p;g.hero.dir=unit(boss.p-g.hero.p);
            boss.dir=-g.hero.dir;
            named(L"near");
            boss.flash=1;g.shake=.45f;named(L"impact");g.save.trip.steady=true;named(L"calm");g.save.trip.steady=false;g.shake=0;
        }
        b.cleared|=mark(Throne);
    }
    g.embark(0,0);
    g.hero.p={2.3f,0,-26.5f};g.eye={0,0,-28.5f};g.arena=true;
    g.worldTime=8.5f;g.areaTime=0;g.msgTime=0;g.spirit=100;
    Fighter& king=g.mobs.back();king.phase=3;king.alert=true;king.health=1701;
    king.pattern=Pattern::Wheel;king.act(Act::Windup,1);king.elapsed=.74f;take(L"king.png");
    g.enter(Mode::Victory);g.save.seconds=2940;take(L"victory.png");
    g.enter(Mode::Title);take(L"resume.png");
    g.enter(Mode::Pause);g.cursor=8;take(L"actions.png");
    g.enter(Mode::Controls);g.cursor=8;take(L"settings.png");g.assigning=6;take(L"listen.png");g.assigning=-1;
    g.save.trip.aftermath=true;g.sailTo(0);take(L"shipyard.png");
    g.enter(Mode::Waybill);g.cursor=1;take(L"pilot.png");
    g.save.bells.discovered|=mark(Breakwater);g.sailTo(Breakwater);
    g.hero.p=g.eye=g.reachMap().ports[7].pos()+V3{3.6f,0,3.8f};
    g.zone=7;g.bellFight(7);g.areaTime=g.msgTime=0;
    Fighter& mariner=g.mobs[0];mariner.pattern=Pattern::Charge;mariner.phase=2;
    mariner.act(Act::Windup,1);mariner.elapsed=.57f;
    take(L"catch.png");
    for(bool high:{false,true}){
        g.sheet().high=high;g.echo.crest=high?1.f:0.f;
        mariner.p=g.center();mariner.dir=unit(catchPoint(1,high));mariner.elapsed=.94f;
        g.eye=g.hero.p=g.center()+mariner.dir*5;g.inv=0;
        take(high?L"blocked-ship.png":L"blocked-stone.png");
    }
    mariner.dir={0,0,1};g.eye=g.hero.p=g.center()+mariner.dir*5;
    take(L"free-anchor.png");
    auto& book=g.save.bells;
    book.discovered=mark(ReachCount)-1;book.gifts=3;g.save.weapon=3;
    book.maps[Breakwater].done=reach(Breakwater).required;
    auto stage=[&](int district,int idx){
        g.sailTo(district);
        g.hero.p=g.eye=g.reachMap().ports[idx].pos()+V3{1.7f,0,2.79f};
        g.zone=idx;g.worldTime=6.7f;g.areaTime=g.msgTime=0;
    };
    for(int i=Belfry;i<ReachCount;i++){
        stage(i,0);take((L"arrive"+std::to_wstring(i)+L".png").c_str());
        g.enter(Mode::Waybill);g.cursor=g.bellGoal();
        take((L"atlas"+std::to_wstring(i)+L".png").c_str());
    }
    stage(5,1);take(L"elevator.png");
    for(Job job:{Job::Choir,Job::Needle,Job::Orrery,Job::Carillon,Job::Rescue}){
        for(int i=Belfry;i<ReachCount;i++){
            int id=reach(i).find(job);
            if(id<0)continue;
            stage(i,id);g.bellFight(id);g.msgTime=g.areaTime=0;
            if(job==Job::Choir){
                g.hero.p=g.clockTarget();g.tryNote();
                g.hero.p=g.eye=g.center()+V3{.83f,0,1.23f};g.echo.delay*=.52f;take(L"choir.png");
            }else if(job==Job::Rescue){
                g.hero.p=g.clockTarget();g.tryNote();
                g.hero.p=g.eye=g.center()+V3{1.5f,0,2.f};
                g.echo.captive=g.hero.p+V3{1.4f,0,-.61f};take(L"rescue.png");
            }else if(job==Job::Needle){
                g.echoMark(g.hero.p,1.32f,3.63f,0);g.strikingClock(1.08f);take(L"needle.png");
            }else if(job==Job::Orrery)take(L"orrery.png");
            else{g.echo.step=2;take(L"carillon.png");}
            break;
        }
    }
    g.save.weapon=4;
    for(int i:{LookingGlass,Zenith}){
        int id=reach(i).find(i==Zenith?Job::LastBell:Job::Duel);
        stage(i,id);g.bellFight(id);g.areaTime=g.msgTime=0;
        auto& enemy=g.mobs.front();enemy.phase=3;enemy.health=enemy.cap*.28f;
        enemy.dir=unit(g.hero.p-enemy.p);enemy.pattern=Pattern::Sweep;
        enemy.act(Act::Windup,1.2f);enemy.elapsed=.63f;g.locked=0;
        g.echoMark(g.hero.p+V3{-.84f,0,-.7f},1.83f,3.71f,2);
        g.echoMark(g.center()+V3{6,0,-3},2.13f,3.85f,2);g.strikingClock(.79f);
        take(i==Zenith?L"cantor.png":L"mirror.png");
        if(i==Zenith){
            g.echo.blasts.clear();g.eye=g.hero.p=g.center()+V3{1,0,1};
            g.echoMark(g.hero.p,1.83f,3.71f,2);g.strikingClock(.19f);
            take(L"chime-ready.png");
            g.ringBell();g.echo.shift=.83f;g.strikingClock(.33f);
            take(L"chime-protected.png");
        }
    }
    stage(0,0);g.enter(Mode::Wake);take(L"empty-hull.png");
    stage(0,0);g.ledgerOffer(0);take(L"apprentice.png");
    stage(2,0);g.ledgerOffer(1);g.cursor=1;take(L"gatekeeper.png");
    stage(5,3);g.ledgerOffer(2);take(L"offer.png");
    book.vows={3,2,2};book.gifts|=mark(12);
    stage(10,0);g.ledgerOffer(5);take(L"response.png");
    g.openLedger();g.cursor=2;take(L"ledger.png");g.cursor=7;take(L"cargo.png");
    g.openPassage();take(L"passage.png");
    g.enter(Mode::Station);take(L"station.png");
    stage(Zenith,0);g.sheet().done=g.reachMap().required;
    g.enter(Mode::Coda);take(L"coda.png");
    g.beginFarewell(1);g.msgTime=0;take(L"lastboat.png");
    g.finishStory();take(L"ending.png");
    book.finish=2;g.cursor=1;take(L"watchlights.png");book.finish=1;
    g.openWatch();take(L"night-menu.png");
    for(int n=0;n<Vigils;n++){
        g.watch.chapter=n;g.watch.weapon=n%5;g.save.weapon=n%5;
        for(int j=0;j<4;++j){
            g.watchRound(j,true);g.msgTime=0;g.worldTime=4.25f;
            auto& w=g.watch;
            if(w.duty()==Duty::Defend){
                g.watchDefense(.98f);g.watchDefense(1.64f);
                w.hasShade=true;w.shade={};
            }else if(w.duty()==Duty::Unbind||w.duty()==Duty::Couple){
                w.hasShade=true;w.shade=w.first;
                g.hero.p=w.second+V3{.14f,0,1.16f};w.dir=unit(g.hero.p-w.first);
            }else{
                w.shade={-6,0,.3f};w.hasShade=true;
            }
            take((L"night"+std::to_wstring(n)+L"-"+std::to_wstring(j)+L".png").c_str());
        }
    }
    g.mobs[0].health=g.mobs[0].cap*.65f;g.whaleAI(g.mobs[0],.02f);
    take(L"whale-chain.png");
    g.enter(Mode::NightHelp);take(L"night-keys.png");
    g.enter(Mode::NightRest);take(L"night-pause.png");
    g.enter(Mode::NightResult);g.watch.passed=true;take(L"night-win.png");
    g.enter(Mode::NightChoice);take(L"night-choice.png");
    g.leaveWatch();
    g.save.vigil.light=1;stage(0,0);g.areaTime=g.msgTime=0;take(L"night-gold.png");
    g.save.vigil.light=2;take(L"night-sea.png");g.save.vigil.light=0;
    g.embark(1,Harbour);g.areaTime=g.msgTime=0;take(L"home.png");
    g.enter(Mode::Postcard);take(L"postcard.png");g.readPostcard(0);take(L"mail.png");
    book.finish=2;g.echo.mail=false;g.msgTime=0;take(L"lanterns.png");
    book.post=1;g.enter(Mode::Postcard);g.cursor=1;take(L"ocean-letter.png");
    g.save.trip.steady=false;
    g.boat.route=1;g.enter(Mode::Charter);take(L"charter.png");
    for(int i=0;i<3;i++){
        g.save.charts.rig=i;g.boat={};g.boat.route=0;g.startLeg(0);
        g.boat.p={1.7f,0,-.71f};g.boat.dir=unit(V3{1,0,-.72f});
        g.boat.t=3.7f;g.boat.wind=57;g.boat.spirit=71;
        take((std::wstring(L"rig")+std::to_wstring(i)+L".png").c_str());
    }
    g.startLeg(2);take(L"refit.png");g.boatMenu({.accept=true});
    g.boat.safe=0;g.shipHit(4000,{});take(L"wreck.png");
    g.enter(Mode::Pilot);take(L"pilot.png");
    for(int i=0;i<CourseCount;i++){
        g.boat={};g.boat.route=i;g.save.charts.rig=i%3;
        for(int leg=0;leg<int(course(i).legs.size());leg++){
            g.startLeg(leg);
            if(g.mode==Mode::Refit)g.boatMenu({.accept=true});
            auto& s=g.boat;
            s.p={1.42f,0,4.89f};s.dir=unit(V3{-.77f,0,-1.31f});s.t=8.02f;
            if(s.now().lord()){
                auto& boss=s.enemies[0];
                boss.p={-1.67f,0,-2.76f};boss.hp=boss.cap*.46f;boss.ready=0;
                boss.dir=unit(s.p-boss.p);boss.attack=0;g.flotilla(.01f);
                for(int j=-2;j<=2;j++)g.bolt(boss.p,s.p+V3{float(j)*3,0,0},8,19);
                g.breakwater(.36f);
            }
            if(i<6||leg==5)take((std::wstring(L"water")+std::to_wstring(i)+L"-"+std::to_wstring(leg)+L".png").c_str());
        }
    }
    g.endLeg();take(L"landfall.png");
    for(int sea=1;sea<=SeaCount;sea++){
        auto label=[&](const wchar_t* prefix){take((std::wstring(prefix)+std::to_wstring(sea)+L".png").c_str());};
        g.save.trip.islands[sea-1].seen|=mark(Oasis);
        g.embark(sea,Oasis);
        g.hero.p=g.eye=chart(sea).sites[Oasis]+ropeWell+V3{.28f,0,1.68f};
        g.msgTime=g.areaTime=0;
        label(L"shaft");
        g.enter(Mode::VaultDoor);label(L"door");
        g.descend();g.carved().done=1;
        g.enter(Mode::Survey);label(L"survey");
        const auto& map=g.cave();
        for(int i=0;i<=map.last();i++){
            auto& b=map.rooms[i];
            if(!b.puzzle()&&!b.boss())continue;
            g.reset(false);g.hero.p=b.spot()+V3{.51f,0,3.91f};g.eye=g.hero.p;
            if(b.boss())g.carved().done|=map.keyMask();
            g.enterShelf(i);g.areaTime=g.msgTime=0;g.cliffFight(.01f,{});
            if(b.boss())label(L"warden-under");
            else take((std::wstring(L"marker-")+std::to_wstring(sea)+L"-"+std::to_wstring(i)+L".png").c_str());
        }
        g.carve(map.last());label(L"technique");
        g.carved().done=mark(map.last()+1)-1;g.reset(false);
        for(auto& edge:map.paths)if(edge.cable()){
            g.zone=edge.a;g.hero.p=g.eye=cleat(map,edge.a,edge.b);
            g.msgTime=g.areaTime=0;label(L"cleat");
            g.tether(edge.a,edge.b);g.delve.travel=g.delve.full*.47f;
            Input attack;attack.attack=true;g.underfoot(.01f,attack);g.eye=g.hero.p;
            label(L"tether");break;
        }
    }
    g.enter(Mode::Runes);g.cursor=5;take(L"runes.png");
}
}
