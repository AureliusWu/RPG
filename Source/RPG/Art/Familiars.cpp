#include "Houseboat.h"

namespace tide {
namespace {
using namespace arch;
struct Toy {
    Mesh& m;
    Color body,accent,metal,eyes;
    float flap;
    void jewel(V3 at,float radius){
        m.ball(at,{radius,radius,radius},eyes,6,3);
    }
    void pane(V3 a,V3 b,V3 c,Color hue){
        m.tri(a,b,c,hue);
        m.rod(a,b,.016f,.013f,metal,4);m.rod(c,b,.012f,.016f,metal,4);
    }
    void bird(bool tall){
        m.ball({},{.205f,.197f,.36f},body,8,4);
        V3 head=tall?V3{0,.64f,.41f}:V3{0,.2f,.31f};
        if(tall){
            m.rod(Z*.22f,head-X*.066f,.123f,.069f,body,7);
            m.rod(head-Y*.121f,head+Y*.068f,.1f,.078f,metal,6);
            m.ball(head+Y*.116f,{.088f,.061f,.103f},0xffff6947,7,3);
        }
        m.ball(head,{.159f,.148f,.156f},pearl,7,4);
        m.rod(head+Z*.088f,head+Z*(tall?.58f:.35f)-Y*.06f,.077f,.012f,metal,6);
        for(float s:{-1.f,1.f}){
            jewel(head+V3{.117f*s,.033f,.07f},.036f);
            V3 root={.165f*s,.036f,0},elbow={.582f*s,.21f+flap*.245f,.11f};
            m.rod(root,elbow,.115f,.061f,metal,6);
            V3 heel=root-Z*.32f;
            pane(root,elbow,heel,pearl);
            for(int i=0;i<6;i++){
                float u=float(i)/6;
                V3 end=elbow+V3{s*(.592f-u*.447f),flap*(.408f-u*.317f),-.36f-u*.42f};
                pane(elbow-X*s*.094f,end,end-X*s*.167f+Z*.09f,i==0?metal:i%2?body:accent);
            }
            V3 tail=-Z*.21f;
            pane(tail,tail+V3{s*.251f,.12f,-(tall?.76f:.48f)},tail-Z*.465f,accent);
        }
        jewel({0,.022f,.376f},.061f);
    }
    void moth(){
        m.rod(-Z*.477f,Z*.237f,.025f,.106f,metal,8);jewel(Z*.244f,.128f);
        for(float s:{-1.f,1.f}){
            V3 joint={.08f*s,.01f,0};
            V3 edge={.89f*s,.296f+.381f*flap,.606f};
            V3 hinge={.65f*s,.22f+.29f*flap,-.082f};
            V3 tip={.581f*s,.133f+.235f*flap,-.684f};
            pane(joint,edge,hinge,body);pane(joint,hinge,tip,accent);
            pane(hinge,edge,edge-X*(s*.262f)+Z*.026f,pearl);
            pane(tip,tip-X*(s*.25f)+Z*.15f,joint,pearl);
            V3 mid=(joint+hinge+edge)/3+Y*.027f;
            jewel(mid,.082f);
            m.rod(Z*.23f,V3{.143f*s,.21f,.462f},.024f,.012f,metal,5);
        }
    }
    void deer(){
        V3 p={0,.366f,.405f};
        m.ball({},{.215f,.212f,.405f},body,8,4);
        m.rod(Z*.259f,p,.167f,.11f,pearl,7);
        m.ball(p,{.175f,.177f,.209f},accent,7,4);
        m.rod(p+Z*.101f,p+Z*.286f-Y*.068f,.149f,.092f,pearl,6);
        gem(m,-Z*.39f+Y*.12f,.096f,.19f,pearl);
        for(float s:{-1.f,1.f}){
            jewel(p+V3{s*.149f,.03f,.108f},.038f);
            auto tip=p+V3{.41f*s,.63f,-.098f},knee=p+V3{.184f*s,.36f,.075f};
            m.rod(p,knee,.048f,.034f,metal,6);m.rod(knee,tip,.039f,.012f,metal,5);
            m.rod(knee,knee+Y*.221f,.036f,.008f,metal,5);
            m.rod(p+Y*.047f,p+V3{s*.345f,.246f,0},.094f,.02f,body,6);
            gem(m,tip,.073f,.146f,0xffb6ff99);
            for(float f:{1.f,-1.f}){
                V3 hip={s*.122f,-.065f,f*.224f},bend=hip+V3{0,-.22f,f*.083f+s*flap*.057f};
                m.rod(hip,bend,.074f,.055f,metal,6);
                m.rod(bend,bend-Y*.204f-Z*.074f,.05f,.037f,accent,5);
            }
        }
    }
    void fish(Pet form){
        bool wide=form==Pet::Ray,whale=form==Pet::Calf;
        const float width=wide?.302f:whale?.402f:.22f;
        m.ball({},{width,whale?.318f:.204f,.579f},body,10,5);
        m.ball(-Y*.102f+Z*.072f,{width*.92f,whale?.245f:.15f,.51f},pearl,8,4);
        m.rod(-Z*.272f,-Z*.89f+X*flap*.165f,width*.71f,.083f,accent,8);
        for(float s:{-1.f,1.f}){
            V3 root={width*.8f*s,0,.162f};
            auto tip=root+V3{(wide?.79f:.358f)*s,.12f+flap*.18f,-.27f};
            pane(root,tip,root-Z*(wide?.69f:.396f),accent);
            pane(root+Z*.13f-Y*.054f,tip,root,metal);
            V3 tail=-Z*.849f+X*(flap*.136f);
            pane(tail,tail+V3{.34f*s,.026f,-.281f},tail-Z*.183f,body);
            jewel(V3{width*.724f*s,.057f,.385f},.048f);
        }
        if(whale){
            V3 p=Y*.267f+Z*.082f;
            m.rod(p,p+Y*.235f,.108f,.076f,metal,6);
            m.rod(p+Y*.231f,p+Y*.41f,.095f,.095f,light,6);
            m.rod(p+Y*.411f,p+Y*.553f,.193f,.018f,metal,6);
        }else if(wide){
            orbit(m,Y*.21f,X*.19f,Z*.19f,.022f,gilt,18);
            gem(m,Y*.256f,.104f,.172f,eyes);
        }else{
            for(int k=0;k<3;k++){
                V3 center=-Z*(k*.17f)+Y*.123f;
                pane(center,center+Y*(.163f+.04f*k)-Z*.196f,center-Z*.197f,metal);
            }
        }
    }
    void crab(){
        m.ball({},{.375f,.235f,.334f},body,8,4);
        disk(m,Y*.195f,.217f,.06f,metal,16);
        gem(m,Y*.23f,.117f,.13f,eyes);
        for(float s:{-1.f,1.f}){
            for(int i=0;i<3;i++){
                V3 root={s*.278f,0,.083f-.15f*i};
                V3 knee=root+V3{s*(.38f-.043f*i),.062f+flap*.04f,.094f-.133f*i};
                m.rod(root,knee,.076f,.048f,metal,6);
                m.rod(knee,knee+V3{s*.053f,-.29f,-.06f},.055f,.014f,accent,5);
            }
            auto claw=V3{.564f*s,.151f+flap*.157f,.401f};
            m.rod(Z*.19f,claw,.108f,.078f,metal,6);
            for(float f:{1.f,-1.f})m.rod(claw,claw+V3{s*.24f*f,.056f,.31f},.15f,.036f,body,6);
            jewel({s*.107f,.073f,.289f},.064f);
        }
    }
};
}
void mechanical(Mesh& m,int id,V3 pos,float size,float turn,float t,bool giltEdge){
    size_t begin=m.faces.size();
    const auto& l=legend(id);
    Color paint=shade(mix(l.light,l.edge,.5f),.84f)&0xffffff;
    Toy animal{m,paint,mix(paint,pearl,.67f),giltEdge?gilt:bronze,shade(lit(l.light),.714f),std::sin(3.15f*t+id)};
    switch(Pet(id)){
    case Pet::Gull:case Pet::Heron:animal.bird(id==int(Pet::Heron));break;
    case Pet::Moth:animal.moth();break;
    case Pet::Doe:animal.deer();break;
    case Pet::Crab:animal.crab();break;
    default:animal.fish(Pet(id));break;
    }
    if(giltEdge){
        gem(m,{0,.44f,-.04f},.055f,.071f,gilt);
        orbit(m,{0,.176f,-.024f},X*.491f,unit(Y+Z*.417f)*.491f,.021f,gilt,21,.09f);
    }
    V3 forward=ray(turn),right=cross(Y,forward);
    auto place=[&](V3 v){return pos+(right*v.x+Y*v.y+forward*v.z)*size;};
    for(size_t i=begin;i<m.faces.size();i++){
        auto& f=m.faces[i];f.a=place(f.a);f.b=place(f.b);f.c=place(f.c);
        if(size>1.f)f.color=shade(f.color,.84f);
    }
}
void companionLive(Mesh& m,const Game& g){
    int i=g.save.house.friendId;
    auto& a=g.pet;
    const float t=g.save.trip.steady?0.f:g.worldTime;
    V3 p=g.hero.p;
    if(g.below())p.y+=pierHeight(g.reachMap(),g.sheet(),p);
    V3 perch=p+V3{-.89f+.086f*std::sin(1.64f*t),1.27f+.11f*std::sin(3.3f*t),.61f};
    Color hue=lit(legend(i).light);
    bool working=a.room==g.stage()&&a.remaining>0;
    if(working&&(i==2||i==6||i==7))perch=a.origin+Y*(p.y+1.05f);
    mechanical(m,i,perch,.63f+.35f*a.pulse,1.85f+.31f*std::sin(.8f*t),t,g.save.house.tuned(i));
    if(a.pulse>0&&a.room==g.stage()){
        disk(m,perch-Y*.36f,.61f,.045f,hue,16,.15f);
        if(i==int(Pet::Gull)&&length(a.origin-g.hero.p)>1.44f)
            rope(m,perch,a.origin+Y*1.2f,-.37f,hue,.014f,6);
    }
    if(!working)return;
    V3 q=a.origin+Y*(.16f+p.y);
    float r=g.petRadius();
    if(i==int(Pet::Crab)){
        V3 end=q+a.facing*r;
        V3 side=cross(Y,a.facing)*1.83f;
        for(float s:{1.f,-1.f})band(m,q+side*s,end+side*s,.043f,hue);
    }else if(i==int(Pet::Gull)){
        return;
    }else if(i==int(Pet::Carp)||i==int(Pet::Calf)){
        float reach=std::min(r,2.21f);
        for(int k=0;k<a.charges;k++){
            auto dir=ray(t*2.11f+tau*k/a.charges);
            gem(m,p+Y*.86f+dir*reach,.125f,.385f,hue,4);
        }
        disk(m,p+Y*.126f,reach,.041f,hue,32,.4f);
    }else{
        disk(m,q,r,.05f,hue,36,.24f);
        if(i==int(Pet::Doe)){
            for(int k=0;k<8;k++){
                auto stem=ray(tau*k/8)*r*.85f;
                gem(m,q+stem+Y*.12f,.091f,.201f,0xff97fcaf);
            }
        }else if(i==int(Pet::Ray))gem(m,q+Y*(a.remaining*4.f),.27f,.8f,hue);
    }
}
}
