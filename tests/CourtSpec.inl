namespace {
Game tidePool(int id){
    Game g=homecoming();
    g.save.bells.place=-1;g.save.trip.sea=id;
    auto& page=g.save.trip.islands[id-1];
    page.camp=Summit;page.seen|=mark(Summit);
    g.save.aspect=id;g.save.reserve=1;g.reset(false);
    VERIFY(g.log().won()&&g.mirrorHere()&&g.nearby()==8);
    return g;
}
void courtChecks(){
    int edges=0,assertions=0,shores=0;
    for(int i=1;i<=SeaCount;i++){
        Game source=tidePool(i);
        const auto& street=source.town();
        auto& page=source.past();
        Game fresh;VERIFY(fresh.restore(source.serialize()));
        page.visited=mark(OldStreets)-1;page.decree=i%2+1;
        for(int j=0;j<OldStreets;j++){
            page.camp=j;
            VERIFY(fresh.restore(source.serialize()));
            VERIFY(fresh.serialize()==source.serialize());
            for(int k=0;k<OldStreets;k++)if(street.connected(k,j)){
                VERIFY(street.connected(j,k)&&street.walk(j,k,page));
                for(int t=0;t<=160;t++){
                    V3 p=street.sites[j]+(street.sites[k]-street.sites[j])*(t/160.f);
                    VERIFY(street.floor(p,page));
                    int spot=street.locate(p,-walkWidth);
                    VERIFY(spot<0||spot==j||spot==k);++assertions;
                }
                ++edges;
            }
        }
        const auto valid=source.serialize();
        for(auto bad:{DreamPage{4,0,0},DreamPage{7,4,0},DreamPage{3,1,1},DreamPage{2047,4,3},
                      DreamPage{2047,7,0},DreamPage{63+mark(8),8,0},DreamPage{63+mark(9),9,0},DreamPage{4095,0,2}}){
            page=bad;VERIFY(!fresh.restore(source.serialize())&&fresh.serialize()==valid);
        }
        page={};
        source.hero.p+=lookingGlass;
        source.hero.health=95;source.flasks=1;source.stamina=21;source.locked=-1;
        source.become(i);source.borrow.left=1.65f;
        auto path=source.hero.p;
        auto ash=source.save.lost;auto ashAt=source.save.grave;
        auto asset=source.save.purse;auto friendId=source.save.house.friendId;
        VERIFY(source.nearby()==17);
        tick(source,{.use=true});VERIFY(source.mode==Mode::Memory&&source.dreaming());
        choose(source,0);
        VERIFY(!source.ashHere()&&source.borrow.active==i);
        wait(source,511);VERIFY(source.borrow.active==i&&source.borrow.left==borrowTime);
        tick(source,{.back=true});VERIFY(source.mode==Mode::Abandon);
        choose(source,1);VERIFY(source.mode==Mode::TownPlan);
        choose(source,9);VERIFY(source.mode==Mode::TownPlan);
        tick(source,{.back=true});VERIFY(source.playing());
        source.hero.p=street.sites[2];source.past().visited=3;
        tick(source);VERIFY(source.dream.room==2);
        source.inv=0;source.hurt(nullptr,1000,{0,0,0},false);
        VERIFY(source.mode==Mode::Repeat&&source.save.lost==ash);
        wait(source,28);choose(source,0);
        VERIFY(source.dream.room==2&&source.hero.health==source.hero.cap&&source.dream.failed==1);
        auto serialized=source.serialize();Game back;
        VERIFY(back.restore(serialized)&&back.serialize()==serialized);
        choose(back,0);
        VERIFY(!back.dreaming()&&back.mirrorHere()&&back.save.aspect==i&&back.past().visited==3);
        tick(source,{.back=true});choose(source,3);
        VERIFY(!source.dreaming()&&source.playing()&&source.borrow.active==i&&source.borrow.left>1.61f);
        VERIFY(length(source.hero.p-path)<.01f&&source.save.purse==asset&&source.hero.health==95&&source.flasks==1);
        VERIFY(source.save.house.friendId==friendId&&source.save.lost==ash&&length(source.save.grave-ashAt)<.01f);

        Game trial=tidePool(i);
        tick(trial,{.use=true});VERIFY(trial.mode==Mode::Rest);
        tick(trial,{.click=true,.x=339,.y=470});choose(trial,0);
        trial.past()={511u,8,0};
        trial.hero.p=street.sites[9]-V3{0,0,6};trial.approach(9);
        auto& officer=trial.mobs.front();
        for(int k=0;k<2;k++)trial.strike(officer,60000,500,{});
        VERIFY(officer.health>0&&officer.health<=officer.cap*.56f);
        trial.levy(.01f);VERIFY(trial.sealed(officer));
        float protectedHealth=officer.health;
        trial.strike(officer,1200,1200,{});VERIFY(officer.health==protectedHealth);
        for(bool heavy:{false,true}){
            // A swipe on the wrong side of the room must never lift the tax.
            Impression miss;miss.id=i;miss.at=trial.dreamCentre()+V3{11,0,0};miss.heavy=heavy;
            miss.form=heavy?aspectOf(i).force:aspectOf(i).quick;
            trial.dreamTouch(miss,0);VERIFY(trial.sealed(officer));
        }
        trial.nextLock();VERIFY(!trial.sealed(officer)&&officer.broken&&officer.duration>3);
        trial.strike(officer,50000,200,{});trial.dreamStep(.01f,{});
        VERIFY(trial.past().remembers(9)&&trial.dream.room==-1);
        trial.hero.p=street.sites[10];trial.dreamStep(.01f,{});
        VERIFY(trial.mode==Mode::Verdict);
        choose(trial,0);VERIFY(trial.mode==Mode::Rest&&trial.past().decree==1);
        tick(trial,{.back=true});trial.become(i);trial.shed();
        VERIFY(trial.exchange.offer>1);
        tick(trial,{.use=true});tick(trial,{.heavy=true});VERIFY(trial.mode==Mode::Memory);
        choose(trial,1);choose(trial,1);VERIFY(trial.past().decree==2&&trial.mode==Mode::Rest);
        tick(trial,{.back=true});trial.become(i);trial.hero.health=15;trial.inv=0;
        trial.hero.act(Act::Parry,.52f);trial.hurt(nullptr,35,{},true);
        VERIFY(trial.borrow.restored&&trial.hero.health>=35);
        float first=trial.hero.health;
        trial.inv=0;trial.hero.act(Act::Parry,.52f);trial.hurt(nullptr,35,{},true);
        VERIFY(trial.hero.health-first+20.f==first-15);
        ++shores;
    }
    std::printf("Memories: %d seas, %d directed paths, %d walk samples, masked dream save/return, death, pressure plate and both boons passed.\n",shores,edges,assertions);
}
}
