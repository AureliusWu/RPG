#include "Tide.h"

namespace tide {
namespace {
constexpr float circle=6.283185307f;
V3 spoke(float angle){return {std::sin(angle),0,-std::cos(angle)};}
V3 perpendicular(V3 dir){return {dir.z,0,-dir.x};}
}
int Game::glyphCount()const{
    if(delve.room<0)return 0;
    switch(cave().rooms[delve.room].kind){
    case Stone::Rays:return 5;
    case Stone::Furnace:return 6;
    case Stone::Wings:return 7;
    case Stone::Garden:return 6;
    case Stone::Twin:return 4;
    case Stone::Chimes:return 5+land()/4;
    case Stone::Hunt:return 6;
    default:return 0;
    }
}
V3 Game::glyph(int i)const{
    if(delve.room<0)return hero.p;
    auto& floor=cave().rooms[delve.room];
    int sea=land();
    float angle=.61f*sea;
    int step=std::max(i,0);
    float radius=floor.r*.63f;
    switch(floor.kind){
    case Stone::Chimes:{
        int sequence[]={0,1,3,2,3,0,2,1,0,3,1,2,3,2,0,1};
        int order=i<0?-i-1:(sequence[(step+sea)%16]+sea)%4;
        angle=order*circle/4;break;
    }
    case Stone::Furnace:
        angle+=(step/2)*circle/3+(step%2)*circle*.5f;break;
    case Stone::Hunt:
        angle+=delve.age*(sea%2?.39f:-.414f)+step*2.56f;
        radius*=.93f+.16f*std::sin(delve.age*2.f);
        break;
    case Stone::Wings:
        angle+=1.35f*step;radius*=step%2?.66f:1.12f;break;
    case Stone::Rays:
        angle+=step*circle*.4f;break;
    case Stone::Twin:
        angle+=step*circle*.25f;break;
    case Stone::Garden:
        angle+=step*2.39f;radius*=step%2?.54f:1.14f;break;
    default:return floor.spot();
    }
    return floor.spot()+spoke(angle)*radius;
}
void Game::cliffFight(float dt,Input in){
    auto& s=delve;int id=s.room;
    const auto& floor=cave().rooms[id];
    auto kind=floor.kind;
    V3 centre=floor.spot();float r=floor.r;
    s.age+=dt;s.timer-=dt;s.pulse=std::max(0.f,s.pulse-dt);
    s.torch=std::max(0.f,s.torch-dt);
    if(floor.violent()){
        bool alive=false;
        for(auto& f:mobs)alive|=f.health>0;
        if(!alive){carve(id);return;}
    }
    if(floor.puzzle()){
        const V3 markPt=glyph(s.progress);
        bool near=length(markPt-hero.p)<(kind==Stone::Furnace?3.13f:kind==Stone::Chimes?2.82f:2.11f);
        bool triggered=near;
        if(kind==Stone::Chimes||kind==Stone::Furnace)triggered=near&&in.use&&hero.state==Act::Idle;
        if(kind==Stone::Chimes&&in.use&&!near){
            for(int i=0;i<4;i++)if(length(hero.p-glyph(-1-i))<2.82f){
                message(L"音高不对   ·   之前的钟音保留",1.66f);cue("pawl");
                warned(HazardKind::Pool,hero.p,{},2.67f,0,1.54f,18);break;
            }
        }
        if(kind==Stone::Twin){
            // Each quarter turn a different mirror becomes the active one.
            V3 delta=hero.p-centre;
            if(in.use&&hero.state==Act::Idle){
                s.flipped=!s.flipped;cue("glass");wave(centre,0xff82f3e2,r,.36f);
            }
            V3 twin=centre+(s.flipped?V3{-delta.x,0,delta.z}:V3{delta.x,0,-delta.z});
            V3 target=markPt-centre;
            s.haunt=twin;s.symbol=centre+(s.progress%2?V3{-target.x,0,target.z}:V3{target.x,0,-target.z});
            triggered=near&&length(twin-s.symbol)<2.11f;
            if(near&&!triggered&&msgTime<=0)message(bindLabel(10)+L"    转动棱镜，使镜影站在白印上",1.38f);
        }
        if(triggered){
            s.progress++;s.halo=.51f;cue(kind==Stone::Chimes?"peal":"pickup");
            wave(markPt,0xff9afcd8,2.64f,.58f);
            stamina=std::min(maxStamina(),stamina+22);
            if(kind==Stone::Wings){s.sprint=2.23f;inv=std::max(inv,.31f);}
            if(kind==Stone::Garden)hero.health=std::min(hero.cap,hero.health+8.f);
            if(kind==Stone::Furnace){
                s.carrying=s.progress%2==1;
                if(!s.carrying){cue("seal");hero.health=std::min(hero.cap,hero.health+13.f);}
            }
            if(s.progress>=glyphCount()){carve(id);return;}
        }
    }
    if(s.timer>0)return;
    int strikeId=s.round++;
    V3 axis=spoke(.37f*land()+strikeId*.833f);
    auto beam=[&](V3 from,V3 v,float width,float delay){
        warned(HazardKind::Beam,from-v*(r+1),v,width,2*r+2,delay,floor.boss()?25:18);
    };
    auto pool=[&](V3 at,float size,float delay){
        warned(HazardKind::Pool,at,{},size,0,delay,floor.boss()?28:18);
    };
    if(floor.boss()){
        // Each keeper echoes the local traversal puzzle. Prisms emit a
        // constant-width front. The needle and tide effects are concentric.
        s.timer=mobs.front().phase==1?6.28f:4.19f;
        switch(land()){
        case 1:beam(hero.p,axis,1.91f,1.44f);break;
        case 2:
            for(int i=-1;i<=1;++i)pool(hero.p+axis*(i*3.57f),2.38f,1.38f+(i+1)*.31f);
            break;
        case 3:
            warned(HazardKind::Halo,hero.p,{},7.63f,3.22f,1.38f,24);
            pool(hero.p,2.98f,2.22f);break;
        case 4:beam(hero.p,axis,1.52f,1.22f);beam(centre*2-hero.p,perpendicular(axis),1.66f,2.06f);break;
        case 5:
            for(int j=-1;j<=1;j++)beam(centre+perpendicular(axis)*(j*4.82f),axis,1.54f,1.21f+.44f*(j+1));
            break;
        case 6:
            for(float k:{-1.f,1.f}){
                V3 at=centre+axis*k*(r*.74f);
                warned(HazardKind::Echo,at,unit(hero.p-at),0,0,k<0?1.14f:1.86f,19);
            }
            break;
        case 7:warned(HazardKind::Spokes,centre,axis,1.26f,r,1.69f,22);break;
        case 8:
            warned(HazardKind::Halo,centre,{},7.79f,3.f,1.44f,27);
            warned(HazardKind::Halo,centre,{},r,7.79f,2.24f,25);break;
        }
        return;
    }
    s.timer=floor.puzzle()?3.38f:6.13f;
    switch(kind){
    case Stone::Twin:
        pool(centre*2.f-hero.p,3.12f,1.55f);pool(hero.p,2.78f,2.18f);break;
    case Stone::Rays:case Stone::Sentry:
        beam(centre,axis,1.37f,1.63f);beam(centre,perpendicular(axis),1.37f,2.26f);break;
    case Stone::Hunt:
        warned(HazardKind::Halo,centre,{},7.82f,3.24f,1.82f,16);break;
    case Stone::Furnace:
        pool(hero.p,3.03f,1.45f);pool(hero.p+axis*3.74f,2.42f,2.03f);break;
    case Stone::Garden:case Stone::Quarry:
        warned(HazardKind::Pool,hero.p,{},2.48f,0,1.39f,16,.8f);break;
    case Stone::Chimes:case Stone::Kennel:
        beam(hero.p,axis,1.31f,1.71f);break;
    default:warned(HazardKind::Spokes,centre,axis,1.26f,r,1.58f,17);break;
    }
}
}
