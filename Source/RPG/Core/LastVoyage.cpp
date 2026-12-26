#include "Tide.h"

namespace tide {
namespace {
constexpr float circle=6.283185307f;
V3 spoke(float f){return {std::sin(f),0,std::cos(f)};}
}
void Game::beginFarewell(int choice){
    auto& book=save.bells;
    if(book.place!=Zenith||!canDepart()||choice<1||choice>2)return;
    enter(Mode::Run);
    echo={};echo.crest=sheet().high?1.f:0.f;
    echo.active=reachMap().find(Job::LastBell);
    echo.ending=choice;echo.armed=true;echo.shutter=3.2f;
    echo.ward=(book.gifts&mark(16))!=0;
    hero.p=eye=center();hero.act(Act::Idle,1);hero.health=hero.cap;
    zone=echo.active;flasks=maxFlasks();stamina=maxStamina();
    inv=1.42f;locked=-1;arena=false;areaTime=0;
    shots.clear();mobs.clear();run.dangers.clear();effects.clear();cue("peal");
    message(choice==1?L"摇响五座栈桥的铜铃，把等候的人送上船。":L"退潮取灯，涨潮放灯。沿途的潮位钟仍能使用。",5.11f);
}
V3 Game::farewellTarget()const{
    if(echo.ending==1){
        V3 d=spoke((echo.step/2)*circle/5.f+.43f);
        return center()+(echo.step%2?V3{0,0,-4.65f}:d*10.12f);
    }
    return center()+spoke(.42f+echo.step*circle*.375f)*8.88f;
}
void Game::farewellTick(float dt,Input in){
    strikingClock(dt);if(!playing())return;
    V3 p=hero.p-center();
    if(echo.ending==1&&echo.step%2)echo.captive+=(hero.p-echo.captive)*std::min(1.f,dt*3.24f);
    if(in.use&&hero.state==Act::Idle){
        if(!wantTide()&&length(hero.p-farewellTarget())<2.38f){
            echo.captive=hero.p;
            if(echo.ending==1)cue(echo.step%2?"level":"pickup");
            else cue(echo.step%2?"glass":"shrine");
            wave(hero.p,0xffcaf9f0,3.2f,.63f);
            ++echo.step;stamina=maxStamina();
            if(echo.step%2==0&&save.bells.stories()>0)hero.health=std::min(hero.cap,hero.health+15);
            if(echo.step>=stationCount()){finishStory();return;}
        }else if(length(p)<2.38f||length(p+V3{0,0,7})<2.38f||length(p-V3{0,0,7})<2.38f)ringBell();
    }
    echo.shutter-=dt;
    if(echo.shutter<=0){
        echo.shutter=echo.ending==1?3.62f:4.23f;
        if(echo.ending==1){
            echoMark(hero.p,1.81f,3.41f,0);
            if(echo.step>=4){
                V3 d=spoke(echo.age*.76f);
                warned(HazardKind::Beam,hero.p-d*12,d,1.17f,24,1.37f,24);
            }
        }else warned(HazardKind::Spokes,center(),spoke(.7f*echo.age),1.09f,14,1.71f,27);
    }
}
void Game::finishStory(){
    int path=echo.ending;
    echo.active=-1;echo.armed=echo.ward=false;echo.ending=0;echo.blasts.clear();
    run.dangers.clear();shots.clear();
    auto& book=save.bells;
    book.finish=path;
    if(!(book.gifts&mark(12+path))){
        book.gifts|=mark(12+path);
        grant(800*save.cycle);
    }
    // The next visit to this save is free exploration at the last lantern.
    save.trip.aftermath=true;save.won=false;dirty=true;
    cue("win");enter(Mode::Dusk);
}
}
