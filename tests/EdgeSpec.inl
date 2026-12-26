// Input, safety and five follow-up contracts. The campaign independently
// exercises the same actions through title menus and normal input.
namespace {
void edgeSpecs(){
    using namespace tide;
    Game h;choose(h,0);h.mobs.clear();
    tick(h,{.switchArm=true});VERIFY(h.save.weapon==0&&!h.paired());
    h.save.seals=3;h.save.choice=5;
    VERIFY(h.reserveArm()==1&&h.paired());
    tick(h,{.armory=true});VERIFY(h.mode==Mode::Arsenal&&h.hover(285,415)==2);
    tick(h,{.mouseMoved=true,.x=295,.y=411});
    tick(h,{.click=true,.x=1080,.y=732});
    VERIFY(h.save.reserve==2&&h.save.weapon==0&&h.mode==Mode::Arsenal);
    auto current=h.serialize();
    tick(h,{.click=true,.x=1386,.y=721});VERIFY(h.practicing()&&h.cursor==int(Drill::Relay)&&h.school.weapon==2);
    choose(h,int(Drill::Relay));VERIFY(h.save.weapon==2&&h.reserveArm()==0);
    tick(h,{.switchArm=true});VERIFY(h.save.weapon==0);
    tick(h,{.back=true});choose(h,3);
    VERIFY(h.mode==Mode::Arsenal&&h.cursor==2&&h.serialize()==current);
    choose(h,2);VERIFY(h.save.reserve==0&&h.save.weapon==2);
    tick(h,{.switchArm=true});VERIFY(h.save.weapon==0&&h.save.reserve==2);
    Game reload;VERIFY(reload.restore(h.serialize()));
    VERIFY(reload.save.reserve==2&&reload.save.weapon==0);
    tick(h,{.heavy=true});tick(h,{.switchArm=true});wait(h,62);
    VERIFY(h.save.weapon==0&&h.exchange.request<=0); // Too early, no free heavy cancellation.
    h.inv=0;h.offerEdge();h.hurt(nullptr,12,h.hero.p,false);
    tick(h,{.switchArm=true});VERIFY(h.hero.state==Act::Stun&&h.exchange.offer<=0);
    wait(h,36);VERIFY(h.save.weapon==2&&h.exchange.primed<=0);
    h.enter(Mode::Controls);choose(h,17);tick(h,{.keyCode=22});
    VERIFY(h.keys.back()==22&&h.keys[0]==5);
    tick(h,{.accept=true,.pad=true});tick(h,{.pad=true,.padCode=1});
    VERIFY(h.pads[1]==10&&h.pads.back()==1&&reload.restore(h.serialize()));
    VERIFY(h.pads==reload.pads&&h.keys==reload.keys);
    Input input;h.bindPress(input,22);VERIFY(!input.switchArm); // Menu movement stays fixed.
    h.enter(Mode::Run);input={};h.bindPress(input,22);VERIFY(input.switchArm);
    // Import a slot using F for movement in ASH9. Assign another unused key.
    h.pads=usualPad;
    auto now=h.serialize();
    auto v10="ASH10"+now.substr(5,now.find(" HOME")-5)+" END";
    VERIFY(reload.restore(v10)&&reload.serialize()==now);
    auto v9="ASH9"+v10.substr(5,v10.find(" EDGE")-5)+" END";
    VERIFY(reload.restore(v9)&&reload.keys[0]==5&&reload.keys[14]!=5&&reload.save.reserve==-1);
    VERIFY(reload.restore(reload.serialize()));
    for(auto suffix:{" EDGE 2 22 10 END"," EDGE 3 22 10 END"," EDGE 1 5 10 END",
                     " EDGE 1 22 11 END"," EDGE -2 22 10 END"," EDGE 1 22 1 END"," EDGE 1 22 10 END x"}){
        auto valid=reload.serialize();
        VERIFY(!reload.restore(v10.substr(0,v10.find(" EDGE"))+suffix)&&valid==reload.serialize());
    }
    for(int arm=0;arm<5;arm++){
        Game g;g.reset(true);g.mobs.clear();
        g.save.seals=3;g.save.choice=5;
        g.save.bells.gifts=mark(0)|mark(1);
        g.save.weapon=arm==0?1:0;g.save.reserve=arm;
        g.hero.p={0,0,0};g.inv=0;
        Fighter guard;guard.p=guard.home={0,0,-2};guard.kind=Kind::Guard;
        guard.health=guard.cap=1220;guard.resist=120;guard.alert=true;
        g.mobs.push_back(guard);g.locked=0;
        tick(g,{.parry=true});g.hurt(&g.mobs.front(),18,guard.p,true);
        VERIFY(g.exchange.offer>0&&g.hero.health==g.hero.cap);
        tick(g,{.switchArm=true});wait(g,9);
        VERIFY(g.save.weapon==arm&&g.exchange.primed>0&&g.exchange.offer==0);
        if(arm==1){guard.p=guard.home={0,0,2.66f};g.mobs.push_back(guard);}
        if(arm>=3)g.mobs[0].p.z=-6.3f;
        tick(g,{.attack=true});VERIFY(g.exchange.special&&g.exchange.primed==0);
        if(arm==2)VERIFY(g.combo==2);
        if(arm==3)VERIFY(length(g.mobs[0].p-g.hero.p)<2.4f);
        wait(g,20);
        VERIFY(g.mobs[0].health<guard.health&&g.exchange.offer<=0&&!g.exchange.special);
        if(arm==0)VERIFY(g.stamina>=98.5f&&g.mobs[0].health<=1172);
        if(arm==1)VERIFY(g.mobs[1].health<guard.health);
        if(arm==2)VERIFY(g.stamina>=96);
        if(arm==4)VERIFY(g.hero.p.z< -3.8f);
    }
    std::puts("Relay: five counters, fixed menu input, title drill, reserve equip, recovery limits, old F binding and ASH9 import passed.");
}
}
