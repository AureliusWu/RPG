#include "Tide.h"
#include <cmath>

namespace tide {
const wchar_t* Train::announcement()const{
    switch(line){
    case 0:return L"放索   ·   远离车顶中线，两条缆索先后扫过";
    case 1:return L"雨点   ·   在伞骨之间移动，避开脚下的水洼";
    case 2:return L"飞信   ·   紫色鸟笼会射出飞羽，可以弹回";
    case 3:return L"验票   ·   切口由左到右，迎着光线翻滚";
    case 4:return L"显影   ·   离开刚才的位置，另一班车也有底片";
    case 5:return L"滚汤   ·   靠近锅心，第二道沸浪再向外滚";
    default:return L"报时   ·   十字指针轮转，穿过指针之间的空隙";
    }
}
void Game::dispatchOrder(const Fighter& driver){
    auto& r=train;
    if(!riding()||!r.driver())return;
    const bool final=driver.phase==2;
    const int toward=railSide(driver.aim);
    const float x=std::clamp(driver.aim.x,r.rear()+1.46f,r.front()-1.46f);
    const V3 along{1,0,0},across{0,0,1},middle=coachPoint(r.car,toward);
    const V3 aimed={x,0,toward*trackGap};
    const int damage=24+r.line*2;
    const float extra=save.trip.gentle?.38f:0.f;
    auto stamp=[&](V3 p,float size,float delay,float hold=.0f){
        warned(HazardKind::Pool,p,{},size,0,delay+extra,damage,hold);
    };
    ++r.raids;
    r.orderTime=2.72f+extra;
    switch(r.line){
    case 0:
        for(int sign:{1,-1}){
            V3 end=coachPoint(r.car,sign*toward,0,-6.62f);
            warned(HazardKind::Beam,end,along,final?1.57f:1.27f,13.24f,extra+(sign==1?.97f:1.91f),damage,.23f);
        }
        cue("drag");break;
    case 1:
        for(int i=-1;i<=1;i++){
            const float offset=std::clamp(x+(i*4.38f),r.rear()+.36f,r.front()-.36f);
            V3 drop={offset,0,middle.z+(i==0?-.56f:1.09f)*toward};
            stamp(drop,i?1.62f:2.23f,i?1.61f:1.08f,.57f);
        }
        if(final)stamp(r.landing(aimed),1.89f,2.34f,.12f);
        cue("flood");break;
    case 2:
        for(int i:{-1,1}){
            const V3 origin=coachPoint(r.car,-toward,0,5.78f*i);
            warned(HazardKind::Echo,origin,unit(aimed-origin),0,0,extra+(i<0?.67f:1.37f),damage);
        }
        if(final)stamp(aimed,1.97f,1.62f,.13f);
        cue("arrow");break;
    case 3:
        for(int i=0;i<5;i++){
            V3 bottom=coachPoint(r.car,1,roofDepth,-5.36f+2.68f*i);
            warned(HazardKind::Beam,bottom,-across,.94f,(trackGap+roofDepth)*2,extra+1.f+(final?.233f:.347f)*i,damage);
        }
        cue("pawl");break;
    case 4:{
        // A glass negative captures where you stood when the shutter
        // opened. The other print freezes the place you dodged to.
        V3 negative=r.negative;
        stamp(negative,2.28f,1.06f);
        stamp(r.landing(negative),2.28f,1.45f);
        if(final){
            stamp(aimed,1.89f,1.86f);
            stamp(r.landing(aimed),1.89f,2.21f);
        }
        cue("glass");break;
    }
    case 5:
        warned(HazardKind::Halo,middle,{},7.46f,2.23f,extra+1.23f,damage,.18f);
        stamp(middle,2.41f,2.34f);
        if(final)stamp(r.landing(middle),2.87f,1.74f);
        cue("wave");break;
    default:
        for(int i=0;i<(final?3:2);i++){
            float angle=.24f+.57f*i;
            V3 d={std::cos(angle),0,std::sin(angle)};
            warned(HazardKind::Spokes,r.base(),d,.88f,11.12f,extra+1.18f+i*.703f,damage);
        }
        cue("peal");break;
    }
}
}
