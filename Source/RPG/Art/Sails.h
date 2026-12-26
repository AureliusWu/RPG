#pragma once
#include "Shipyard.h"

namespace tide::sail {
using namespace arch;
struct Frame {
    V3 base,x,y,z;
    Frame(V3 origin,V3 d,float scale,float lean=0,float pitch=0){
        z=unit(d+Y*pitch);x=unit(cross(d,Y)+Y*lean);
        y=unit(cross(x,z));
        x=unit(cross(z,y))*scale;y=y*scale;z=z*scale;base=origin;
    }
    V3 operator()(float a,float b,float c)const{return base+x*a+y*b+z*c;}
};
void lugger(Mesh& m,V3 p,V3 d,float scale,float time,int design,int flag,float roll,float flash,bool enemy,bool steady);
void leviathan(Mesh& m,const Raider& enemy,float t,bool steady);
void marking(Mesh& m,const Tender& s,float time,bool steady,Color color);
void warning(Mesh& m,const Chop& h,float t,bool steady);
void beacon(Mesh& m,const Tender& s,int index,int objective,float time,bool steady,Color color);
}
