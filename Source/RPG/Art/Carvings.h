#pragma once
#include "Shipyard.h"

namespace tide::basalt {
using namespace arch;
struct Stonework {Color tile,stone,edge,accent,lamp,abyss;};
const Stonework& colours(int island);
void spire(Mesh& m,V3 p,float size,int sea,int shape);
void pulley(Mesh& m,V3 p,V3 d,Color glow,float s);
void insignia(Mesh& m,const Game& game,const Fighter& f,V3 origin);
void reading(Mesh& m,const Game& game);
}
