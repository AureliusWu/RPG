#include "BeforeDawn.h"

namespace tide::story {
void Location::sky()const{
    // A curved cyclorama behind the flotilla. Each cut is lit separately.
    Stream rnd{66152};
    V3 moon={f.cut()==0?9.f:-8.9f,8.65f,-29};
    const Color horizon=mix(0xffe59250,0xff346984,dusk);
    const Color space=mix(0xff304264,0xff0b1831,dusk);
    const Color haze=mix(0xffb25333,0xff284465,dusk);
    constexpr int arcs=16;
    for(int i=0;i<arcs;i++){
        V3 a=ray(1.31f+i*.23f)*58.f,b=ray(1.31f+(i+1)*.23f)*58.f;
        for(int j=0;j<20;j++){
            float y=-5+j*3.25f;
            Color hue=mix(horizon,space,ease((y+1)*.043f));
            m.quad(a+Y*y,b+Y*y,b+Y*(y+3.28f),a+Y*(y+3.28f),hue);
        }
    }
    // Slender interrupted rings behind the moon.
    Color moonlight=mix(0xffffcd70,0xffa6eff6,dusk);
    for(int i=0;i<4;i++){
        float r=4.66f+i*i*.318f;
        orbit(m,moon-Z*.04f,X*r,Y*r,i==0?.095f:.035f,i==1?moonlight:haze,92,i==2?.32f:0,.02f*time*i);
    }
    for(int j=0;j<32;j++){
        float a=(j-16)/16.f,b=(j-15)/16.f;
        float ax=std::sqrt(1-a*a),bx=std::sqrt(1-b*b);
        auto corner=[&](float x,float y){return moon+(X*x+Y*y)*4.36f;};
        m.quad(corner(-ax,a),corner(ax,a),corner(bx,b),corner(-bx,b),
            mix(moonlight,lit(pearl),.6f*ease(b+.58f)));
    }
    for(int i=0;i<172;i++){
        V3 p={rnd.between(-38,38),rnd.between(1,25),-26.3f};
        float k0=rnd.between(.016f,.058f)*(.86f+.14f*std::sin(i+time));
        stripe(m,p-X*k0,p+X*k0,Y,k0,moonlight);
        if(i%7==0)stripe(m,p-Y*k0*2,p+Y*k0*2,X,k0*.7f,light);
    }
    for(int i=0;i<32;i++){
        V3 p={rnd.between(-41,41)+time*.184f,rnd.between(2,16),-25};
        float w=rnd.between(1.6f,11.f),h=rnd.between(.18f,.77f);
        Color c=mix(haze,space,rnd.between(.24f,.63f));
        m.tri(p-X*w,p+Y*h,p+X*w*.54f,c);
        m.tri(p-X*w*.86f,p-Y*h*.29f,p+X*w,c);
    }
    for(int i=-18;i<=18;i++){
        V3 p={i*2.36f,-.25f,rnd.between(-22.5f,-15.f)};
        float height=rnd.between(1.25f,6.5f)+std::abs(i)*.235f;
        if(i%6==0)height+=3.4f;
        if(f.cut()==0&&i>=2&&i<=4)height*=.54f;
        if(f.cut()>0&&i>=-4&&i<=-2)height*=.48f;
        float r=rnd.between(.73f,1.62f);
        Color c=mix(0x142436,0x62404b,rnd.between(.04f,.71f)*(1-.69f*dusk));
        V3 b=p+Y*height;
        m.rod(p,b,r*1.39f,r,c,6);
        m.rod(b,b+Y*r*.4f,r,r*1.21f,bronze,6);
        m.rod(b+Y*r*.4f,b+Y*r*r*1.79f,r*1.39f,0,c,6);
        if(i%4==0){
            m.rod(b,b+Y*(r*r*1.79f+1.52f),.17f,.021f,bronze,6);
            m.ball(b+Y*(r*r*1.79f+.92f),{.17f,.23f,.17f},warm,5,3);
        }
        for(int j=0;j<4;j++){
            float a=-.95f+j*.64f;
            V3 q=b+ray(a)*(r+.05f);
            float u=rnd.between(.45f,1.f);
            m.rod(q-Y*u,q-Y*.17f,.058f,.046f,u>dusk*.673f?warm:azure,4);
        }
        float n=std::sin(time*.44f+i)*.16f;
        m.rod(p+Y*.52f,p+Z*(2.1f+n),r*1.08f,r*.53f,ink,6);
    }
    if(f.cut()>0){
        // Distant rain is deliberately absent in reduced motion mode.
        if(!still)for(int i=0;i<131;i++){
            float t0=std::fmod(time*1.568f+rnd.unitFloat(),1.f);
            V3 p={rnd.between(-13,13)+t0*2,11-13*t0,rnd.between(-13,-3)};
            m.tri(p,p+X*.018f,p+V3{.16f,-.74f,0},mix(0x719e9e,0x435868,rnd.unitFloat()));
        }
        return;
    }
    for(int i=0;i<9;i++){
        float a=i*1.85f;
        V3 p={time*.93f+1.03f*i-9.f,7.87f-std::abs(i-6)*.29f+.17f*std::sin(a+time),-10+std::sin(a)};
        for(float s:{1.f,-1.f}){
            V3 q=p+X*.41f*s+Y*(.05f+.22f*std::sin(time*3.86f+a));
            m.tri(p-Z*.19f,p+Z*.24f,q,ink);
            m.tri(p,p+Y*.134f+X*s*.164f,q,ink);
        }
    }
}
void Location::water()const{
    Stream rnd{2383};
    for(int i=-12;i<12;i++)for(int j=-14;j<8;j++){
        float x=i*2.86f,z=j*1.59f;
        auto at=[&](int s,int n){
            float a=x+s*2.86f,b=z+n*1.59f;
            return V3{a,ripple(a,b,time),b};
        };
        V3 a=at(0,0),b=at(1,0),c=at(1,1),d=at(0,1);
        float glow=ease(1.f-std::abs(x+(f.cut()==0?-1.f:1.f)*(3.f-.21f*z))*.164f+rnd.between(-.18f,.18f));
        Color sea=mix(0x2c3e53,0x153546,dusk);
        Color flint=mix(0xffda703e,0xff51b2c7,dusk);
        Color base=mix(sea,flint,glow*(.37f+a.y*1.45f));
        m.tri(a,b,c,shade(base,.84f+b.y*1.83f));
        m.tri(a,c,d,shade(base,1.16f+d.y*2.61f));
        if(j<-10)continue;
        V3 p=a+(b-a)*.51f+(c-b)*.6f+Y*.142f;
        float w=rnd.between(.32f,1.72f),h=.029f+rnd.unitFloat()*.069f;
        float phase=.5f+.5f*std::sin(6*time+i*2.79f-j*4.21f);
        m.tri(p-X*w*(1-phase*.63f),p+Z*h,p+X*w*.36f,
              glow+phase*.31f>1.02f?mix(warm,cold,dusk):shade(base,1.54f));
    }
}
void Location::lantern(V3 p,float r,Color c)const{
    m.rod(p-Y*.346f*r,p+Y*.346f*r,r*.281f,r*.281f,c,8);
    for(float side:{-1.f,1.f}){
        m.rod(p+Y*(.303f*r*side),p+Y*(.489f*r*side),r*.403f,r*.102f,side>0?gilt:rail,8);
    }
    for(int j=0;j<6;j++){
        V3 q=p+ray(j*tau/6)*r*.278f;
        m.rod(q-Y*.39f*r,q+Y*.39f*r,r*.026f,r*.026f,bronze,4);
    }
    orbit(m,p+Y*r*.61f,X*r*.144f,Y*r*.2f,r*.047f,gilt,10);
}
void Location::shipping()const{
    float x=-3.8f+6.3f*k;
    sail::lugger(m,{x,.09f,.32f},{.92f,0,-.36f},1.34f,time,0,0,.02f,0,false,still);
    for(int j=0;j<3;j++){
        V3 p={j*8.f-6.8f+2.11f*k,0,-7.15f-j*1.5f};
        sail::lugger(m,p,{.61f,0,-1.f},j==1?1.13f:1.25f,time+.5f*j,j%2?4:2,j+2,0,0,false,still);
    }
    for(int i=0;i<3;i++){
        float s=i%2?-1.f:1.f;
        V3 p={-5.94f+s*.078f,0,-1.f+i*2.81f};
        if(i==2)p.x=5.46f;
        m.rod(p-Y,p+Y*3.9f,.225f,.15f,oak,7);
        m.rod(p+Y*3.6f,p+Y*3.83f,.242f,.23f,gilt);
        m.rod(p+Y*2.27f,p+Y*2.66f,.229f,.231f,rail,8);
        lantern(p+Y*4.37f,1.24f,warm);
        if(i==1)rope(m,p+Y*2.54f,p-Z*2.81f+Y*2.54f,1.17f,bronze,.068f);
    }
    for(int i=0;i<42;i++){
        float q=std::fmod(time*.632f+i*.311f,1.f);
        V3 p={x+1.3f-q*5,.226f+(1-q)*.146f*std::sin(i*3.166f),.14f+q*2.18f+(i%2?1.f:-1.f)*(.53f+q*.76f)};
        m.tri(p,p-X*(1.f-q)*.661f,p+Z*.078f,i%3?0x7cd3cf:0xbafff0);
    }
}
}
