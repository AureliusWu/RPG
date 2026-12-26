#include "Trade.h"

namespace tide::riverside {
using namespace arch;
namespace {
constexpr Color keel=0x382a2a,cord=0xe8bb7b,brick=0x973627,cobalt=0x244479;
void oven(Mesh& m,V3 p,float k){
    auto top=p+Y*3.26f*k;
    m.rod(p-Y*2.f,top,2.31f*k,1.43f*k,0x33536e,9);
    m.rod(top,top+Y*1.63f*k,1.46f*k,.73f*k,0x829dac,9);
    for(int j=0;j<4;j++){
        auto q=p+Y*(.26f+j*.83f)*k;
        m.rod(q,q+Y*.14f*k,(2.43f-j*.18f)*k,(2.43f-j*.18f)*k,pearl,10);
    }
    V3 opening=p+Z*(1.96f*k)+Y*(.81f*k);
    m.rod(opening,opening+Z*.46f*k,1.21f*k,1.11f*k,cobalt,9);
    m.rod(opening+Z*.41f*k,opening+Z*.49f*k,.87f*k,.75f*k,fire,9);
    m.rod(top+Y*1.51f*k,top+Y*2.13f*k,.88f*k,.81f*k,pearl,9);
    disk(m,top+Y*(k*2.16f),.71f*k,.2f*k,light,14);
}
void branch(Mesh& m,V3 p,float k,int id){
    auto crown=p+Y*4.24f*k;
    m.rod(p-Y*1.49f,crown,.71f*k,.21f*k,keel,6);
    for(int i=0;i<7;i++){
        auto v=ray(i*2.42f);
        V3 tip=crown+(v*1.73f+Y*(i%3-1.f))*k;
        m.rod(crown-Y*2.9f*k,tip,.31f*k,.072f*k,0x684640,5);
        m.ball(tip,V3{1.61f,.91f,1.55f}*k,id==3?(i%2?0x4e9252:0x80ba5b):(i%2?0xd93a24:0xf48039),6,3);
        for(float s:{-1.f,1.f}){
            V3 q=tip+X*(s*k*.94f);
            gem(m,q-Y*.52f*k,.21f*k,.37f*k,id==3?0xffcdff89:0xffff852e,5);
        }
    }
}
void bellows(Mesh& m,V3 p,V3 dir,float size){
    auto q=p+Y*size*2.13f;
    m.rod(p-Y*2,q,1.84f*size,1.54f*size,keel,8);
    m.rod(q,q+Y*size*1.72f,1.64f*size,.58f*size,bronze,8);
    for(int j=0;j<3;j++){
        V3 a=p+Y*(.23f+.87f*j)*size;
        m.rod(a,a+Y*.24f*size,(1.91f-.137f*j)*size,(1.94f-.137f*j)*size,fire,8);
    }
    m.rod(q+Y*1.68f*size,q+Y*4.14f*size,.77f*size,.54f*size,coal,8);
    for(int j=0;j<4;j++){
        V3 spout=q+Y*(1.81f+.71f*j)*size;
        m.rod(spout,spout+Y*.16f*size,(.88f-j*.07f)*size,(.9f-j*.07f)*size,bronze,8);
    }
    auto rim=p+Y*size*1.32f+dir*1.63f*size;
    V3 side=cross(Y,dir);
    orbit(m,rim,Y*size*1.35f,side*size*1.35f,.16f,gilt,14);
    for(int j=0;j<10;j++)band(m,rim,rim+(side*std::sin(j*tau/10)+Y*std::cos(j*tau/10))*size*1.51f,.12f,bronze);
}
void pennant(Mesh& m,V3 p,V3 side,V3 out,float scale,Color tint){
    for(float v:{-1.f,1.f}){
        V3 top=p+side*.62f*v*scale;
        auto tail=top+(out*.23f-Y*1.87f)*scale;
        m.quad(p,top,tail,p+(out*.38f-Y*1.51f)*scale,v>0?tint:shade(tint,.84f));
        m.rod(top,tail,.033f,.032f,gilt,4);
    }
    gem(m,p+(out*.3f-Y*.76f)*scale,.21f*scale,.35f*scale,gilt,4);
}
void paper(Mesh& m,V3 p,float k,Color tint){
    m.rod(p-Y*.42f*k,p+Y*.42f*k,.37f*k,.37f*k,tint,8);
    for(float s:{-1.f,1.f})m.rod(p+Y*.41f*s*k,p+Y*.55f*s*k,.36f*k,.21f*k,bronze,8);
    gem(m,p-Y*.81f*k,.061f*k,.28f*k,light,4);
}
}
void marketplace(Mesh& m,int id,V3 p,float yaw,float h,int kind){
    V3 d=ray(yaw),s=cross(Y,d);
    float ground=std::max(.04f,h-.16f);
    V3 beam=p+d*2.35f+Y*ground;
    if(id==1){
        if(h>1){
            for(float v:{-1.f,1.f}){
                V3 q=beam+s*(1.73f*v);
                m.rod(q-Y*(ground+.72f),q+Y*1.32f,.13f,.094f,keel,6);
                m.rod(q+Y*.13f,q+Y*.79f+d*1.52f,.094f,.067f,bronze,6);
                rope(m,q+Y*1.32f,q+Y*.79f+d*1.52f,.12f,cord,.036f);
                auto hook=q+Y*.79f+d*1.52f;
                m.rod(hook,hook-Y*1.37f,.041f,.043f,cord,5);
                yard::anchor(m,hook-Y*1.9f,.39f,yaw-.1f,bronze);
            }
            pennant(m,beam,s,d,1.06f,0xab432f);
        }
        for(int j=-1;j<=1;j++){
            V3 deck=p+d*2.56f+s*(j*1.14f);
            m.box(deck+Y*.29f,{1.03f,.65f,1.12f},0x765446,yaw);
            m.rod(deck+Y*.63f,deck+Y*(.91f+.29f*std::abs(j)),.49f,.102f,0xc1d5d6,6);
        }
    }else if(id==2){
        if(h>1){
            V3 a=beam-s*3.21f+Y*.94f,b=beam+s*3.21f+Y*.94f;
            rope(m,a,b,.81f,cord,.036f,10);
            for(int j=-3;j<=3;j++){
                auto hanger=beam+s*(j*.91f)+Y*(.061f+j*j*.063f);
                paper(m,hanger-Y*.49f,j%2?.71f:1.f,j%2?0xffff4721:0xffff9942);
            }
            if(kind%3)branch(m,p-s*2.25f,.97f,2);
        }
    }else if(id==3){
        if(h>1)branch(m,p,.98f+.085f*(kind%3),3);
        Stream r{3845u+unsigned(kind)};
        for(int j=-3;j<=3;j++)foliage(m,3,p+d*2.87f+s*(j*.79f),.68f+.137f*(j%3),r);
    }else if(id==4){
        if(h>1)oven(m,p+d*1.13f,.94f);
        for(int j=-2;j<=2;j++){
            V3 q=p+d*2.41f+s*(j*.87f);
            for(int n=0;n<2+(j+3)%4;n++){
                V3 base=q+Y*(n*.21f);
                m.rod(base,base+Y*.25f,.21f,.39f,pearl,7);
                disk(m,base+Y*.255f,.39f,.095f,cobalt,12);
            }
        }
    }else if(id==5){
        if(h>1)bellows(m,p+d*1.2f,d,.97f);
        for(float sign:{-1.f,1.f}){
            auto hearth=p+d*2.71f+s*(1.97f*sign);
            m.rod(hearth-Y*.71f,hearth+Y*.78f,.38f,.22f,coal,5);
            m.rod(hearth+Y*.71f,hearth+Y*1.26f,.18f,.61f,bronze,7);
            for(int i=0;i<5;i++)gem(m,hearth+Y*1.38f+ray(i*1.24f)*.29f,.18f,.684f,fire,5);
        }
    }else if(id==6){
        for(float v:{-1.f,1.f}){
            auto top=beam+s*(2.11f*v)+Y*.34f;
            auto curtain=top-s*(1.28f*v);
            m.rod(top-Y*(h+1),top+Y*.48f,.103f,.117f,bronze,6);
            if(h>1)for(int j=0;j<5;j++){
                V3 q=curtain+s*(v*j*.34f)+d*(j%2?.093f:0.f);
                V3 hem=top-Y*(h-.42f)+s*((j-3)*v*.29f);
                m.quad(q-s*.26f,q+s*.26f,hem+s*.21f,hem-s*.21f,j%2?0xb72137:0xe33a46);
            }
            paper(m,top-Y*.51f,.81f,0xffff4477);
        }
        if(h>1)pennant(m,beam+Y*.46f,s,d,1.13f,0x7e1851);
    }else if(id==7){
        if(h>1){
            V3 globe=beam-Y*.33f;
            orbit(m,globe,Y*2.21f,s*2.21f,.15f,bronze,34);
            orbit(m,globe,Y*1.76f,s*1.76f,.041f,light,24,.17f);
            orbit(m,globe,unit(Y+d)*2.01f,s*2.13f,.097f,gilt,32);
            for(int j=0;j<6;j++)gem(m,globe+(Y*std::cos(tau*j/6)+s*std::sin(tau*j/6))*1.76f,.16f,.29f,0xffb998ff);
            gem(m,globe,.71f,1.38f,0xffbb8cff,6);
        }
    }else{
        for(int j=-2;j<=2;j++){
            V3 origin=p+d*2.34f+s*(j*1.23f);
            V3 bend=origin-d*.83f+Y*(ground*.91f+.77f);
            V3 high=bend+Y*(1.24f-std::abs(j)*.4f)+d*1.48f;
            m.rod(origin-Y*1.92f,bend,.51f,.268f,0x8ca5a0,7);
            m.rod(bend,high,.271f,.039f,0xcce8c2,7);
            gem(m,bend+d*.24f,.137f,.437f,0xff68ede0,4);
        }
    }
}
void causeway(Mesh& m,int id,int room,V3 p,float r){
    // Give the four workshops a different material history than the roofs
    // and keep paint below player cues, which start at y=.09.
    p+=Y*.053f;
    Color low=mix(legend(id).floor,deep,.54f);
    bool alternate=(room%2!=0);
    if(id==1||id==5){
        for(int side:{-1,1}){
            V3 a=p+X*(side*r*.41f);
            band(m,a-Z*(r*.94f),a+Z*(r*.94f),id==1?.68f:.93f,low);
            for(int j:{-1,1}){
                auto b=a+X*(j*.34f)+Y*.003f;
                band(m,b-Z*(r*.94f),b+Z*(r*.94f),.063f,bronze);
            }
            for(int j=-12;j<=12;j++){
                auto b=a+Z*(r*j*.074f)+Y*.008f;
                if(id==1){
                    auto u=j%2?.21f:.11f;
                    orbit(m,b,X*u,Z*.43f,.051f,0xac9762,8);
                }else{
                    band(m,b-X*.28f,b+X*.28f,.32f,(room+j)%3?0x953917:0xffba451a);
                }
            }
        }
    }else if(id==2||id==6){
        for(int side:{-1,1}){
            V3 q=p+X*(side*r*.61f);
            float a=alternate?0.f:.14f;
            V3 axis=ray(a),s=cross(Y,axis);
            band(m,q-axis*(r*.77f),q+axis*(r*.77f),1.63f,id==6?0x941932:0x983428);
            for(int j:{-1,1}){
                V3 b=q+s*(j*.72f)+Y*.003f;
                band(m,b-axis*(r*.77f),b+axis*(r*.77f),.042f,gilt);
            }
            for(int j=-4;j<=4;j++)orbit(m,q+axis*(r*j*.16f)+Y*.004f,X*.47f,Z*.55f,.062f,bronze,id==2?4:6);
        }
    }else if(id==3){
        Stream rng{unsigned(945+room*13)};
        for(int k=0;k<15;k++){
            float a=k*tau/15;V3 axis=ray(a),s=cross(Y,axis);
            V3 q=p+axis*(r*.98f);
            for(int j=0;j<6;j++){
                V3 v=q-axis*(r*.08f)+s*rng.between(-.91f,.91f);
                m.rod(q-Y*.089f,v-Y*.086f,.29f-j*.027f,.25f-j*.025f,0x5c4933,6);
                if((j+k)%3==0)foliage(m,id,v,.31f,rng);
                q=v;
            }
        }
    }else if(id==4){
        for(int k=0;k<24;k++){
            V3 q=ray(k*tau/24),s=cross(Y,q);
            auto bulb=p+q*(r*.83f);
            m.tri(bulb-s*.82f,bulb+q*(r*.136f),bulb+s*.82f,cobalt);
            m.tri(bulb-s*.82f,bulb+s*.82f,bulb-q*(r*.149f),low);
            band(m,bulb-s*.82f,bulb+s*.82f,.061f,pearl);
        }
    }else if(id==7){
        for(int i=0;i<96;i++){
            auto d=ray(tau*i/96);
            band(m,p+d*(r*.78f),p+d*(r*(i%4?.824f:.88f)),i%4?.043f:.083f,gilt);
        }
        orbit(m,p,X*r*.88f,Z*r*.88f,.073f,bronze,64);
    }else{
        for(int j=0;j<6;j++){
            V3 q=p+Z*r*.116f*(j-2.5f);
            for(int side:{-1,1}){
                V3 line=q+X*(side*1.02f);
                for(int k=0;k<7;k++){
                    V3 next=line+X*(side*r*.106f)+Z*((k-4)*.131f);
                    band(m,line,next,.42f-k*.049f,mix(low,pearl,.51f));line=next;
                }
            }
        }
    }
}
}
