#pragma once
#include "Tide.h"

namespace tide {
// Keep the floor stencil, HUD and contact tests on the same geometry.
// Guards in the original keep use variants and attack fractions. Later
// enemies use named patterns and a fixed delay after their wind-up.
enum class Footprint { NoContact, Arc, Line, Burst };
struct AttackArea {
    Footprint form=Footprint::NoContact;
    float radius=0,cosine=0;
    bool classic=false;
    static constexpr float rear=.55f;
    static constexpr float width=1.34f;
    bool blockable()const{return form==Footprint::Arc||form==Footprint::Line;}
    bool covers(V3 dir,V3 delta)const{
        if(form==Footprint::NoContact)return false;
        if(form==Footprint::Line){
            float along=dot(dir,delta);
            return along>=-rear&&along<=radius&&std::abs(dot({dir.z,0,-dir.x},delta))<width;
        }
        float range=length(delta);
        if(classic?range>=radius:range>radius)return false;
        if(form==Footprint::Burst)return true;
        float facing=dot(dir,unit(delta));
        return classic?facing>cosine:facing>=cosine;
    }
};
inline AttackArea reachOf(const Fighter& f){
    using Shape=Footprint;
    if(f.role==Role::Normal){
        if(f.kind==Kind::Archer||f.kind==Kind::Hero)return {};
        if(f.kind==Kind::Boss&&f.variant==2)return {Shape::Burst,5.6f,-1.f,true};
        return {Shape::Arc,f.kind==Kind::Boss?4.f:f.kind==Kind::Brute?3.3f:2.35f,f.variant==1?-.3f:.13f,true};
    }
    switch(f.pattern){
    case Pattern::Slash:return {Shape::Arc,f.lord()?4.6f:f.major()?4.f:f.kind==Kind::Brute?3.5f:2.8f,.06f};
    case Pattern::Sweep:return {Shape::Arc,f.major()?4.75f:3.5f,-.62f};
    case Pattern::Charge:return {Shape::Line,9.f};
    case Pattern::Wheel:return {Shape::Burst,f.major()?5.2f:3.75f,-1.f};
    case Pattern::Sickle:return {Shape::Arc,3.25f,-.36f};
    default:return {};
    }
}
inline float contactDelay(const Fighter& f){
    if(f.role!=Role::Normal)return .084f;
    const float lengthSec=f.kind==Kind::Boss?.86f:f.kind==Kind::Brute?.95f:.69f;
    return lengthSec*.12f;
}
inline float impactIn(const Fighter& f){
    return (f.state==Act::Windup?f.duration:0.f)-f.elapsed+contactDelay(f)+std::max(0.f,f.shift);
}
inline int blockedAnchor(const Game& game,const Fighter& f,bool high){
    if(f.role!=Role::Mariner||f.pattern!=Pattern::Charge||f.phase<2||game.echo.active<0)return -1;
    float closest=9.15f;
    int chosen=-1;
    for(int i=0;i<4;++i){
        V3 gap=game.center()+catchPoint(i,high)-f.p;
        float along=dot(gap,f.dir);
        if(along<0||along>closest||length(gap-f.dir*along)>1.82f)continue;
        chosen=i;closest=along;
    }
    return chosen;
}
inline bool contactTide(const Game& game,const Fighter& f){
    if(game.echo.shift>0&&game.echo.shift<=impactIn(f))return !game.sheet().high;
    return game.sheet().high;
}
enum class Counter { NoAction, Reflect, Dodge };
inline Counter counterFor(const Game& g,const Fighter& f){
    if(f.health<=0||!f.alert||(f.state!=Act::Windup&&(f.state!=Act::Attack||f.hit)))return Counter::NoAction;
    const auto zone=reachOf(f);
    if(impactIn(f)>(zone.blockable()?.219f:.28f)||!zone.covers(f.dir,g.hero.p-f.p))return Counter::NoAction;
    if(f.role==Role::Mariner&&blockedAnchor(g,f,contactTide(g,f))>=0)return Counter::NoAction;
    return zone.blockable()?Counter::Reflect:Counter::Dodge;
}
}
