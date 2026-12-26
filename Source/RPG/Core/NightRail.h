#pragma once
#include "OldTides.h"

namespace tide {
// The two trains share a horizontal coordinate. A gap separates them.
// Renderers, leap targeting, collision, the HUD and the route pilot all use
// the same deck limits and landing projection.
constexpr int RailLines=7,RailStops=4,Cars=5;
constexpr int RailStage=DreamStage+1,RailScenery=DreamScenery+SeaCount,SceneryCount=RailScenery+RailLines;
constexpr float coachLength=13.8f,trackGap=4.27f,roofDepth=3.16f;
constexpr int railSide(V3 p){return p.z<0?-1:1;}
inline V3 coachPoint(int car,int side,float across=0,float along=0){
    return {coachLength*car+along,0,trackGap*side+across};
}
enum class Freight {
    Light, Relay, Skirmish, Sniper, Anvil, Pair, Luggage, Courier,
    Thunder, Rescue, Pursuit, Twins, Nightman
};
struct Block {
    const wchar_t* title;
    std::array<Freight,Cars> order;
};
struct Service {
    int pier,to;
    const wchar_t *name,*text,*conductor,*traveller,*address,*gift,*request,
                  *delivered,*unfinished,*blessing;
    Color night,day,signal;
    Block stops[RailStops];
};
const Service& nightLine(int line);
int serviceTo(int to);
struct Stubs {
    // Each stop has its own saved car. Completing the fifth car advances the
    // stop. A parcel must reach the final hook to earn its one-time stamp.
    int progress=0;
    unsigned punched=0;
    bool carrying=false;
    bool arrived()const{return progress==RailStops*Cars;}
    int platform()const{return std::min(RailStops-1,progress/Cars);}
    bool delivered(int n)const{return (punched&mark(n))!=0;}
    int parcels()const{return countBits(punched);}
};
struct Tickets {
    std::array<Stubs,RailLines> lines{};
    int pending=-1,benefit=0;
    int mishaps=0;
    bool through=false;
    bool valid(const BellBook& book)const;
    int total()const;
    int complete()const;
    bool canWear(int id)const;
};
struct Train {
    std::shared_ptr<const Game> ground;
    int line=0,stop=0,car=0,first=0,cleared=0,staff=0,route=-1,returnLine=0;
    bool timetable=false;
    int rail=1,signal=0,beam=0,hazards=0,parries=0,broken=0,raids=0;
    int attempts=0,leaps=0,shifts=0,burn=0,catchCount=0,sequence=0;
    bool parcel=false,picked=false,wasClear=false,stamped=false,rush=false;
    bool dropped=false;float grace=0.f;
    V3 bag{};
    float time=0,age=0,jump=0,cool=0,request=0,shock=0,dim=0,stampTime=0;
    float wait=0,alarm=0,duration=0,recent=0,flare=0,charge=0;
    float orderTime=0;
    V3 src{},dst{},negative{},take{};
    const wchar_t* announcement()const;
    const Service& path()const{return nightLine(line);}
    const Block& block()const{return path().stops[stop];}
    Freight job()const{return block().order[car];}
    int number()const{return stop*Cars+car;}
    int homeRail()const{return (line*3+stop+car)%2?-1:1;}
    V3 base()const{return coachPoint(car,1, -trackGap);}
    V3 gift()const{return coachPoint(0,-1,1.f,-4.54f);}
    bool driver()const{return job()==Freight::Nightman;}
    bool commuting()const{return jump>0;}
    float lift()const;
    bool marked(int side,float x)const;
    bool onRoof(V3 p)const;
    bool canStand(V3 p)const;
    V3 landing(V3 origin)const;
    V3 objective()const;
    int needed()const;
    float front()const{return car*coachLength+6.62f;}
    float rear()const{return car*coachLength-6.62f;}
};
}
