#pragma once
#include "Shipyard.h"
namespace tide::riverside {
void marketplace(Mesh& m,int id,V3 p,float yaw,float h,int kind);
void causeway(Mesh& m,int id,int room,V3 center,float r);
void taxman(Mesh& m,const Game& g,V3 at,float t);
void token(Mesh& m,V3 p,int id,float k,float turn);
void refugees(Mesh& m,const Game& g);
}
