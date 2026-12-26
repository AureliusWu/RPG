#include "Tide.h"

namespace tide {
namespace {
constexpr float revolution=6.283185307f;
V3 ray(float at){return {std::sin(at),0,std::cos(at)};}
}
V3 mirrorStone(int k){
    return ray((.125f+k*.25f)*revolution)*7.48f;
}
void Game::echoSwing(){
    if(!below()||!arena||mobs.empty()||mobs[0].role!=Role::Double||echo.respite>0)return;
    // Echo only the first blow of a chain. A roll out of the first point
    // opens a punish if the reflected swordsman follows.
    echo.respite=hero.state==Act::Heavy?2.6f:2.1f;
    echo.feint=hero.dir;
    echo.recall=hero.p;
    float width=hero.state==Act::Heavy?3.96f:3.32f;
    echoMark(hero.p,1.78f,width,2);
    if(mobs[0].phase>1){
        for(int k=0;k<4;k++)if(length(hero.p-center()-mirrorStone(k))<2.32f){
            // The stone stores the blow and cracks. The player can see
            // which reflection was spent before choosing where to fight next.
            if(echo.notes&mark(k))continue;
            echo.notes|=mark(k);
            echoMark(mobs[0].p,.61f,4.34f,1);
            echo.shieldTime=2.f;
            message(L"镜面碎裂   ·   倒影将承受你的回击",1.81f);
            cue("glass");break;
        }
    }
}
void Game::cityConductor(float dt){
    if(mobs.empty()||mobs[0].health<=0)return;
    Fighter& f=mobs[0];
    echo.respite=std::max(0.f,echo.respite-dt);
    echo.helpTime=std::max(0.f,echo.helpTime-dt);
    echo.shutter-=dt;
    if(f.role==Role::Double){
        if(echo.shutter<=0){
            echo.shutter=f.phase==3?5.89f:7.68f;
            if(f.phase>1){
                V3 axis=unit(hero.p-f.p);
                if(length(axis)<.5f)axis={0,0,1};
                warned(HazardKind::Beam,hero.p-axis*11,axis,1.18f,22,1.36f,43);
            }
            if(f.phase==3)echoMark(f.p,1.66f,3.25f,2);
        }
        return;
    }
    if(f.role!=Role::Cantor)return;
    // The route's travellers help only if their letters have been returned.
    int help=save.bells.stories();
    if(help>0&&echo.helpTime<=0&&echo.age>4.f){
        echo.helpTime=save.bells.relay(2,0)?10.44f:14.88f;
        int who=echo.chorus%3;
        for(int j=0;j<3&&!save.bells.answered(who);++j)who=(who+1)%3;
        echo.chorus=who+1;
        if(save.bells.vows[who]==2){
            hero.health=std::min(hero.cap,hero.health+38.f);
            echo.shieldTime=4.9f;
            wave(hero.p,0xff9ae6cd,3,.58f);cue("shrine");
        }else{
            echoMark(f.p,.69f,4.32f,1);spirit=std::min(100.f,spirit+23);
            wave(f.p,0xffce9aea,4,.61f);
        }
        message(std::wstring(who==0?L"阿七":who==1?L"戚婶":L"荻")+
            (save.bells.vows[who]==2?L"的灯护住了你":L"的铃牵住了唱钟人"),2.14f);
    }
    if(echo.shutter>0)return;
    echo.shutter=f.phase==1?5.56f:f.phase==2?5.16f:4.83f;
    // First beat marks the singer. The next beat targets the player's
    // previous position. A timely strike on the bell neutralises one echo.
    const V3 anchor=hero.p;
    echoMark(anchor,1.83f,3.71f,2);
    if(f.phase>1){
        V3 to=unit(anchor-center());
        if(length(to)<.2f)to={1,0,0};
        if(sheet().high){
            V3 side={to.z,0,-to.x};
            warned(HazardKind::Beam,anchor-side*13,side,1.37f,26,2.58f,42);
        }else{
            warned(HazardKind::Halo,center(),{},10.73f,5.5f,2.69f,47);
        }
    }
    if(f.phase>2){
        for(float s:{-1.f,1.f})echoMark(center()+ray(echo.age*.46f+s*.93f)*6.6f,3.13f,3.86f,2);
        if(save.bells.gifts&mark(15))echoMark(f.p,1.92f,3.61f,1);
    }
}
}
