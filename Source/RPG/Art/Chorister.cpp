#include "Shipyard.h"

namespace tide::yard {
namespace {
constexpr Color wine=0x7e1f3d,cobalt=0x253764,middle=0x354572;
V3 arcVector(float angle){return {std::sin(angle),std::cos(angle),0};}
void flange(Mesh& m,V3 p,V3 d,float s,Color c){
    V3 u=unit(cross(Z,d)),v=unit(cross(d,u));
    m.tri(p-u*.18f*s,p+u*.18f*s,p+d*.81f*s,c);
    m.tri(p-v*.07f*s,p+u*.18f*s,p+d*.81f*s,shade(c,.78f));
}
void chime(Mesh& m,V3 top,float size,float swing,Color c){
    V3 d={std::sin(swing),-std::cos(swing),0};
    m.rod(top,top+d*(.52f*size),.151f*size,.236f*size,gilt,7);
    m.rod(top+d*(.48f*size),top+d*(.69f*size),.235f*size,.384f*size,bronze,7);
    m.rod(top+d*(.69f*size),top+d*(.76f*size),.395f*size,.408f*size,c,8);
    gem(m,top+d*(.85f*size),.071f*size,.169f*size,c,5,d);
}
}
void chorister(Mesh& m,const Game& g,const Fighter& f){
    // The singer is held aloft by an array of tuning forks. The fork and
    // the free hand close on the blade's strike frame, then rebound.
    float t=g.worldTime;
    float u=f.pct(),ready=f.state==Act::Windup?ease(u):f.state==Act::Attack?1.f-ease(f.elapsed/.095f):0;
    float hit=f.state==Act::Attack?ease(f.elapsed/.087f)*ease(1.34f-u*1.54f):0;
    float collapse=f.state==Act::Stun?ease(u*8)*ease((1-u)*4):0;
    float step=std::sin(t*8.6f)*f.moving;
    float beat=g.save.trip.steady?0.f:std::sin(t*2.24f);
    Color robe=f.phase==1?cobalt:f.phase==2?wine:0x461c38;
    Color tint=f.phase==1?foam:f.phase==2?light:0xffff744d;
    V3 waist=Y*(1.31f+beat*.063f-collapse*.839f+ready*.12f);
    V3 neck=waist+Y*(1.29f-.212f*collapse)-Z*(.138f+.51f*hit+.49f*collapse);
    V3 mask=neck+Y*.391f-Z*.141f;
    for(float side:{1.f,-1.f}){
        V3 knee=waist+X*(side*.38f)-Y*.55f-Z*.21f;
        V3 foot=Y*(.141f+std::max(.0f,step*side)*.34f)+X*(side*.47f)+Z*(.19f+side*.31f*step);
        m.rod(waist+X*(.337f*side),knee,.231f,.256f,deep,7);
        m.rod(knee,foot,.176f,.123f,bronze,6);
        m.box(foot-Z*.1f,{.346f,.26f,.65f},deep);
    }
    for(int i=0;i<18;i++){
        V3 a=ray(i*tau/18.f),b=ray((i+1)*tau/18.f);
        float spread=(i%2?.92f:1.f)+.24f*ready+.24f*hit;
        float drift=.121f*std::sin(t*2.5f+.84f*i);
        V3 trailing=Z*(.226f+f.moving*.42f+hit*.66f)+Y*(.193f+.29f*collapse+.148f*hit);
        V3 lo=trailing+a*spread+Y*drift,ro=trailing+b*spread+Y*(.071f-drift);
        V3 l=waist+a*.433f,q=waist+b*.433f;
        m.quad(l,q,ro,lo,i%2?robe:shade(robe,.71f));
        m.quad(lo,ro,ro+Y*.08f,lo+Y*.078f,i%3?gilt:tint);
        m.tri(l,lo,(l+lo)*.51f-a*.124f,i%2?gilt:middle);
    }
    m.rod(waist-Y*.29f,neck,.413f,.73f,deep,9);
    for(int k=0;k<4;k++){
        V3 a=waist+(neck-waist)*(.068f+.21f*k);
        m.rod(a,a+(neck-waist)*.13f,.488f+.082f*k,.519f+.082f*k,k%2?robe:bronze,10);
    }
    V3 chest=(waist+neck)*.5f-Z*.651f;
    gem(m,chest,.21f,.52f,tint,6);
    orbit(m,chest,X*.246f,Y*.54f,.046f,gilt,6);
    m.rod(neck-Y*.172f,neck+Y*.184f,.849f,.667f,pearl,10);
    m.rod(neck-.12f*Y,neck+Y*.054f,.914f,.94f,robe,10);
    m.ball(mask,{.454f,.536f,.439f},0xf5dca7,10,5);
    V3 veil=mask-Z*.417f;
    m.rod(veil,veil-Z*.064f,.328f,.293f,deep,9);
    for(int i=-1;i<=1;i++){
        V3 at=veil-Z*.071f+X*(.123f*i);
        m.rod(at-Y*.176f,at+Y*.176f,.033f,.034f,tint,5);
    }
    for(float side:{1.f,-1.f}){
        m.rod(mask+X*(side*.276f),mask+X*(side*.483f)+Y*.67f+Z*.15f,.201f,.018f,gilt,6);
        m.rod(veil-Z*.064f-X*.038f*side+Y*.22f,veil+X*.431f*side+Y*.36f,.044f,.107f,bronze,5);
    }
    V3 soundboard=mask+Z*.696f+Y*.192f;
    float expansion=1.28f+.237f*ready-.29f*collapse;
    for(int i=0;i<2;i++){
        float k=expansion+i*.299f;
        orbit(m,soundboard+Z*(.06f*i),X*k,Y*k,i?.083f:.149f,i?tint:gilt,42,i?.26f:0);
    }
    for(int i=0;i<9;i++){
        float angle=(i-4)*.417f+(g.save.trip.steady?0.f:beat*.072f);
        V3 a=arcVector(angle),across={a.y,-a.x,0};
        V3 q=soundboard+a*expansion;
        float h=(i%2?.63f:.97f)+.23f*ready+.121f*f.phase;
        for(float side:{-1.f,1.f}){
            auto edge=q+across*side*.127f;
            m.rod(edge,edge+a*h,.053f,.033f,i%2?pearl:gilt,5);
        }
        m.rod(q+across*.159f,q-across*.159f,.061f,.055f,gilt,5);
        if(i%2==0)gem(m,q+a*h,.098f,.22f,tint,4,a);
        else m.rod(q,q+a*(h*.8f),.038f,.047f,tint,4);
    }
    for(float side:{1.f,-1.f}){
        V3 shoulder=neck+X*side*.73f-Y*.14f;
        V3 elbow=shoulder+X*side*(.626f+.206f*ready)-Y*(.491f-.557f*ready)-Z*(.166f+.136f*hit);
        V3 hand=elbow+X*side*(.209f+.326f*ready-.537f*hit)+Y*(.16f+.62f*ready-.29f*hit)-Z*(.721f+.58f*hit);
        m.rod(shoulder,elbow,.267f,.287f,robe,8);
        m.ball(shoulder,{.465f,.293f,.51f},bronze,8,4);
        m.rod(elbow,hand,.36f,.158f,robe,7);
        m.rod(hand,hand+(elbow-hand)*.29f,.227f,.286f,gilt,7);
        gem(m,hand,.21f,.258f,pearl,6);
        for(int i=0;i<3;i++){
            V3 joint=shoulder+Z*(.35f+i*.14f);
            V3 wing=joint+X*side*(1.43f-i*.18f+.42f*ready)+Y*(.644f-i*.369f+beat*.112f+ready*.226f-collapse*.65f);
            m.tri(joint-Y*.286f,joint+Y*.184f,wing,i%2?middle:robe);
            m.rod(joint,wing,.099f,.047f,gilt,5);
            chime(m,wing,.67f,.493f*hit*side+.15f*step,tint);
        }
        if(side<0){
            V3 d=unit(V3{.16f+.68f*hit,1-ready*.39f-hit*.91f,-.47f-hit});
            m.rod(hand-d*1.47f,hand+d*1.71f,.069f,.067f,bronze,7);
            gem(m,hand-d*1.47f,.146f,.313f,tint,6,d);
            V3 crown=hand+d*1.583f;
            for(float s:{1.f,-1.f}){
                V3 foot=crown+X*.32f*s,point=foot+d*1.022f;
                m.rod(crown,foot,.085f,.11f,gilt,5);
                m.rod(foot,point,.103f,.059f,gilt,5);
                flange(m,point,d,.57f,tint);
            }
        }else{
            chime(m,hand-Z*.21f,1.21f,.47f*std::sin(t*3.64f),tint);
            for(int k=0;k<3;k++){
                V3 tip=hand+V3{.097f*(k-1),-.063f,-.328f};
                m.rod(hand,tip,.069f,.03f,pearl,4);
            }
        }
    }
}
void brokenMirror(Mesh& m,const Game& g,const Fighter& f){
    float t=g.save.trip.steady?0.f:g.worldTime;
    float release=f.state==Act::Windup?f.pct():f.state==Act::Attack?1.f-ease(f.pct()*2.f):0;
    V3 at=Y*(1.66f+.054f*std::sin(t*3.f))+Z*.43f;
    float radius=1.19f+.239f*release;
    for(float side:{1.f,-1.f}){
        for(int i=0;i<5;++i){
            float angle=side*(.24f+.497f*i+.073f*std::sin(t*2.31f+i));
            V3 v=arcVector(angle),right={v.y,-v.x,0};
            V3 pos=at+v*radius;
            float step=f.phase==3?.341f:f.phase==2?.26f:.129f;
            V3 tip=pos+v*(i%2?.51f:.29f)+Z*step;
            m.tri(tip,pos-right*step,pos-v*.74f,0x4272bd);
            m.tri(tip,pos+right*step,pos-v*.74f,0xacdbf7);
            m.rod(tip,pos+right*step,.039f,.014f,foam,4);
        }
        V3 shoulder=at+X*(side*.39f);
        for(int i=0;i<f.phase;i++){
            V3 tail=shoulder+X*side*(.39f+i*.37f+.37f*release)+Z*(1.43f+.43f*release)-Y*(1.35f-i*.233f);
            m.tri(shoulder,shoulder-X*side*.21f,tail,0x3662b2);
            m.rod(shoulder,tail,.037f,.013f,foam,4);
        }
    }
}
}
