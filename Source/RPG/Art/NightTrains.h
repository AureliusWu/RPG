#pragma once
#include "ArchArt.h"

namespace tide::railArt {
using namespace arch;
constexpr Color iron=0x192933,linen=0xe7d1a8,brass=0xc18c43,hot=0xffff9a36,brake=0xffe43217;
constexpr Color paint[RailLines][2]={
    {0x176467,0x844229},{0x375782,0x686378},{0x993d48,0x4c3870},{0x654481,0x394265},
    {0x316889,0x257a82},{0xa34b25,0x614124},{0x8d2233,0x4e3135}
};
inline void rivet(Mesh& m,V3 p,float s,Color c){
    m.rod(p,p+Y*(s*.56f),s,s*.713f,c,6);
}
void rollingStock(Mesh& m,int line,int n,int side);
void passingCity(Mesh& m,const Game& g);
}
