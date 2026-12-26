#pragma once
#include "Bells.h"

namespace tide {
// Separate voyage stamps and stable IDs. The old seas and piers remain
// the points of departure, never array indices into the open water.
constexpr int Crossings=6, CourseCount=Crossings+SeaCount, WaterStage=1+SeaCount+ReachCount;
constexpr float OpenRadius=22.f;
enum class ReachTask {
    Slalom, Rescue, Beacons, Customs, Drifters, Chain, Towboat, Patrol, Current,
    Lantern, Fishery, Gate, Conch, Hydra, Monarch, Sounder
};
struct Leg {
    ReachTask type;
    const wchar_t* title;
    int variant=0;
    bool lord()const{return type>=ReachTask::Conch;}
};
struct Course {
    int pier; // Departure district or -1 for optional harbour departures.
    const wchar_t *name,*start,*close,*token;
    std::vector<Leg> legs;
};
const Course& course(int id);
const wchar_t* rigName(int id);
const wchar_t* rigHelp(int id);
const wchar_t* windfall(int id);
const wchar_t* stow(int id);
int crossingAt(int place);
struct Charts {
    std::array<int,CourseCount> log{}; // Next leg. Count means complete.
    int rig=0,pennant=0;
    std::array<unsigned,CourseCount> upgrades{};
    int wrecks=0;
    bool finished(int sea)const{return log[sea]==int(course(sea).legs.size());}
    int treasures()const{
        int count=0;
        for(int i=Crossings;i<CourseCount;++i)count+=int(finished(i));
        return count;
    }
};
struct Mooring {
    V3 p{},dir{};
    float reach=2.4f;
    int code=0;
    bool done=false;
};
struct Reef {
    V3 p{};
    float r=1;
    bool breaks=false;
};
enum class Hull { Cutter, Sculler, Mortar, Bastion, Wraith, Pearl, Maw, Queen, Scribe };
struct Raider {
    V3 p{},dir{0,0,1},velocity{},aim{};
    Hull style=Hull::Cutter;
    float hp=0,cap=0,radius=1.1f;
    float wind=0,ready=0,rest=0,surge=0,flash=0,orbit=0,guard=0;
    int attack=0,phase=1,pattern=0;
    bool boss()const{return style>=Hull::Pearl;}
};
struct Dart {
    V3 p{},v{};
    float damage=0,time=0,span=.4f;
    int type=0; // 0 enemy, 1 volley, 2 harpoon, 3 reflected
};
struct Chop {
    V3 p{},dir{};
    float radius=0,span=0,time=0,full=0,force=0;
    int kind=0; // 0 splash, 1 breaker, 2 ring, 3 friendly
    bool hits(V3 point)const;
};
struct Spray {V3 p{},v{};float remaining=0,full=0,radius=0;Color color=0;};
struct Tender {
    bool active=false;
    int route=-1,leg=0,last=-1,step=0,deliveries=0,round=0,offset=-1,focus=-1;
    int patches=0,score=0,chain=0,parries=0;
    int pick(int option)const;
    unsigned tactics=0;
    bool high=false,towing=false,repeat=false;
    bool boon(int index)const{return (tactics&mark(index))!=0;}
    V3 p{},v{},dir{0,0,-1},passengerP{},current{},lastFoam{},fireTarget{};
    float hp=100,hpMax=100,wind=100,spirit=0;
    int rig=0,flag=0;
    float t=0,since=0,blast=0,brace=0,braceWait=0,dash=0,safe=0,gun=0,shot=0;
    float bell=0,change=0,storm=0,roll=0,shake=0,hurt=0,smoke=0,fury=0,tailwind=0,repair=0,glow=0;
    std::vector<Mooring> marks;
    std::vector<Reef> rocks;
    std::vector<Raider> enemies;
    std::vector<Dart> darts;
    std::vector<Chop> swells;
    std::vector<Spray> foam;
    const Course& area()const{return course(route);}
    const Leg& now()const{return area().legs[leg];}
    float gunRange()const{return (rig==1?15.8f:13.7f)+(boon(0)?3.4f:0.f);}
    float gunPeriod()const{return rig==1?1.6f:1.22f;}
    float maxSpeed()const{return (rig==0?7.65f:rig==1?6.35f:7.12f)+(boon(3)?1.37f:0)+(flag==3?.67f:0);}
    bool offShore()const{return route>=Crossings;}
    int standing()const;
    int target()const;
    int nextMark()const;
    bool wantsBell()const;
    V3 guide()const;
    std::wstring objective()const;
    float speed()const{return length(v);}
};
struct Game;
void buildCurrent(Mesh& m,int id);
void skiffLive(Mesh& m,const Game& g,Mesh* front);
}
