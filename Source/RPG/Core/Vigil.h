#pragma once
#include "Lanterns.h"
#include <memory>
#include <string>
namespace tide {
struct Game;
constexpr int Vigils=6,WatchStage=VaultStage+1,WatchScenery=WaterStage+CourseCount+SeaCount;
constexpr float platformRadius=11.7f,watchSealRadius=1.91f,watchEdge=1.49f;
enum class Duty { Couple, Unbind, Defend, Beacon, Leviathan };
struct WatchRound {
    Duty duty;
    int count;       // seals or waves
    int patrol;      // crew pattern
    int weather;     // secondary warning
};
struct WatchIsland {
    const wchar_t* name;
    const wchar_t* letter;
    const wchar_t* after;
    Color dark,stone,trim,shine;
    std::array<WatchRound,4> rounds;
};
const WatchIsland& watchIsland(int which);
struct Keepsake {
    std::array<int,Vigils> times{},harsh{}; // tenths, zero means not completed
    int light=0; // in-world lantern, chosen by the player
    int complete()const{int n=0;for(int t:times)n+=t>0;return n;}
    bool open(int index)const{return index>=0&&index<Vigils&&(index==0||times[index-1]>0);}
    bool valid()const;
};
struct Cinder {
    V3 from{},p{};
    float life=0,duration=0;
    bool split=false;
};
struct NightWatch {
    std::shared_ptr<const Game> home;
    int chapter=0,weapon=0,wick=0,round=0,score=0,hits=0,links=0,wards=0,rot=0,issued=0,missed=0,hearts=4;
    bool harsh=false,passed=false,hasShade=false,newRecord=false;
    float elapsed=0,timer=0,quiet=0,storm=0,spray=0,snap=0,flare=0,anchorLock=0;
    V3 shade{},dir{0,0,-1},first{},second{},target{};
    std::vector<Cinder> cinders;
    const WatchIsland& island()const{return watchIsland(chapter);}
    const WatchRound& task()const{return island().rounds[round];}
    Duty duty()const{return task().duty;}
    int goal()const{return task().count;}
    int limit()const{return (harsh?2:4)+(wick==1);}
    float castingRange()const{return wick==0?4.16f:3.14f;}
    bool coupled(V3 at)const;
    bool across(V3 at,V3 point,float radius=watchEdge)const;
    bool covered(V3 at,V3 point,float reach)const;
};
std::wstring watchHint(const Game& g);
std::wstring watchTime(int tenths);
void watchStatic(Mesh& m,int chapter);
void watchLive(Mesh& m,const Game& g);
void nightWhale(Mesh& m,const Game& g,const struct Fighter& f);
}
