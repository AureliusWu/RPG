#pragma once
#include "ArchArt.h"

namespace tide::yard {
using namespace arch;
struct Swatch { Color deck,trim,base,wave,cloth,burn; };
const Swatch& pigment(int id);
void tower(Mesh& m,V3 p,float height,const Swatch& c);
void greatBell(Mesh& m,V3 p,float size,Color tint,float swing=0.f);
void anchor(Mesh& m,V3 p,float size,float angle,Color trim);
void ship(Mesh& m,V3 p,float scale,float a,const Swatch& paint,bool mast);
void shrine(Mesh& m,V3 p,Color c,float k=1.f);
void quayDress(Mesh& m,const Berth& b,const Swatch& c,int area,int index);
void passengerModel(Mesh& m,V3 p,float t,int id,int answer,bool walking);
void portLetters(Mesh& m,V3 base,const Game& g);
void clockSignals(Mesh& m,const Game& g);
void lift(Mesh& m,V3 p,const Swatch& c,float t,bool powered);
void clockCity(Mesh& m,const Berth& b,const Swatch& c,int id,int index);
void skyMotion(Mesh& m,const Game& g,const Swatch& c);
void chorister(Mesh& m,const Game& game,const Fighter& f);
void brokenMirror(Mesh& m,const Game& game,const Fighter& f);
void belledKnight(Mesh& m,const Game& game,const Fighter& f);
void hullMark(Mesh& m,V3 p,float scale,Color ink);
}
