#include "Tide.h"

namespace tide {
void Game::approach(int room){
    auto& d=dream;
    if(room==5){remember(room);return;}
    if(room==10){enter(Mode::Verdict);cursor=past().decree==2;cue("glass");return;}
    d.room=room;d.step=d.part=d.locks=0;
    d.weather=2.87f;d.breath=.45f;d.wall=false;
    d.entrance=hero.p;
    run={};mobs.clear();shots.clear();locked=-1;
    veil=charm(4);arena=room==9;
    if(borrow.on()){borrow.heat=0;borrow.paired=false;borrow.traces.clear();}
    auto guard=[&](Role role,int side){
        V3 center=dreamCentre(),dir=unit(center-hero.p),right={dir.z,0,-dir.x};
        V3 spawn=center+dir*3.13f+right*(side*4.92f);
        addMarine(role,spawn,int(mobs.size()));
        auto& f=mobs.back();
        f.cap=f.health=std::round(f.cap*(room==9?1.37f:room==7?.94f:.84f));
        f.turn=room==9?2:(land()+room+side+1)%3;
    };
    using R=Role;
    constexpr R soldiers[]={R::Bulwark,R::Fencer,R::Lancer,R::Fencer,R::Bulwark,R::Lancer,R::Fencer,R::Lancer};
    constexpr R archers[]={R::Cannoneer,R::Seer,R::Bellkeeper,R::Seer,R::Cannoneer,R::Bellkeeper,R::Seer,R::Cannoneer};
    int k=land()-1;
    switch(room){
    case 1:d.locks=1;break;
    case 2:d.locks=1;guard(soldiers[k],-1);guard(archers[k],1);break;
    case 3:guard(soldiers[(k+2)%8],-1);guard(archers[(k+1)%8],1);guard(soldiers[k],0);break;
    case 4:d.locks=2;break;
    case 6:d.locks=2;guard(archers[k],0);guard(soldiers[(k+3)%8],1);break;
    case 7:guard(R::Warden,0);guard(archers[(k+2)%8],-1);break;
    case 8:d.locks=2;break;
    case 9:guard(R::Warden,0);flasks=maxFlasks();hero.health=hero.cap;break;
    default:break;
    }
    if(room!=1)message(room==9?tale().officer:tale().street[room],1.74f);
    else message(L"白环是起手位置    ·    金框是目标，站好会自动瞄准",4.f);
    cue(room==9?"roar":mobs.empty()?"glass":"warning");
}
void Game::remember(int room){
    const bool first=!past().remembers(room);
    past().visited|=mark(room);past().camp=room;
    arena=false;locked=-1;mobs.clear();shots.clear();run={};
    dream.room=-1;dream.step=dream.part=dream.locks=0;
    dream.wall=false;dream.last=room;
    if(dream.pin==room)dream.pin=-1;
    if(!first)return;
    dirty=true;stamina=maxStamina();inv=1.21f;
    flasks=std::min(maxFlasks(),flasks+1);
    hero.health=std::min(hero.cap,hero.health+hero.cap*.35f);
    switch(room){
    case 1:message(aspectOf(land()).memory,5);break;
    case 3:message(L"打退守兵    ·    征收官一战多带一瓶药",3.6f);break;
    case 4:message(L"街坊来帮忙    ·    王印碎后，征收官会踉跄更久",3.8f);break;
    case 5:
        hero.health=hero.cap;flasks=maxFlasks();
        message(L"老街的灯已亮    ·    回程便道接通了",3.35f);break;
    case 8:message(std::wstring(tale().token)+L"    ·    "+tale().kept,5.8f);break;
    case 9:message(tale().testimony,6.f);break;
    default:message(std::wstring(tale().street[room])+L"    ·    这条街记住了你",2.5f);break;
    }
    wave(hero.p,0xff74ffcf,4.19f,.68f);particles(hero.p,0xfff5d47b,23,3.6f);
    cue(room==9?"win":"seal");
}
bool Game::sealed(const Fighter& f)const{
    return dreaming()&&dream.room==9&&dream.wall&&f.major();
}
void Game::levy(float dt){
    auto& d=dream;
    if(d.room==9&&!d.step&&!d.wall&&!mobs.empty()&&mobs.front().health<=mobs.front().cap*.56f){
        auto& f=mobs.front();
        d.wall=true;d.locks=1;
        d.breath=.23f;d.weather=2.62f;
        f.act(Act::Stun,1.52f);f.broken=false;f.stagger=0;
        cue("roar");message(std::wstring(tale().writ)+L"    ·    解开白环，击破王印",2.06f);
        wave(f.p,0xffce5467,4.13f,.49f);
    }
    if(!d.puzzle())return;
    auto gate=impressionGate();
    d.breath-=dt;
    if((land()==8||(land()==2&&d.part))&&d.breath<=0){
        shots.push_back({gate.target,-gate.axis*(land()==2?5.69f:4.68f),2.72f,d.room==1?0:9,false});
        d.breath=land()==2?1.14f:1.33f;cue("arrow");
    }
    // The eight levies reuse the same footprints as the combat tells.
    if(d.room!=4&&d.room!=6&&d.room!=8&&d.room!=9)return;
    d.weather-=dt;
    if(d.weather>0)return;
    d.weather=d.room==6?5.48f:d.room==9?5.11f:4.21f;
    const auto c=dreamCentre(),s=gate.axis;
    V3 t={-s.z,0,s.x};
    switch(land()){
    case 1:warned(HazardKind::Beam,hero.p-s*12,s,1.31f,24,1.78f,19);break;
    case 2:
        warned(HazardKind::Pool,hero.p,{},2.12f,0,1.52f,15);
        warned(HazardKind::Pool,hero.p+t*3.5f,{},2.21f,0,2.06f,15);break;
    case 3:
        for(int k=-1;k<=1;k++)warned(HazardKind::Pool,c+t*(k*4.2f),{},2.18f,0,1.71f+.25f*k,17,.56f);
        break;
    case 4:warned(HazardKind::Spokes,c,t,1.12f,11.54f,1.88f,18);break;
    case 5:warned(HazardKind::Halo,c,{},7.56f,3.1f,1.51f,21);break;
    case 6:
        warned(HazardKind::Beam,hero.p-t*13,t,1.26f,26,1.54f,16);
        warned(HazardKind::Beam,hero.p-s*13,s,1.26f,26,2.13f,16);break;
    case 7:warned(HazardKind::Pool,hero.p,{},3.22f,0,1.86f,17);break;
    case 8:warned(HazardKind::Beam,c-t*11,t,2.01f,22,1.51f,20);break;
    }
}
void Game::dreamStep(float dt,Input in){
    auto& d=dream;
    d.flash=std::max(0.f,d.flash-dt);
    if(d.room<0){
        int here=town().locate(hero.p,1.22f);
        if(here<0)return;
        if(here==10&&past().decree&&in.use){enter(Mode::Verdict);cursor=past().decree-1;return;}
        if(!past().remembers(here)){approach(here);return;}
        d.last=here;
        if(in.use&&length(hero.p-town().sites[here])<2.36f){
            if(!here){leaveDream();return;}
            enter(Mode::TownPlan);cursor=dreamGoal();cue("glass");
        }
        return;
    }
    levy(dt);
    if(d.puzzle())return;
    for(auto& foe:mobs)if(foe.health>0)return;
    if(d.room==8&&(!in.use||length(hero.p-dreamCentre())>2.65f))return;
    remember(d.room);
}
}
