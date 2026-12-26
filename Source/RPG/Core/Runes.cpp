#include "Tide.h"

namespace tide {
namespace {
V3 turnRune(V3 axis,float radians){
    return axis*std::cos(radians)+cross(V3{0,1,0},axis)*std::sin(radians);
}
}
const wchar_t* runeName(int index){
    constexpr const wchar_t* names[]={L"归潮",L"系潮",L"火签",L"回春",L"二月",L"熔断",L"替身",L"逐星",L"黑鲸"};
    return names[std::clamp(index,0,SeaCount)];
}
const wchar_t* runeDetail(int index){
    constexpr const wchar_t* names[]={
        L"全力震击四周敌人，消解附近的飞弹和落点。",
        L"范围扩大两米，拉近小型敌人，恢复 28 体力。伤害降低两成。",
        L"向前散出七支火签，适合近身齐射。圆形冲击范围略小。",
        L"留下六秒花阵。站在阵内持续恢复生命，起手伤害减半。",
        L"在原处留下一次延迟震击。首击威力降低，适合诱敌。",
        L"近身大幅削减架势，适合对付重甲敌人。范围缩小两米。",
        L"四秒内可以抵挡一次伤害。替身消失时震开周围敌人。",
        L"召来三颗逐次追击最近目标的流星，适合游走牵制。",
        L"收窄攻击范围。五秒内重击会放出沿地面前行的鲸浪。"
    };
    return names[std::clamp(index,0,SeaCount)];
}
void Game::releaseRune(float& power,float& radius){
    int k=save.scraps.rune;
    if(k<=0)return;
    auto& a=resonance;
    a={};a.kind=k;a.origin=hero.p;a.axis=hero.dir;
    switch(k){
    case 1:
        radius+=2;power*=.8f;stamina=std::min(maxStamina(),stamina+28);
        for(auto& foe:mobs){
            if(foe.major()||foe.structure()||foe.health<=0)continue;
            V3 v=foe.p-hero.p;float gap=length(v);
            if(gap>radius||gap<2.38f)continue;
            for(int i=0;i<18;i++)move(foe,-unit(v)*((gap-2.37f)/18));
            particles(foe.p,0xff8cc9ff,8,2.16f);
        }
        break;
    case 2:
        radius-=1.47f;
        for(int i=-3;i<=3;i++){
            V3 d=turnRune(hero.dir,.236f*i);
            shots.push_back({hero.p+d*.79f,d*16.f,.76f,23,true});
        }
        cue("fan");break;
    case 3:power*=.5f;a.growth=6.04f;a.interval=.26f;cue("heal");break;
    case 4:power*=.75f;a.delay=1.28f;a.repeat=1;cue("glass");break;
    case 5:radius-=2.f;cue("heavy");break;
    case 6:power*=.72f;a.ward=4.f;cue("peal");break;
    case 7:power*=.69f;a.delay=.43f;a.repeat=3;break;
    case 8:radius-=1.97f;a.tempo=5.02f;cue("roar");break;
    }
}
void Game::runeStep(float dt){
    auto& a=resonance;
    if(a.kind==0)return;
    a.ward=std::max(0.f,a.ward-dt);a.tempo=std::max(0.f,a.tempo-dt);
    if(a.growth>0){
        a.growth-=dt;a.interval-=dt;
        if(a.interval<=0){
            a.interval=.59f;
            if(length(hero.p-a.origin)<4.66f){
                hero.health=std::min(hero.cap,hero.health+hero.cap*.029f);
                particles(hero.p,0xff7ee99d,4,1.91f);
            }
        }
    }
    if(a.repeat>0){
        a.delay-=dt;
        if(a.delay>0)return;
        --a.repeat;
        if(a.kind==7){
            const Fighter* target=nullptr;
            float closest=17.2f;
            for(auto& e:mobs){
                float d=length(e.p-hero.p);
                if(d<closest&&e.health>0){closest=d;target=&e;}
            }
            if(target){
                V3 d=unit(target->p-hero.p);
                shots.push_back({hero.p,d*19.f,1.f,48,true});
                wave(hero.p,0xff9dbfff,1.3f,.25f);cue("lance");
            }
            a.delay=.57f;
        }else{
            float reach=a.kind==4?6.85f:5.22f;
            wave(a.origin,0xff89f6ff,reach,.34f);cue("blast");
            float prior=spirit;
            for(auto& e:mobs){
                if(e.health<=0||length(e.p-a.origin)>reach)continue;
                strike(e,a.kind==4?97.f:66.f,76,unit(e.p-a.origin));
                if(!playing())break;
            }
            spirit=prior;
        }
    }
}
}
