#include "FarShore.h"

namespace tide::sail {
namespace {
constexpr Inlet paint[]={
    {0x102b43,0x307580,0x1d384b,0x365065,0xffffb76a,0}, // safe beacons
    {0x352234,0x7e4643,0x321e30,0x893d26,0xffff822e,1}, // spilled oil
    {0x0a303e,0x267462,0x184553,0x576950,0xff82ffda,2}, // floating town
    {0x1d1d40,0x3d5681,0x263356,0x5d4c90,0xff89d3ff,3}, // rain in reverse
    {0x301834,0x874361,0x291d39,0x82385d,0xffff95ae,4}, // paper theatre
    {0x11253f,0x497783,0x213541,0x316364,0xfff1cb65,5}, // the dead post
    {0x0d2f3d,0x318575,0x19414b,0x336c5c,0xffa7ffb4,5},
    {0x2d2134,0x8f573e,0x422433,0x7c3421,0xffffaf4a,1},
    {0x122c48,0x406b8c,0x344758,0x426f88,0xff96e2ff,3},
    {0x0e3b44,0x408477,0x17454a,0x2e6867,0xff77ebbf,0},
    {0x0c1837,0x2d5581,0x152643,0x34325f,0xffceadff,6},
    {0x321f37,0x805573,0x443552,0x9e374b,0xfffad278,4},
    {0x171935,0x4a4586,0x19183f,0x635ba1,0xffddabfc,6},
    {0x0c2745,0x488ba1,0x253764,0x257ba1,0xffb3e8ff,7}
};
static_assert(sizeof(paint)/sizeof(Inlet)==CourseCount);
void rigging(Mesh& m,V3 p,V3 u,float height,Color c){
    V3 up=Y*height;
    m.rod(p,p+up,.25f,.137f,coal,6);
    m.rod(p+up-u*2.74f,p+up+u*2.74f,.126f,.12f,bronze,6);
    for(float k:{-2.2f,0.f,2.2f}){
        m.rod(p+up+u*k,p+up+u*k-Y*1.1f,.03f,.03f,0x423430,4);
        gem(m,p+up+u*k-Y*1.42f,.25f,.62f,c,6);
    }
}
void observatory(Mesh& m,V3 origin,V3 x,V3 z,float k,Color c){
    m.rod(origin,origin+Y*(4*k),1.83f*k,.57f*k,0x313045,8);
    V3 centre=origin+Y*(5*k);
    for(int j=0;j<3;++j){
        float angle=j*tau/6;
        V3 axis=x*std::cos(angle)+z*std::sin(angle);
        orbit(m,centre,axis*(3.18f*k),Y*(3.18f*k),.18f,bronze,43);
        gem(m,centre+axis*(3.1f*k),.23f,.56f,c);
    }
    gem(m,centre,.75f*k,1.62f*k,c,7);
    orbit(m,centre,x*(3.17f*k),z*(3.17f*k),.11f,c,48,.2f);
}
void fan(Mesh& m,V3 origin,V3 x,V3 z,float scale,Color c){
    V3 top=origin+Y*(4.58f*scale);
    m.rod(origin,top,1.14f*scale,.68f*scale,0x786b6a,7);
    m.rod(top,top+Y*(1.43f*scale),1.38f*scale,.1f,0x274656,7);
    V3 pin=top+z*(.91f*scale);
    for(int j=0;j<4;j++){
        float angle=tau*j/4+.47f+origin.x*.11f;
        V3 step=(x*std::cos(angle)+Y*std::sin(angle))*scale;
        V3 tangent=(Y*std::cos(angle)-x*std::sin(angle))*scale;
        m.rod(pin,pin+step*3.36f,.096f,.066f,bronze,6);
        m.quad(pin+step,pin+step*3.36f,pin+step*3.36f+tangent,pin+step+tangent*.45f,0xa3bdc8);
    }
    gem(m,pin+z*.09f,.29f,.59f,c,6);
}
void canopy(Mesh& m,V3 p,float k,Color roof,Color c){
    m.rod(p,p+Y*(k*3.7f),k*.16f,k*.13f,0x412233,6);
    for(int j=0;j<12;j++){
        V3 a=ray(j*tau/12),b=ray((j+1)*tau/12);
        V3 e=p+(a*2.44f+Y*3.29f)*k,f=p+(b*2.44f+Y*3.29f)*k;
        m.tri(e,f,p+Y*(k*4.62f),j%2?roof:0xdc8a57);
        m.rod(e,f,.066f,.07f,gilt,5);
        m.rod(e,e-Y*.67f,.041f,.03f,bronze,4);
        gem(m,e-Y*.77f,.13f,.27f,c);
    }
    gem(m,p+Y*(4.65f*k),k*.2f,k*.59f,gilt);
}
}
const Inlet& inlet(int id){return paint[std::clamp(id,0,CourseCount-1)];}
void harbourWorks(Mesh& m,const Inlet& env,int id){
    int style=env.coast;
    Stream random{unsigned(8242*(id+1))};
    V3 last{};
    for(int i=0;i<18;i++){
        float angle=(i+.1f*id)*tau/18;
        V3 outward=ray(angle),u=cross(Y,outward);
        V3 p=outward*random.between(24.72f,26.19f);
        Color bulb=env.sparks;
        float k=(outward.z>.39f?.5f:1.f)*random.between(.78f,1.22f);
        if(outward.z>.6f){
            if(i%3==2)rigging(m,p,u,1.64f,bulb);
            continue;
        }
        if(style==0){
            if(i%3==0)rigging(m,p,u,4.2f*k,bulb);
            else if(i%2==1)yard::ship(m,p,1.15f,angle,yard::pigment(0),true);
            else yard::shrine(m,p,bulb,.83f);
        }else if(style==1){
            m.rod(p,p+Y*(k*2.74f),1.94f,1.51f,0x452b2b,8);
            m.rod(p+Y*(k*2.32f),p+Y*(k*3.f),1.38f,1.89f,bronze,9);
            for(int j=0;j<7;++j){
                V3 base=p+ray(j*tau/7)*1.08f+Y*(3*k);
                m.rod(base,base+Y*random.between(1,4)*k+u*.86f,.53f,.02f,j%2?0xb25128:bulb,5);
            }
        }else if(style==2){
            m.rod(p-Y*.4f,p+Y*1.14f,2.45f,2.1f,0x47323b,11);
            for(int j=-1;j<2;++j){
                V3 a=p+u*(1.27f*j);
                float h=k*(j==0?5.84f:3.59f);
                m.box(a+Y*h*.5f,{1.39f,h,1.67f},j?0x87624e:0x957755,angle);
                m.rod(a+Y*h,a+Y*(h+1.48f),1.4f,.11f,env.roof,4);
                for(int n=0;n<int(h*.68f);++n)
                    m.rod(a-outward*.95f+Y*(h-1.13f*n-.92f),a-outward*.95f+Y*(h-1.13f*n-.41f),.17f,.14f,bulb,5);
            }
        }else if(style==3){
            if(i%2==1)fan(m,p,u,-outward,k,bulb);
            else yard::greatBell(m,p+Y*1.87f,k*1.48f,gilt);
        }else if(style==4){
            canopy(m,p,k,env.roof,bulb);
            if(i%2==0)canopy(m,p+u*2.58f+outward,k*.66f,0x5f4972,light);
        }else if(style==5){
            rigging(m,p,u,4.86f*k,bulb);
            V3 top=p+Y*(4.45f*k);
            if(length(last)>1&&length(top-last)<12){
                rope(m,last,top,1.49f,0x322239,.047f);
                for(int j=1;j<=7;j++){
                    float a=j*.125f;
                    V3 here=last+(top-last)*a-Y*(1.49f*4*a*(1-a));
                    m.tri(here-u*.39f,here+u*.39f,here-Y*.93f,(i+j)%2?0xbc6038:0xcec387);
                }
            }
            last=top;
        }else if(style==6)observatory(m,p,u,-outward,k,bulb);
        else for(int j=0;j<6;++j){
            V3 origin=p+u*random.between(-2.63f,2.63f);
            float s=random.between(.61f,1.32f);
            V3 axis=unit(Y+u*random.between(-.32f,.32f));
            gem(m,origin+Y*(s*1.46f),s,s*k*4.61f,shade(0x568ca5,s),5,axis);
            if(j==0)gem(m,origin+axis*(s*k*4.4f),.16f,.37f,bulb);
        }
    }
}
}
