#include "Tide.h"

namespace tide {
bool Game::attend()const{
    return save.house.friendId!=0&&!aboard()&&!watching()&&!afloat()&&!practicing()&&
        hero.health>0&&!delve.flying();
}
float Game::petRadius()const{
    const bool gilt=save.house.tuned(save.house.friendId);
    switch(Pet(save.house.friendId)){
    case Pet::Moth:return gilt?5.f:3.33f;
    case Pet::Doe:return 3.4f;
    case Pet::Carp:return 2.15f;
    case Pet::Crab:return gilt?8.65f:5.05f;
    case Pet::Heron:return 4.1f;
    case Pet::Ray:return 4.45f;
    case Pet::Calf:return 5.6f;
    default:return 1.35f;
    }
}
void Game::helpPet(Pet signal){
    if(save.house.friendId!=int(signal)||!attend()||!playing()||pet.cooldown>0||pet.remaining>0)return;
    const bool gilt=save.house.tuned(save.house.friendId);
    pet.room=stage();pet.origin=hero.p;pet.facing=hero.dir;
    pet.pulse=.47f;pet.charges=1;
    switch(signal){
    case Pet::Gull:
        pet.remaining=.24f;pet.cooldown=5.4f;pet.charges=gilt?2:1;break;
    case Pet::Moth:
        pet.remaining=.69f;pet.cooldown=4.8f;break;
    case Pet::Doe:
        pet.remaining=gilt?6.f:4.f;pet.cooldown=8;break;
    case Pet::Carp:
        pet.remaining=4;pet.charges=gilt?3:1;pet.cooldown=8.5f;break;
    case Pet::Crab:
        pet.remaining=.37f;pet.cooldown=5.2f;break;
    case Pet::Heron:
        pet.remaining=.52f;pet.cooldown=4.6f;break;
    case Pet::Ray:{
        pet.remaining=1.08f;pet.cooldown=4.5f;
        int most=0;
        for(const auto& e:mobs){
            if(e.health<=0||!e.alert||length(e.p-hero.p)>9.5f)continue;
            int cnt=int(&e==((locked>=0&&locked<int(mobs.size()))?&mobs[locked]:nullptr));
            for(const auto& j:mobs)if(j.health>0&&j.alert&&length(j.p-e.p)<=petRadius())cnt+=2;
            if(cnt>most){most=cnt;pet.origin=e.p;}
        }
        break;
    }
    case Pet::Calf:
        pet.remaining=2.f;pet.cooldown=46.f;inv=std::max(inv,2.f);
        for(auto& s:shots)if(!s.friendly&&length(s.p-hero.p)<petRadius())s.life=0;
        if(gilt){hero.health=std::min(hero.cap,hero.health+rally);rally=rallyLeft=0;}
        ++pet.contacts;wave(hero.p,0xff8ef8ff,petRadius(),.47f);cue("glass");break;
    default:return;
    }
    ++pet.activations;
}
// Resolve echoes only between simulated input and AI. In particular, never
// change the projectile list or attack a creature while hurt() is iterating.
void Game::petStep(float dt){
    if(!attend())return;
    pet.cooldown=std::max(0.f,pet.cooldown-dt);
    pet.pulse=std::max(0.f,pet.pulse-dt);
    if(pet.remaining<=0)return;
    if(pet.room!=stage()){pet.remaining=pet.pulse=0;return;}
    const Pet type=Pet(save.house.friendId);
    const bool gilt=save.house.tuned(save.house.friendId);
    const float radius=petRadius();
    float stepTime=std::min(dt,pet.remaining);
    pet.remaining=std::max(0.f,pet.remaining-dt);
    if(type==Pet::Calf)return;
    if(type==Pet::Doe){
        if(length(pet.origin-hero.p)<=radius){
            hero.health=std::min(hero.cap,hero.health+9.f*stepTime);
            if(gilt)stamina=std::min(maxStamina(),stamina+19.f*stepTime);
            if(pet.charges){++pet.contacts;pet.charges=0;}
        }
        return;
    }
    if(type==Pet::Carp){
        for(auto& s:shots)if(s.life>0&&!s.friendly&&length(s.p-hero.p)<=radius&&dot(s.velocity,hero.p-s.p)>0){
            s.friendly=true;s.velocity=-s.velocity*1.35f;s.life=1.85f;s.damage=below()?125:86;
            cue("glass");wave(s.p,0xffa9edff,.86f,.21f);
            pet.pulse=.27f;++pet.contacts;
            if(--pet.charges==0){pet.remaining=0;break;}
        }
        return;
    }
    if(pet.remaining>0)return;
    const Color hue=legend(save.house.friendId).light;
    if(type==Pet::Gull){
        // Only wake targets already in the fight. Do not consume the
        // player's parry execution window on the return strike.
        Fighter* pick=nullptr;
        float best=0;
        bool away=pet.charges==(gilt?2:1);
        for(auto& e:mobs){
            float d=length(e.p-hero.p);
            if(e.health<=0||!e.alert||d>13.8f||e.structure())continue;
            float weight=away?d+.1f:14.f-d;
            if(weight>best){pick=&e;best=weight;}
        }
        if(!pick)return;
        pet.origin=pick->p;pet.pulse=.31f;
        wave(pick->p,hue,1.4f,.27f);
        strike(*pick,away?34.f:21.f,away?38.f:16.f,unit(pick->p-hero.p),true);
        ++pet.contacts;if(--pet.charges>0)pet.remaining=.48f;
        return;
    }
    if(type==Pet::Ray)
        for(auto& s:shots)if(!s.friendly&&length(s.p-pet.origin)<radius)s.life=0;
    if(type==Pet::Crab){
        for(int i=1;i<4;i++)wave(pet.origin+pet.facing*(radius*i/3.f),hue,1.4f,.3f);
    }else wave(pet.origin,hue,radius,.35f);
    pet.pulse=.27f;
    cue(type==Pet::Crab?"heavy":type==Pet::Heron?"fan":"peal");
    bool hit=false;
    for(auto& e:mobs){
        if(!e.alert||e.health<=0)continue;
        auto delta=e.p-pet.origin;
        if(length(delta)>radius+(e.kind==Kind::Boss?.75f:0.f))continue;
        if(type==Pet::Crab&&(dot(pet.facing,delta)<-.35f||std::abs(cross(pet.facing,delta).y)>1.83f))continue;
        if(type==Pet::Heron&&!gilt&&dot(delta,pet.facing)<-.15f)continue;
        float damage=type==Pet::Moth?46.f:type==Pet::Crab?37.f:type==Pet::Heron?59.f:64.f;
        float poise=type==Pet::Crab?86.f:type==Pet::Moth&&gilt?74.f:32.f;
        strike(e,damage,poise,unit(delta),true);hit=true;
        ++pet.contacts;
        if(!playing())return;
    }
    if(hit&&type==Pet::Ray&&gilt)spirit=std::min(100.f,spirit+25.f);
}
}
