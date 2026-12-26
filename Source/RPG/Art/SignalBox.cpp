#include "NightTrains.h"

namespace tide::railArt {
namespace {
void bag(Mesh& m,V3 p,float s,Color c){
    m.box(p+Y*.378f*s,{1.048f*s,.716f*s,.623f*s},shade(c,.63f));
    m.box(p+Y*.711f*s,{1.083f*s,.18f*s,.66f*s},c);
    for(float side:{1.f,-1.f})m.box(p+X*.293f*side*s+Y*.388f*s,{.093f*s,.823f*s,.712f*s},gilt);
    m.box(p+Z*.334f*s+Y*.542f*s,{.158f*s,.245f*s,.092f*s},hot);
    orbit(m,p+Y*.82f*s,X*.196f*s,Y*.201f*s,.061f*s,bronze,12);
}
void passenger(Mesh& m,V3 p,Color c,float walk){
    for(float s:{-1.f,1.f}){
        m.rod(p+Y*.53f+X*.11f*s,p+Y*.04f+X*.125f*s+Z*s*walk,.136f,.091f,iron,5);
        m.rod(p+Y*.95f+X*.21f*s,p+Y*.67f+X*.4f*s-Z*s*walk,.137f,.091f,c,5);
    }
    m.rod(p+Y*.412f,p+Y*1.12f,.341f,.233f,c,7);
    m.rod(p+Y*.41f,p+Y*.51f,.354f,.361f,gilt,7);
    m.rod(p+Y*1.034f,p+Y*1.189f,.31f,.267f,linen,7);
    m.ball(p+Y*1.376f,{.25f,.316f,.25f},0xc5875b,6,4);
    for(float s:{-1.f,1.f})m.ball(p+Y*1.398f+Z*.217f+X*.085f*s,{.026f,.052f,.04f},iron,5,3);
    m.rod(p+Y*1.57f,p+Y*1.91f,.56f,0,bronze,8);
    m.rod(p+Y*1.535f,p+Y*1.634f,.557f,.46f,gilt,8);
}
void gate(Mesh& m,const Game& g){
    const auto& r=g.train;
    float t=g.save.trip.steady?0:r.time;
    for(int side:{-1,1}){
        V3 p=coachPoint(r.car,side,.0f,6.47f)+Y*.106f;
        Color sign=r.cleared?foam:0xd7824d;
        m.box(p,{.219f,.163f,6.331f},r.cleared?0x31866f:iron);
        for(float s:{-1.f,1.f}){
            V3 at=p+Z*s*2.936f;
            m.rod(at,at+Y*.981f,.156f,.123f,brass,5);
            gem(m,at+Y*1.08f,.153f,.27f,sign);
        }
        if(!r.cleared){
            m.rod(p+Y*.643f-Z*2.92f,p+Y*.643f+Z*2.92f,.074f,.074f,bronze,6);
            for(int i=-4;i<=4;i++)m.box(p+Y*.62f+Z*(i*.68f),{.112f,.26f,.25f},i%2?0xcf8138:0x583235);
        }else for(int i=0;i<3;i++)for(float s:{-1.f,1.f}){
            V3 q=p-X*(.76f*i+.864f-.48f*std::sin(5*t));
            stripe(m,q,q-X*.684f+Z*s*.926f,Z,.219f,foam);
        }
    }
    if(r.cleared)return;
    if(r.needed()){
        V3 q=r.objective()+Y*.118f;
        Color active=r.job()==Freight::Luggage&&r.signal?hot:foam;
        disk(m,q,1.384f,.058f,active,32);
        orbit(m,q+Y*.028f,X*1.219f,Z*1.219f,.126f,active,12,.18f,t);
        if(r.job()==Freight::Luggage)bag(m,q,1.35f,r.signal?0xe30522:0x248389);
        else if(r.job()==Freight::Rescue&&!r.signal)passenger(m,q,r.path().day,0);
        else{
            m.rod(q,q+Y*.24f,.59f,.326f,bronze,6);
            m.rod(q+Y*.21f,q+Y*.88f,.168f,.126f,bronze,6);
            m.rod(q+Y*.826f,q+Y*1.32f,.283f,.269f,active,6);
            m.rod(q+Y*1.22f,q+Y*1.49f,.38f,.014f,gilt,6);
        }
        gem(m,q+Y*(2.126f+.119f*std::sin(3*t)),.19f,.29f,active);
        if(r.job()==Freight::Rescue&&r.signal){
            V3 follow=g.hero.p-X*.84f+Y*r.lift();
            passenger(m,follow,r.path().day,g.hero.moving*.13f*std::sin(t*12));
        }
    }
    if(r.driver()&&!g.mobs.empty()&&r.sequence==1){
        const Fighter& boss=g.mobs.front();
        V3 p=boss.p+Y*4.711f;
        for(int i=0;i<3;i++){
            float x=(i-1)*.451f;
            gem(m,p+X*x+Y*(.127f*std::sin(t*2+i)),.162f,.241f,
                i>=r.catchCount?hot:foam,5);
        }
        orbit(m,p-Y*2.931f,X*1.82f,Y*1.82f,.086f,hot,12,.16f,t);
    }
    if(!r.commuting()&&g.hero.health>0){
        V3 p=r.landing(g.hero.p)+Y*.164f;
        Color c=r.cool>0?brass:0xb5d8ce;
        disk(m,p,.604f,.043f,c,14,.31f);
        for(float s:{-1.f,1.f})stripe(m,p+Z*(.32f*r.rail),p+X*.216f*s-Z*(.031f*r.rail),X,.069f,c);
    }
}
void crossbar(Mesh& m,const Game& g){
    const auto& r=g.train;
    if(!r.beam&&r.flare<=0)return;
    const int side=r.beam?r.beam:r.burn;
    V3 p=coachPoint(r.car,side)+Y*.106f;
    if(r.beam){
        float f=1-r.alarm/r.duration;
        for(float z:{-1.f,1.f}){
            band(m,p-X*6.57f+Z*z*3.033f,p+X*6.57f+Z*z*3.033f,.101f,brake);
            band(m,p+X*6.56f+Z*z*2.886f,p+X*(6.56f-13.12f*f)+Z*z*2.886f,.161f,hot);
        }
        for(int i=-2;i<=2;i++){
            V3 x=p+X*(i*2.622f);
            for(float s:{-1.f,1.f}){
                band(m,x+X*1.12f+Z*s*2.62f,x-X*1.12f-Z*s*2.62f,.093f,0xb14127);
                band(m,x+X*.43f+Z*s*.69f,x-X*.43f-Z*s*.69f,.126f,brake);
            }
        }
    }
    // The striped bar approaches from the right and stays outside the
    // playable part of the coach until impact. Its debris lies flat so the
    // next swing and the player silhouette are always visible.
    float x=r.beam?6.77f+9.55f*(r.alarm/r.duration):-6.32f;
    V3 u=p+X*x;
    if(r.beam){
        for(float sign:{-1.f,1.f}){
            V3 q=u+Z*sign*3.32f;
            m.rod(q-Y*4,q+Y*1.31f,.19f,.158f,bronze,6);
            gem(m,q+Y*1.63f,.22f,.38f,brake);
        }
        for(int i=-7;i<=7;i++)m.box(u+Z*(i*.448f)+Y*.73f,{.302f,.482f,.451f},i%2?iron:hot);
    }else for(int i=0;i<17;i++){
        V3 q=p+X*(i*.784f-6.23f);
        band(m,q-Z*3.013f,q+Z*3.013f,r.flare*.517f,i%2?brake:hot);
    }
}
}
}
namespace tide {
void trainLive(Mesh& m,const Game& g){
    using namespace railArt;
    auto& r=g.train;
    passingCity(m,g);gate(m,g);crossbar(m,g);
    if(r.commuting()){
        V3 a=g.hero.p+Y*(r.lift()+1.21f);
        V3 p=r.dst+Y*.243f;
        m.rod(a,p,.035f,.035f,foam,5);
        disk(m,p,1.255f,.054f,foam,24,.17f);
        for(int i=1;i<=7;i++){
            V3 q=a+(p-a)*(.118f*i);
            gem(m,q,.06f,.107f,light,4,unit(p-a));
        }
    }
    if(r.dropped||(!r.car&&!r.picked&&!r.wasClear)){
        V3 p=r.bag+Y*.066f;
        bag(m,p,1.f,0xd17d27);
        disk(m,p,1.42f,.049f,hot,24,.11f);
        gem(m,p+Y*1.53f,.191f,.353f,hot);
    }else if(r.parcel){
        bag(m,g.hero.p-X*.694f+Y*(r.lift()+.94f),.575f,0xc57f29);
    }
}
}
