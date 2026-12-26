#include "Tide.h"

namespace tide {
namespace {
constexpr float turn=6.283185307f;
V3 ray(float angle){return {std::sin(angle),0,std::cos(angle)};}
using R=Role;
using J=Job;
V3 anchorPoint(int id,bool afloat){
    if(afloat)return {id%2?5.7f:-5.7f,0,id<2?2.7f:-2.7f};
    return {id%2?3.6f:-3.6f,0,id<2?5.9f:-5.9f};
}
bool marked(Job job){return job==J::Relay||job==J::Tow||job==J::Flare||job==J::Glass||
        job==J::Wake||echoTask(job);}
}
V3 catchPoint(int id,bool high){return anchorPoint(id,high);}
void Game::bellFoe(Role role,int line,int pos){
    Fighter enemy;
    const int region=save.bells.place;
    enemy.role=role;enemy.aspect=std::min(8,3+region/2);enemy.alert=true;
    enemy.kind=Kind::Guard;
    float hp=490,body=110;
    switch(role){
    case R::Chainhand:enemy.kind=Kind::Brute;hp=570;body=147;break;
    case R::Sapper:enemy.kind=Kind::Archer;hp=385;body=95;break;
    case R::Harrier:hp=435;body=84;break;
    case R::Scribe:enemy.kind=Kind::Archer;hp=455;body=116;break;
    case R::Widow:hp=570;body=128;break;
    case R::Drummer:enemy.kind=Kind::Brute;hp=680;body=155;break;
    case R::WardenBell:enemy.kind=Kind::Boss;hp=2080;body=248;break;
    case R::Mariner:enemy.kind=Kind::Boss;hp=6850;body=395;break;
    case R::Double:enemy.kind=Kind::Boss;hp=6120;body=278;break;
    case R::Cantor:enemy.kind=Kind::Boss;hp=8840;body=460;break;
    case R::Anchor:hp=345;body=1000;break;
    default:break;
    }
    V3 spawnOffset=enemy.lord()?V3{0,0,-3.5f}:ray(float(pos)*2.15f+line*1.131f)*6.4f;
    if(length(center()+spawnOffset-hero.p)<4.f)spawnOffset=-spawnOffset;
    enemy.home=enemy.p=center()+spawnOffset;
    enemy.dir=unit(hero.p-enemy.p);
    enemy.number=pos;enemy.cool=1.05f+pos*.51f;
    enemy.cap=enemy.health=std::round(hp*(1.f+std::min(region,13)*.024f)*(1.f+.24f*(save.cycle-1)));
    enemy.resist=body;
    mobs.push_back(enemy);
    wave(enemy.p,0xffffbf63,1.55f,.64f);
}
void Game::deploy(){
    auto& berth=reachMap().ports[echo.active];
    const int plan=berth.score;
    locked=-1;mobs.clear();
    auto add=[&](Role role){bellFoe(role,plan+echo.round,int(mobs.size()));};
    auto pair=[&](Role a,Role b){add(a);add(b);};
    if(berth.boss()){
        add(plan==0?R::Mariner:plan==1?R::Double:R::Cantor);
        locked=0;cue("roar");return;
    }
    if(berth.job==J::Bastion){
        if(echo.round==0){pair(R::Sapper,R::Chainhand);if(plan%2)add(R::Harrier);}
        else if(echo.round==1){pair(plan%2?R::Widow:R::Drummer,R::Scribe);add(R::Harrier);}
        else{pair(R::WardenBell,plan%2?R::Sapper:R::Chainhand);}
        return;
    }
    if(berth.job==J::Hull){add(R::Chainhand);return;}
    if(berth.job==J::Seal){pair(R::Anchor,R::Sapper);add(R::Chainhand);return;}
    if(berth.job==J::Ransom){add(R::WardenBell);return;}
    if(marked(berth.job)){
        if(berth.job==J::Relay)add(R::Sapper);
        if(berth.job==J::Tow)pair(R::Chainhand,R::Harrier);
        if(berth.job==J::Flare)add(R::Harrier);
        if(berth.job==J::Wake)add(R::Chainhand);
        if(berth.job==J::Needle&&plan>=3)pair(plan%2?R::Drummer:R::Widow,R::Harrier);
        if(berth.job==J::Rescue)pair(plan%2?R::Chainhand:R::Scribe,plan%2?R::Sapper:R::Harrier);
        if(berth.job==J::Choir&&plan>4)add(R::Drummer);
        return;
    }
    switch((plan+echo.round*5)%12){
    case 0:pair(R::Harrier,R::Chainhand);add(R::Sapper);break;
    case 1:pair(R::Chainhand,R::Sapper);break;
    case 2:pair(R::Harrier,R::Harrier);break;
    case 3:pair(R::Sapper,R::Chainhand);add(R::Harrier);break;
    case 4:pair(R::Widow,R::Harrier);break;
    case 5:pair(R::Chainhand,R::Drummer);break;
    case 6:pair(R::Drummer,R::Sapper);add(R::Sapper);break;
    case 7:pair(R::Chainhand,R::Chainhand);add(R::Widow);break;
    case 8:pair(R::Scribe,R::Harrier);break;
    case 9:pair(R::Drummer,R::Scribe);add(R::Harrier);break;
    case 10:pair(R::Widow,R::Scribe);add(R::Sapper);break;
    default:add(R::WardenBell);add(R::Harrier);break;
    }
}
void Game::bellFight(int id,bool again){
    const auto& b=reachMap().ports[id];
    if(!b.fight()||echo.active>=0||sheet().cleared(id)!=again)return;
    echo.active=id;echo.rematch=again;echo.armed=marked(b.job);
    echo.step=echo.round=0;echo.switches=0;echo.channel=false;
    echo.age=echo.melody=echo.shieldTime=0;echo.warning=3.3f;
    echo.object=center();echo.trail=hero.p;
    veil=charm(4);arena=b.boss();locked=-1;shots.clear();run.dangers.clear();
    hero.health=std::min(hero.cap,hero.health+(b.boss()?hero.cap:0.f));
    if(b.boss())flasks=maxFlasks();
    deploy();
    if(arena)message(b.score==0?L"锚链将人拖近。诱导锚头撞上白桩，打断收链。":
                     b.score==1?L"镜子记得你上一刀落在何处。":L"迟来的钟声，将重复你走过的路。",4.f);
    else if(b.job==J::Hull)message(L"拖钩手蓄力时，横滚或在金线收拢时弹反。",3.f);
    else if(b.job==J::Seal)message(L"砸碎赤色锚石，解除敌军的护甲。",3.5f);
    else if(b.job==J::Kiln)message(L"涨潮能熄炉，退潮会同时灼伤敌我。",4.f);
    else if(b.job==J::Hunt)message(L"先遣队之后，还有追兵。",2.4f);
    else if(echo.armed)message(L"靠近光柱按交互。台心与场地南北均可鸣钟。",3.4f);
    startClockwork();
}
void Game::finishFight(){
    const int i=echo.active;
    const auto& b=reachMap().ports[i];
    bool again=echo.rematch;
    arena=false;echo.active=-1;echo.rematch=echo.armed=false;echo.blasts.clear();
    shots.clear();run.dangers.clear();mobs.clear();locked=-1;
    stamina=maxStamina();rally=rallyLeft=0;
    if(again){cue("win");message(L"回响归于平静   ·   未重复结算");return;}
    pierClear(i);
    hero.health=std::min(hero.cap,hero.health+hero.cap*(b.boss()?1.f:.24f));
    flasks=std::min(maxFlasks(),flasks+(b.boss()?3:1));
    if(b.job==J::Ransom){
        if(b.score<2){
            save.bells.gifts|=mark(8+b.score);
            message(b.score==0?L"船工的铜钩   ·   引潮枪牵引会恢复体力":L"水牢的门牌   ·   极限闪避额外恢复潮息",4.8f);
        }else{
            spirit=100.f;flasks=maxFlasks();
            message(std::wstring(b.name)+L"   ·   注满潮息与药剂",3.8f);
        }
    }
    if(b.boss()){
        if(b.score==0){
            save.bells.gifts|=2;
            message(L"黑帆已落   ·   获得折帆刃，极限闪避后轻击可折返",5.5f);
        }else if(b.score==1){
            save.bells.gifts|=mark(15);
            message(L"倒影归队  ·  唱钟人濒危时，镜中人也会为你落刀",4.8f);
        }else message(L"借来的声音回到了主人身边。走到北边，决定谁来掌舵。",5.f);
    }
}
bool Game::wantTide()const{
    if(echo.active<0||!echo.armed)return false;
    Job j=reachMap().ports[echo.active].job;
    if(echo.ending==2)return sheet().high!=bool(echo.step%2);
    return (j==J::Wake||j==J::Glass)&&sheet().high!=bool(echo.step%2);
}
V3 Game::bellTarget()const{
    if(echo.active<0||!echo.armed)return hero.p;
    const auto& b=reachMap().ports[echo.active];
    if(wantTide())return center();
    if(echo.ending)return farewellTarget();
    if(echoTask(b.job))return clockTarget();
    float a=turn*(b.score%6)/6;
    if(b.job==J::Tow&&!echo.channel)return echo.object;
    if(b.job==J::Wake||b.job==J::Flare)return center()+ray(a+echo.step*2.398f)*6.5f;
    return center()+ray(a+echo.step*(b.job==J::Glass?turn*.25f:turn*.371f))*7.65f;
}
void Game::bellTrial(float dt,Input in){
    auto& berth=reachMap().ports[echo.active];
    echo.age+=dt;echo.warning-=dt;
    echo.shieldTime=std::max(0.f,echo.shieldTime-dt);
    if(echo.ending){farewellTick(dt,in);return;}
    if(save.bells.place>=Belfry){cityPulse(dt);if(!playing())return;}
    bool use=in.use&&hero.state==Act::Idle;
    if(use&&tryNote())use=false;
    V3 p=hero.p-center();
    if(use&&echo.armed&&!wantTide()&&length(hero.p-bellTarget())<2.38f){
        if(berth.job==J::Tow&&!echo.channel){
            echo.channel=true;cue("pickup");message(L"牵住小船，带它到下一座灯标。");
        }else{
            wave(bellTarget(),0xff9df8ff,3,.41f);cue("level");
            if(++echo.step>=(berth.job==J::Glass||berth.job==J::Flare?4:3)){
                echo.armed=false;echo.channel=false;
                if(!mobs.empty())message(L"钟声已齐   ·   击退余敌",2.f);
            }
        }
    }else if(use&&(length(p)<2.38f||length(p+V3{0,0,7})<2.38f||length(p-V3{0,0,7})<2.38f))ringBell();
    if(echo.channel)echo.object+=(hero.p-echo.object)*std::min(1.f,dt*3.f);
    const bool alive=std::any_of(mobs.begin(),mobs.end(),[](auto& e){return e.health>0;});
    if(!alive&&!echo.armed){
        if(berth.job==J::Bastion&&echo.round<2){
            ++echo.round;deploy();message(echo.round==1?L"钟响两声   ·   增援正从侧翼赶来":L"最后一队   ·   等卫队长露出破绽",1.91f);cue("drag");
        }else if(berth.job==J::Hunt&&echo.round==0){
            echo.round=1;deploy();message(L"追兵已经靠岸。",1.85f);cue("warning");
        }else finishFight();
        return;
    }
    if(echo.warning>0||arena||berth.job==J::Choir||berth.job==J::Carillon||berth.job==J::Orrery)return;
    echo.warning=4.44f;
    float angle=echo.age*.321f;
    if(berth.job==J::Flare||berth.job==J::Glass){
        warned(HazardKind::Spokes,center(),ray(angle),1.34f,18,1.48f,27);
    }else if(berth.job==J::Kiln){
        if(!sheet().high){
            for(int i=0;i<3;++i)warned(HazardKind::Pool,center()+ray(angle+i*turn/3)*5.2f,{},3.7f,0,1.48f,38,.58f);
            for(auto& e:mobs)if(e.health>0)warned(HazardKind::Pool,e.p,{},2.18f,0,1.23f,31);
        }
    }else if(sheet().high){
        V3 axis=ray(angle);
        warned(HazardKind::Beam,hero.p-axis*14,axis,1.32f,28,1.28f,26);
    }else if(berth.job==J::Wake)warned(HazardKind::Halo,center(),{},9.1f,4.4f,1.33f,28);
}
}
