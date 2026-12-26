#include "Sails.h"

namespace tide {
namespace sail {
namespace {
void fort(Mesh& m,V3 p,V3 d,float flash){
    Color body=mix(0x524146,gilt,std::clamp(flash*4,0.f,1.f));
    m.rod(p,p+Y*1.11f,1.6f,1.22f,body,8);
    for(float j:{.19f,.94f,1.16f})
        m.rod(p+Y*j,p+Y*(j+.13f),1.63f-j*.21f,1.46f-j*.14f,bronze,8);
    for(int i=0;i<8;i++){
        float a=i*tau/8;
        m.box(p+Y*1.46f+ray(a)*1.09f,{.57f,.59f,.41f},body,a);
    }
    m.ball(p+Y*1.59f,{.96f,.82f,.96f},coal,8,5);
    m.rod(p+Y*1.86f,p+d*1.62f+Y*2.36f,.43f,.32f,bronze,8);
    m.rod(p+d*1.62f+Y*2.36f,p+d*1.64f+Y*2.375f,.27f,.28f,0xfffa4731,8);
}
void raiders(Mesh& m,const Tender& s,float t,bool steady){
    int aim=s.target();
    for(int j=0;j<int(s.enemies.size());++j){
        auto& f=s.enemies[j];if(f.hp<=0)continue;
        V3 p=f.p+Y*.091f;
        if(f.boss())leviathan(m,f,t,steady);
        else if(f.style==Hull::Bastion)fort(m,f.p,f.dir,f.flash);
        else lugger(m,f.p,f.dir,f.style==Hull::Sculler?.8f:.87f,t,3+int(f.style),0,0,f.flash,true,steady);
        Color c=f.guard>0?0xffab90ef:0xffee523d;
        if(f.wind>0){
            float radius=f.radius+1.36f*f.wind;
            V3 shot=unit(f.aim-f.p);
            orbit(m,p,Z*radius,X*radius,.134f,c,24,.082f,t);
            V3 normal=cross(Y,shot);
            V3 p1=p+shot*(radius+.32f);
            m.tri(p1-normal*.42f,p1+normal*.42f,p1+shot*.65f,c);
            gem(m,p+Y*(f.boss()?3.53f:2.68f),.22f,.47f,fire);
        }
        if(f.guard>0)disk(m,p,f.radius+.26f,.12f,c,19,.061f);
        if(j==aim&&length(f.p-s.p)<=s.gunRange()+f.radius)
            orbit(m,p+Y*.137f,Z*(f.radius+.36f),X*(f.radius+.36f),.133f,0xffffcb65,6,.58f,t*.5f);
    }
}
void guide(Mesh& m,const Tender& s,float t,bool steady,Color c){
    V3 p=s.p+Y*.156f;
    disk(m,p,1.34f,.09f,s.safe>0?light:foam,27,.186f);
    if(s.fury>0||s.brace>0){
        float radius=s.brace>0?1.86f:1.61f;
        for(int j=0;j<2;j++){
            orbit(m,p+Y*.57f,X*radius,Z*radius+Y*(j?.38f:-.38f),.118f,s.brace>0?light:foam,39,.16f);
        }
    }
    if(s.change>0){
        float radius=(s.rig==2?10.4f:7.37f)*s.change/.48f;
        disk(m,p,radius,.157f,s.high?light:foam);
    }
    if(s.towing){
        V3 at=s.passengerP+Y*.18f;
        rope(m,p+Y*.5f,at+Y*.46f,.13f,gilt,.047f);
        if(s.now().type==ReachTask::Rescue){
            m.rod(at,at+Y*.37f,.68f,.71f,0x9d6532,8);
            disk(m,at+Y*.41f,.71f,.15f,light);
            m.ball(at+Y*.68f,{.29f,.35f,.29f},pearl,7,5);
        }else lugger(m,at,unit(s.p-at),.62f,t,4,0,0,0,false,steady);
    }
    V3 delta=s.guide()-s.p;
    if(length(delta)>4.21f){
        V3 u=unit(delta),v=cross(Y,u);
        float pulse=steady?0:.13f*std::sin(5*t);
        for(int j=0;j<2;j++){
            V3 at=p+u*(2.73f+.58f*j+pulse);
            for(float k:{-1.f,1.f})band(m,at,at-u*.45f+v*k*.43f,.137f,c);
        }
    }
}
}
}
void skiffLive(Mesh& m,const Game& g,Mesh* front){
    using namespace sail;
    auto& s=g.boat;
    const bool steady=g.save.trip.steady;
    float t=steady?0:s.t;
    constexpr Color water[]={0xff71e2ed,0xffffa666,0xff88ffce,0xff89aaff,0xffe990e5,0xfffacc67,0xffa6e6fa,0xffff8355};
    Color tint=water[s.route%8];
    marking(m,s,t,steady,tint);
    for(auto& h:s.swells)warning(m,h,t,steady);
    int goal=s.nextMark();
    for(int j=0;j<int(s.marks.size());++j)
        beacon(m,s,j,goal,t,steady,foam);
    guide(m,s,t,steady,goal>=0?(s.wantsBell()?light:foam):fire);
    raiders(m,s,t,steady);
    for(auto& e:s.foam){
        float k=std::max(.02f,1-e.remaining/e.full);
        float r=e.radius*std::sqrt(k);
        if(e.radius<.49f){
            orbit(m,e.p+Y*.049f,X*r,Z*r*.76f,.09f,shade(e.color,1-k*.61f),7,.25f);
        }else{
            disk(m,e.p+Y*.196f,r,.17f*(1-k)+.02f,e.color,24,.36f);
            if(!steady)for(int i=0;i<7;++i){
                auto v=ray(i*2.416f)*r*.67f;
                gem(m,e.p+v+Y*(.12f+4.2f*k*(1-k)),.074f*(1-k),.154f*(1-k),e.color,4);
            }
        }
    }
    size_t from=m.faces.size();
    lugger(m,s.p,s.dir,1.f,t,s.rig,s.flag,s.roll,s.hurt,false,steady);
    size_t to=m.faces.size();
    bool overlap=false;
    for(auto& f:s.enemies)if(f.hp>0&&length(f.p-s.p)<4.2f+f.radius)overlap=true;
    auto projectile=[&](const Dart& d){
        V3 at=d.p+Y*.88f,v=unit(d.v);
        Color shine=d.type==0?0xffffad33:d.type==2?0xff98c5ff:d.type==3?0xffc5ffe7:0xff75d3c5;
        float w=d.type==1?.173f:d.span;
        m.rod(at-v*1.19f,at,.036f,w*.77f,d.type?0x72b5c9:0xffef4f23,5);
        gem(m,at,w,w*(d.type==0?1.17f:1.92f),shine,6,v);
        if(!d.type){
            orbit(m,at,X*.46f,Y*.46f,.076f,light,9);
            disk(m,d.p+Y*.171f,.51f,.092f,0xa13d26,10);
        }
    };
    for(auto& d:s.darts)projectile(d);
    if(!front)return;
    // Bring the actual hull and hostile projectiles forward along their
    // original sightlines when a large ship or sail could conceal them.
    const V3 eye=cameraTarget(g)+V3{0,14,15}*cameraScale(g);
    auto project=[&](V3 p){return p+(eye-p)*.315f;};
    auto pass=[&](size_t begin,size_t end,float strength,float delta){
        for(size_t i=begin;i<end;++i){
            const auto& tri=m.faces[i];
            auto bump=[&](V3 p){return project(p)+(eye-p)*delta;};
            front->tri(bump(tri.a),bump(tri.b),bump(tri.c),mix(tri.color,0x93dbe3,strength));
        }
    };
    if(overlap)pass(from,to,.21f,0);
    if(!s.darts.empty())pass(to,m.faces.size(),0,.066f);
}
}
