#pragma once
#include "ArchArt.h"
namespace tide {
void deckHull(Mesh& m);
void openCanopy(Mesh& m,int id);
void deckLife(Mesh& m,const Game& g);
void mechanical(Mesh& m,int id,V3 pos,float size,float turn,float t,bool gilt);
void companionLive(Mesh& m,const Game& g);
inline bool portraitView(const Game& g){return g.mode==Mode::Cabinet||g.mode==Mode::Order;}
inline V3 deckCamera(const Game& g){
    if(portraitView(g))return workbench(g.houseboat.station)+V3{3.63f,1.34f,.12f};
    return g.houseboat.eye*.87f+V3{0,.44f,-.08f};
}
}
