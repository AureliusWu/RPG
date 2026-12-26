#pragma once
#include "Vigil.h"

namespace tide {
// The deck has its own position and camera. The last lamp, any lost ash and
// the actual shore stay put while the player is aboard.
constexpr int HomeStage=WatchStage+1, HomeScenery=WatchScenery+Vigils, SceneryCount=HomeScenery+1;
enum class Pet : int { None, Gull, Moth, Doe, Carp, Crab, Heron, Ray, Calf };
struct House {
    unsigned berths=0,brass=0;
    int friendId=0;
    bool built(int i)const{return i>0&&i<=SeaCount&&(berths&mark(i-1));}
    bool tuned(int i)const{return i>0&&i<=SeaCount&&(brass&mark(i-1));}
    bool valid(const Journey& trip,int seals)const;
};
struct Workshop {
    const wchar_t *room,*pet,*action,*talent,*upgrade,*description,*answerA,*answerB;
    int price,refit;
};
const Workshop& cabin(int id);
bool canFrame(int id,const Journey& trip);
inline V3 workbench(int i){return {(i%2?-1.f:1.f)*5.74f,0,8.8f-7.05f*((i-1)/2)};}
inline V3 visiting(int i){return workbench(i)+V3{i%2?1.16f:-1.16f,0,1.5f};}
struct Aboard {
    V3 p={0,0,11.65f},dir={0,0,-1},eye={0,0,10.55f};
    float speed=0,stride=0;
    int station=1,lastRow=0,radio=0;
    int nearby()const;
};
struct Companion {
    V3 origin{},facing{};
    float cooldown=0,pulse=0,remaining=0;
    int charges=0,room=0;
    unsigned activations=0,contacts=0;
};
}
