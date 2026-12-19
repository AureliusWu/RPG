#include "Tide.h"

namespace tide {
void Game::particles(V3 p,Color color,int count,float speed){
    for(int i=0;i<count;i++){
        float angle=i*2.4f+worldTime,v=(.4f+.6f*std::abs(std::sin(17.14f*i)))*speed;
        effects.push_back({p,{std::sin(angle)*v,v*(1+i%4)*.29f,std::cos(angle)*v},0,.22f+.08f*(i%5),.035f+.014f*(i%3),color,0,0});
    }
}
void Game::wave(V3 p,Color color,float radius,float life){
    effects.push_back({p,{},0,life,radius,color,1,0});
}
void Game::think(Fighter& e,float dt){
    e.elapsed+=dt;
    if(e.health<=0)return;
    bool boss=e.kind==Kind::Boss,archer=e.kind==Kind::Archer,brute=e.kind==Kind::Brute;
    e.flash=std::max(0.f,e.flash-dt*5.8f);
    e.stagger=std::max(0.f,e.stagger-4.f*dt);
    e.cool=std::max(0.f,e.cool-dt);e.moving=0;
    V3 to=hero.p-e.p;float dist=length(to);V3 aim=unit(to);
    if(arena!=boss)return;
    if(boss||dist<(archer?9.f:brute?7.6f:6.1f))e.alert=true;
    if(!boss&&!cryptActive&&(dist>12.5f||length(e.home-e.p)>11.f))e.alert=false;
    if(!e.alert){
        if(length(e.p-e.home)>.1f){e.dir=unit(e.home-e.p);e.moving=.65f;move(e,e.dir*dt*2.65f);}
        if(e.state!=Act::Idle){e.act(Act::Idle,1);e.broken=false;}
        return;
    }
    if(boss&&e.phase==1&&e.health<=e.cap*.53f){
        e.phase=2;e.turn=2;e.broken=false;e.act(Act::Windup,1.42f);e.variant=2;
        message(L"王冠崩裂   ·   红潮不可弹反，翻滚穿过",3.f);
        cue("roar");shake=.47f;
    }
    if(e.state==Act::Stun){
        if(e.pct()>=1){e.broken=false;e.act(Act::Idle,1);e.cool=.24f;}
        return;
    }
    float gap=boss?1.54f:brute?1.18f:.92f;
    if(dist<gap&&hero.state!=Act::Dodge){
        if(dist<.001f)aim={0,0,1};
        move(hero,aim*((gap-dist)*.5f));move(e,-aim*((gap-dist)*.5f));
    }
    if(e.state==Act::Windup){
        if(e.pct()<.64f)e.dir=aim;
        if(e.pct()>=1){
            e.act(Act::Attack,boss?.86f:brute?.95f:.69f);
            cue(archer?"arrow":boss||brute?"heavy":"swing");
        }
        return;
    }
    if(e.state==Act::Attack){
        bool nova=boss&&e.variant==2;
        if(e.pct()<.16f&&!archer&&!nova)move(e,e.dir*(dt*(boss?9.f:4.f)));
        if(!e.hit&&e.pct()>=.12f){
            e.hit=true;
            if(archer){
                for(int i=-1;i<=1;i++){
                    V3 dir=unit(e.dir+V3{e.dir.z,0,-e.dir.x}*(i*.31f));
                    shots.push_back({e.p+dir*.35f,dir*8.4f,1.75f,21,false});
                }
            }else{
                if(nova){
                    wave(e.p,0xffff4939,5.6f,.36f);cue("wave");shake=.44f;
                    if(e.phase==2){
                        for(int i=0;i<12;i++){
                            float t=i*.523599f+worldTime;
                            V3 ray={std::sin(t),0,std::cos(t)};
                            shots.push_back({e.p+ray,ray*5.7f,2.3f,19,false});
                        }
                    }
                }
                float radius=nova?5.6f:boss?4.f:brute?3.3f:2.35f;
                if(dist<radius&&(nova||dot(e.dir,aim)>(e.variant==1?-.3f:.13f)))
                    hurt(&e,nova?41:boss?34:brute?31:20,e.p,!nova);
            }
        }
        if(e.pct()>=1){
            e.act(Act::Idle,1);e.cool=boss?(e.phase==2?.13f:.44f):archer?.94f:.65f;
        }
        return;
    }
    e.dir=aim;
    bool wide=boss&&e.turn%3==2;
    float start=wide?5.4f:boss?4.45f:brute?3.2f:archer?9.3f:2.4f;
    if(e.cool<=0&&dist<start){
        e.variant=e.turn++%(boss?3:2);
        float prep=wide?1.15f:boss?.82f:brute?1.f:archer?.9f:.72f;
        e.act(Act::Windup,prep*(e.phase==2?.81f:1.f));
        cue("warning");return;
    }
    float speed=boss?(e.phase==2?4.35f:3.25f):brute?2.45f:2.95f;
    if(archer&&dist<4.3f){e.moving=.62f;move(e,-aim*(dt*2.f));}
    else if(dist>start*.76f){
        e.moving=1;
        if(!boss&&!cryptActive&&std::abs(e.p.x)>8&&std::abs(e.p.x)<17&&std::abs(e.p.z)>2.4f)
            aim=unit(V3{0,0,-e.p.z});
        move(e,aim*dt*speed);
    }
    for(auto& o:mobs)if(&e!=&o&&o.health>0&&length(o.p-e.p)<1.22f)
        move(e,unit(e.p-o.p)*dt*1.6f);
}
}
