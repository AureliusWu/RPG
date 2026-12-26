#include "Shipyard.h"

namespace tide {
namespace watchart {
using namespace arch;
constexpr Color tideblue=0xff64eef4,lampgold=0xffffcf65,vermillion=0xffff4c3b;
void shadow(Mesh& m,const Game& g){
    const auto& w=g.watch;
    if(!w.hasShade)return;
    V3 a=w.shade+Y*.115f,b=g.hero.p+Y*.12f;
    float t=g.worldTime;
    bool litPair=w.duty()==Duty::Couple&&w.coupled(g.hero.p);
    bool aimed=w.duty()==Duty::Unbind||w.wards;
    bool cuts=aimed&&w.across(g.hero.p,w.target);
    bool litNow=w.flare>0||litPair||cuts;
    Color line=litNow?lampgold:tideblue;
    if(length(b-a)>.46f){
        band(m,a,b,litNow?.208f:.115f,line);
        V3 side=unit(cross(Y,b-a))*.166f;
        for(int s:{-1,1})band(m,a+side*float(s),b+side*float(s),.029f,litNow?light:0x51adb8);
        int dots=std::max(1,int(length(b-a)*.58f));
        for(int i=0;i<dots;i++){
            float f=(i+std::fmod(t*1.18f,1.f))/dots;
            gem(m,a+(b-a)*f+Y*.16f,.073f,.137f,line,4);
        }
    }
    disk(m,a,.86f,.124f,line,20,.19f);
    if(w.snap>0)disk(m,a,1.72f-w.snap,.05f,line);
    if(length(g.hero.p-w.shade)<1.21f){
        // Stacked doubles should never cover the actual player's silhouette.
        for(int i=0;i<4;i++){
            V3 d=ray(tau*i/4);
            gem(m,a+d*1.13f+Y*(.44f+.21f*std::sin(5*t)),.094f,.21f,tideblue,4);
        }
        return;
    }
    const auto start=m.faces.size();
    float p=1.f-w.flare/.28f;
    const Act pose=w.flare>0?(g.hero.state==Act::Heavy?Act::Heavy:Act::Attack):Act::Idle;
    knight(m,{Kind::Hero,pose,p,0,t,g.hero.variant,2,0,g.save.weapon});
    V3 dir=length(w.dir)>.6f?w.dir:V3{0,0,-1};
    auto mirror=[&](V3 v){return a+V3{-v.x*dir.z-v.z*dir.x,v.y,v.x*dir.x-v.z*dir.z};};
    for(size_t i=start;i<m.faces.size();i++){
        Face& f=m.faces[i];f.a=mirror(f.a);f.b=mirror(f.b);f.c=mirror(f.c);
        int value=((f.color>>16)&255)+((f.color>>8)&255)+(f.color&255);
        f.color=value>515?tideblue:value>310?0x75daec:value>150?0x338fa8:0x144b69;
    }
    gem(m,a+Y*(2.36f+std::sin(t*2)*.12f),.17f,.32f,tideblue);
}
void lamp(Mesh& m,V3 p,bool filled,float t){
    Color c=filled?tideblue:lampgold;
    p+=Y*.135f;
    for(int k=0;k<4;k++){
        V3 a=ray(tau*k/4),b=ray(tau*(k+1)/4);
        band(m,p+a*watchSealRadius,p+b*watchSealRadius,.139f,c);
        band(m,p+a*1.61f,p+b*1.61f,.047f,c);
        V3 side=cross(Y,a);
        for(float s:{-1.f,1.f})band(m,p+a*2.17f,p+a*2.58f+side*(s*.265f),.081f,c);
    }
    disk(m,p,watchSealRadius,.054f,c,48,.22f);
    if(!filled){
        gem(m,p+Y*(.93f+.18f*std::sin(t*3.8f)),.34f,.65f,c,4);
        orbit(m,p+Y*.94f,X*.53f,Y*.53f,.045f,c,4);
    }else{
        disk(m,p,1.06f,.36f,c,16,.08f);
        for(int i=0;i<11;i++){
            V3 u=p+ray(i*2.4f)*1.43f;
            m.rod(u,u+Y*(.54f+.44f*std::sin(i*2+t*3.4f)),.058f,.018f,c,4);
        }
    }
}
void knot(Mesh& m,const Game& g){
    auto& w=g.watch;
    V3 p=w.target+Y*.18f;
    float t=g.worldTime;
    Color c=w.across(g.hero.p,w.target)?lampgold:vermillion;
    disk(m,p,watchEdge,.107f,c,20,.20f);
    V3 axis=unit(w.second-w.first);
    for(float s:{-1.f,1.f}){
        V3 side=cross(Y,axis);
        V3 q=p+side*(s*watchEdge);
        band(m,q,q+side*(s*.77f),.086f,c);
        for(int i=0;i<3;i++){
            V3 a=p+axis*((2.51f+.85f*i)*s);
            band(m,a,a+axis*(s*.49f),.066f,lampgold);
        }
        disk(m,p+axis*(4.62f*s),.34f,.067f,lampgold,12,.13f);
    }
    for(int n=0;n<3;n++){
        V3 a=ray(t*.87f+n*tau/3),b=unit(Y+cross(Y,a)*.5f);
        orbit(m,p+Y*.76f,a*.92f,b*.52f,.127f,c,18);
    }
    gem(m,p+Y*.77f,.28f,.61f,light);
    if(w.wards&&!g.mobs.empty()){
        auto tail=g.mobs.front().p+Y*1.71f;
        rope(m,p+Y*.79f,tail,.55f,c,.058f);
        for(int i=1;i<7;i++){
            V3 u=p+(tail-p)*(i/7.f);
            orbit(m,u+Y*.11f,X*.24f,Y*.31f,.061f,bronze,10);
        }
    }
}
void well(Mesh& m,const Game& g){
    const auto& w=g.watch;
    V3 p=Y*.131f;
    disk(m,p,1.72f,.125f,foam,32,.06f);disk(m,p,2.08f,.037f,gilt);
    for(int i=0;i<w.limit();++i){
        V3 u=ray(tau*i/w.limit());
        Color c=i<w.hearts?lampgold:coal;
        gem(m,p+u*1.91f+Y*.23f,.16f,.39f,c);
    }
    for(auto& star:w.cinders){
        if(star.life<=0)continue;
        V3 head=p+star.p,axis=unit(star.p);
        bool near=w.covered(g.hero.p,star.p,w.castingRange());
        Color c=near?0xffffe886:0xffff684d;
        V3 right=unit({star.from.z,0,-star.from.x});
        float prog=1.f-star.life/star.duration;
        V3 last=head;
        for(int j=1;j<=9;j++){
            float u=prog+(1-prog)*j/9;
            V3 point=p+star.from*(1-u)+(star.split?right*(2.85f*std::sin(u*tau*.5f)):V3{});
            band(m,last,last+(point-last)*.55f,.074f,c);
            last=point;
        }
        disk(m,head,.96f,.089f,c,6);
        m.rod(head+Y*.69f+axis*2.04f,head+Y*.69f,0,.43f,c,6);
        gem(m,head+Y*.69f,.43f,.64f,light);
        for(float s:{-1.f,1.f})
            band(m,head-axis*1.33f,head-axis*.73f+right*(s*.66f),.086f,c);
    }
}
void atmosphere(Mesh& m,const Game& g){
    auto& w=g.watch;
    Color shine=lit(w.island().shine);
    float t=g.worldTime*(g.save.trip.steady?.16f:1.f);
    for(int i=0;i<59;i++){
        V3 d=ray(i*2.39996f+t*(w.chapter==3?.112f:.026f));
        float age=std::fmod(i*.62951f+t*(w.chapter==4?.45f:.152f),1.f);
        V3 p=d*(13.09f+std::abs(std::sin(i*7.f))*7.1f)+Y*(age*7.8f-2.1f);
        if(w.chapter==3&&i%4==0){
            V3 forward=cross(Y,d);
            for(float s:{-1.f,1.f}){
                V3 joint=p+d*(s*.34f)+Y*(.15f+.24f*std::sin(i+t*5.4f));
                V3 tip=joint+d*s*.46f-forward*.26f+Y*.23f*std::sin(t*5.4f+i-.87f);
                m.tri(p-forward*.13f,joint,p+forward*.32f,pearl);
                m.tri(joint,p-forward*.14f,tip,pearl);
            }
        }else gem(m,p,.045f,.16f,shine,4);
    }
    if(w.chapter==4)for(int k=0;k<24;k++){
        V3 p=ray(tau*k/24)*12.24f;
        float height=.46f+.33f*std::sin(t*4.17f+3*k);
        m.rod(p,p+Y*height,.118f,0,fire,5);
    }
}
}
void watchLive(Mesh& m,const Game& g){
    using namespace watchart;
    atmosphere(m,g);
    auto& w=g.watch;
    if(g.mode==Mode::NightChart)return;
    shadow(m,g);
    bool objectives=w.score<w.goal()||w.wards>0;
    if(!objectives||w.quiet>0)return;
    if(w.duty()==Duty::Couple){
        for(auto p:{w.first,w.second})
            lamp(m,p,length(g.hero.p-p)<watchSealRadius||(w.hasShade&&length(w.shade-p)<watchSealRadius),g.worldTime);
    }else if(w.duty()==Duty::Unbind||w.wards)knot(m,g);
    else if(w.duty()==Duty::Defend)well(m,g);
}
}
