#include "Tide.h"

namespace tide {
namespace {
using R=Role;
using P=Pattern;
Pattern order(const Fighter& f,bool high){
    const int k=f.turn;
    switch(f.role){
    case R::Chainhand:return k%3==0?P::Charge:k%3==1?P::Sweep:P::Slash;
    case R::Sapper:return k%3==0?P::Rupture:k%3==1?P::Volley:high?P::Barrage:P::Focus;
    case R::Harrier:return k%3?P::Sickle:P::Charge;
    case R::Scribe:return k%3==0?P::Phantom:k%3==1?P::Tide:P::Rime;
    case R::Widow:return k%3==0?P::Dive:k%3==1?P::Slash:P::Wheel;
    case R::Drummer:return k%3==0?P::Quake:k%3==1?P::Sweep:P::Charge;
    case R::Mariner:{
        constexpr P anchors[]={P::Charge,P::Sweep,P::Slash,P::Charge,P::Wheel,P::Quake};
        if(f.phase==3&&k%4==2)return high?P::Tide:P::Corsair;
        return anchors[k%6];
    }
    case R::WardenBell:{
        constexpr P pairs[]={P::Charge,P::Hammer,P::Sweep,P::Rime,P::Dive,P::Wheel,P::Sickle,P::Orbit};
        return pairs[(k+f.aspect*3+f.phase)%8];
    }
    case R::Double:{
        constexpr P mirror[]={P::Sickle,P::Dive,P::Charge,P::Phantom,P::Wheel,P::Sweep};
        return mirror[k%6];
    }
    case R::Cantor:{
        constexpr P hymn[]={P::Orbit,P::Charge,P::Maw,P::Sweep,P::Tide,P::Slash,P::Hammer,P::Wheel};
        return hymn[(k+2*(f.phase-1))%8];
    }
    default:return P::Slash;
    }
}
float approachRange(P pattern,const Fighter& f){
    switch(pattern){
    case P::Slash:return f.lord()?4.1f:f.major()?3.65f:f.kind==Kind::Brute?3.02f:2.55f;
    case P::Sweep:return f.major()?4.42f:3.23f;
    case P::Wheel:return f.major()?4.66f:3.38f;
    case P::Charge:return 8.58f;
    case P::Sickle:return 3.02f;
    case P::Quake:return 6.57f;
    default:return 13.5f;
    }
}
}
void Game::bellBait(Fighter& f){
    f.phase++;f.stagger=0;f.broken=false;f.turn=0;
    f.dir=unit(hero.p-f.p);f.aim=hero.p;
    f.pattern=f.role==R::Mariner?P::Charge:order(f,sheet().high);
    f.act(Act::Windup,1.49f);f.variant=2;
    cue("roar");shake=.42f;
    if(f.role==R::Mariner)message(f.phase==2?L"主锚已松动  ·  把金线引向白桩，或在钟旁换潮":L"断链  ·  收锚后还会横扫，请留意脚下",3.1f);
    if(f.role==R::Double){message(L"自己踏入白镜出刀，再闪离落点。倒影将承受这一击。",3.3f);cue("glass");}
    if(f.role==R::Cantor){message(L"鸣钟换潮获得护盾，可抵消一次迟来的钟锤。",3.3f);cue("peal");}
    wave(f.p,0xffef8b5a,4.2f,.53f);
}
void Game::bellBlow(Fighter& f){
    const bool skipper=f.role==R::Mariner;
    if(f.pattern==P::Charge&&(skipper||f.role==R::Chainhand)){
        const V3 from=f.p;
        if(skipper&&f.phase>1){
            for(int k=0;k<4;k++){
                V3 pos=center()+catchPoint(k,sheet().high);
                V3 v=pos-from;
                float along=dot(v,f.dir);
                if(along<0||along>9.15f||length(v-f.dir*along)>1.82f)continue;
                wave(pos,0xff84fff5,3,.52f);cue("reeve");
                f.act(Act::Stun,2.25f);f.broken=true;f.stagger=0;
                message(sheet().high?L"浮船挡住了锚链  ·  可以追击":L"主锚卡在礁缝里  ·  可以追击",2.2f);
                return;
            }
        }
        float previousHP=hero.health;
        attackPattern(f);
        if(hero.health<previousHP&&playing()){
            move(hero,unit(from-hero.p)*std::max(0.f,length(from-hero.p)-1.8f));
            // The powder carrier primes its charge where the hook actually landed.
            if(!skipper)for(const auto& ally:mobs)if(ally.role==R::Sapper&&ally.health>0){
                warned(HazardKind::Pool,hero.p,{},2.43f,0,1.61f,32);break;
            }
        }
        if(skipper&&f.phase==3&&f.state==Act::Attack)
            warned(HazardKind::Beam,f.p-V3{12,0,0},{1,0,0},1.55f,24,1.26f,47);
        return;
    }
    if(f.pattern==P::Dive){
        if(wharfOpen(f,f.aim))f.p=f.aim;
        wave(f.p,0xff8fdbff,2.3f,.34f);
        warned(HazardKind::Pool,f.p,{},3.28f,0,.72f,f.lord()?49:32);
    }else attackPattern(f);
}
void Game::bellAI(Fighter& f,float dt){
    if(f.health<=0)return;
    if(f.shift>0){f.shift=std::max(0.f,f.shift-dt);f.moving=0;return;}
    f.elapsed+=dt;
    f.flash=std::max(0.f,f.flash-6*dt);f.cool=std::max(0.f,f.cool-dt);
    f.stagger=std::max(0.f,f.stagger-6*dt);f.moving=0;
    if(f.structure())return;
    if(f.major()&&(f.phase==1||(f.phase==2&&f.lord()))&&f.health<f.cap*(f.phase==2?.31f:f.lord()?.67f:.47f)){
        bellBait(f);return;
    }
    if(f.state==Act::Stun){
        if(f.elapsed>=f.duration){f.act(Act::Idle,1);f.broken=false;f.cool=.35f;}
        return;
    }
    V3 d=hero.p-f.p;float dist=length(d);
    V3 facing=dist>.001f?unit(d):V3{0,0,1};
    if(f.state==Act::Windup){
        if(f.pct()<(f.pattern==P::Charge?.37f:.56f)){f.dir=facing;f.aim=hero.p;}
        if(f.pct()>=1){
            f.act(Act::Attack,f.major()?.97f:.73f);cue(f.major()?"heavy":"swing");
        }
        return;
    }
    if(f.state==Act::Attack){
        if(!f.hit&&f.elapsed>=.084f){
            f.hit=true;bellBlow(f);
            if(f.state!=Act::Attack||!playing())return;
        }
        if(f.role!=R::Mariner&&f.role!=R::Chainhand&&f.pattern==P::Charge&&f.elapsed>.08f&&f.elapsed<.42f)move(f,f.dir*dt*19.5f);
        if(f.pct()>=1){
            f.act(Act::Idle,1);
            f.cool=f.major()?(f.phase==1?.5f:.29f):f.kind==Kind::Archer?1.07f:.62f;
            if(f.pattern==P::Charge&&f.role==R::Mariner)f.cool+=.53f;
        }
        return;
    }
    const float collision=f.major()?1.42f:1.02f;
    if(dist<collision&&hero.state!=Act::Dodge)move(f,-facing*(collision-dist)*.54f);
    f.dir=facing;
    auto next=order(f,sheet().high);
    const float reach=approachRange(next,f);
    if(dist<=reach&&f.cool<=0){
        f.turn++;f.pattern=next;f.aim=hero.p;
        f.variant=next==P::Wheel||next==P::Quake||int(next)>=int(P::Corsair)?2:next==P::Sweep||next==P::Sickle?1:0;
        float tell=next==P::Wheel?1.14f:next==P::Sickle?.72f:f.major()?1.09f:.93f;
        if(f.phase>1)tell*=.88f;
        if(next==P::Charge&&(f.role==R::Mariner||f.role==R::Chainhand))cue("drag");
        else if(f.role==R::Double)cue("glass");
        else if(f.role==R::Cantor)cue("peal");
        f.act(Act::Windup,tell);return;
    }
    V3 aim{};
    if(dist>reach*.83f)aim=facing;
    else if(f.kind==Kind::Archer&&dist<4.86f)aim=-facing;
    else if(dist>2.24f&&f.cool>0)aim=V3{-facing.z,0,facing.x}*(f.number%2?1.f:-1.f);
    else return;
    for(auto& other:mobs)if(&other!=&f&&other.health>0&&length(other.p-f.p)<1.9f)aim+=unit(f.p-other.p)*.62f;
    f.moving=1;
    float speed=f.role==R::Harrier?5.02f:f.major()?4.05f:f.kind==Kind::Brute?2.8f:3.44f;
    move(f,unit(aim)*speed*dt);
}
}
