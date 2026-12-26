#include "Shipyard.h"

namespace tide::yard {
namespace {
// Fixed outer ring = actual collision radius. The inner clock and the
// triangular ticks convey timing in monochrome as well as in colour.
void telegraph(Mesh& m,const BellShock& hit,bool steady){
    float u=std::clamp(1.f-hit.left/std::max(.01f,hit.duration),0.f,1.f);
    bool aid=hit.kind==1;
    V3 p=hit.where+Y*(aid?.158f:.175f);
    float r=hit.radius;
    Color c=aid?foam:hit.left<.32f?0xffffdd82:hit.kind==2?0xffff5750:0xffff8031;
    disk(m,p,r,.229f,aid?0x113837:0x4d1124,52);
    disk(m,p+Y*.015f,r,.121f,c,52);
    orbit(m,p+Y*.019f,-Z*(r-.237f),X*(r-.237f),.106f,c,48,.04f,0,u*tau);
    if(!steady)band(m,p,p+ray(3.14159265f-u*tau)*(r-.32f),.08f,c);
    for(int i=0;i<12;i++){
        V3 dir=ray(i*tau/12.f);
        V3 a=p+dir*(r-.344f),l=cross(Y,dir);
        if(aid){
            if(i%3==0){band(m,a,a-dir*.55f,.11f,c);band(m,a-dir*.26f+l*.267f,a-dir*.26f-l*.267f,.11f,c);}
        }else if(i%3==0||u>.68f){
            m.tri(a+l*.216f,a-l*.216f,a-dir*(.24f+u*.29f),c);
        }else band(m,a,a-dir*.19f,.057f,c);
    }
    if(!aid){
        for(float s:{1.f,-1.f}){
            V3 d=(X+Z*s)*.38f;
            band(m,p-d,p+d,.134f,c);
        }
        // The clapper is kept small and falls during the last 240 ms.
        if(!steady){
            V3 tip=p+Y*(.14f+3.13f*ease(hit.left/.24f)+.62f*(1-u));
            gem(m,tip+Y*.34f,.254f,.38f,c,5);
            orbit(m,tip+Y*.64f,X*.414f,Z*.414f,.073f,light,9);
            m.rod(tip+Y*.33f,tip+Y*1.19f,.055f,.044f,bronze,5);
        }
    }
}
void mirrors(Mesh& m,const Game& g){
    float t=g.worldTime;
    for(int i=0;i<4;i++){
        V3 p=g.center()+mirrorStone(i)+Y*.113f;
        bool intact=!(g.echo.notes&mark(i));
        Color c=intact?0xffcffffc:0x64718a;
        disk(m,p,2.32f,.101f,c,32,intact?.01f:.5f);
        disk(m,p,2.052f,.088f,c,8,.07f);
        V3 marker=p+Y*.05f;
        if(intact){
            for(float d:{1.f,-1.f}){
                V3 x=X*d*.65f;
                m.tri(marker+x,marker+Z*1.29f,marker-Z*1.29f,d>0?c:0x75ced7);
            }
            gem(m,p+Y*(.83f+.161f*std::sin(t*2+i)),.197f,.53f,c,4);
        }else{
            V3 d=ray(float(i));
            band(m,p-d*1.73f,p,.134f,c);
            band(m,p,p+orient(d,.464f)*1.676f,.12f,c);
        }
    }
}
void relay(Mesh& m,const Game& g,const Berth& b){
    const auto& e=g.echo;
    float t=g.worldTime;
    if(e.ending==1){
        V3 anchor=g.center()-Z*4.65f;
        ship(m,anchor+Z*.3f+Y*.27f,.52f,1.57f,pigment(12),false);
        for(int i=0;i<5;++i)if(e.step<=i*2){
            const V3 q=g.center()+ray(i*tau/5+.43f)*10.12f;
            passengerModel(m,q,t+i,i+3,0,false);
            if(i*2==e.step)disk(m,q+Y*.104f,2.38f,.126f,light,30,.05f);
        }
    }
    if(e.ending==2){
        for(int k=1;k<e.step;k+=2){
            V3 p=g.center()+ray(.42f+k*tau*.375f)*8.88f;
            shrine(m,p,foam,1.31f);
        }
        if(e.step%2)gem(m,g.hero.p+Y*2.37f,.19f,.36f,light);
    }
    if(b.job==Job::Choir){
        bool second=e.step%2==1;
        V3 a=g.clockTarget();
        V3 start=second?e.captive:a;
        V3 end=second?a:g.center()*2-a;
        for(int k=0;k<2;k++){
            V3 p=(k?end:start)+Y*.101f;
            Color c=k?light:0xfff4ffff;
            disk(m,p,2.381f,.092f,c,6,.04f);
            disk(m,p,1.388f,.092f,c,6);
            for(float sign:{-1.f,1.f})band(m,p+X*.59f*sign+Z*.31f,p-Z*.21f,.136f,c);
        }
        if(second){
            float left=e.delay/std::max(.001f,e.lastStep);
            orbit(m,start+Y*.143f,-Z*1.91f,X*1.91f,.196f,foam,36,.05f,0,tau*left);
            gem(m,start+Y*.93f,.219f,.641f,foam);
            for(int j=0;j<13;j++){
                float a0=(j+std::fmod(t*2.f,1.f))/13;
                V3 at=start+(end-start)*a0+Y*.084f;
                band(m,at,at+(end-start)*.042f,.074f,light);
            }
        }
    }
    if(b.job==Job::Carillon||b.job==Job::Orrery){
        for(int i=0;i<4;++i){
            V3 p=g.notePos(i);
            bool active=length(p-g.clockTarget())<.31f;
            Color c=active?light:e.notes&mark(i)?foam:0x918c9b;
            disk(m,p+Y*.091f,2.38f,.081f,c,12,.052f);
            if(b.job==Job::Orrery){
                V3 face=ray((e.notes&mark(i))?1.54f:.41f);
                V3 top=p+Y*1.25f;
                orbit(m,top,face*.88f,Y*1.09f,.126f,gilt,8);
                orbit(m,top,face*.722f,Y*.907f,.661f,c,8);
                for(float side:{1.f,-1.f})m.rod(p+face*.91f*side,top+face*.91f*side,.116f,.071f,bronze,5);
            }else{
                // One, two, three or four pips appear on each case.
                V3 tangent=orient(unit(g.center()-p),1.5708f);
                for(int k=0;k<=i;k++)gem(m,p+tangent*((k-.5f*i)*.43f)+unit(p-g.center())*1.51f+Y*.24f,.129f,.264f,c,4);
                greatBell(m,p+Y*1.69f,.82f,c,active?.16f*std::sin(3.1f*t):0);
            }
        }
    }
    if(b.job==Job::Rescue&&!e.ending){
        V3 p=g.clockTarget();
        if(!(e.step%2)){
            passengerModel(m,p,t,4,0,false);
            for(int i=0;i<7;++i){
                V3 pos=p+ray(tau*i/7)*.883f;
                m.rod(pos,pos+Y*2.33f,.059f,.052f,bronze,5);
            }
            disk(m,p+Y*2.27f,.993f,.145f,gilt,7);
        }else{
            for(float s:{1.f,-1.f})shrine(m,p+X*1.48f*s,foam,1.29f);
        }
    }
    if((e.ending==1||b.job==Job::Rescue)&&(e.step%2)){
        V3 side=unit(cross(Y,g.hero.dir))*.69f;
        passengerModel(m,e.captive+side,t,3+e.step/2,2,g.hero.moving>.2f);
    }
    if(b.job==Job::Needle){
        V3 p=g.clockTarget();
        for(int j=0;j<9;j++){
            V3 v=ray(t+j*tau/9);
            band(m,p+Y*.099f+v*1.61f,p+Y*.099f+v*2.09f,.381f,bronze);
        }
        disk(m,p+Y*.095f,1.72f,.34f,gilt,24);
    }
}
}
void clockSignals(Mesh& m,const Game& g){
    if(g.echo.active<0)return;
    const auto& b=g.reachMap().ports[g.echo.active];
    if(g.echo.armed)relay(m,g,b);
    if(g.arena&&b.job==Job::Duel&&b.score==1&&!g.mobs.empty()&&g.mobs[0].phase>1)mirrors(m,g);
    if(g.echo.protectedFromChime()){
        V3 at=g.hero.p+Y*.26f;
        for(int i=0;i<3;i++){
            float a=i*tau/3+g.worldTime;
            orbit(m,at,Z*1.03f,X*1.03f,.087f,foam,12,0,a,1.62f);
            gem(m,at+ray(a)*1.02f+Y*.34f,.074f,.23f,foam);
        }
    }
    for(const auto& f:g.mobs)if(f.shift>0&&f.health>0){
        V3 p=f.p+Y*.147f;
        disk(m,p,1.06f,.132f,foam,6);
        for(int j=0;j<5;j++)gem(m,p+ray(j*tau/5)*1.02f+Y*.36f,.096f,.63f,foam);
    }
    for(const auto& hit:g.echo.blasts)telegraph(m,hit,g.save.trip.steady);
}
void lift(Mesh& m,V3 p,const Swatch& c,float t,bool powered){
    Color lamp=powered?foam:0x827d71;
    m.rod(p+Y*.041f,p+Y*.134f,2.93f,2.97f,c.trim,8);
    m.rod(p+Y*.14f,p+Y*.172f,2.86f,2.86f,c.base,8);
    disk(m,p+Y*.194f,2.64f,.104f,lamp,8,.08f);
    for(float s:{-1.f,1.f}){
        V3 post=p+X*(s*2.55f)-Z*1.03f;
        m.rod(post,post+Y*3.29f,.17f,.14f,bronze,8);
        for(int i=0;i<9;i++){
            orbit(m,post+Y*(.36f*i+.26f)+X*(s*.35f),X*.099f,Y*.219f,.028f,i%2?c.trim:bronze,7);
        }
        orbit(m,post+Y*3.25f,Y*.52f,X*.52f,.15f,lamp,12);
        for(float z:{-.31f,.31f}){
            V3 at=p+Z*z+Y*.214f;
            band(m,at+X*.75f*s,at-Z*.59f,.146f,lamp);
        }
    }
    V3 top=p+Y*3.29f-Z*1.03f;
    m.rod(top-X*2.91f,top+X*2.91f,.117f,.117f,c.trim,6);
    gem(m,top-Y*.73f+Y*.133f*std::sin(t*2.7f),.197f,.44f,lamp,4);
}
}
