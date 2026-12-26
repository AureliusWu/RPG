#pragma once
#include "Sails.h"

namespace tide::story {
using namespace arch;
constexpr V3 origin{450,0,0};
constexpr Color oak=0x61362a,rail=0xc07434,azure=0x379996,ink=0x122838;
constexpr Color warm=0xffffcc68,cold=0xff81fffb,red=0xffea6038;
struct Location {
    Mesh& m;
    const FirstBell& f;
    bool still;
    float time,t,k,dusk;
    Location(Mesh& mesh,const Game& g):
        m(mesh),f(g.film),still(g.save.trip.steady),
        time(still?0.f:f.at),t(f.at),k(still?.5f:f.progress()),dusk(ease((t-8.3f)*.4f)){}
    void sky()const;
    void water()const;
    void shipping()const;
    void bronzeBell()const;
    void coronation()const;
    void deck()const;
    void lantern(V3 p,float scale,Color c)const;
};
inline float ripple(float x,float z,float t){
    return .056f*std::sin(2.6f*t+z*1.7f+x*.29f)+.073f*std::cos(z*.73f-2*t-x*.5f);
}
}
