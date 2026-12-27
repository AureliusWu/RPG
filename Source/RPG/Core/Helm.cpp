#include "Tide.h"

namespace tide {
namespace {
constexpr V3 mast={0,1,0};
V3 rotateArc(V3 d,float a){return d*std::cos(a)+cross(mast,d)*std::sin(a);}
V3 normal(V3 v){return length(v)>.001f?unit(v):V3{0,0,-1};}
void reduce(float& f,float dt){f=std::max(0.f,f-dt);}
}
void Game::mist(V3 p,Color color,float radius,float duration,V3 velocity){
    boat.foam.push_back({p,velocity,duration,duration,radius,color});
}
void Game::swell(V3 p,V3 dir,float radius,float span,float delay,float damage,int kind){
    boat.swells.push_back({p,unit(dir),radius,span,delay,delay,damage,kind});
    if(kind!=3)cue("pawl");
}
void Game::bolt(V3 p,V3 to,float speed,float damage,int type){
    V3 dir=normal(to-p);
    boat.darts.push_back({p,dir*speed,damage,type==0?4.11f:2.32f,type==2?.596f:type==3?.53f:.32f,type});
}
void Game::shipHit(float damage,V3 point){
    auto& s=boat;
    if(s.safe>0||!afloat()||!playing())return;
    if(s.fury>0){
        s.fury=0;s.safe=.67f;
        mist(s.p,0xffd8f6ff,2.81f,.42f);cue("glass");return;
    }
    float loss=damage*(save.trip.gentle?.58f:1.f)*(save.vow?1.28f:1.f);
    s.hp=std::max(0.f,s.hp-loss);
    if(s.hp<=0)review.impact(*this,nullptr,false,loss);
    s.v+=normal(s.p-point)*2.82f;
    s.safe=.91f;s.shake=.56f;s.hurt=.42f;
    mist(s.p,0xffff723b,1.34f,.53f);cue("hurt");
    if(s.hp<=0){
        save.charts.wrecks=std::min(100000000,save.charts.wrecks+1);
        dirty=true;enter(Mode::Wreck);cue("death");
    }
}
void Game::sink(int index,float damage,V3 from){
    auto& s=boat;
    Raider& f=s.enemies[index];
    if(f.hp<=0)return;
    if(f.guard>0){
        f.guard=std::max(0.f,f.guard-damage);
        mist(f.p,0xff96a9fa,1.42f,.21f);
        if(f.guard<=0){cue("glass");f.rest=1.32f;}
        damage*=.21f;
    }
    f.hp=std::max(0.f,f.hp-damage);
    f.flash=.28f;
    if(!f.boss()&&f.style!=Hull::Bastion)f.velocity+=normal(f.p-from)*1.43f;
    s.spirit=std::min(100.f,s.spirit+2.18f);
    mist(f.p,0xffffbf66,1.07f,.3f);
    if(f.hp>0){cue("hit");return;}
    mist(f.p,0xffff8851,3.f,.82f);cue("reeve");
    if(index==s.focus)s.focus=-1;
    s.score++;s.wind=std::min(100.f,s.wind+21);s.spirit=std::min(100.f,s.spirit+11);
    if(f.boss())s.shake=.71f;
}
void Game::helmRing(){
    auto& s=boat;
    s.change=0;
    s.high=!s.high;
    if(s.boon(4))s.fury=1;
    cue(s.high?"flood":"ebb");mist(s.p,0xff9dfceb,8.09f,.7f);
    float reach=s.rig==2?10.4f:7.37f;
    for(int i=0;i<int(s.enemies.size());++i){
        auto& f=s.enemies[i];
        if(f.hp<=0||length(f.p-s.p)>reach+f.radius)continue;
        if(!f.boss())f.rest=std::max(f.rest,1.02f);
        sink(i,s.rig==2?55.f:14.f,s.p);
    }
}
void Game::cannon(float dt,Input in){
    auto& s=boat;
    if(in.lock){
        const int n=int(s.enemies.size());
        int i=s.focus;
        s.focus=-1;
        for(int j=1;j<=n;++j){
            int k=(i+j)%n;
            if(s.enemies[k].hp>0){s.focus=k;cue("click");break;}
        }
    }
    float cost=s.flag==8?.8f:1.f;
    if(in.use&&s.bell<=0){
        s.change=.48f;s.bell=s.rig==2?2.1f:3.1f;
        cue("peal");
    }
    if(s.change>0){s.change-=dt;if(s.change<=0)helmRing();}
    if(in.parry&&s.braceWait<=0){
        s.braceWait=.78f;s.brace=(s.rig==2?.461f:.304f)+(s.flag==6?.109f:0.f)+(save.trip.gentle?.094f:0.f);
        cue("pawl");
    }
    if(in.heal&&s.patches>0&&s.hp<s.hpMax&&s.repair<=0){
        --s.patches;s.repair=2.31f;
        s.hp=std::min(s.hpMax,s.hp+(s.flag==4?78.f:56.f));cue("shrine");
        mist(s.p,0xff7ff6ca,2.13f,.47f);
    }
    if(in.skill&&s.spirit>=100){
        s.spirit=0;s.darts.clear();s.swells.clear();
        s.safe=1.37f;s.wind=100;s.glow=.95f;
        for(int i=0;i<int(s.enemies.size());++i)
            if(length(s.p-s.enemies[i].p)<17.f)sink(i,107.f,s.p);
        mist(s.p,0xffb9fdf9,17.f,.83f);cue("wave");cue("peal");
    }
    const int target=s.target();
    if(target<0)return;
    auto& f=s.enemies[target];
    const float range=length(f.p-s.p);
    if(range>s.gunRange()+f.radius)return;
    float speed=s.boon(0)?27.f:21.f;
    V3 lead=f.p+f.velocity*std::min(.44f,range/speed);
    V3 aim=normal(lead-s.p);
    auto loose=[&](float power,float offset){
        V3 origin=s.p+cross(mast,aim)*offset;
        bolt(origin,lead,speed,power,1);
    };
    if(s.gun<=0){
        ++s.chain;
        s.gun=s.gunPeriod();
        loose(s.rig==1?31.f:22.f,0.f);
        if(s.boon(5)&&s.chain%3==0)loose(23.f,.783f);
        cue("lance");
    }
    if(in.attack&&s.shot<=0){
        // Short-range fan: aim is automatic, positioning controls how
        // many of the outer darts can connect with the selected hull.
        s.shot=1.81f;
        for(int i=-1;i<=1;i++){
            V3 d=rotateArc(aim,.184f*i);
            bolt(s.p,s.p+d,speed,14.65f,1);
        }
        if(s.flag==2)loose(11.2f,.51f);
        mist(s.p+aim*.88f,0xffffc576,.89f,.23f);cue("fan");
    }
    if(in.heavy&&s.blast<=0&&s.wind>=38.f*cost){
        s.wind-=38.f*cost;s.blast=2.91f;
        float force=(s.rig==1?93.f:73.f)+(s.flag==5?22.f:0.f);
        bolt(s.p,f.p+f.velocity*std::min(.39f,range/27.f),28.f,force,2);
        s.v-=aim*2.14f;
        mist(s.p+aim*.93f,0xff8cf5ec,1.61f,.32f);cue("drag");
    }
}
void Game::breakwater(float dt){
    auto& s=boat;
    for(auto& dart:s.darts){
        dart.time-=dt;
        dart.p+=dart.v*dt;
        if(dart.time<=0)continue;
        if(!dart.type){
            if(length(dart.p-s.p)<=1.02f+dart.span){
                if(s.brace>0){
                    const int target=s.target();
                    V3 dir=target>=0?normal(s.enemies[target].p-s.p):-unit(dart.v);
                    dart.v=dir*26.f;dart.type=3;dart.damage=92;dart.time=2.31f;
                    s.wind=std::min(100.f,s.wind+18.f);
                    if(s.boon(1)){s.wind=100;s.hp=std::min(s.hpMax,s.hp+13.f);}
                    s.spirit=std::min(100.f,s.spirit+34);++s.parries;
                    s.braceWait=.1f;s.glow=.49f;cue("parry");
                    mist(s.p,0xffc3ffdd,2.7f,.54f);
                }else{
                    shipHit(dart.damage,dart.p);dart.time=0;if(!playing())return;
                }
            }
        }else{
            for(int i=0;i<int(s.enemies.size());++i){
                auto& target=s.enemies[i];
                if(target.hp<=0||length(target.p-dart.p)>target.radius+dart.span)continue;
                if(dart.type==2){
                    if(target.guard>0&&s.now().type!=ReachTask::Chain)target.guard=0;
                    if(!target.boss()&&target.style!=Hull::Bastion)target.velocity=unit(s.p-target.p)*7.f;
                }
                sink(i,dart.damage,s.p);dart.time=0;break;
            }
        }
        if(length(dart.p)>OpenRadius+5)dart.time=0;
    }
    std::erase_if(s.darts,[](const Dart& d){return d.time<=0;});
    for(auto& wave:s.swells){
        wave.time-=dt;
        if(wave.time>0)continue;
        const bool friendly=wave.kind==3;
        mist(wave.p,friendly?0xff7fcaff:0xffff7835,wave.radius,.381f);cue("wave");
        if(!friendly&&wave.hits(s.p)){shipHit(wave.force,wave.p);if(!playing())return;}
        for(int i=0;i<int(s.enemies.size());i++){
            const auto& f=s.enemies[i];
            if(f.hp>0&&wave.hits(f.p)&&(!f.boss()||friendly))sink(i,wave.force*(friendly?1.7f:1.f),wave.p);
        }
    }
    std::erase_if(s.swells,[](const Chop& h){return h.time<=0;});
}
void Game::helm(float dt,Input in){
    auto& s=boat;
    save.seconds+=dt;worldTime+=dt;
    s.t+=dt;s.since+=dt;
    reduce(s.safe,dt);reduce(s.brace,dt);reduce(s.braceWait,dt);reduce(s.blast,dt);
    reduce(s.gun,dt);reduce(s.shot,dt);reduce(s.dash,dt);reduce(s.bell,dt);
    reduce(s.shake,dt*2);reduce(s.hurt,dt);reduce(s.tailwind,dt);reduce(s.repair,dt);
    reduce(s.glow,dt);reduce(s.smoke,dt);
    s.wind=std::min(100.f,s.wind+dt*13.93f);
    for(auto& effect:s.foam){effect.remaining-=dt;effect.p+=effect.v*dt;}
    std::erase_if(s.foam,[](const Spray& spark){return spark.remaining<=0;});
    V3 heading=length(in.move)>.09f?unit(in.move):s.dir;
    float dashCost=(s.rig==0?19.f:27.f)*(s.flag==8?.8f:1.f);
    if(in.roll&&s.dash<=0&&s.wind>=dashCost){
        s.wind-=dashCost;s.dash=.75f;s.safe=std::max(s.safe,.392f);
        s.v=heading*18.3f;s.dir=heading;cue("flood");
        mist(s.p,0xff88e5ed,1.56f,.48f,-heading*2.f);
    }
    if(s.dash<=.48f){
        float thrust=s.maxSpeed()*(s.towing?.87f:1.f)*(s.tailwind>0?1.26f:1.f);
        V3 desired=heading*thrust*std::min(1.f,length(in.move));
        if(s.now().type==ReachTask::Current||s.now().type==ReachTask::Towboat){
            desired+=s.current*((s.high?1.0f:-1.f)*(s.now().type==ReachTask::Towboat?.86f:1.55f));
        }
        float gain=(s.rig==1?4.36f:6.77f)+(s.boon(3)?2.53f:0);
        s.v+=(desired-s.v)*std::min(1.f,gain*dt);
        if(length(in.move)>.09f){
            float yaw=std::atan2(dot(cross(mast,s.dir),heading),dot(s.dir,heading));
            s.dir=unit(rotateArc(s.dir,std::clamp(yaw,-gain*dt,gain*dt)));
            s.roll+=dt*(std::clamp(yaw,-1.f,1.f)-s.roll)*6.86f;
        }else s.roll*=1-6.68f*dt;
    }
    s.p+=s.v*dt;
    if(length(s.p)>OpenRadius){
        V3 dir=unit(s.p);s.p=dir*OpenRadius;s.v-=dir*std::max(0.f,dot(s.v,dir));
    }
    for(auto& reef:s.rocks){
        float r=reef.r+.91f;
        if(reef.r<=0||length(s.p-reef.p)>=r)continue;
        if(reef.breaks&&s.dash>.37f){
            mist(reef.p,0xfff1c887,3.18f,.71f);reef.r=0;cue("glass");s.spirit=std::min(100.f,s.spirit+21);continue;
        }
        V3 dir=normal(s.p-reef.p);
        s.p=reef.p+dir*r;s.v-=dir*std::min(0.f,dot(s.v,dir))*1.14f;
    }
    if(length(s.p-s.lastFoam)>.59f){
        V3 tangent=cross(mast,s.dir);
        for(float k:{-1.f,1.f})mist(s.p-s.dir*.98f+tangent*k*.37f,0x83c5c7,.365f,.89f,tangent*(k*1.6f));
        s.lastFoam=s.p;
    }
    cannon(dt,in);
    flotilla(dt);if(!playing())return;
    seaWeather(dt);breakwater(dt);if(!playing())return;
    salvage(dt);
}
}
