#include "Tide.h"
namespace tide {
namespace {
constexpr float pi=3.141592654f;
V3 azimuth(float angle){return {std::sin(angle),0,std::cos(angle)};}
constexpr const wchar_t* dutyLabel[]={L"合灯    ·    两个人，两枚灯印",L"断索    ·    灯线穿过绳结时出刀",
    L"拾星    ·    别让落星沉进井心",L"换班    ·    与灯影夹击守军",L"解缚    ·    鲸背上的最后一道锁"};
bool clearSea(const Game& g){
    for(const auto& mob:g.mobs)if(mob.health>0)return false;
    return true;
}
}
void Game::watchPatrol(int pattern){
    if(!pattern)return;
    using R=Role;
    constexpr R group[9][3]={
        {R::Lancer,R::Normal,R::Normal},{R::Fencer,R::Lancer,R::Normal},
        {R::Cannoneer,R::Fencer,R::Normal},{R::Lancer,R::Seer,R::Normal},
        {R::Bulwark,R::Lancer,R::Normal},{R::Seer,R::Fencer,R::Fencer},
        {R::Cannoneer,R::Bulwark,R::Lancer},{R::Warden,R::Fencer,R::Normal},
        {R::Warden,R::Cannoneer,R::Seer}
    };
    const int bank=(pattern-1)%9;
    auto add=[&](Role role,int k){
        float a=(watch.chapter+1)*.87f+watch.round*1.35f+watch.score*.72f+k*2.12f;
        V3 p=azimuth(a)*9.38f;
        if(length(p-hero.p)<4)p=azimuth(a+.79f)*9.93f;
        Fighter f;f.role=role;
        f.home=f.p=p;f.dir=unit(hero.p-f.p);f.alert=true;f.cool=1.14f+k*.7f;
        f.aspect=1+(watch.chapter+2*k+watch.round)%8;
        f.number=int(mobs.size());
        f.kind=role==R::Cannoneer||role==R::Seer?Kind::Archer:
               role==R::Bulwark||role==R::Warden?Kind::Brute:Kind::Guard;
        float life=role==R::Warden?1150.f:role==R::Bulwark?516.f:f.kind==Kind::Archer?302.f:372.f;
        f.cap=f.health=std::round(life*(1+.22f*(save.cycle-1)));
        f.resist=role==R::Warden?226.f:role==R::Bulwark?121.f:86.f;
        if(role==R::Bulwark)f.shield=4;
        wave(f.p,0xffffb557,1.64f,.62f);mobs.push_back(f);
    };
    for(int k=0;k<3;k++)if(group[bank][k]!=R::Normal)add(group[bank][k],k);
    if(watch.harsh&&bank<5)add(R::Seer,2);
}
void Game::watchRound(int round,bool retry){
    auto& w=watch;
    w.round=round;w.score=0;w.rot=0;w.issued=0;w.hearts=w.limit();w.wards=0;
    w.timer=0;w.quiet=0;w.storm=3.88f;w.spray=.94f;w.snap=w.anchorLock=w.flare=0;
    w.hasShade=false;w.cinders.clear();w.dir={0,0,-1};
    w.first=w.second=w.target=w.shade={};
    run={};echo={};resonance={};effects.clear();shots.clear();mobs.clear();locked=-1;
    buffer=bleed=regen=freeze=steps=rally=rallyLeft=shake=weaponFlow=dodgeGlow=parryGlow=0;
    chain=0;combo=0;msgTime=0;areaTime=0;
    float hp=hero.health;
    hero=Fighter{};hero.cap=float(maxHealth());
    hero.health=retry?hero.cap:std::min(hero.cap,hp+hero.cap*.35f);
    hero.phase=save.ivory?2:1;
    hero.p={0,0,5.64f};eye=hero.p;stamina=maxStamina();inv=1.17f;veil=charm(4);
    if(retry){flasks=maxFlasks();spirit=0;}
    else flasks=std::min(maxFlasks(),flasks+1);
    arena=w.duty()==Duty::Leviathan;
    enter(Mode::Run);cue("start");zone=w.round;
    if(arena){
        Fighter whale;whale.kind=Kind::Boss;whale.role=Role::Whale;
        whale.cap=whale.health=std::round(7480.f*(1+.2f*(save.cycle-1)));
        whale.alert=true;whale.aspect=8;whale.resist=426;whale.dir={0,0,1};
        whale.p=whale.home={0,0,-5.28f};whale.cool=1.65f;
        mobs.push_back(whale);locked=0;cue("roar");
    }else{
        watchTarget();watchPatrol(w.task().patrol);
    }
    message(dutyLabel[int(w.duty())],2.22f);
}
void Game::watchTarget(){
    auto& w=watch;
    if(w.duty()==Duty::Couple){
        float a=w.chapter*.823f+w.round*.76f+w.score*1.87f;
        w.first=azimuth(a)*(w.score%2?8.19f:6.91f);
        w.second=azimuth(a+pi+.7f*std::sin(.7f*w.score))*7.42f;
        if(!w.round&&!w.chapter&&!w.score)w.first=hero.p;
    }else if(w.duty()==Duty::Unbind||w.duty()==Duty::Leviathan){
        const bool boss=w.duty()==Duty::Leviathan;
        int n=boss?w.wards+w.rot:w.score;
        float a=(boss?1.3f:.81f)*w.chapter+w.round+n*2.52f;
        w.target=azimuth(a)*(n%2?4.95f:3.08f);
        if(!boss&&n==0&&w.chapter==0)w.target={};
        V3 span=azimuth(a+pi*.5f)*4.64f;
        w.first=w.target+span;w.second=w.target-span;
    }
}
void Game::unmoor(){
    auto& w=watch;
    ++w.links;
    if(w.duty()==Duty::Leviathan){
        --w.wards;
        if(w.wards>0){watchTarget();cue("seal");return;}
        auto& whale=mobs[0];whale.act(Act::Stun,2.64f);whale.broken=true;whale.stagger=0;
        run.dangers.clear();cue("break");
        message(L"赤锁已断    ·    鲸腹的灯芯露了出来",2.38f);
        return;
    }
    ++w.score;
    if(w.score<w.goal()){
        watchTarget();cue("seal");
        if(w.chapter>=2&&w.score==w.goal()/2)watchPatrol(1+(w.round+w.chapter)%4);
    }else cue("pickup");
}
void Game::watchSwing(){
    auto& w=watch;
    const bool spell=hero.state==Act::Skill;
    const bool heavy=hero.state==Act::Heavy;
    float reach=spell?6.3f:w.castingRange()+(heavy?.7f:0);
    w.flare=.28f;
    if(w.duty()==Duty::Defend)watchDeflect();
    if(!w.hasShade)return;
    if(w.duty()==Duty::Couple&&w.score<w.goal()&&w.coupled(hero.p)){
        wave(w.first,0xff99fff1,3,.55f);wave(w.second,0xff99fff1,3,.55f);unmoor();
    }else if((w.duty()==Duty::Unbind&&w.score<w.goal())||(w.wards&&w.duty()==Duty::Leviathan)){
        if(w.across(hero.p,w.target)){
            wave(w.target,0xffffbf53,4,.48f);particles(w.target,0xffff9c56,24,3.21f);unmoor();
        }
    }
    float nearest=1000;
    w.dir=hero.dir;
    for(auto& e:mobs){
        if(e.health<=0||tangled(e))continue;
        float dist=length(e.p-w.shade);
        bool line=w.across(hero.p,e.p,w.wick==2?1.96f:1.09f);
        if(dist>reach&&!line)continue;
        if(dist<nearest){nearest=dist;w.dir=unit(e.p-w.shade);}
        float damage=spell?109.f:heavy?83.f:43.f;
        if(line&&w.wick==2)damage*=1.44f;
        strike(e,damage,heavy?54.f:21.f,unit(e.p-w.shade));
    }
    wave(w.shade,0xff6ffff3,reach,.3f);
}
void Game::watchStep(float dt,Input in){
    auto& w=watch;
    w.elapsed+=dt;w.timer+=dt;
    auto fade=[&](float& t){t=std::max(0.f,t-dt);};
    fade(w.anchorLock);fade(w.flare);fade(w.snap);
    if(w.quiet>0){
        if((w.quiet-=dt)<=0){watchRound(w.round+1);return;}
        return;
    }
    if(in.use&&w.anchorLock<=0&&hero.state!=Act::Stun){
        if(w.hasShade)wave(w.shade,0xff72e9dc,1.45f,.32f);
        w.shade=hero.p;w.dir=hero.dir;w.hasShade=true;w.snap=.51f;w.anchorLock=.28f;
        cue("glass");wave(w.shade,0xff74f2de,2.68f,.42f);
        if(w.wick==1)stamina=std::min(stamina+8.f,maxStamina());
    }
    watchWeather(dt);
    if(w.duty()==Duty::Defend)watchDefense(dt);
    if(!playing())return;
    if(!clearSea(*this))return;
    if(w.duty()==Duty::Beacon){
        if(++w.score<w.goal()){
            locked=-1;mobs.clear();watchPatrol(1+(w.task().patrol+w.score*2-1)%9);
            cue("peal");return;
        }
    }else if(w.duty()!=Duty::Leviathan&&w.score<w.goal())return;
    if(w.round==3){watchFinish(true);return;}
    shots.clear();run.dangers.clear();inv=1.f;w.quiet=.72f;cue("level");
    message(L"本更已过  ·  回一瓶药，前往下一处",.7f);
    wave(hero.p,0xff74f2de,5.6f,.69f);
}
}
