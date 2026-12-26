#include "Shipyard.h"

namespace tide::yard {
namespace {
constexpr Color night=0x1c2539,ginger=0xb74728;
void paperLantern(Mesh& m,V3 tip,float s,Color c){
    V3 q=tip-Y*.57f*s;
    for(float d:{1.f,-1.f}){
        m.rod(tip,q+X*(.16f*s*d)+Y*(.26f*s),.019f*s,.02f*s,bronze,4);
        m.rod(q,q+Y*.24f*s*d,.218f*s,.175f*s,c,6);
        m.rod(q+Y*(d*s*.24f),q+Y*(d*s*.29f),.193f*s,.212f*s,night,7);
    }
    gem(m,q-Y*.38f*s,.066f*s,.141f*s,ginger,5);
}
}
void passengerModel(Mesh& m,V3 p,float t,int id,int answer,bool walking){
    // An apron and a mallet, a gatekeeper's oilskins, and the child's
    // braided bell rope keep the three silhouettes distinct, even in fog.
    float size=id==2?.78f:id==0?.97f:1.f;
    size_t first=m.faces.size();
    Color cloth=id==0?0x396484:id==1?0xad3529:id==2?0x3b8b75:id%2?0x36475e:0x805249;
    Color facing=id==0?0xcd8950:id==1?0xe4be5d:0xf0dec0;
    Color hair=id==1?0xc6c2bd:id==0?0x522d26:night;
    Color skin=id==0?0xd28459:id==1?0xbd835d:0xffbd82;
    Color token=answer==3?0xffd897ff:answer==2?foam:light;
    float stride=walking?std::sin(t*10.f):0;
    V3 origin=Y*(.023f*std::sin(t*1.86f+id)+.034f*std::abs(stride));
    V3 hip=origin+Y*.88f,neck=origin+Y*1.58f;
    for(float side:{1.f,-1.f}){
        V3 foot=X*(side*.21f)+Z*(.12f+side*.21f*stride)+Y*.12f;
        m.rod(hip+X*.13f*side,foot,.174f,.126f,night,6);
        m.box(foot,{.24f,.22f,.42f},night);
    }
    float hem=id==1?.54f:.43f;
    m.rod(hip,origin+Y*(id==0?.59f:.23f),.261f,hem,cloth,9);
    m.rod(hip-Y*.026f,neck,.31f,.377f,cloth,8);
    m.rod(hip-Y*.055f,hip+Y*.094f,.347f,.343f,id==0?night:facing,8);
    V3 face=neck+Y*.209f+Z*.053f;
    m.ball(face,{.244f,.282f,.236f},skin,8,4);
    m.ball(face+Y*.118f-Z*.055f,{.283f,.227f,.267f},hair,8,4);
    for(float s:{1.f,-1.f}){
        m.ball(face+Z*.217f+X*(.097f*s),{.023f,.036f,.016f},night,4,2);
        V3 joint=neck-Y*.17f+X*.319f*s;
        V3 elbow=joint+X*.134f*s-Y*.303f+Z*.077f;
        V3 hand=elbow+Z*.266f+X*(s*.038f)+Y*(s<0?.04f:.157f+.06f*std::sin(t*2));
        m.rod(joint,elbow,.173f,.147f,cloth,6);
        m.rod(elbow,hand,.162f,.098f,cloth,6);
        m.rod(hand,hand+Z*.067f,.108f,.092f,skin,6);
        m.rod(hand-Z*.048f,hand-Z*.104f,.124f,.142f,facing,6);
        if(s>0)paperLantern(m,hand+Z*.12f,.94f,token);
        else if(id==0){
            V3 d=unit(V3{-.25f,.89f,.21f}),q=hand+d*.66f;
            m.rod(hand-d*.24f,q,.047f,.068f,bronze,6);
            m.box(q,{.49f,.21f,.201f},night);
            m.box(q+X*.24f,{.083f,.226f,.228f},gilt);
        }else if(id==1){
            m.rod(hand-Y*1.11f,hand+Y*1.59f,.053f,.067f,night,6);
            for(int k=0;k<3;k++){
                V3 top=hand+Y*1.58f+X*.153f;
                m.rod(top,top+Z*.18f-X*(.14f*k),.031f,.044f,gilt,4);
            }
            orbit(m,hand+Y*1.33f,X*.18f,Y*.18f,.051f,gilt,10);
        }else if(id==2)greatBell(m,hand+Y*.058f,.38f,light,.18f*stride);
        if(id==2){
            V3 knot=face+X*.265f*s-Y*.07f;
            for(int k=0;k<4;k++)m.ball(knot-Y*(.121f*k)-X*(s*.042f*std::sin(t+1.2f*k)),{.09f,.101f,.097f},k==3?ginger:night,5,3);
            m.tri(knot,knot+X*.15f*s+Y*.28f,knot-X*.055f*s+Y*.17f,ginger);
        }
    }
    if(id==0){
        m.quad(neck-X*.219f+Z*.314f,neck+X*.219f+Z*.314f,hip+X*.312f+Z*.493f-Y*.29f,hip-X*.312f+Z*.493f-Y*.29f,facing);
        m.rod(face+Y*.145f,face+Y*.24f,.314f,.292f,ginger,8);
        m.tri(face+X*.22f+Y*.2f,face+X*.48f-Z*.16f,face+Y*.13f+X*.24f,ginger);
    }else if(id==1||id>=3){
        m.rod(neck-Y*.18f,neck+Y*.074f,.55f,.298f,facing,9);
        m.rod(face+Y*.148f,face+Y*(id==1?.421f:.318f),id==1?.53f:.405f,.143f,id==1?0xe5a348:cloth,10);
        m.rod(face+Y*.148f,face+Y*.18f,id==1?.52f:.408f,id==1?.48f:.36f,night,10);
    }else{
        m.rod(neck-Y*.17f,neck,.46f,.286f,pearl,8);
        m.rod(neck+Y*.013f,neck+Y*.094f,.307f,.289f,ginger,8);
        gem(m,neck+Z*.37f-Y*.14f,.083f,.159f,token);
    }
    float yaw=walking?.15f*stride:.091f*std::sin(t*1.17f+id);
    for(size_t i=first;i<m.faces.size();i++){
        auto& f=m.faces[i];
        f.a=p+orient(f.a,yaw)*size;f.b=p+orient(f.b,yaw)*size;f.c=p+orient(f.c,yaw)*size;
    }
}
void portLetters(Mesh& m,V3 base,const Game& g){
    const auto& book=g.save.bells;
    const float t=g.worldTime;
    const bool cleared=book.post&mark(g.land()-1);
    const V3 box=base+quaySign;
    m.rod(box,box+Y*.94f,.162f,.12f,deep,7);
    m.box(box+Y*1.24f,{1.01f,.8f,.65f},cleared?0x256461:0xb54229);
    m.box(box+Y*1.37f+Z*.333f,{.77f,.129f,.04f},coal);
    m.box(box+Y*1.65f,{1.14f,.106f,.74f},bronze);
    Color c=cleared?foam:light;
    disk(m,box+Y*.126f,1.19f,.079f,c,26,.1f);
    V3 flap=box+Y*(2.14f+.084f*std::sin(t*2))+Z*.23f;
    m.box(flap,{.82f,.518f,.036f},c);
    for(float s:{1.f,-1.f})
        m.rod(flap+Z*.037f+X*(s*.396f)+Y*.19f,flap+Z*.038f-Y*.087f,.023f,.024f,bronze,4);
    gem(m,flap+Z*.046f-Y*.061f,.072f,.089f,ginger);
    if(g.echo.mail){
        V3 at=g.mailPoint()+Y*.171f;
        disk(m,at,1.78f,.1f,light,24,.07f);
        gem(m,at+Y*(1.35f+.21f*std::sin(t*3)),.3f,.697f,foam,6);
        orbit(m,at+Y*1.22f,ray(t*.84f)*.827f,Y*.886f,.06f,gilt,6);
    }
    if(g.land()==1&&book.finish){
        for(int i=0;i<5;++i){
            float side=(i%2?1.f:-1.f);
            V3 walk=base+X*(side*(7.7f-i*.47f))+Z*(4.1f-(i/2)*3.79f);
            if(book.finish==1)passengerModel(m,walk,t+i,i+3,2,false);
            else for(int j=0;j<4;j++){
                V3 pos=walk+X*(1.57f*side*j)+Y*(2.23f+.57f*std::sin(t*.53f+i+j*2.1f)+j*.82f);
                paperLantern(m,pos,1.31f,j%2?light:foam);
                m.rod(pos,walk,.015f,.015f,bronze,4);
            }
        }
    }
}
}
