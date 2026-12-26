#include "Tide.h"
namespace tide {
namespace {
Pattern dominant(int aspect){
    return static_cast<Pattern>(int(Pattern::Corsair)+std::clamp(aspect-1,0,7));
}
Pattern sequence(const Fighter& f,int i,int site){
    const int node=std::max(0,site);
    const bool rage=f.phase>=2;
    using P=Pattern;
    static constexpr P cycles[8][6]={
        {P::Slash, P::Charge,P::Corsair,P::Sweep,P::Quake,P::Corsair},
        {P::Volley,P::Tide,P::Dive,P::Slash,P::Barrage,P::Tide},
        {P::Charge,P::Bloom,P::Sweep,P::Dive,P::Wheel,P::Bloom},
        {P::Slash,P::Rime,P::Charge,P::Rime,P::Sickle,P::Sweep},
        {P::Sweep,P::Quake,P::Hammer,P::Charge,P::Wheel,P::Hammer},
        {P::Sickle,P::Dive,P::Phantom,P::Barrage,P::Slash,P::Phantom},
        {P::Focus,P::Orbit,P::Barrage,P::Dive,P::Orbit,P::Wheel},
        {P::Charge,P::Maw,P::Sweep,P::Bloom,P::Maw,P::Quake}
    };
    switch(f.role){
    case Role::Lancer:return i%3==0?P::Charge:i%3==1?P::Slash:P::Sickle;
    case Role::Fencer:return i%3==0?P::Sickle:i%3==1?P::Sweep:P::Charge;
    case Role::Bulwark:return i%3==0?P::Sweep:i%3==1?P::Wheel:P::Quake;
    case Role::Bellkeeper:return i%2?P::Barrage:P::Rupture;
    case Role::Seer:return i%3==0?P::Rupture:i%3==1?P::Focus:P::Volley;
    case Role::Gun:return P::Volley;
    case Role::Cannoneer:return i%2?P::Cones:P::Volley;
    case Role::Warden:
        if(i%4==2||((node==Secret||rage)&&i%4==0))return dominant((f.aspect+node+i/4)%8+1);
        return cycles[(f.aspect+node)%8][(i+node+(rage?2:0))%6];
    case Role::Beast:
        if(f.phase==3&&i%4==0)return dominant(f.aspect);
        return cycles[f.aspect-1][(i+(rage?2:0))%6];
    case Role::Regent:{
        constexpr P king[]={P::Slash,P::Charge,P::Wheel,P::Sweep,P::Quake,P::Dive};
        if(i%2||f.phase==3)return dominant((i/2+3*(f.phase-1))%8+1);
        return king[(i/2+f.phase-1)%6];
    }
    default:return P::Slash;
    }
}
float trigger(const Fighter& e,Pattern p){
    switch(p){
    case Pattern::Slash:return e.major()?4.15f:2.52f;
    case Pattern::Sweep:return e.major()?4.2f:3.15f;
    case Pattern::Wheel:return e.major()?5.1f:3.6f;
    case Pattern::Charge:return 8.4f;
    case Pattern::Sickle:return 3.12f;
    case Pattern::Quake:return 5.8f;
    default:return e.structure()?27.f:14.5f;
    }
}
}
void Game::marineAI(Fighter& f,float dt){
    f.elapsed+=dt;
    if(f.health<=0)return;
    f.flash=std::max(0.f,f.flash-6*dt);
    f.shield=std::max(0.f,f.shield-dt);
    f.shift=std::max(0.f,f.shift-dt);
    f.cool=std::max(0.f,f.cool-dt);
    f.stagger=std::max(0.f,f.stagger-5*dt);
    if(f.role==Role::Anchor)return;
    if(f.role==Role::Regent&&!arena)return;
    f.alert=true;f.moving=0;
    const V3 v=hero.p-f.p;float d=length(v);
    V3 dir=d>.001f?unit(v):V3{0,0,1};
    if(!f.structure()&&d<(f.major()?1.52f:1.02f)&&hero.state!=Act::Dodge){
        float gap=(f.major()?1.52f:1.02f)-d;
        move(hero,dir*(gap*.52f));move(f,-dir*(gap*.48f));
    }
    if(f.major()&&f.phase<3){
        float threshold=f.phase==1?(f.lord()?.68f:.49f):f.lord()?.31f:0.f;
        if(f.health<=f.cap*threshold){seaChange(f);return;}
    }
    if(f.state==Act::Stun){
        if(f.pct()>=1){f.act(Act::Idle,1);f.broken=false;f.cool=.26f;}
        return;
    }
    if(f.state==Act::Windup){
        if(f.pct()<.54f){f.dir=dir;f.aim=hero.p;}
        if(f.pct()>=1.f){
            f.act(Act::Attack,f.pattern==Pattern::Charge?.82f:f.major()?.87f:.68f);
            cue(f.major()||f.role==Role::Bulwark?"heavy":"swing");
        }
        return;
    }
    if(f.state==Act::Attack){
        if(!f.hit&&f.elapsed>=.084f){
            f.hit=true;attackPattern(f);
            if(f.state!=Act::Attack||!playing())return;
        }
        if(f.pattern==Pattern::Charge&&f.elapsed>.08f&&f.elapsed<.44f)move(f,f.dir*(dt*20.f));
        if(f.pct()>=1){
            f.act(Act::Idle,1);
            f.cool=f.major()?(f.phase>1?.27f:.43f):f.structure()?.66f:f.kind==Kind::Archer?.82f:.52f;
            if(f.major()&&int(f.pattern)>=int(Pattern::Corsair))f.cool+=.68f;
            if(f.role==Role::Bulwark)f.shield=1.9f;
        }
        return;
    }
    f.dir=dir;
    if(f.structure())f.cool=std::min(f.cool,1.25f);
    Pattern next=sequence(f,f.turn,run.site);
    if(f.cool<=0&&d<=trigger(f,next)){
        f.pattern=next;f.turn++;f.aim=hero.p;
        f.variant=next==Pattern::Wheel||next==Pattern::Quake||int(next)>=int(Pattern::Corsair)?2:
                  next==Pattern::Sweep||next==Pattern::Sickle?1:0;
        float prep=next==Pattern::Wheel?1.1f:next==Pattern::Charge?.91f:next==Pattern::Sickle?.74f:
                    f.major()?1.05f:f.role==Role::Bulwark?1.11f:.87f;
        if(f.phase>=2)prep*=.88f;
        f.act(Act::Windup,prep);
        return;
    }
    if(f.structure())return;
    if(f.role==Role::Bellkeeper&&d<4.15f&&f.shift<=0){
        V3 far=chart(land()).sites[run.site];
        V3 away=unit(far-hero.p);
        V3 to=far+(length(away)<.5f?V3{0,0,1}:away)*6.35f;
        if(length(to-f.p)>4.2f){
            wave(f.p,0xffa791ff,1.25f,.41f);f.p=to;
            f.shift=5.25f;f.cool=.68f;
            wave(f.p,0xffa791ff,1.45f,.41f);cue("cast");return;
        }
    }
    V3 toward{};
    if(d>trigger(f,next)*.82f)toward=dir;
    else if(f.kind==Kind::Archer&&d<4.4f)toward=-dir;
    else if(f.cool>0&&f.major()&&d>2.55f)toward=V3{dir.z,0,-dir.x}*(f.turn%2?1.f:-1.f);
    else return;
    // Spread a group into a flank before it attacks, rather than stacking.
    for(const auto& other:mobs){
        if(&other==&f||other.health<=0)continue;
        V3 a=f.p-other.p;
        if(length(a)<1.6f)toward+=unit(a)*.6f;
    }
    float speed=f.role==Role::Fencer?4.4f:f.major()?3.9f:f.kind==Kind::Brute?2.55f:3.32f;
    f.moving=1;move(f,unit(toward)*(dt*speed));
}
}
