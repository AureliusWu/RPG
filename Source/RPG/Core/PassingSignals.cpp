#include "Tide.h"

namespace tide {
void Game::passingBeam(float dt){
    auto& r=train;
    if(r.job()==Freight::Light)return;
    if(r.beam==0){
        r.wait-=dt;
        if(r.wait>0)return;
        r.beam=railSide(hero.p);
        if(r.driver()&&r.sequence>0&&r.hazards%3==1)r.beam=-r.beam;
        ++r.hazards;
        r.duration=r.job()==Freight::Thunder?1.46f:r.job()==Freight::Pursuit?1.27f:
            r.driver()&&r.sequence>=1?1.52f:1.94f;
        if(save.trip.gentle)r.duration+=.62f;
        r.alarm=r.duration;cue("warning");return;
    }
    r.alarm-=dt;
    if(r.alarm>.0f)return;
    int side=r.beam;
    const bool over=r.marked(railSide(hero.p),hero.p.x)&&!r.commuting();
    r.beam=0;r.alarm=0;r.flare=.286f;r.burn=side;
    r.wait=r.job()==Freight::Thunder?1.23f:r.driver()?2.08f:3.35f;
    cue("drag");shake=.244f;
    if(over)hurt(nullptr,r.driver()?58:34,hero.p-V3{.81f,0,0},false);
    if(!playing())return;
    for(auto& foe:mobs){
        if(foe.health<=0||railSide(foe.p)!=side)continue;
        float power=r.recent>0?228.f:113.f;
        if(foe.role==Role::Bulwark){foe.shield=0;power*=1.55f;}
        strike(foe,power,193.f,{1,0,0},true);
        ++r.broken;
        if(foe.health>0&&foe.broken)foe.duration=std::max(1.26f,foe.duration);
    }
}
void Game::driverAI(Fighter& f,float dt){
    auto& r=train;
    if(f.health<=0){f.elapsed+=dt;return;}
    if(f.major()&&r.driver()){
        // At the signal the driver seals the line and retreats to the
        // other train. Either a boarding leap or three direct hits can
        // shear the seal. The same rail never has a hidden damaging beam.
        if(f.phase==1&&f.health<=f.cap*.561f){
            r.sequence=1;r.catchCount=0;
            wave(f.p,0xffffb347,2.164f,.37f);
            f.p=r.landing(f.p);f.home=f.p;
            f.dir=unit(hero.p-f.p);
            f.phase=2;f.stagger=0;f.broken=false;f.shield=15;
            f.act(Act::Idle,1);f.cool=.94f;f.turn=0;
            r.beam=0;r.wait=.26f;r.orderTime=0;
            shots.clear();run.dangers.clear();
            cue("roar");wave(f.p,0xffff7342,3.22f,.4f);
            message(bindLabel(10)+L"   追上车掌截令   ·   或直击三次破令",2.8f);return;
        }
        // Resolve the challenge if a heavy hit or ranged skill was used
        // instead of grappling across.
        if(r.sequence==1&&r.catchCount>=3){
            r.sequence=2;f.shield=0;f.broken=true;
            f.act(Act::Stun,1.44f);cue("break");return;
        }
    }
    // On the first signal in each phase the conductor draws a different
    // route across the roofs. The spell is interruptible until release.
    if(f.major()&&r.driver()&&f.state==Act::Idle&&f.cool<=0&&f.turn%4==0&&r.sequence!=1){
        f.dir=unit(hero.p-f.p);f.aim=hero.p;f.variant=2;
        f.pattern=Pattern::Dispatch;
        ++f.turn;
        r.negative=hero.p;
        r.negative.z=railSide(hero.p)*trackGap;
        r.orderTime=1.61f;f.act(Act::Windup,f.phase==1?1.24f:1.01f);cue("cast");
    }
    if(r.job()==Freight::Pursuit&&f.state==Act::Idle&&f.shift<=0&&
        railSide(f.p)!=railSide(hero.p)&&!r.commuting()&&r.age>1.67f+f.number*.51f){
        wave(f.p,0xffff963a,1.44f,.43f);
        f.p=r.landing(f.p);f.home=f.p;f.shift=4.98f;f.cool=.52f;
        wave(f.p,0xffff963a,1.62f,.43f);cue("reeve");return;
    }
    if(f.state==Act::Idle&&f.cool<=0&&railSide(f.p)!=railSide(hero.p)&&
       (f.major()||f.role==Role::Fencer||f.role==Role::Lancer||f.role==Role::Bulwark)){
        // An assailant stranded on the other train covers the gap with
        // warning shots. Parry them back or cross beneath them.
        f.dir=unit(hero.p-f.p);f.aim=hero.p;f.variant=0;
        f.pattern=f.major()&&r.sequence>0&&f.turn%2?Pattern::Barrage:Pattern::Volley;
        ++f.turn;f.act(Act::Windup,f.major()?1.11f:1.24f);
    }
    marineAI(f,dt);
}
}
