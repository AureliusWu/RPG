#include "Houseboat.h"
#include "Trade.h"

namespace tide {
namespace {
using namespace arch;
void tools(Mesh& m,int id,V3 q,float t,bool tuned){
    auto tone=lit(legend(id).light);
    const Color rim=tuned?gilt:bronze;
    switch(Pet(id)){
    case Pet::Gull:{
        m.rod(q-Y*.21f,q+Y*.21f,.58f,.53f,coal,10);
        for(float y:{-.19f,.18f})m.rod(q+Y*y,q+Y*(y+.085f),.63f,.63f,rim,10);
        for(int i=0;i<8;i++)disk(m,q+Y*(-.17f+.046f*i),.568f,.086f,pearl,16);
        break;
    }
    case Pet::Moth:
        for(int i=0;i<6;i++)m.box(q+Y*(i*.065f),{.72f,.061f,.52f},i%2?rim:pearl,.345f*i);
        break;
    case Pet::Doe:
        m.rod(q,q+Y*.37f,.34f,.42f,0x9b562d,7);
        for(int j=0;j<7;j++){
            V3 leaf=ray(tau*j/7)*.34f+Y*.4f;
            gem(m,q+Y*.38f+leaf*.65f,.149f,.37f,j%2?0x4fa763:0x98c755,5,unit(leaf));
        }
        gem(m,q+Y*1.04f,.142f,.27f,tone);break;
    case Pet::Carp:
        for(int j=0;j<3;j++){
            V3 p=q+X*(.38f*j-.35f);
            m.rod(p,p+Y*(.4f-.1f*j),.123f,.227f,pearl,8);
            m.rod(p+Y*(.41f-.1f*j),p+Y*(.47f-.1f*j),.228f,.166f,0x5297ad,8);
        }
        break;
    case Pet::Crab:
        m.box(q,{.77f,.38f,.44f},0x423543);
        m.rod(q+Y*.29f-X*.58f,q+Y*.29f+X*.52f,.081f,.231f,bronze,6);
        for(int j=0;j<5;j++){
            auto k=ray(tau*j/5);
            gem(m,q+Y*(.51f+.17f*std::sin(t*4+j*2))+k*.185f,.089f,.236f,fire);
        }
        break;
    case Pet::Heron:
        m.rod(q-Y*.4f,q+Y*.78f,.036f,.042f,rim,6);
        m.rod(q+Y*.61f,q+Y*.88f,.71f,.015f,0xb13e55,10);
        disk(m,q+Y*.614f,.713f,.064f,gilt,10);break;
    case Pet::Ray:
        gem(m,q+Y*.52f,.212f,.38f,tone);
        orbit(m,q+Y*.52f,ray(t)*.5f,Y*.5f,.053f,rim,22);
        orbit(m,q+Y*.52f,ray(-t)*.59f,Y*.59f,.029f,gilt,22);
        break;
    case Pet::Calf:
        m.rod(q,q+Y*.52f,.52f,.314f,rim,11);m.rod(q-Y*.08f,q+Y*.061f,.64f,.64f,gilt,11);
        orbit(m,q+Y*.61f,X*.156f,Y*.212f,.05f,bronze,12);
        m.rod(q-Y*.007f,q+Y*.057f,.653f,.653f,tone,11);
        break;
    default:break;
    }
}
void passenger(Mesh& m,V3 p,int id,int answer,float t){
    float s=id%2?-1.f:1.f;
    auto dye=legend(id).edge&0xffffff;
    V3 head=p+Y*(1.27f+.023f*std::sin(t*2+id));
    m.rod(p+Y*.069f,p+Y*.99f,.384f,.226f,dye,8);
    m.rod(p+Y*.719f,p+Y*.813f,.289f,.28f,bronze,8);
    m.ball(head,{.23f,.276f,.224f},0xd2a381,8,4);
    m.ball(head-Y*.256f,{.31f,.112f,.279f},answer==2?0xffd392:0x91d5c2,8,3);
    m.ball(head+Y*.061f-Z*.086f,{.257f,.249f,.216f},0x29202b,7,4);
    for(float j:{-1.f,1.f}){
        V3 a=head+V3{j*.247f,-.352f,0},b=head+V3{j*.261f-s*.17f,-.461f,.36f};
        m.rod(a,b,.13f,.089f,dye,7);
        m.ball(b,{.082f,.082f,.082f},0xe2b891,6,3);
        m.ball(head+V3{j*.097f,.025f,.208f},{.029f,.043f,.022f},0x1b1721,5,2);
    }
    if(id%3==1)m.rod(head+Y*.181f,head+Y*.4f,.47f,.085f,0xc49254,10);
    else if(id%3==2)m.rod(head+Y*.172f,head+Y*.31f,.249f,.245f,dye,8);
    else m.ball(head+Y*.344f-Z*.085f,{.126f,.142f,.142f},0x241920,7,3);
}
void display(Mesh& m,const Game& g,int i,float t,bool inspect){
    auto p=workbench(i);float side=i%2?-1.f:1.f;
    bool ready=g.save.house.built(i),tuned=g.save.house.tuned(i);
    Color hue=lit(legend(i).light);
    bool open=canFrame(i,g.save.trip);
    Color lamp=ready?hue:open?light:0x7b7168;
    if(!ready&&!inspect){
        for(int j=0;j<4;j++)
            m.box(p+Y*(.11f+j*.198f),{1.92f,.18f,1.34f},j%2?0x573e32:0x714a39,.04f*j);
        for(float k:{-1.f,1.f})m.box(p+X*(k*.593f)+Y*.41f,{.09f,.862f,1.42f},0xaa8255);
        m.box(p+Y*.878f,{1.08f,.048f,.73f},open?pearl:0x8b8273,-.28f);
        gem(m,p+Y*(1.47f+.059f*std::sin(t*2+i)),.16f,.253f,lamp);
        return;
    }
    m.rod(p,p+Y*.18f,1.28f,1.23f,0x36252b,10);
    m.rod(p+Y*.18f,p+Y*.79f,1.06f,1.18f,0x583632,10);
    for(int j=0;j<10;j++){
        V3 q=ray(tau*j/10+.31416f);
        m.rod(p+q*1.003f+Y*.19f,p+q*1.085f+Y*.77f,.061f,.048f,bronze,5);
    }
    m.rod(p+Y*.79f,p+Y*.9f,1.26f,1.27f,tuned?gilt:bronze,12);
    m.rod(p+Y*.9f,p+Y*.963f,1.16f,1.122f,0x17333d,12);
    disk(m,p+Y*.972f,1.053f,.043f,lamp,24,.13f);
    disk(m,p+Y*.976f,.87f,.024f,gilt,6);
    if(ready){
        V3 q=p+V3{.99f*side,1.223f,-1.78f};
        if(!inspect)tools(m,i,q,t,tuned);
        int reply=g.save.trip.islands[i-1].request;
        if(reply>=2&&!inspect)passenger(m,p+V3{-side*1.41f,0,-.86f},i,reply,t);
        for(int k=0;k<4;k++){
            auto c=p+V3{side*1.58f,.36f,-1.26f+k*.53f};
            m.box(c,{.77f,.717f,.466f},k%2?0x724230:0x936344);
            m.box(c+Y*.393f,{.83f,.064f,.493f},bronze);
        }
    }
    float y=inspect?1.95f:1.715f;
    float angle=.41f+.44f*std::sin(.83f*t+i);
    mechanical(m,i,p+Y*(y+.09f*std::sin(t*2)),inspect?1.52f:.98f,angle,t,tuned);
    if(tuned&&!inspect)orbit(m,p+Y*1.86f-Z*.74f,X*1.04f,Y*1.04f,.056f,gilt,36,.18f);
    if(g.save.house.friendId==i)disk(m,p+Y*.053f,1.78f,.085f,foam,24,.23f);
}
}
void deckLife(Mesh& m,const Game& g){
    const auto& d=g.houseboat;
    const bool close=portraitView(g);
    const float t=g.save.trip.steady?0:g.clock;
    for(int id=1;id<=SeaCount;id++){
        if(close){if(id!=d.station)continue;}
        else if(std::abs(workbench(id).z-d.p.z)>13.5f)continue;
        V3 local=d.p-workbench(id);
        // Fold the awning when the camera would put it over the keeper.
        if(close||std::abs(local.x)>2.67f||local.z>-.42f||local.z<-6.46f)
            openCanopy(m,id);
        display(m,g,id,t,close);
        if(g.save.past[id-1].remembers(8)){
            V3 q=workbench(id)+V3{close?2.02f:id%2?-1.58f:1.58f,close?1.22f:1.08f,close?.44f:-.18f};
            riverside::token(m,q+Y*(.053f*std::sin(1.2f*t)),id,close?.95f:.77f,.39f*std::sin(.87f*t));
        }
    }
    if(close)return;
    for(int i=0;i<85;i++){
        auto p=V3{(i%2?1.f:-1.f)*(8.95f+std::fmod(i*4.132f,7.f)),-1.379f,-24.f+std::fmod(9.1f*i+1.82f*t,46.f)};
        float r=.132f+.074f*std::sin(2.5f*t+i);
        m.tri(p-X*r,p+X*r,p+Z*.23f,i%3?0x679b8e:light);
    }
    for(int i=0;i<32;i++){
        float k=std::fmod(t*.147f+i*.341f,1.f);
        V3 p={(i%2?1.f:-1.f)*(5.21f+.86f*std::sin(3*k+i)),2.2f*k+.14f,-12.1f+std::fmod(i*7.983f,25.f)};
        gem(m,p,.032f,.073f,fire,4);
    }
    if(g.save.house.friendId){
        int i=g.save.house.friendId;
        auto p=d.p+V3{-.96f,1.38f+.13f*std::sin(t*2.64f),.76f};
        mechanical(m,i,p,.72f,1.93f+.37f*std::sin(t),t,g.save.house.tuned(i));
    }
    const size_t start=m.faces.size();
    knight(m,{Kind::Hero,Act::Idle,0,d.speed,g.worldTime,0,g.hero.phase,0,g.save.weapon});
    auto place=[&](V3 v){return V3{-v.x*d.dir.z-v.z*d.dir.x,v.y,v.x*d.dir.x-v.z*d.dir.z}+d.p;};
    for(size_t i=start;i<m.faces.size();i++){
        auto& f=m.faces[i];f.a=place(f.a);f.b=place(f.b);f.c=place(f.c);
    }
}
}
