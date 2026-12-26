#include "../Source/RPG/Core/Impact.h"
namespace {
void impactSpec(){
    Game g;
    choose(g,0);
    g.hero.p={};
    auto warning=[&](Fighter f,V3 at){
        f.act(Act::Windup,.91f);f.elapsed=.83f;f.alert=true;
        f.dir={0,0,1};f.p={};g.hero.p=at;
        return counterFor(g,f);
    };
    Fighter e;e.kind=Kind::Guard;
    VERIFY(warning(e,{0,0,2.34f})==Counter::Reflect);
    VERIFY(warning(e,{0,0,2.38f})==Counter::NoAction);
    VERIFY(warning(e,{1.95f,0,-.5f})==Counter::NoAction);
    e.variant=1;
    VERIFY(warning(e,{1.95f,0,-.5f})==Counter::Reflect);
    e.kind=Kind::Boss;e.variant=2;
    VERIFY(warning(e,{0,0,-5.5f})==Counter::Dodge);
    VERIFY(warning(e,{0,0,-5.7f})==Counter::NoAction);
    e.kind=Kind::Archer;
    VERIFY(warning(e,{0,0,1})==Counter::NoAction);
    // Test warning/collision equivalence, with the source on either side
    // and with a parry held when a red wheel is about to hit.
    int pairs=0;
    for(auto role:{Role::Harrier,Role::WardenBell,Role::Cantor})
    for(auto pattern:{Pattern::Charge,Pattern::Slash,Pattern::Sickle,Pattern::Sweep,Pattern::Wheel})
    for(int x=-6;x<=6;x++)for(int z=-6;z<=10;z++){
        e=Fighter{};e.role=role;e.pattern=pattern;e.kind=Kind::Guard;
        e.p={};e.dir={0,0,1};e.alert=true;e.act(Act::Attack,.97f);e.elapsed=.07f;
        g.hero=Fighter{};g.hero.p={x*.94f,0,z*.97f};g.inv=0;
        g.run.dangers.clear();g.effects.clear();g.sounds.clear();
        Counter prediction=counterFor(g,e);
        g.attackPattern(e);
        VERIFY((prediction!=Counter::NoAction)==(g.hero.health<g.hero.cap));
        g.inv=0;g.hero=Fighter{};g.hero.p={x*.94f,0,z*.97f};g.hero.act(Act::Parry,.52f);
        g.attackPattern(e);
        VERIFY((prediction==Counter::Dodge)==(g.hero.health<g.hero.cap));
        VERIFY((prediction==Counter::Reflect)==e.broken);
        ++pairs;
    }
    Game hook=inCity(Breakwater);
    hook.hero.p=hook.reachMap().ports[7].pos();tick(hook);
    auto& boss=hook.mobs[0];boss.phase=2;boss.pattern=Pattern::Charge;
    boss.p=hook.center();boss.dir=unit(catchPoint(1,false));
    boss.act(Act::Windup,1);boss.elapsed=.95f;
    hook.hero.p=hook.center()+boss.dir*5.f;
    hook.sheet().high=false;
    VERIFY(blockedAnchor(hook,boss,false)==1&&counterFor(hook,boss)==Counter::NoAction);
    hook.echo.shift=.08f;VERIFY(contactTide(hook,boss));
    VERIFY(blockedAnchor(hook,boss,true)<0&&counterFor(hook,boss)==Counter::Reflect);
    hook.echo.shift=.34f;VERIFY(!contactTide(hook,boss)&&counterFor(hook,boss)==Counter::NoAction);
    std::printf("Impact: %d warning/strike/parry pairs, wide prologue swings, burst and moving tide cover passed.\n",pairs);
}
}
