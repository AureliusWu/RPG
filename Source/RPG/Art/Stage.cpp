#include "Scene.h"
#include "../Core/Tide.h"

namespace tide {
namespace {
constexpr float turn=6.2831853f;
V3 polar(float angle){return {std::sin(angle),0,std::cos(angle)};}
void ring(Mesh& m,V3 p,float r,float width,Color col,float a=0,float arc=turn,int n=48){
    p.y+=.095f;
    for(int i=0;i<n;i++){
        V3 v=polar(a+arc*i/n),w=polar(a+arc*(i+1)/n);
        m.quad(p+v*r,p+w*r,p+w*(r-width),p+v*(r-width),col);
    }
}
void model(Mesh& m,const Game& g,const Fighter& f){
    if(f.health<=0&&f.elapsed>1)return;
    bool hero=f.kind==Kind::Hero,boss=f.kind==Kind::Boss;
    if(!hero&&length(f.p-g.hero.p)>18)return;
    float t=g.worldTime;
    float pct=f.state==Act::Dead&&hero?std::min(g.modeTime*1.6f,1.f):f.pct();
    size_t b=m.faces.size();
    knight(m,{f.kind,f.state,pct,f.moving,t,f.variant,f.phase,f.flash,hero?g.save.weapon:0});
    float s=-f.dir.x,c=-f.dir.z;
    auto place=[&](V3 p){return V3{p.x*c+p.z*s,p.y,p.z*c-p.x*s}+f.p;};
    for(size_t i=b;i<m.faces.size();i++){
        auto& fce=m.faces[i];fce.a=place(fce.a);fce.b=place(fce.b);fce.c=place(fce.c);
    }
    if(f.state==Act::Dead)return;
    if(f.state==Act::Windup){
        bool nova=boss&&f.variant==2;
        float r=nova?5.6f:boss?4.f:f.kind==Kind::Brute?3.3f:2.35f;
        Color tint=nova?0xffff2d22:0xffffbf54;
        float a=std::atan2(f.dir.x,f.dir.z);
        float half=nova?turn*.5f:f.variant==1?1.875f:1.44f;
        if(f.kind==Kind::Archer){
            for(int i=-1;i<=1;i++){
                V3 dir=polar(a+i*.30f);
                V3 start=f.p+V3{0,.12f,0};
                m.rod(start,start+dir*(3+8*pct),.029f,.017f,tint,4);
            }
        }else{
            ring(m,f.p,r,.044f,tint,a-half,half*2);
            ring(m,f.p,r*pct,.11f,nova?0xffff5b3a:0xffffeb9a,a-half,half*2);
            if(!nova)for(int i:{-1,1})m.rod(f.p+V3{0,.1f,0},f.p+polar(a+half*i)*r+V3{0,.1f,0},.027f,.022f,tint,5);
        }
        if(pct>.75f){
            V3 p=f.p+V3{0,boss?3.2f:2.f,0};float q=std::sin((pct-.75f)*12.56f);
            m.ball(p,{q*.63f,.042f,.046f},0xfffffbdf);
        }
    }
    if(f.broken)ring(m,f.p,boss?1.8f:.89f,.055f,0xff91fbf9);
    if(hero&&(f.state==Act::Parry||g.parryGlow>0)){
        ring(m,f.p+V3{0,.72f,0},1.15f,.085f,0xff99ffef,std::atan2(f.dir.x,f.dir.z)-1.4f,2.8f);
    }
    if(hero&&g.spirit>=100)ring(m,f.p,.68f,.035f,0xffffbd53,t,4.58f);
}
void altar(Mesh& m,V3 p,float t,Color hot){
    m.rod(p,p+V3{0,.16f,0},.75f,.62f,0x393635,8);
    m.rod(p+V3{0,.16f,0},p+V3{0,.72f,0},.44f,.22f,0x8c6842);
    m.rod(p+V3{0,.69f,0},p+V3{0,.9f,0},.28f,.54f,0xc69758);
    for(int i=0;i<11;i++){
        V3 v=polar(i*2.4f)*(.18f*(1+std::sin(23.f*i)));
        m.rod(p+v+V3{0,.89f,0},p+v*.71f+V3{.08f*std::sin(t*6+i),1.22f+.3f*std::sin(31.f*i+5*t)+.6f/(i+1),0},.135f,0,i%3?hot:0xffffecc3,5);
    }
    ring(m,p,1.1f,.024f,hot,t,turn*.81f);ring(m,p,1.27f,.025f,0xd2ac64);
}
}
V3 cameraTarget(const Game& g){
    float q=g.shake*.255f;
    return g.eye+V3{q*std::cos(g.clock*119),.38f+q*std::sin(g.clock*83),0};
}
float cameraScale(const Game& g){return g.arena||g.cryptActive?1.075f:.89f;}
void buildFrame(const Game& g,Mesh& m){
    m.faces.clear();
    if(g.mode==Mode::Title||g.mode==Mode::Confirm||(!g.cryptActive&&g.mobs.empty()))return;
    float t=g.worldTime;
    if(g.cryptActive){
        for(int i=0;i<100;i++){
            float a=i*2.39996f+t*.14f,k=std::fmod(i*.3215f+t*.23f,1.f);
            V3 p=V3{0,4.6f*k,56}+polar(a)*(2+9.8f*std::abs(std::sin(i*12.47f)));
            float s=.018f+.019f*std::sin(3.14159f*k);
            m.ball(p,{s,2*s,s},0xffd8abff,4,2);
        }
        if(g.intermission>0)ring(m,{0,0,56},2.2f+g.intermission,.059f,0xffc089ff,t,turn*.91f);
    }else{
    tideEffects(m,g.hero.p,t,g.save.seals,g.mobs.back().phase);
    if(length(g.hero.p-boatman)<18){
        ferryman(m,boatman,t,g.save.quest>2);
        ring(m,boatman,.87f,.026f,0xff8fdadf,t,turn*.83f);
    }
    for(auto p:beacons)if(length(p-g.hero.p)<20)altar(m,p,t,0xffff8324);
    if(g.save.seals!=3||g.arena){
        float z=g.arena?-18.f:-11.f;
        for(int i=-21;i<=21;i++){
            V3 p={i*.135f,0,z};
            float top=1.64f+.47f*std::cos(3*t+i*.48f);
            m.rod(p,p+V3{0,top,0},.049f,0,i%4?0x5b9498:0xff8ee7de,4);
        }
    }
    for(int i=0;i<4;i++){
        if(i==3?g.save.lost==0:(g.save.loot&(1<<i))!=0)continue;
        V3 p=i==3?g.save.grave:relics[i];
        Color c=i==3?0xffff5e31:0xff88ffff;
        ring(m,p,.57f,.035f,c);
        V3 v=p+V3{0,.93f+.16f*std::sin(3*t),0};
        m.rod(v-V3{0,.38f,0},v,0,.22f,c,4);m.rod(v,v+V3{0,.38f,0},.22f,0,c,4);
        for(int j=0;j<7;j++)m.ball(p+polar(j*1.7f+t)*.42f+V3{0,std::fmod(j*.81f+t,1.9f),0},{.02f,.08f,.02f},c,4,2);
    }
    }
    for(auto& e:g.mobs)model(m,g,e);
    model(m,g,g.hero);
    for(auto& s:g.shots){
        V3 p=s.p+V3{0,1,0};Color c=s.friendly?0xff93faff:0xffff5530;
        m.rod(p-unit(s.velocity)*1.24f,p,0,.135f,c,6);
        m.ball(p,{.15f,.15f,.15f},0xffffedb8);
    }
    for(auto& e:g.effects){
        float k=e.age/e.life;
        if(e.type==0)m.rod(e.p,e.p-e.velocity*.044f,e.size*(1-k),0,e.color,4);
        if(e.type==1){
            ring(m,e.p,e.size*std::sqrt(k),.15f*(1-k),e.color);
            ring(m,e.p+V3{0,.55f*(1-k),0},e.size*k,.23f*(1-k),e.color);
        }
    }
}
}
