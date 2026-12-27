#include "Impact.h"

namespace tide {
namespace {
V3 rayAt(float angle){return {std::sin(angle),0,std::cos(angle)};}
void saveStar(Game& g,Cinder& star,bool perfect){
    auto& w=g.watch;
    if(star.life<=0)return;
    w.score++;w.links++;star.life=0;
    g.wave(star.p,0xff84f7dd,1.54f,.44f);g.particles(star.p,0xffabfef0,13,2.29f);
    g.cue(perfect?"parry":"pickup");
    g.stamina=std::min(g.maxStamina(),g.stamina+(perfect?50.f:24.f));
    g.spirit=std::min(100.f,g.spirit+(perfect?35.f:13.f));
    if(perfect)g.hero.health=std::min(g.hero.cap,g.hero.health+17);
}
}
void Game::watchDeflect(){
    auto& w=watch;
    if(w.duty()!=Duty::Defend)return;
    const bool guard=hero.state==Act::Parry;
    float reach=hero.state==Act::Skill?6.3f:w.castingRange()+(hero.state==Act::Heavy?.7f:0);
    for(auto& star:w.cinders){
        if(star.life<=0)continue;
        if(guard?length(star.p-hero.p)<3.35f:w.covered(hero.p,star.p,reach))saveStar(*this,star,guard);
    }
}
void Game::watchDefense(float dt){
    auto& w=watch;
    if(w.score>=w.goal())return;
    if(w.issued<w.goal()&&(w.spray-=dt)<=0){
        int num=w.issued++;
        w.spray=(w.harsh?.91f:1.19f)+.19f*((w.chapter+num*7)%3);
        bool swerving=w.chapter>1&&num%3==2;
        float at=w.chapter*1.17f+w.round*.77f+num*2.31f;
        float life=w.harsh?2.28f:3.37f;
        V3 start=rayAt(at)*11.33f;
        w.cinders.push_back({start,start,life,life,swerving});
        cue("pawl");wave(start,0xffef7f59,1.27f,.34f);
    }
    for(auto& star:w.cinders){
        if(star.life<=0)continue;
        star.life-=dt;
        float t=std::clamp(1.f-star.life/star.duration,0.f,1.f);
        V3 right=unit({star.from.z,0,-star.from.x});
        star.p=star.from*(1-t)+(star.split?right*(2.85f*std::sin(t*3.14159f)):V3{});
        if(star.life>0&&hero.state==Act::Parry&&hero.elapsed<.255f&&length(hero.p-star.p)<2.5f){
            saveStar(*this,star,true);hero.act(Act::Idle,1);inv=.51f;parryGlow=.53f;continue;
        }
        if(star.life<=0){
            wave({},0xffff562e,2.14f,.48f);cue("warning");
            w.score++;w.missed++;--w.hearts;
            if(!w.hearts){
                review.last={};review.last.kind=Threat::Extinguish;
                watchFinish(false);return;
            }
        }
    }
    std::erase_if(w.cinders,[](const Cinder& star){return star.life<=0;});
}
void Game::watchWeather(float dt){
    auto& w=watch;
    if(w.duty()==Duty::Leviathan)return;
    if((w.storm-=dt)>0)return;
    const int type=w.task().weather;
    w.storm=w.harsh?3.6f:5.3f+.28f*(w.chapter%3);
    float angle=w.chapter*.62f+(w.rot++)*1.182f;
    V3 axis=rayAt(angle);
    if(type==1)warned(HazardKind::Pool,hero.p,{},3.09f,0,1.66f,37,.23f);
    if(type==2){
        V3 center=(w.rot%2)?hero.p:V3{};
        warned(HazardKind::Beam,center-axis*14,axis,1.38f,28,1.63f,36);
        if(w.chapter>=2)warned(HazardKind::Halo,{}, {},9.65f,5.41f,2.64f,40);
    }
    if(type==3){
        warned(HazardKind::Spokes,{},axis,1.28f,14,1.93f,39);
        if(w.rot%2)warned(HazardKind::Spokes,{},rayAt(angle+.69f),1.21f,14,2.81f,38);
    }
    if(type==4){
        for(int i=-1;i<=1;i++){
            V3 p=rayAt(angle+i*1.97f)*5.12f;
            warned(HazardKind::Pool,p,{},3.29f,0,1.76f+.37f*i,41,.21f);
        }
        if(w.hasShade)warned(HazardKind::Pool,w.shade,{},2.59f,0,2.41f,34,.35f);
    }
    if(w.harsh)warned(HazardKind::Pool,hero.p,{},2.64f,0,2.73f,36,.2f);
}
void Game::whaleAI(Fighter& f,float dt){
    if(f.health<=0)return;
    auto& w=watch;
    f.elapsed+=dt;
    f.cool=std::max(0.f,f.cool-dt);f.flash=std::max(0.f,f.flash-dt*4.2f);
    f.stagger=std::max(0.f,f.stagger-dt*4);f.moving=0;
    if(f.phase<3&&f.health<=f.cap*(f.phase==1?.666f:.30f)){
        f.phase++;f.turn=0;f.act(Act::Idle,1);f.cool=.88f;f.broken=false;f.stagger=0;
        w.wards=f.phase-1+(w.harsh?1:0);w.rot=f.phase;w.storm=2.14f;
        f.p={0,0,-6.41f};f.dir={0,0,1};
        watchTarget();shots.clear();run.dangers.clear();
        inv=1.07f;wave(f.p,0xff7bffea,6.46f,.62f);cue("roar");
        message(f.phase==2?L"鲸腹被赤索锁住   ·   灯线穿过绳结，出刀":L"最后的锁   ·   割断所有绳结，再向灯芯进攻",2.47f);
        return;
    }
    V3 to=hero.p-f.p;
    float gap=length(to);
    V3 facing=gap>.01f?unit(to):V3{0,0,1};
    if(w.wards>0){
        f.dir=facing;
        if((w.storm-=dt)<=0){
            w.storm=w.harsh?2.8f:3.79f;
            warned(HazardKind::Pool,hero.p,{},2.83f,0,1.54f,34);
            if(f.phase==3){
                V3 line=rayAt(w.timer*.71f);
                warned(HazardKind::Beam,w.target-line*15,line,1.34f,30,2.02f,39);
            }
            cue("drag");
        }
        return;
    }
    if(f.state==Act::Stun){
        if(f.elapsed>=f.duration){f.act(Act::Idle,1);f.broken=false;f.cool=.49f;}
        return;
    }
    if(f.state==Act::Windup){
        if(f.pct()<.42f){f.dir=facing;f.aim=hero.p;}
        if(f.pct()>=1){f.act(Act::Attack,.91f);cue("heavy");}
        return;
    }
    if(f.state==Act::Attack){
        if(!f.hit&&f.elapsed>=contactDelay(f)){
            f.hit=true;attackPattern(f);
            if(f.state!=Act::Attack||!playing())return;
            if(w.harsh&&w.hasShade&&f.turn%2)warned(HazardKind::Pool,w.shade,{},2.9f,0,1.67f,39);
        }
        if(f.pattern==Pattern::Charge&&f.elapsed>.08f&&f.elapsed<.42f)move(f,f.dir*(dt*21.51f));
        if(f.elapsed>=f.duration){f.act(Act::Idle,1);f.cool=f.phase>1?.51f:.8f;}
        return;
    }
    using P=Pattern;
    constexpr P order[][7]={
        {P::Charge,P::Sweep,P::Tide,P::Slash,P::Wheel,P::Quake,P::Charge},
        {P::Maw,P::Sickle,P::Charge,P::Orbit,P::Sweep,P::Tide,P::Slash},
        {P::Charge,P::Rime,P::Sweep,P::Maw,P::Slash,P::Wheel,P::Orbit}
    };
    P next=order[f.phase-1][f.turn%7];
    const float reach=next==P::Charge?8.74f:next==P::Sickle?3.03f:next==P::Sweep||next==P::Slash?4.37f:
                      next==P::Wheel?5.f:next==P::Quake?6.3f:22.f;
    if(gap<1.87f&&hero.state!=Act::Dodge)move(f,-facing*(1.87f-gap)*.41f);
    f.dir=facing;
    if(gap>reach){
        f.moving=1;move(f,facing*dt*(f.phase>1?4.51f:3.39f));return;
    }
    if(f.cool>0)return;
    f.pattern=next;f.aim=hero.p;f.turn++;
    f.variant=next==P::Charge?0:next==P::Sweep||next==P::Sickle?1:2;
    float prep=next==P::Sickle?.77f:next==P::Charge?1.03f:1.25f;
    f.act(Act::Windup,prep*(f.phase==3?.87f:1.f));
    cue(next==P::Charge?"drag":next==P::Maw?"roar":"peal");
}
}
