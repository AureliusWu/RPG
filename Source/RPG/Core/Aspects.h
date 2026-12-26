#pragma once
#include "Seas.h"

namespace tide {
constexpr float borrowTime=8.f;
enum class Outline { Sweep, Lane, Disc, Cross };
struct MoveShape {
    Outline kind=Outline::Sweep;
    float span=0,width=0,power=0,breakage=0,duration=.5f;
    // For sweeps width is the cosine of the half-angle. For lanes and crosses
    // it is the half-width. A disc lands at a target within span.
};
struct Aspect {
    const wchar_t *title,*light,*heavy,*gift,*advice,*memory;
    const char* sound;
    Color color;
    MoveShape quick,force;
};
const Aspect& aspectOf(int id);
const wchar_t* shapeName(int id);

struct Impression {
    MoveShape form{};
    V3 at{},direction{0,0,-1};
    float tick=0,life=0,delay=0;
    int id=0;
    bool heavy=false,echo=false;
    bool includes(V3 point,float body=0)const;
};
struct Borrow {
    float left=0,flare=0,rush=0;
    int active=0,heat=0;
    bool releasing=false,paired=false,restored=false;
    V3 post{},dash{};
    std::vector<Impression> traces;
    bool on()const{return active>0;}
};
}
