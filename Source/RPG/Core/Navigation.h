#pragma once
#include "Tide.h"

namespace tide {
// Shared chart projection and hit boxes for Slate, Direct2D, and gamepad focus.
inline V3 projectSite(const Chart& map,V3 p){
    float k=std::min(725.f/map.width,474.f/map.height);
    return {510.f+(p.x-map.width*.5f)*k,0,420.f+(p.z-map.height*.5f)*k};
}
constexpr int dockSite(int option){return option==2?Summit:option==1?Oasis:Harbour;}
constexpr int dockIndex(int site){return site==Summit?2:site==Oasis?1:0;}
constexpr V3 dialTile(int i){return {638.f+108*(i%4),0,282.f+108*(i/4)};}
inline int compass(int dx,int dz){return dz<0?0:dx>0?1:dz>0?2:dx<0?3:-1;}
constexpr V3 heading(int d){
    return {d==1?1.f:d==3?-1.f:0.f,0,d==0?-1.f:d==2?1.f:0.f};
}
}
