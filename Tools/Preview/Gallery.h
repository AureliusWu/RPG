#pragma once
// Reproducible rendering fixtures. --capture exits before loading any profile.
namespace preview {
template<class SaveImage> void gallery(Game& g,SaveImage take){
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
}
}
