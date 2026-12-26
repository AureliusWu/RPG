namespace {
Game entranceFixture(int sea){
    Game g=crownFixture(3);
    auto& log=g.save.trip.islands[sea-1];log.seen|=mark(Oasis);
    g.embark(sea,Oasis);
    VERIFY(g.frontier()&&g.land()==sea&&g.log().camp==Oasis);
    g.hero.p=chart(sea).sites[Oasis]+ropeWell;
    tick(g,{.use=true});VERIFY(g.mode==Mode::VaultDoor);
    choose(g,0);VERIFY(g.inVault()&&g.stage()==VaultStage&&g.zone==0);
    return g;
}
void ruinChecks(){
    Game old,base=crownFixture(0);
    auto raw=base.serialize();auto legacy="ASH7"+raw.substr(4,raw.find(" VAULT")-4)+" END";
    VERIFY(old.restore(legacy)&&old.serialize()==raw);
    int rooms=0,paths=0;
    for(int sea=1;sea<=SeaCount;sea++){
        Game g=entranceFixture(sea);
        auto& map=g.cave();
        VERIFY(map.last()<ChamberLimit&&map.rooms.front().camp()&&map.rooms.back().boss());
        rooms+=map.last()+1;paths+=int(map.paths.size());
        int fire=-1;bool flight=false;
        for(int i=0;i<=map.last();i++){
            if(i&&map.rooms[i].camp())fire=i;
            VERIFY(map.nearRoom(map.rooms[i].spot())==i);
            for(int j=0;j<i;j++){
                const auto& a=map.rooms[i];auto& b=map.rooms[j];
                VERIFY(length(a.spot()-b.spot())>a.r+b.r);
            }
        }
        unsigned all=mark(map.last()+1)-1;
        for(auto& p:map.paths){
            VERIFY(p.a>=0&&p.b>=0&&p.a<=map.last()&&p.b<=map.last()&&p.a!=p.b&&!(p.requiresMask&~all));
            V3 a=map.rooms[p.a].spot(),b=map.rooms[p.b].spot();
            if(p.cable()){
                Game player=g;
                player.carved().done=all;
                player.hero.p=cleat(map,p.a,p.b);
                player.zone=p.a;
                VERIFY(player.tetherEnd()==p.b);
                tick(player,{.use=true});VERIFY(player.delve.flying());
                for(int j=0;j<360&&player.delve.flying();j++){
                    tick(player,{.heavy=true});
                    VERIFY(player.delve.lift>=0&&player.delve.lift<5.f);
                }
                VERIFY(!player.delve.flying()&&player.zone==p.b&&player.cave().nearRoom(player.hero.p)==p.b);
                flight=true;
            }else{
                for(int j=0;j<=100;j++)VERIFY(map.floor(a+(b-a)*(j*.01f),all));
            }
        }
        VERIFY(flight&&fire>0);
        // Ensure no path unlock relies on a mark obtained through itself.
        unsigned available=1;
        for(int j=0;j<=map.last();j++)for(int i=1;i<=map.last();i++)
            if(map.towards(0,i,available)>=0)available|=mark(i);
        VERIFY(available==all);
        Game copy=g;
        copy.carved().done=1|mark(map.last());VERIFY(!old.restore(copy.serialize()));
        copy=g;copy.save.scraps.rune=sea;VERIFY(!old.restore(copy.serialize()));
        copy=g;copy.save.scraps.inside=sea%8+1;VERIFY(!old.restore(copy.serialize()));
        copy=g;copy.carved().done=all;copy.carved().camp=map.last();VERIFY(!old.restore(copy.serialize()));
        copy=g;copy.carved().done=all;copy.carved().camp=fire;copy.reset(false);
        int before=copy.save.purse;
        copy.inv=0;copy.hurt(nullptr,9999,{},false);
        VERIFY(copy.mode==Mode::Fallen&&copy.ashHere()&&copy.save.lost==before);
        Game resumed;VERIFY(resumed.restore(copy.serialize()));choose(resumed,0);
        VERIFY(resumed.inVault()&&resumed.zone==fire&&resumed.ashHere());
        resumed.leaveCave();VERIFY(!resumed.ashHere()&&resumed.save.lost==before);
        resumed.descend();VERIFY(resumed.ashHere());
        resumed.hero.p=resumed.save.grave;tick(resumed);
        VERIFY(!resumed.save.lost&&resumed.save.purse==before);
        resumed.carved().done&=~mark(map.last());
        resumed.carve(map.last());int paid=resumed.save.purse;
        resumed.carve(map.last());VERIFY(resumed.save.purse==paid&&paid>before);
        choose(resumed,1);VERIFY(resumed.mode==Mode::Runes);
        choose(resumed,sea);VERIFY(resumed.save.scraps.rune==sea);
        Game again;VERIFY(again.restore(resumed.serialize()));
        choose(resumed,2);VERIFY(!resumed.inVault());
        resumed.spirit=100;resumed.hero.health*=.4f;
        float hp=resumed.hero.health;
        resumed.addMarine(Role::Lancer,resumed.hero.p+V3{0,0,-4.96f},0);
        resumed.mobs.front().cap=resumed.mobs.front().health=2000;
        resumed.hero.act(Act::Skill,1);resumed.swing();
        VERIFY(resumed.resonance.kind==sea);
        if(sea==1)VERIFY(length(resumed.hero.p-resumed.mobs[0].p)<3);
        if(sea==2)VERIFY(resumed.shots.size()==7&&resumed.shots.front().life>0);
        if(sea==3){resumed.runeStep(.53f);VERIFY(resumed.hero.health>hp);}
        if(sea==4){
            auto prior=resumed.mobs.front().health;
            resumed.runeStep(1.46f);VERIFY(resumed.mobs.front().health<prior);
        }
        if(sea==5){
            resumed.mobs[0].p=resumed.hero.p+V3{0,0,-1.71f};resumed.swing();VERIFY(resumed.mobs[0].broken);
        }
        if(sea==6){
            resumed.inv=0;resumed.hurt(nullptr,56,{},false);
            VERIFY(resumed.hero.health==hp&&!resumed.resonance.ward);
        }
        if(sea==7){resumed.runeStep(.48f);VERIFY(resumed.shots.size()==1&&resumed.shots[0].friendly);}
        if(sea==8){resumed.hero.act(Act::Heavy,1);resumed.swing();VERIFY(resumed.shots.size()==1);}
        resumed.reset(true);VERIFY(!resumed.inVault()&&resumed.save.scraps.total()==0&&resumed.save.scraps.rune==0);
    }
    std::printf("Vault: ASH7 import, %d rooms, %d trails, rope endpoints, return, death ashes, one payout, 8 rune effects, safety and NG+ passed.\n",rooms,paths);
}
}
