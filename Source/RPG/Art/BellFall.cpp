#include "BeforeDawn.h"

namespace tide::story {
void Location::bronzeBell()const{
    float snap=t-10.19f;
    float fall=still?(snap>0?4.82f:0.f):std::max(0.f,snap);
    V3 pivot={0,6.45f,0};
    // Frame is pegged into two crib piers. The severed end follows the bell.
    for(float side:{-1.f,1.f}){
        V3 p=X*side*3.06f;
        m.rod(p-Y,p+Y*7.12f,.49f,.268f,oak,8);
        for(int j=0;j<5;j++)m.rod(p+Y*(.73f+j*1.43f),p+Y*(.91f+j*1.43f),.468f,.51f,rail);
        m.rod(p+Y*4.5f,pivot+X*side*1.17f,.188f,.188f,bronze,6);
        lantern(p+Y*3.06f+Z*.55f,1.19f,warm);
        rope(m,p+Y*5.34f,p+X*side*7+Y*4.5f-Z*9,3.67f,gilt,.053f);
        m.box(p+Y*.23f,{1.48f,.96f,1.48f},ink);
        for(int j=0;j<3;j++)m.rod(p+X*side*.612f+Y*(5.42f-j*.72f),
            p+X*side*2.42f-Y*(j*.721f)+Y*4.83f,.14f,.13f,rail);
    }
    m.box(pivot+Y*.28f,{8.91f,.62f,.66f},oak);
    m.box(pivot+Y*.636f,{9.26f,.16f,.84f},rail);
    m.box(pivot+Y*.788f,{9.77f,.231f,1.77f},azure);
    m.rod(pivot+Y,pivot-Y*.279f,.107f,.097f,bronze);
    for(int j=0;j<7;j++){
        V3 p=pivot-Y*.186f+ray(j*tau/7)*.061f;
        m.rod(p,p+ray(j*tau/7)*std::min(.31f,fall)-Y*(.23f+j*.038f),.037f,.009f,gilt,4);
    }
    float swing=still?-.145f:.39f*std::sin(std::min(t,10.19f)*3.51f);
    float a=swing+.741f*fall;
    V3 up=Y*std::cos(a)+X*std::sin(a),east=cross(up,Z);
    V3 p=pivot-Y*(4.91f*fall*fall)+X*(1.7f*fall);
    if(fall<1.4f){
        m.rod(p,p-up*1.11f,.137f,.089f,rail);
        orbit(m,p-up*.986f,east*.362f,up*.372f,.111f,gilt,16);
        p-=up*1.138f;
        auto rim=[&](float y,float d,float r,float w,Color c){
            m.rod(p-up*y,p-up*(y+d),r,w,c,24);
        };
        rim(0,.28f,.41f,.943f,bronze);
        rim(.27f,.13f,1.029f,1.065f,gilt);
        rim(.39f,1.52f,.968f,1.26f,azure);
        rim(.51f,.036f,1.021f,1.04f,gilt);
        rim(.6f,.041f,1.04f,1.04f,gilt);
        rim(1.55f,.079f,1.225f,1.242f,gilt);
        rim(1.76f,.18f,1.29f,1.36f,bronze);
        rim(1.93f,.371f,1.32f,1.76f,0x83572c);
        rim(2.21f,.066f,1.695f,1.81f,warm);
        rim(2.32f,.191f,1.86f,1.88f,gilt);
        for(int j=0;j<12;j++){
            float v=j*tau/12;
            V3 n=east*std::sin(v)+Z*std::cos(v),q=p-up*1.079f+n*1.13f;
            V3 bar=unit(cross(n,up))*.18f,longAxis=(up-n*.19f)*.39f;
            m.quad(q-longAxis,q+bar,q+longAxis,q-bar,gilt);
            gem(m,q+n*.041f,.073f,.163f,warm,5,unit(longAxis));
        }
        V3 bulb=p-up*3.02f+east*.74f*std::sin(5*time);
        m.rod(p-up*2.23f,bulb,.067f,.132f,bronze,8);
        m.ball(bulb,{.269f,.322f,.269f},rail);
    }
    if(snap<0||still)return;
    Stream rnd{712};
    for(int i=0;i<54;i++){
        V3 delta=ray(rnd.between(0,tau))*rnd.between(.3f,4.f)+Y*rnd.between(-5,2);
        V3 q=pivot+delta*fall-Y*(4.91f*fall*fall+.38f);
        if(q.y>0)m.rod(q,q+(delta-Y*(9.8f*fall))*.056f,.029f,0,i%2?warm:red,4);
    }
    for(int i=0;i<103;i++){
        float v=fall-.51f-rnd.between(.0f,.36f);
        if(v<0)continue;
        V3 delta=ray(rnd.between(0,tau))*rnd.between(.62f,3.81f)+Y*rnd.between(3,10);
        V3 q=X+delta*v-Y*(6.39f*v*v);
        if(q.y>0)m.rod(q,q+(delta-Y*(12.78f*v))*.057f,.062f,0,i%3?0x8de7e9:cold,4);
    }
}
void Location::coronation()const{
    float open=ease((t-14.01f)*.337f);
    V3 p={0,3.02f+(still?.2f:.55f*std::sin(k*2.3f)),0};
    for(int j=0;j<8;j++){
        float n=(j+.52f)*tau/8+time*.398f;
        V3 v=ray(n),side=cross(Y,v);
        V3 q=p+v*1.78f;
        V3 tip=q+Y*(1.23f+(j%2?0:.49f))+v*.571f;
        float v0=ease(t-14.2f-.345f*j);
        V3 start=ray(n-.23f)*5.03f+Y*(.802f+.126f*std::sin(2.9f*time+j));
        V3 lamp=start*(1-v0)+(tip+Y*.144f)*v0+Y*(2.61f*v0*(1-v0));
        lantern(lamp,.97f-.41f*v0,j%2?cold:warm);
        if(v0>0&&v0<1&&!still){
            for(int i=0;i<7;i++){
                float u=std::max(0.f,v0-.066f*(i+1));
                V3 a=start*(1-u)+(tip+Y*.144f)*u+Y*(2.61f*u*(1-u));
                gem(m,a,.084f-i*.009f,.11f,j%2?cold:warm,4);
            }
        }
        V3 a=q-side*.71f,b=q+side*.71f;
        V3 high=q+v*.447f+Y*.576f;
        m.tri(a,b,high,0x794332);
        m.tri(a,high,tip,0xc9833f);
        m.tri(b,tip,high,gilt);
        m.rod(a,tip,.11f,.027f,bronze,5);
        m.rod(b,tip,.11f,.027f,gilt,5);
        gem(m,high+v*.04f,.196f,.342f,v0>=.99f?red:ink);
        V3 c=p+v*1.68f;
        m.rod(c-Y*.64f,q+Y*.05f,.099f,.081f,bronze,5);
        gem(m,c-Y*.84f,.116f,.461f,gilt,5);
    }
    m.rod(p-Y*.631f,p,1.586f,1.84f,0x9d6a30,24);
    m.rod(p-Y*.71f,p-Y*.58f,1.702f,1.725f,gilt,24);
    m.rod(p-Y*.201f,p-Y*.04f,1.924f,1.94f,open>.98f?warm:gilt,24);
    for(int j=0;j<9;j++){
        float h=.161f+j*.183f;
        m.rod(Y*h,Y*(h+.134f),2.47f-.137f*j,2.481f-.135f*j,j%2?0x2c414d:0x263541,16);
    }
    for(int j=0;j<4;j++){
        float a=2.67f+j*.63f;
        orbit(m,Y*(.278f+j*.031f),X*a,Z*a,.069f,j%2?azure:cold,61,.105f,time*.31f);
    }
    if(still)return;
    for(int i=0;i<64;i++){
        float s=std::fmod(time*.441f+.63813f*i,1.f);
        V3 q=ray(tau*i/64+time*.851f)*(2.41f-1.28f*s)+Y*(.29f+s*2.71f);
        m.rod(q,q-Y*.13f,.026f,0,i%2?warm:cold,4);
    }
}
}
