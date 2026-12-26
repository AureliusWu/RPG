#pragma once
#include "Home.h"
#include "Aspects.h"

namespace tide {
constexpr int DreamStage=HomeStage+1,DreamScenery=HomeScenery+1,SceneryCount=DreamScenery+SeaCount;
constexpr int OldStreets=11;
constexpr V3 lookingGlass={5.23f,0,4.89f};
constexpr float mirrorRadius=1.85f;
struct Recollection {
    const wchar_t *story,*writ,*order,*discovery,*testimony,*token,*kept,*officer,*pledge,*mercy;
    const wchar_t *street[OldStreets];
};
const Recollection& recollection(int id);
struct DreamPage {
    unsigned visited=0;
    int camp=0,decree=0;
    bool remembers(int room)const{return (visited&mark(room))!=0;}
    bool valid(const TravelLog& book)const;
};
struct OldTown {
    std::array<V3,OldStreets> sites{};
    std::array<unsigned,OldStreets> gates{};
    bool connected(int a,int b)const{return (gates[a]&mark(b))!=0;}
    bool walk(int a,int b,const DreamPage& page)const;
    int nearest(V3 point)const;
    int locate(V3 point,float margin=0)const;
    bool floor(V3 point,const DreamPage& page)const;
    int next(int a,int b,const DreamPage& page)const;
};
const OldTown& oldTown(int land);
constexpr float walkWidth=2.62f;
constexpr float plotSize(int i){return i==9?13.4f:i==0||i==10?8.6f:i==5?9.3f:11.66f;}
inline float plotDistance(V3 p){return std::max({std::abs(p.x),std::abs(p.z),.657f*(std::abs(p.x)+std::abs(p.z))});}
struct MemoryGate {
    V3 foot{},target{},axis{};
    bool on(V3 p)const{return length(p-foot)<=mirrorRadius;}
    bool across(V3 p)const{return length(p-target)<=mirrorRadius;}
};
struct OldDream {
    std::shared_ptr<const Game> coast;
    int room=-1,last=0,pin=-1;
    int step=0,part=0,locks=0,failed=0;
    float weather=0,breath=0,flash=0;
    bool wall=false;
    V3 entrance{},crossing{};
    bool puzzle()const{return step<locks;}
};
}
