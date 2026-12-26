#include "Trade.h"

namespace tide {
namespace riverside {
using namespace arch;

void ropeway(Mesh& m,const Game& g,int a,int b){
    const auto& plan=g.town();
    V3 u=plan.sites[a],v=plan.sites[b];
    if(length(u-g.hero.p)>34&&length(v-g.hero.p)>34)return;
    V3 axis=unit(v-u),side=cross(Y,axis);
    u+=axis*(plotSize(a)/plotDistance(axis)-1.5f);
    v-=axis*(plotSize(b)/plotDistance(axis)-1.5f);
    const float width=walkWidth;
    const float span=length(v-u);
    if(span<=.1f)return;
    bool pass=plan.walk(a,b,g.past());
    const float angle=std::atan2(axis.x,axis.z);
    Color trim=legend(g.land()).edge;
    if(pass){
        int boards=std::max(1,int(std::ceil(span/.81f)));
        float pitch=span/boards;
        m.box((u+v)*.5f-Y*.74f,{2*width,1.27f,span},deep,angle);
        for(int i=0;i<boards;i++){
            auto plank=mix(0x684336,legend(g.land()).floor,.42f);
            V3 p=u+axis*(pitch*(i+.5f));
            m.box(p-Y*.046f,{width*2,.192f,pitch-.028f},shade(plank,.88f+.059f*((i+g.land())%5)),angle);
            if(i>1&&i<boards-2&&i%3==0)band(m,p-side*.67f+Y*.056f,p+side*.67f+Y*.056f,.057f,gilt);
        }
        for(float s:{-1.f,1.f}){
            V3 start=u+side*(s*width),end=v+side*(s*width);
            m.box((start+end)*.5f+Y*.08f,{.26f,.26f,span},trim,angle);
            int knots=std::max(1,int(span/5.f));
            for(int i=0;i<=knots;i++){
                V3 p=start+axis*(span*i/knots);
                m.rod(p-Y*.35f,p+Y,.17f,.135f,bronze,5);
                gem(m,p+Y*1.18f,.14f,.25f,fire);
                if(i<knots)rope(m,p+Y,p+axis*(span/knots)+Y,.31f,trim,.04f,4);
            }
        }
    }else{
        for(V3 p:{u+axis*1.46f,v-axis*1.46f}){
            if(length(p-g.hero.p)>22)continue;
            for(float s:{-1.f,1.f}){
                V3 along=p+side*(s*width);
                m.rod(along-Y*1.86f,along+Y*1.28f,.24f,.13f,deep,6);
                m.rod(along+Y*1.27f,along+Y*1.43f,.23f,.17f,bronze,6);
                m.rod(along+Y*1.28f,p+Y*.53f,.044f,.044f,0xffd06845,5);
            }
            gem(m,p+Y*.61f,.28f,.41f,fire,4);
        }
    }
}
void seal(Mesh& m,const Game& g){
    auto gate=g.impressionGate();
    auto t=g.save.trip.steady?0:g.worldTime;
    auto a=gate.foot+Y*.089f,b=gate.target+Y*.091f;
    const auto col=lit(aspectOf(g.land()).color);
    V3 across=cross(Y,gate.axis);
    const bool ready=g.cooperate();
    for(auto pos:{a,b}){
        bool end=length(pos-b)<.5f;
        Color tint=end?0xffffbe42:0xffd9fff7;
        int pieces=end?8:40;
        disk(m,pos,mirrorRadius+.16f,.26f,0x261a2f,pieces);
        disk(m,pos+Y*.01f,mirrorRadius,.122f,tint,pieces);
        if(!end){
            disk(m,pos+Y*.018f,mirrorRadius-.29f,ready?.109f:.058f,tint,18,.28f);
            for(int j=0;j<4;j++)gem(m,pos+ray(j*tau/4)*2.12f+Y*.13f,.122f,.21f,tint,4);
        }
    }
    int beads=std::max(4,int(length(b-a)/.52f));
    for(int i=0;i<beads;i++){
        V3 p=a+(b-a)*std::fmod(i*1.f/beads+t*.38f,1.f);
        gem(m,p+Y*.12f,.079f,.182f,0xffffdfa4,4,gate.axis);
    }
    const bool raised=g.dream.part!=0;
    switch(g.land()){
    case 1:{
        V3 hull=raised?a+gate.axis*2.39f:b;
        for(int i=-2;i<=2;i++)m.box(hull+X*(.31f*i),{.3f,.34f,1.81f},i%2?bronze:coal);
        yard::anchor(m,hull+Y*.38f,.41f,.54f,light);
        if(raised)rope(m,a+Y*.49f,hull+Y*.48f,.18f,bronze,.071f);
        break;
    }
    case 2:
        for(int i=-1;i<=1;i++){
            V3 q=b+across*(i*.64f)+Y*(1.23f+i*.23f+.07f*std::sin(t*2+i));
            m.rod(q-Y*.59f,q+Y*.59f,.23f,.23f,raised?fire:0xffe34a28,7);
            for(float s:{-1.f,1.f})m.rod(q+Y*.51f*s,q+Y*.62f*s,.29f,.25f,bronze,7);
            gem(m,q-Y*.69f,.08f,.28f,light);
        }break;
    case 3:
        for(int i=0;i<6;i++){
            V3 q=b+ray(tau*i/6)*.99f;
            auto stem=Y*(raised?.95f:.41f);
            m.rod(q,q+stem,.071f,.039f,0x6dc464,5);
            for(float s:{-1.f,1.f})gem(m,q+stem+X*(.13f*s),.155f,.29f,raised?0xffc6ff69:0x7dc96a,4,unit(X*s+Y));
        }break;
    case 4:
        for(auto pos:{a,b}){
            m.rod(pos,pos+Y*.38f,.15f,.21f,bronze,7);
            m.rod(pos+Y*.36f,pos+Y*.85f,.23f,.66f,0xdeebff,9);
            disk(m,pos+Y*.86f,.66f,.1f,light,12);
        }break;
    case 5:
        m.box(b+Y*.47f,{.91f,.87f,1.23f},deep);
        m.box(b+Y*.88f,{1.67f,.29f,1.28f},bronze);
        for(int i=0;i<2;i++)gem(m,b+Y*1.23f+X*(i?-.41f:.41f),.27f,.49f,g.borrow.heat>i?fire:coal,6);
        break;
    case 6:
        for(float s:{-1.f,1.f}){
            auto q=b+X*s*1.11f;
            m.rod(q,q+Y,.046f,.046f,gilt,6);gem(m,q+Y*1.29f,.34f,.46f,0xffdb4588,6);
        }break;
    case 7:
        for(int i=0;i<3;i++)gem(m,b+ray(t*.4f+tau*i/3)*1.11f+Y*.91f,.22f,.57f,
                                g.dream.part>i+1?fire:col,4);
        break;
    case 8:
        for(int i=0;i<5;i++){
            V3 q=b+across*((i-2)*.41f);
            m.rod(q,q+Y*(1.73f-.28f*std::abs(i-2)),.196f,.065f,i==2?col:0x198995,6);
        }break;
    }
}
void ribbon(Mesh& m,const Game& g){
    V3 target=g.dreamPath(),delta=target-g.hero.p;
    if(length(delta)<1.28f)return;
    V3 axis=unit(delta),s=cross(Y,axis);
    V3 at=g.hero.p+Y*.13f+axis*std::min(2.4f,length(delta)*.61f);
    for(int k=0;k<3;k++){
        for(float side:{1.f,-1.f})band(m,at,at+s*side*.33f-axis*.32f,.092f,k?foam:light);
        at+=axis*.51f;
    }
}
}
void tideMirror(Mesh& m,const Game& g,V3 p){
    using namespace arch;
    float t=g.save.trip.steady?0:g.worldTime;
    Color col=lit(aspectOf(g.land()).color);
    m.rod(p,p+Y*.23f,1.53f,1.24f,deep,10);
    disk(m,p+Y*.29f,1.26f,.13f,bronze,20);
    auto q=p+Y*1.53f;
    orbit(m,q,X*1.35f,Y*1.35f,.168f,bronze,24);
    orbit(m,q,X*1.18f,Y*1.18f,.046f,col,24,.24f,t*.36f);
    for(int i=0;i<10;i++){
        auto a=i*tau/10;
        gem(m,q+(Y*std::sin(a)+X*std::cos(a))*1.34f,.144f,.193f,light,4);
    }
    gem(m,q+Y*(.12f*std::cos(1.24f*t)),.36f,.69f,col,6);
    if(g.past().decree)orbit(m,q,X*.85f,Y*.85f,.09f,light,4,0,t*.27f);
}
void dreamLife(Mesh& m,const Game& g){
    using namespace arch;
    auto& plan=g.town();
    int room=g.dream.room;
    float t=g.save.trip.steady?0:g.worldTime;
    for(int i=0;i<OldStreets;i++){
        V3 p=plan.sites[i];
        for(int j=i+1;j<OldStreets;j++)if(plan.connected(i,j))riverside::ropeway(m,g,i,j);
        if(length(p-g.hero.p)>25||room==i)continue;
        if(i==0||i==10)tideMirror(m,g,p);
        else if(g.past().remembers(i)){
            disk(m,p+Y*.071f,1.17f,.111f,foam,16,.17f);
            m.rod(p,p+Y*.31f,.64f,.39f,bronze,6);
            gem(m,p+Y*(.88f+.11f*std::sin(1.76f*t)),.22f,.53f,light);
        }else if(i==g.dreamGoal()){
            for(int j=0;j<4;j++)gem(m,p+Y*(.77f+j*.86f),.19f,.42f,light);
        }
    }
    if(room>=0){
        V3 middle=g.dreamCentre();
        for(int i=0;i<OldStreets;i++)if(plan.walk(i,room,g.past())){
            V3 dir=unit(plan.sites[i]-middle),bar=cross(Y,dir);
            V3 entry=middle+dir*((plotSize(room)-.28f)/plotDistance(dir));
            for(float s:{-1.f,1.f}){
                auto q=entry+bar*(s*walkWidth);
                m.rod(q,q+Y*1.51f,.074f,.083f,deep,6);
                gem(m,q+Y*1.64f,.15f,.28f,0xffbe7394);
                m.rod(entry+Y*.56f,q+Y*1.26f,.048f,.048f,0xffdc4768,5);
            }
        }
        if(g.dream.puzzle())riverside::seal(m,g);
        if(room==8&&!g.dream.puzzle()){
            auto p=g.dreamCentre();
            m.box(p+Y*.28f,{1.33f,.55f,.89f},bronze);
            m.box(p+Y*.47f,{1.37f,.28f,.92f},0x874932);
            riverside::token(m,p+Y*1.59f,g.land(),1.42f,t*.62f);
            disk(m,p+Y*.072f,2.65f,.1f,light,28,.23f);
        }
        if(g.dream.wall&&!g.mobs.empty()){
            auto p=g.mobs.front().p;
            for(int i=0;i<3;i++){
                V3 u=ray(t+i*tau/3)*1.68f;
                orbit(m,p+Y*1.56f,u,Y*1.81f,.077f,0xffff5795,12,.14f);
            }
        }
    }
    for(int i=0;i<36;i++){
        float x=std::fmod(t*.65f+31.0f+31.f*std::sin(i*1.55f),31.f)-15.5f;
        float z=std::cos(i*4.26f)*12.f;
        V3 p={g.hero.p.x+x,.35f+2.91f*std::abs(std::sin(i*3.81f+t*.38f)),g.hero.p.z+z};
        gem(m,p,.034f,.089f,i%3?light:lit(legend(g.land()).light),4,unit(X+Y*std::sin(t+i)));
    }
    riverside::refugees(m,g);
    if(g.save.trip.tracker&&(room<0||g.dream.puzzle()||room==8))riverside::ribbon(m,g);
}
}
