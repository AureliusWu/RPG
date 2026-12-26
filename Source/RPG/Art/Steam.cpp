#include "NightTrains.h"

namespace tide::railArt {
namespace {
void skyline(Mesh& m,V3 p,int id,float s,int n){
    auto& service=nightLine(id);
    Color c=paint[id][0],u=paint[id][1];
    m.rod(p-Y*6.f,p,1.41f*s,.94f*s,shade(c,.74f),6);
    m.rod(p-Y*.53f,p,1.18f*s,1.21f*s,bronze,6);
    if(id==0){
        m.rod(p,p+Y*s,.824f*s,.76f*s,service.signal,6);
        for(int j=0;j<5;j++){
            V3 a=p+ray(j*tau/5)*.97f*s;
            m.rod(a,a+Y*s,.104f,.086f,iron,4);
        }
        m.rod(p+Y*s,p+Y*s*2.74f,1.48f*s,0,shade(u,1.33f),6);
    }else if(id==1||id==4){
        V3 centre=p+Y*(s*1.04f);
        V3 b=unit(Y+Z*.91f);
        for(int j=0;j<8;j++){
            V3 q=centre+(X*std::sin(j*tau/8)+b*std::cos(j*tau/8))*s;
            m.rod(q,q+(q-centre)*.21f,.119f,.062f,brass,5);
        }
        orbit(m,centre,X*s,b*s,.23f,gilt,24);
        orbit(m,centre,X*s*.79f,b*s*.79f,.089f,service.signal,24);
        if(id==1){
            m.rod(centre,centre+X*(s*.571f),.073f,.042f,hot);
            m.rod(centre,centre+b*(s*.722f),.044f,.028f,hot);
        }else gem(m,centre,.36f*s,.83f*s,service.signal,4,b);
    }else if(id==2||id==5){
        float h=s*(n%2?1.42f:2.16f);
        m.box(p+Y*(h*.5f),{s*1.37f,h,s*1.37f},c);
        for(int k=0;k<3;k++){
            float x=.446f*s*(k-1);
            m.box(p+Y*(h*.41f)+Z*(.69f*s)+X*x,{.258f*s,h*.44f,.043f},hot);
        }
        m.rod(p+Y*h,p+Y*(h+s*1.08f),1.72f*s,0,u,4);
        m.rod(p+Y*h,p+Y*(h+.128f),1.71f*s,1.82f*s,gilt,4);
    }else{
        for(int j=0;j<4;j++){
            V3 q=p+ray(j*tau/4)*.88f*s;
            gem(m,q+Y*s,.28f*s,1.42f*s,j%2?u:gilt,5);
        }
        gem(m,p+Y*s*1.92f,.54f*s,1.63f*s,service.signal,5);
        orbit(m,p+Y*s*2.39f,X*s*1.09f,unit(Y+Z)*s*1.09f,.094f,gilt,12);
    }
}
}
void passingCity(Mesh& m,const Game& g){
    auto& r=g.train;
    bool steady=g.save.trip.steady;
    float speed=steady?0:r.time*(r.driver()?9.5f:6.31f);
    float at=g.eye.x;
    const auto& route=r.path();
    auto scroll=[&](float distance,float space,int n){
        return n*space-std::fmod(distance+at+space*7,space)+at;
    };
    for(int i=-10;i<=12;i++){
        float x=scroll(speed,2.073f,i);
        for(int side:{1,-1}){
            V3 q={x,-3.77f,trackGap*side};
            m.box(q,{.36f,.471f,5.87f},shade(iron,1.4f));
            if((i+int((speed+at+2.073f*7)/2.073f))%2)continue;
            m.box(q-Y*.318f,{1.12f,.354f,5.42f},bronze);
        }
    }
    for(int i=-5;i<=5;i++){
        float distance=speed*.52f;
        int index=int((distance+at+6.51f*7)/6.51f)+i;
        float x=scroll(distance,6.51f,i),s=1.44f+.48f*std::sin(index*11.92f);
        V3 p={x,-1.36f-1.42f*std::sin(index*7.66f),-15.f-1.33f*std::cos(index*3.38f)};
        skyline(m,p,r.line,s,index);
        if(index%2){
            V3 q=p+Z*30.f-Y*.72f;
            m.rod(q-Y*6.f,q,1.f,.73f,route.night,6);
            m.rod(q,q+Y*.51f,.84f,.53f,gilt,6);
            gem(m,q+Y*1.29f,.46f,1.12f,route.signal);
        }
    }
    for(int i=-2;i<=3;i++){
        V3 p={scroll(speed,11.74f,i),-6.65f,-9.77f};
        m.rod(p,p+Y*8.87f,.251f,.166f,iron,7);
        m.rod(p+Y*7.94f,p+Y*7.52f+Z*.97f,.096f,.073f,bronze);
        m.rod(p+Y*7.88f+Z*1.03f,p+Y*6.91f+Z*1.03f,.221f,.193f,hot,6);
        m.rod(p+Y*8.231f,p+Y*8.219f+Z*1.51f,.164f,.152f,railArt::brass);
        if(i<3)rope(m,p+Y*8.8f,p+Y*8.8f+X*11.74f,1.07f,0x314151,.043f,5);
        V3 step=p+Z*9.77f;
        m.box(step+Y*2.43f,{2.04f,.66f,17.74f},iron);
        for(float k:{-1.f,1.f})m.rod(step+Z*k*6,step+Z*k*6+Y*2.4f,.78f,.51f,bronze);
    }
    // Wheels are coupled to the speed of the sleepers. Shadow lines remain
    // visible between the parallel train roofs while switching sides.
    for(int n=0;n<Cars;n++){
        if(std::abs(n*coachLength-at)>27.f)continue;
        for(int side:{-1,1})for(float a:{-1.f,1.f}){
            V3 centre=coachPoint(n,side,2.798f,4.7f*a)-Y*2.411f;
            m.rod(centre-Z*.327f,centre+Z*.196f,1.f,1.f,iron,14);
            orbit(m,centre+Z*.207f,X,Y,.174f,brass,14);
            V3 crank=centre+Z*.235f;
            for(int key=0;key<5;key++){
                float angle=key*tau/5-speed;
                V3 arm=X*std::cos(angle)+Y*std::sin(angle);
                m.rod(crank,crank+arm*.842f,.067f,.047f,brass,4);
            }
            m.rod(centre,centre+Z*.312f,.249f,.197f,hot,6);
        }
    }
    if(!steady){
        for(int i=0;i<85;i++){
            float k=std::fmod(i*.67453f+speed*.194f,1.f);
            V3 a=V3{at+21-42*k,-5.f+std::sin(i*7.23f)*1.59f,11.5f*std::sin(i*3.66f)};
            m.tri(a,a+X*(1.05f+1.02f*std::sin(i*.58f)),a+Z*.052f,i%8?route.day:route.signal);
        }
        if(r.car>=3)for(int side:{-1,1})for(int i=0;i<19;i++){
            float k=std::fmod(r.time*.36f+i*.857521f,1.f);
            V3 a=coachPoint(Cars-1,side,.88f*std::sin(i*3.89f)*k,12.59f-5.8f*k)+Y*(3.72f+4.63f*k);
            float span=.49f+.81f*k;
            m.ball(a,{span,span*.66f,span*.78f},mix(0x7d8c91,route.night,k),5,3);
        }
    }
}
}
