#include "Tide.h"

namespace tide {
namespace {
constexpr float circle=6.283185307f;
V3 ray(float f){return {std::sin(f),0,std::cos(f)};}
bool tuned(Job job){return job==Job::Choir||job==Job::Needle||job==Job::Orrery||job==Job::Rescue||job==Job::Carillon;}
}
bool echoTask(Job job){return tuned(job);}
int Game::stationCount()const{
    if(echo.active<0)return 0;
    if(echo.ending)return echo.ending==1?10:8;
    const Berth& b=reachMap().ports[echo.active];
    switch(b.job){
    case Job::Choir:return b.score<2?4:6;
    case Job::Needle:return b.score<4?4:6;
    case Job::Orrery:return 4;
    case Job::Carillon:return 4+b.score%3;
    case Job::Rescue:return 6;
    case Job::Glass:case Job::Flare:return 4;
    default:return 3;
    }
}
int Game::noteAt(int step)const{
    const auto& b=reachMap().ports[echo.active];
    // Each score is printed on the ribbon as well as played by the chimes.
    constexpr int patterns[6][6]={{0,2,1,3,2,0},{2,1,0,2,3,1},{3,0,1,2,1,3},
                                  {1,0,3,1,2,3},{0,1,3,2,0,3},{1,2,0,3,1,2}};
    return (patterns[b.score%6][step%6]+b.score/6)%4;
}
V3 Game::notePos(int note)const{return center()+ray((note+2)*circle*.25f)*7.3f;}
V3 Game::clockTarget()const{
    auto& b=reachMap().ports[echo.active];
    float a=circle*(b.score%8)*.125f;
    if(b.job==Job::Carillon)return notePos(noteAt(echo.step));
    if(b.job==Job::Orrery)return notePos((echo.step*3+b.score)%4);
    if(b.job==Job::Choir){
        V3 axis=ray(a+(echo.step/2)*1.97f);
        return center()+axis*((echo.step%2?-1.f:1.f)*(b.score<2?4.4f:6.3f));
    }
    if(b.job==Job::Rescue){
        V3 side=ray(a+circle*(echo.step/2)/3);
        return center()+side*(echo.step%2?-7.8f:8.7f);
    }
    return center()+ray(a+echo.step*2.39996f)*(echo.step%2?7.2f:8.5f);
}
void Game::startClockwork(){
    auto& b=reachMap().ports[echo.active];
    echo.delay=echo.lastStep=echo.shutter=echo.respite=echo.helpTime=0;
    echo.stumbles=echo.chorus=echo.ending=0;
    echo.notes=0;echo.blasts.clear();echo.feint={};echo.recall=hero.p;echo.captive={};
    if(b.job==Job::Choir)message(L"触碰白印留下回声，赶在它散去前触碰对面的金印。",4.4f);
    if(b.job==Job::Rescue)message(L"靠近囚笼交互，把乘客领向对面的灯。引路时仍能战斗。",4.4f);
    if(b.job==Job::Orrery)message(L"转动四面光镜。按方向提示找到下一面，别站在聚光线上。",4.6f);
    if(b.job==Job::Needle)message(L"碰触发条就会引来钟锤。闪离光圈，也能引它砸向敌人。",4.6f);
    if(b.job==Job::Carillon)message(L"照上方钟谱依次敲四方钟。敲错只需补这一拍。",4.4f);
    if(b.job==Job::Tower)message(L"听差会在你脚下留下延迟重击。用它震倒同伴。",4.1f);
    if(b.job==Job::Bastion)message(L"三批人马分头登船。敲钟可短暂定住小兵。",4.1f);
}
void Game::echoMark(V3 p,float delay,float radius,int kind){
    const auto& b=reachMap().ports[echo.active];
    V3 local=p-center();
    float bound=b.size()-.42f;
    local.x=std::clamp(local.x,-bound,bound);local.z=std::clamp(local.z,-bound,bound);
    echo.blasts.push_back({center()+local,delay,delay,radius,kind});
    cue(kind==2?"peal":"pawl");
}
void Game::strikingClock(float dt){
    if(echo.blasts.empty())return;
    for(auto& strikeNote:echo.blasts){
        strikeNote.left-=dt;
        if(strikeNote.left>0)continue;
        V3 pos=strikeNote.where;
        bool resonant=strikeNote.kind==1;
        wave(pos,resonant?0xff72e6ff:0xffef763d,strikeNote.radius,.31f);cue("reeve");
        // Shock is simultaneous. Both the visible perimeter and the hit test
        // use one radius. Enemies can be led under the matching pendulum.
        if(!resonant&&length(hero.p-pos)<=strikeNote.radius){
            if(inv<=0&&echo.shieldTime>0){
                echo.shieldTime=0;
                wave(hero.p,0xff9ff3f1,2.3f,.41f);cue("parry");
                spirit=std::min(100.f,spirit+18);
            }else hurt(nullptr,strikeNote.kind==2?45:31,pos,false);
            if(!playing())return;
        }
        for(auto& f:mobs){
            if(f.health<=0||length(f.p-pos)>strikeNote.radius)continue;
            float force=f.lord()?205.f:287.f;
            if(resonant)force*=.66f;
            strike(f,force,resonant&&save.bells.craft==6?184.f:124.f,unit(f.p-pos));
            if(f.health>0&&f.lord()&&!resonant&&f.state!=Act::Stun){
                f.act(Act::Stun,1.11f);f.broken=true;f.stagger=0;
                message(L"回声击碎了架势   ·   贴身重击",1.3f);
            }
        }
    }
    std::erase_if(echo.blasts,[](const BellShock& s){return s.left<=0;});
}
bool Game::tryNote(){
    auto& b=reachMap().ports[echo.active];
    if(!tuned(b.job)||!echo.armed)return false;
    V3 p=clockTarget();
    if(length(hero.p-p)>=2.38f){
        if(b.job==Job::Carillon||b.job==Job::Orrery){
            for(int i=0;i<4;i++)if(length(hero.p-notePos(i))<2.38f){
                echoMark(notePos(i),1.46f,2.6f,0);
                cue("warning");message(b.job==Job::Carillon?L"不是这一拍，按钟谱的方位重试":L"镜子没有对准，跟随光点",1.7f);
                return true;
            }
        }
        return false;
    }
    wave(p,0xffacfbff,2.4f,.46f);cue("pawl");
    if(b.job==Job::Choir){
        if(echo.step%2==0){
            echo.captive=p;echo.delay=(b.score<2?4.7f:3.75f)+std::min(2.4f,.67f*echo.stumbles)+(save.trip.gentle?.9f:0.f)+(save.bells.relay(1,2)?1.6f:0.f);
            echo.lastStep=echo.delay;cue("glass");
        }else{echo.delay=0;echo.stumbles=0;cue("seal");}
    }
    if(b.job==Job::Rescue){
        if(echo.step%2==0){
            echo.captive=p;cue("pickup");
            if(save.bells.relay(0,1)){
                echo.shieldTime=4.24f;
                wave(p,0xffc8e7ff,2.44f,.5f);
                message(L"阿七架板，戚婶开闸   ·   获得一次落锤护盾",2.36f);
            }
        }
        else{
            cue("shrine");hero.health=std::min(hero.cap,hero.health+24);stamina=maxStamina();
            echoMark(p,.16f,4.f,1);
        }
    }
    if(b.job==Job::Needle){
        echoMark(p,1.24f,3.93f,0);
        // Each strike closes the preceding spoke, leaving the next wide open.
        if(echo.step>0)warned(HazardKind::Beam,p,unit(center()-p),1.08f,8.f,1.91f,27);
    }
    if(b.job==Job::Orrery){
        echo.notes|=mark((echo.step*3+b.score)%4);
        warned(HazardKind::Beam,p,unit(center()-p),1.38f,18,.99f,29);
    }
    if(b.job==Job::Carillon)cue(noteAt(echo.step)%2?"flood":"ebb");
    if(++echo.step>=stationCount()){
        echo.armed=false;cue("level");
        if(std::any_of(mobs.begin(),mobs.end(),[](const Fighter& e){return e.health>0;}))
            message(L"已通过机关   ·   解决守卫",2.2f);
    }
    return true;
}
void Game::cityPulse(float dt){
    const auto& b=reachMap().ports[echo.active];
    strikingClock(dt);if(!playing())return;
    if(echo.armed&&b.job==Job::Choir&&echo.step%2&&echo.delay>0){
        echo.delay-=dt;
        if(echo.delay<=0){
            --echo.step;++echo.stumbles;
            message(L"回声散了，再敲白印。下一次会多停留一会。",2.31f);cue("warning");
        }
    }
    if(b.job==Job::Rescue&&echo.step%2)echo.captive+=(hero.p-echo.captive)*std::min(1.f,dt*3.9f);
    if(b.job==Job::Tower||b.job==Job::Needle||b.job==Job::Rescue||b.job==Job::Bastion){
        echo.shutter-=dt;
        if(echo.shutter<=0){
            echo.shutter=b.job==Job::Tower?3.88f:b.job==Job::Bastion?5.1f:6.13f;
            echoMark(hero.p,b.job==Job::Tower?1.62f:1.85f,b.job==Job::Tower?3.54f:3.16f,0);
        }
    }
    if(b.boss()&&b.score>0)cityConductor(dt);
}
}
