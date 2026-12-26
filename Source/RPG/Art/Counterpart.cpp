#include "Counterpart.h"
#include "ArchArt.h"
#include "Shipyard.h"

namespace tide {
void counterpart(Mesh& m,const Game& g){
    using namespace arch;
    const auto& h=g.hero;
    const int id=g.borrow.active;
    Fighter figure=h;
    figure.kind=Kind::Boss;figure.role=Role::Beast;
    figure.aspect=id;figure.phase=2;
    if(h.state==Act::Heavy){
        float f=h.pct();
        if(f<.36f)figure.act(Act::Windup,1),figure.elapsed=f/.36f;
        else figure.act(Act::Attack,1),figure.elapsed=(f-.36f)/.64f;
    }
    if(h.state==Act::Skill)figure.act(Act::Windup,1),figure.elapsed=h.pct();
    float t=g.worldTime;
    float distance=5.6f;
    for(const auto& e:g.mobs)if(e.health>0)distance=std::min(distance,length(e.p-h.p));
    // Fold wing tips, the parasol and the star disk as a threat approaches.
    const float relief=g.save.trip.steady?1.f:std::clamp((5.6f-distance)*.34f,0.f,1.f);
    const auto first=m.faces.size();
    portrait(m,figure,t,relief);
    const auto tint=aspectOf(id).color;
    const bool still=g.save.trip.steady;
    const float leap=h.state==Act::Dodge?std::sin(h.pct()*3.14159f):0;
    const float flash=still?0:std::clamp(h.flash*.44f+g.borrow.flare*.48f,0.f,.72f);
    const float expansion=still?0:.055f*std::sin(tau*std::clamp(g.borrow.flare*2.2f,0.f,1.f));
    constexpr float size[]={0,.72f,.82f,.56f,.72f,.68f,.82f,.87f,.68f};
    float k=size[id]*(1+expansion-.24f*leap)*(1.f-.18f*relief);
    auto local=[=](V3 p){return p*k+Y*.43f*leap;};
    for(size_t i=first;i<m.faces.size();i++){
        auto& f=m.faces[i];
        f.a=local(f.a);f.b=local(f.b);f.c=local(f.c);
        if(flash>.01f)f.color=mix(f.color,pearl,flash);
    }
    // Always retain the hero's scarf, even when both fighters share a body.
    const Color hem=g.save.ivory?0xe2fafa:0xd40f31;
    const float motion=still?0.f:t*5.18f;
    for(int i:{0,1}){
        V3 root={i?-.25f:.19f,1.67f,.25f};
        V3 off=X*.158f+Y*.043f;
        for(int j=0;j<8;j++){
            float wind=motion-j*.68f+i*.45f;
            V3 tip=root+V3{.1f*std::cos(wind)+(i?-.052f:.052f),.115f*std::sin(wind)-.041f,.263f+.069f*h.moving};
            V3 side=V3{.158f,.087f*std::cos(wind),0}*(1-.098f*j);
            m.quad(root-off,root+off,tip+side,tip-side,shade(hem,j%2?.88f:1.f));
            if(i==0)m.rod(root+off,tip+side,.019f,.019f,gilt,4);
            root=tip;off=side;
        }
    }
    orbit(m,Y*.102f,Z*1.01f,X*1.01f,.041f,tint|0xff000000u,36,.13f);
    m.tri(Y*.13f-Z*1.65f,Y*.13f-Z*1.13f-X*.19f,Y*.13f-Z*1.13f+X*.19f,pearl);
}
namespace {
void trackShape(Mesh& m,const Game& g,const Impression& hit){
    using namespace arch;
    const bool forming=hit.tick<0;
    const float k=forming?1+hit.tick/hit.delay:hit.tick/hit.life;
    const auto& f=hit.form;
    V3 forward=hit.direction,right={forward.z,0,-forward.x};
    V3 p=hit.at+Y*.171f;
    if(g.below())p+=Y*pierHeight(g.reachMap(),g.sheet(),hit.at);
    Color shade0=lit(aspectOf(hit.id).color);
    Color ink=forming?lit(0x7edbd7):mix(shade0,pearl,.25f);
    float weight=forming?.033f:.03f+.058f*(1-k);
    if(f.kind==Outline::Disc){
        orbit(m,p,forward*f.width,right*f.width,weight,ink,36,forming?.31f:.08f);
        if(forming&&hit.id==7){
            V3 end=p+Y*(.28f+3.31f*(1-k));
            gem(m,end,.17f,.42f,ink);
            m.rod(end,end+Y*1.81f,.084f,.009f,ink,5);
        }else{
            for(int j=0;j<8;j++){
                V3 v=ray(tau*j/8);
                V3 near=p+v*(.81f*f.width*k),edge=p+v*(f.width+.07f);
                m.rod(near,edge,weight,.005f,shade0,4);
            }
        }
    }else if(f.kind==Outline::Sweep){
        float angle=std::acos(f.width);
        const float r=f.span;
        for(int j=0;j<2;j++){
            float radius=r*(j?.45f+.55f*k:1.f);
            orbit(m,p+Y*(j?.17f:0),forward*radius,right*radius,weight,ink,44,
                  forming?.34f:.02f,-angle,angle*2);
        }
        if(f.width>-.99f)for(float s:{-1.f,1.f}){
            V3 d=forward*f.width+right*(s*std::sin(angle));
            m.rod(p+d*r,p+d*.57f,weight,.024f,shade0,4);
        }
    }else{
        int count=f.kind==Outline::Cross?2:1;
        for(int i=0;i<count;i++){
            V3 a=p-(count==1?V3{}:forward*f.span);
            V3 end=p+forward*f.span;
            for(float sign:{-1.f,1.f}){
                V3 off=right*(sign*f.width);
                m.rod(a+off,end+off,weight,weight,ink,4);
            }
            if(!forming){
                V3 at=a+(end-a)*k+Y*.22f;
                m.rod(at-right*f.width,at+right*f.width,.057f,.057f,shade0,4);
                if(hit.id==1){
                    V3 start=p+Y*.53f,hook=end*.92f+p*.08f+Y*.24f;
                    m.rod(start,hook,.055f,.054f,gilt,6);
                    for(float s:{-1.f,1.f})m.rod(hook,hook+right*.77f*s-forward*.54f,.149f,.03f,ink,5);
                }
            }
            std::swap(forward,right);
        }
    }
}
}
void spiritStrokes(Mesh& m,const Game& g){
    using namespace arch;
    for(const auto& v:g.borrow.traces)trackShape(m,g,v);
    if(g.borrow.active==6&&g.borrow.paired){
        V3 at=g.borrow.post;
        if(g.below())at+=Y*pierHeight(g.reachMap(),g.sheet(),at);
        m.rod(at,at+Y*1.64f,.05f,.048f,gilt,6);
        for(int i=0;i<12;i++){
            V3 a=ray(i*tau/12),b=ray((i+1)*tau/12);
            m.tri(at+Y*1.78f,at+a+Y*1.34f,at+b+Y*1.34f,i%2?0xb72658:0xe26191);
            m.rod(at+a+Y*1.34f,at+Y*1.78f,.019f,.019f,pearl,4);
        }
        orbit(m,at+Y*.1f,X*.95f,Z*.95f,.032f,lit(0xff90bd),28,.24f);
    }
}
}
