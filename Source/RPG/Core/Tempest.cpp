#include "Tide.h"

namespace tide {
namespace {
constexpr float tau=6.2831853f;
V3 arc(V3 v,float a){float s=std::sin(a),c=std::cos(a);return {c*v.x-s*v.z,0,s*v.x+c*v.z};}
float sq(float v){return v*v;}
}

bool hazardCovers(const Hazard& h,V3 p){
    const V3 delta=p-h.p;
    switch(h.kind){
    case HazardKind::Beam:{
        float z=dot(delta,h.dir);
        return z>=0&&z<=h.span&&std::abs(delta.x*h.dir.z-delta.z*h.dir.x)<=h.radius;
    }
    case HazardKind::Halo:return dot(delta,delta)>=sq(h.span)&&dot(delta,delta)<=sq(h.radius);
    case HazardKind::Spokes:
        {
            float a=std::abs(dot(delta,h.dir)),b=std::abs(delta.x*h.dir.z-delta.z*h.dir.x);
            return std::min(a,b)<=h.radius&&std::max(a,b)<=h.span;
        }
    case HazardKind::Echo:return false;
    default:return dot(delta,delta)<=sq(h.radius);
    }
}
void Game::warned(HazardKind kind,V3 p,V3 axis,float r,float span,float delay,int damage,float linger){
    run.dangers.push_back({kind,p,unit(axis),r,span,delay,delay,linger,damage,false});
}
void Game::hazards(float dt){
    for(auto& pulse:run.dangers){
        pulse.life-=dt;
        if(pulse.life>0)continue;
        if(!pulse.fired){
            if(below()&&echo.active>=0&&reachMap().ports[echo.active].job==Job::Kiln&&pulse.kind==HazardKind::Pool&&!sheet().high){
                for(auto& foe:mobs)if(foe.health>0&&hazardCovers(pulse,foe.p))strike(foe,96,63,unit(foe.p-pulse.p));
            }
            if(pulse.kind==HazardKind::Echo){
                for(int k=-1;k<=1;k++)shots.push_back({pulse.p,arc(pulse.dir,k*.27f)*8.75f,2.4f,pulse.damage,false});
                cue("arrow");
            }else{
                if(pulse.kind==HazardKind::Pool||pulse.kind==HazardKind::Halo)wave(pulse.p,0xffff6748,pulse.radius,.27f);
                else wave(pulse.p+pulse.dir*(pulse.span*.5f),0xffff7944,1.45f,.27f);
                shake=std::max(shake,.18f);cue("wave");
            }
        }
        if((!pulse.fired||pulse.life>=-pulse.linger)&&hazardCovers(pulse,hero.p))hurt(nullptr,pulse.damage,pulse.p,false);
        pulse.fired=true;
        if(!playing()){
            if(pulse.kind==HazardKind::Halo)lesson=L"环形浪潮的中央是安全区。往里滚，别跟着外圈跑。";
            if(pulse.kind==HazardKind::Pool)lesson=L"落点固定后离开红圈。归潮可以驱散附近的圆形陷阱。";
            if(pulse.kind==HazardKind::Spokes)lesson=L"向红线之间的扇形空隙移动。先躲最亮的那一组。";
            if(pulse.kind==HazardKind::Beam)lesson=L"红线会依次落下。向侧面翻滚，再避开残留的火焰。";
            return;
        }
    }
    std::erase_if(run.dangers,[](const Hazard& h){return h.life<-(h.linger+.19f);});
}
void Game::breakWave(V3 p,int count,float speed,int damage,float offset){
    for(int i=0;i<count;i++){
        float theta=offset+tau*i/count;
        V3 dir={std::sin(theta),0,std::cos(theta)};
        shots.push_back({p+dir*.36f,dir*speed,3.8f,damage,false});
    }
}
void Game::seaChange(Fighter& f){
    f.phase++;f.stagger=0;f.broken=false;f.turn=0;
    f.pattern=static_cast<Pattern>(int(Pattern::Corsair)+(f.aspect==9?7:f.aspect-1));
    f.dir=unit(hero.p-f.p);f.aim=hero.p;
    f.act(Act::Windup,1.47f);f.variant=2;
    if(f.role==Role::Regent)f.pattern=f.phase==2?Pattern::Maw:Pattern::Orbit;
    if(!f.lord())f.pattern=Pattern::Wheel;
    cue("roar");shake=.37f;
    particles(f.p+V3{0,1,0},0xffe2b279,41,3.9f);
    if(f.lord()){
        static const wchar_t* const calls[]={L"折锚   ·   侧身避开双线",L"扑火   ·   离开落羽标记",
            L"蔓生   ·   绕出藤丛",L"畔影   ·   留心第二道斩痕",L"炉鸣   ·   躲开地上的熔沟",
            L"替身   ·   旧影也会发射暗器",L"星蚀   ·   找到十字之间的空隙",
            L"吞灯   ·   龙息过后会再卷起巨浪",L"王冠崩裂   ·   记住八海的招式"};
        message(calls[f.aspect-1],2.75f);
    }
}

void Game::attackPattern(Fighter& e){
    const bool major=e.major(),boss=e.lord();
    V3 dir=e.dir,point=e.p,delta=hero.p-point,side={dir.z,0,-dir.x};
    float gap=length(delta);
    const int strength=(boss?31:major?27:e.role==Role::Bulwark?24:16)+std::max(0,e.aspect-1)*2;
    auto blow=[&](float reach,float threshold,int damage,bool block){
        if(gap<=reach&&(threshold<=-1||dot(dir,unit(delta))>=threshold))hurt(&e,damage,point,block);
    };
    auto fan=[&](int sides,float angle,float speed,int damage){
        for(int i=-sides;i<=sides;i++){
            V3 ray=arc(dir,i*angle);
            shots.push_back({point+ray*.35f,ray*speed,3.3f,damage,false});
        }
        cue("arrow");
    };
    auto beam=[&](V3 start,V3 tangent,float width,float range,float delay,float stay=0.f){
        warned(HazardKind::Beam,start,tangent,width,range,delay,strength,stay);
    };
    auto mine=[&](V3 p,float r,float delay,float stay=0.f){
        warned(HazardKind::Pool,p,{},r,0,delay,strength,stay);
    };
    auto shell=[&](V3 p,float inner,float outer,float delay){
        warned(HazardKind::Halo,p,{},outer,inner,delay,strength);
    };
    const bool frenzy=e.phase>1;
    switch(e.pattern){
    case Pattern::Slash:
        blow(boss?4.6f:major?4.f:e.kind==Kind::Brute?3.5f:2.8f,.06f,strength,true);break;
    case Pattern::Sweep:
        blow(major?4.75f:3.5f,-.62f,strength+4,true);break;
    case Pattern::Charge:{
        float x=dot(dir,delta);
        if(x>=-.55f&&x<=9.f&&std::abs(dot(side,delta))<1.34f)hurt(&e,strength,point,true);
        break;
    }
    case Pattern::Volley:fan(e.role==Role::Gun?0:1,.32f,e.role==Role::Gun?7.25f:8.5f,strength);break;
    case Pattern::Rupture:mine(e.aim,2.65f,.97f,.12f);break;
    case Pattern::Cones:fan(2,.38f,8.25f,strength);break;
    case Pattern::Wheel:
        blow(major?5.2f:3.75f,-1,strength+4,false);
        wave(e.p,0xffff6547,major?5.2f:3.75f,.33f);cue("wave");
        if(major&&frenzy)breakWave(point,9,5.1f,17,e.elapsed);break;
    case Pattern::Barrage:
        fan(2,.28f,8.6f,18);
        warned(HazardKind::Echo,point,unit(hero.p-point),0,0,.64f,19);break;
    case Pattern::Dive:{
        // The destination is frozen during the wind-up and never leaves the
        // current stage. The aftershock can be rolled but cannot be parried.
        wave(point,0xff78dcff,2,.45f);
        if(frontier()&&inBounds(e,e.aim))e.p=e.aim;
        else if(!frontier()&&e.aim.z<=-18.9f)e.p=e.aim;
        mine(e.p,3.28f,.7f);
        break;
    }
    case Pattern::Sickle:
        blow(3.25f,-.36f,strength,true);
        if(e.state!=Act::Stun)beam(point-dir*2,dir,.85f,10,1.25f);break;
    case Pattern::Quake:
        mine(point,3.2f,.56f);shell(point,3.2f,8.15f,1.34f);break;
    case Pattern::Focus:
        warned(HazardKind::Spokes,hero.p,dir,1.03f,30,1.38f,strength);break;
    case Pattern::Corsair:
        beam(point-dir*2,dir,1.65f,22,.87f);
        if(frenzy)for(float n:{-1.f,1.f})beam(point-dir*2+side*(4.f*n),dir,1.18f,22,1.72f);
        shell(point,5.1f,10.3f,2.03f);break;
    case Pattern::Tide:
        fan(frenzy?4:3,.27f,7.4f,20);
        for(int i=-1;i<=1;i++)mine(e.aim+side*(i*3.54f),1.86f,1.23f+.24f*std::abs(i),.5f);
        break;
    case Pattern::Bloom:
        for(int j=0;j<(frenzy?7:5);j++){
            V3 blossom=j?e.aim+arc(dir,j*1.0472f)*4.6f:e.aim;
            mine(blossom,j?1.75f:2.5f,.82f+j*.156f,.75f);
        }
        if(frenzy)fan(1,.45f,6.8f,17);break;
    case Pattern::Rime:
        beam(point-dir*3,dir,1.48f,23,.64f);
        beam(e.aim-side*13,side,1.56f,26,1.32f);
        if(frenzy)beam(e.aim-dir*13,dir,1.56f,26,2.04f);
        break;
    case Pattern::Hammer:
        for(int j=-2;j<=2;j++)beam(point+side*(j*4.f)-dir*13,dir,1.38f,26,.65f+std::abs(j)*.57f,.36f);
        mine(e.aim,2.3f,1.6f);break;
    case Pattern::Phantom:
        for(int j:{-1,1}){
            V3 origin=point+side*(j*5.f);
            warned(HazardKind::Echo,origin,unit(e.aim-origin),0,0,j<0?.78f:1.38f,20);
        }
        if(frontier()){
            const V3 center=chart(land()).sites[run.site];
            V3 opposite=center+(center-point)*.82f;
            if(inBounds(e,opposite))e.p=opposite;
        }
        mine(point,3.45f,.9f);break;
    case Pattern::Orbit:
        for(int j=0;j<(frenzy?3:2);j++)
            warned(HazardKind::Spokes,point,arc(dir,j*.59f),1.32f,32,1.f+j*.8f,strength);
        if(frenzy)mine(e.aim,2.35f,1.34f);
        break;
    case Pattern::Maw:
        beam(point-dir*2,dir,2.28f,23,.83f,.72f);
        shell(point,3.42f,8.2f,1.73f);
        if(frenzy){shell(point,8.2f,14.f,2.26f);breakWave(point,12,5.7f,19,.24f);}
        break;
    }
}
}
