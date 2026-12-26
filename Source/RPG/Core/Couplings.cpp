#include "Tide.h"

namespace tide {
namespace {
constexpr float jumpTime=.372f;
void decay(float& n,float dt){n=std::max(0.f,n-dt);}
}
void Game::startCar(int n){
    auto& r=train;r.car=n;r.age=0;r.cleared=0;r.rail=railSide(hero.p);
    hero.p.x=std::max(hero.p.x,r.rear()+.044f);
    r.hazards=r.signal=r.sequence=r.burn=r.beam=r.catchCount=0;
    r.alarm=r.dim=r.stampTime=r.recent=r.charge=0;
    r.wait=r.job()==Freight::Thunder?.86f:r.driver()?2.93f:3.45f;
    r.take=r.objective();
    r.shock=.43f;
    arena=r.driver();
    locked=-1;run.dangers.clear();mobs.clear();effects.clear();shots.clear();
    if(!r.car)r.bag=r.gift();
    if(r.dropped)r.bag=coachPoint(n,-1,0,-3.96f);
    auto spawnOn=[&](int side,float x,Role role,float hp,float cooldown,int face=0){
        Fighter f;f.p=f.home=coachPoint(n,side,0,x);
        f.dir={-1,0,0};f.role=role;
        f.kind=role==Role::Warden?Kind::Boss:role==Role::Seer||role==Role::Cannoneer?Kind::Archer:
            role==Role::Bulwark?Kind::Brute:Kind::Guard;
        f.number=int(mobs.size());f.aspect=face?face:1+(r.line+r.stop+n+f.number)%8;
        f.cap=f.health=hp*(1+.047f*r.line+.029f*r.stop+.20f*(save.cycle-1));
        if(save.trip.gentle)f.cap=f.health=f.health*.94f;
        f.resist=f.major()?266.f:role==Role::Bulwark?145.f:107.f;
        f.cool=cooldown;f.alert=true;
        if(role==Role::Bulwark)f.shield=2.3f;
        mobs.push_back(f);
    };
    using enum Freight;
    int s=r.homeRail();
    switch(r.job()){
    case Skirmish:spawnOn(s,2.7f,Role::Lancer,374,.1f);spawnOn(s,4.9f,Role::Fencer,326,.91f);break;
    case Sniper:spawnOn(-s,4.62f,Role::Seer,447,.17f);spawnOn(s,1.81f,Role::Fencer,366,.22f);break;
    case Anvil:spawnOn(s,3.22f,Role::Bulwark,704,.24f);spawnOn(-s,4.74f,Role::Cannoneer,351,1.76f);break;
    case Pair:spawnOn(s,2.12f,Role::Fencer,445,.35f);spawnOn(-s,3.41f,Role::Lancer,521,.18f);break;
    case Thunder:spawnOn(s,3.11f,Role::Bulwark,732,.11f);spawnOn(s,1.19f,Role::Lancer,306,.81f);break;
    case Twins:spawnOn(s,.69f,Role::Seer,496,.8f);spawnOn(-s,3.73f,Role::Seer,501,.14f);break;
    case Pursuit:
        spawnOn(s,3.21f,Role::Fencer,458,.61f);spawnOn(-s,.18f,Role::Fencer,358,.23f);
        spawnOn(-s,5.18f,Role::Lancer,352,1.3f);break;
    case Nightman:
        spawnOn(s,3.49f,Role::Warden,r.line==6?3480.f:2690.f,.51f,1+r.line);
        message(r.path().conductor,2.21f);cue("roar");break;
    default:break;
    }
    if(n>0)wave(hero.p,0xffbaffce,2.141f,.48f);
}
void Game::crossTrains(){
    auto& r=train;
    r.src=hero.p;r.dst=r.landing(hero.p);r.jump=jumpTime;r.cool=.925f;
    r.request=0;++r.leaps;
    inv=std::max(inv,.204f);
    hero.act(Act::Idle,1);hero.dir=unit(r.dst-r.src);
    buffer=0;combo=0;chain=0;echo.rush=0;exchange.request=0;
    wave(hero.p,0xff8de7ed,1.68f,.27f);
    cue("reeve");
    if(r.marked(railSide(r.src),hero.p.x)&&r.alarm<.594f){
        r.recent=.78f;++r.shifts;offerEdge();
        stamina=std::min(maxStamina(),stamina+21);
        spirit=std::min(100.f,spirit+16);
        cue("glass");
    }
}
void Game::looseCargo(){
    auto& r=train;
    if(!r.parcel||r.commuting()||r.cleared)return;
    r.parcel=false;r.dropped=true;r.bag=hero.p;r.grace=.91f;
    r.bag.x=std::clamp(r.bag.x,r.rear()+.58f,r.front()-.58f);
    r.bag.z=trackGap*railSide(hero.p);
    message(L"行李掉在车顶了   ·   靠近金色提箱拾回",1.68f);
}
void Game::fare(){
    auto& r=train;
    if(r.commuting()||r.parcel||r.grace>0||(!r.dropped&&(r.picked||r.car||r.wasClear)))return;
    if(length(hero.p-r.bag)>1.45f)return;
    r.picked=r.parcel=true;r.dropped=false;
    if(r.cleared&&r.car+1<Cars&&ticket().progress==r.number()+1){ticket().carrying=true;dirty=true;}
    message(std::wstring(L"带好   ·   ")+r.path().gift,1.88f);
    cue("pickup");wave(hero.p,0xffffd485,1.9f,.43f);
}
void Game::switchRail(float dt,Input in){
    auto& r=train;
    r.time+=dt;r.age+=dt;
    decay(r.orderTime,dt);
    decay(r.shock,dt);decay(r.cool,dt);decay(r.recent,dt);decay(r.flare,dt);
    decay(r.request,dt);decay(r.stampTime,dt);decay(r.dim,dt);decay(r.grace,dt);
    if(in.use)r.request=.46f;
    if(!r.commuting()&&r.request>0&&r.cool<=0){
        bool eligible=hero.state==Act::Idle||hero.state==Act::Parry||
            (hero.state!=Act::Stun&&hero.state!=Act::Heal&&hero.pct()>.54f);
        if(eligible)crossTrains();
    }
    if(r.commuting()){
        decay(r.jump,dt);
        float u=1-r.jump/jumpTime;
        u=u*u*(3-2*u);
        hero.p=r.src*(1-u)+r.dst*u;
        inv=std::max(inv,.184f);buffer=0;
        if(!r.commuting()){
            r.rail=railSide(r.dst);hero.p=r.dst;hero.dir={1,0,0};
            wave(hero.p,0xffdce8b5,1.74f,.32f);cue("step");
            for(auto& f:mobs){
                if(f.health<=0||railSide(f.p)!=r.rail)continue;
                if(f.major()&&r.sequence==1){
                    r.sequence=2;f.shield=0;f.act(Act::Stun,1.39f);f.broken=true;
                    particles(f.p,0xffefc245,21,3.7f);cue("break");
                    message(L"截断车令   ·   贴近后重击",1.53f);
                }
                if(length(f.p-hero.p)<2.34f)strike(f,47.f,52.f,unit(f.p-hero.p));
            }
        }
    }
    fare();
    if(!r.cleared){
        passingBeam(dt);if(!playing())return;
        railRoute(dt);if(!playing())return;
        carFight(dt);if(!playing())return;
    }else if(r.car==Cars-1){
        if(!r.dropped||(r.stampTime<=0&&in.move.x>.12f&&hero.p.x>r.front()-.61f))carClear();
    }else if(hero.p.x>=r.front()+.16f&&!r.commuting()){
        if(r.car==0&&!r.picked)r.picked=true;
        startCar(r.car+1);
    }
}
void Game::railRoute(float dt){
    auto& r=train;
    if(!r.needed())return;
    if(r.job()==Freight::Relay&&r.signal){
        decay(r.charge,dt);
        if(r.charge<=0){r.signal=0;r.take=r.objective();message(L"信号中断   ·   从第一灯再来一次",1.48f);}
    }
    if(r.job()==Freight::Luggage||r.commuting()||length(hero.p-r.objective())>1.38f)return;
    if(r.job()==Freight::Relay)r.charge=save.trip.gentle?10.4f:5.67f;
    wave(r.objective(),0xfff3ca7c,2.24f,.41f);cue("glass");
    ++r.signal;
    if(r.signal==r.needed()){carClear();return;}
    r.take=r.objective();
}
void Game::hitBrake(bool heavy){
    auto& r=train;
    if(r.cleared||r.job()!=Freight::Luggage||r.commuting())return;
    if(length(hero.p-r.objective())>3.16f)return;
    if(heavy!=(r.signal==1)){
        message(r.signal?L"沉锁要用重击":L"轻扣第一枚搭扣",1.2f);cue("warning");return;
    }
    wave(r.objective(),0xffff9138,2.06f,.46f);
    particles(r.objective(),0xffffad42,20,3.f);cue("break");
    if(++r.signal==2)carClear();else r.take=r.objective();
}
void Game::carFight(float){
    auto& r=train;
    if(r.cleared||r.needed())return;
    for(const auto& e:mobs)if(e.health>0)return;
    carClear();
}
void Game::carClear(){
    auto& r=train;
    const bool already=r.cleared!=0;
    if(already&&r.car<Cars-1)return;
    r.cleared=1;r.beam=0;r.alarm=r.flare=r.shock=0;
    run.dangers.clear();shots.clear();locked=-1;arena=false;
    int progress=r.number()+1;
    bool last=r.car==Cars-1;
    if(last&&r.dropped&&!already){
        r.stampTime=.49f;
        message(L"行李还在车顶   ·   可以捡回，或直接走到车头",2.7f);return;
    }
    if(progress>ticket().progress){
        ticket().progress=progress;
        ticket().carrying=!last&&r.parcel;
        save.purse=std::min(100000000,save.purse+(last?229:41));
    }else if(progress==ticket().progress&&!last&&r.parcel)ticket().carrying=true;
    dirty=true;cue(last?"win":"seal");wave(hero.p,0xff8afff1,2.166f,.38f);
    if(!last){
        hero.health=std::min(hero.cap,hero.health+23);
        return;
    }
    if(r.parcel&&!ticket().delivered(r.stop)){
        ticket().punched|=mark(r.stop);
        save.purse=std::min(100000000,save.purse+157);
        r.stamped=true;
    }
    enter(r.stop+1==RailStops?Mode::Stamp:Mode::Transfer);
}
}
