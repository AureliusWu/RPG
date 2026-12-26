#include "Sails.h"

namespace tide::sail {
namespace {
void conch(Mesh& m,const Raider& f,const Frame& base,float t){
    bool raging=f.phase==2;
    Color body=raging?0xb44c4b:0x5e3888,shell=f.guard>0?0xb5dae3:0xce8753;
    float glow=std::clamp(f.flash/.26f,0.f,1.f);
    m.ball(base(0,.62f,0),{1.94f,.93f,1.82f},mix(body,pearl,glow),10,5);
    for(int i=0;i<9;i++){
        float side=i%2?1.f:-1.f;
        float a=t*.14f+tau*i/9;
        V3 p=base.base+Y*.76f+ray(a)*1.01f;
        for(int j=1;j<=6;j++){
            V3 q=p+ray(a+side*(j*.17f+std::sin(j*.86f+t*2.63f)*.27f))*.436f
                +Y*(.165f*std::sin(t*2.44f+i+j*.85f)-.065f);
            m.rod(p,q,.211f-.026f*(j-1),.211f-.026f*j,shade(body,.96f+.037f*j),6);
            p=q;
        }
        gem(m,p,.083f,.169f,f.wind>0?light:0xca8495);
    }
    float open=f.guard>0?.19f:.91f+.141f*std::sin(t*2.63f);
    for(int j=0;j<14;j++){
        float a=tau*j/14;
        V3 u=ray(a),v=ray(a+.417f);
        auto at=[&](V3 axis,float r,float h){return base.base+axis*r+Y*h;};
        float r=1.82f+open*.86f;
        float h=3.28f-open*1.64f;
        Color scale=j%2?shade(shell,.84f):shell;
        V3 tip=at(unit(u+v),r,h+.37f);
        V3 a1=at(u,1.66f,1.13f),b1=at(v,1.66f,1.13f),a2=at(u,r,h),b2=at(v,r,h);
        m.quad(a1,b1,b2,a2,scale);
        m.tri(a2,b2,tip,shade(scale,1.08f));
        m.rod(a1,tip,.083f,.036f,gilt,5);
    }
    V3 orb=base(0,1.98f+.26f*std::sin(t*3.41f),0);
    m.ball(orb,{.897f,.91f,.897f},f.wind>0?0xffffa345:0xfff49997,9,6);
    orbit(m,orb,X*1.21f,Z*1.21f+Y*.39f,.062f,light,24,.137f,t*.46f);
}
void whale(Mesh& m,const Raider& f,const Frame& b,float t){
    Color shell=mix(f.phase==1?0x315c7c:0x39407b,pearl,std::clamp(f.flash*3.6f,0.f,.89f));
    float polarise=f.wind>0&&f.pattern!=1?.42f:1.f;
    V3 last=b(0,.93f,1.22f);
    const float width[]={1.8f,2.08f,1.57f,.92f,.51f,.34f,.26f};
    const float rise[]={-.57f,-.79f,-.51f,-.31f,1.17f,2.14f};
    for(int i=0;i<6;i++){
        float wave=std::sin(t*2.4f-i*.53f);
        V3 q=b(i*wave*.14f,rise[i]+.64f+wave*.27f,1.11f-(i+1)*1.12f);
        m.rod(last,q,width[i]*polarise,width[i+1]*polarise,shade(shell,i%2?.93f:1.04f),10);
        if(i<4)m.rod(last,last+(q-last)*.072f,width[i]*polarise+.047f,width[i]*polarise+.047f,gilt,10);
        last=q;
    }
    V3 nose=b(0,.66f,2.33f);
    m.rod(b(0,.93f,1.2f),nose,1.81f*polarise,1.21f*polarise,shell,10);
    for(float k:{-1.f,1.f}){
        V3 edge=nose+b.x*k*1.19f*polarise;
        V3 jaw=b(k*.42f,.36f,2.34f);
        m.tri(edge,jaw,b(k*1.77f,.14f,.73f),pearl);
        gem(m,b(k*1.44f*polarise,1.18f,1.68f),.182f,.153f,fire);
        m.rod(edge,edge+b.z*1.42f+Y*.58f,.172f,.012f,gilt,6);
        V3 fin=b(k*3.63f,.69f+.63f*std::sin(t*3.29f),-.92f);
        m.quad(b(k,1.4f,.3f),b(k*2.83f,.95f,.183f),fin,b(k,.43f,-1.42f),shell);
        m.rod(fin,b(k,.43f,-1.42f),.083f,.112f,bronze,6);
        m.tri(last-Y*.44f,last+b.x*(k*1.83f)+Y*.83f,last-b.z*.85f+Y*.26f,shade(shell,1.35f));
    }
    if(polarise<.6f)return;
    // The houses are carried on the whale's back, their windows lit at night.
    for(int j=0;j<5;j++){
        float x=(j%3-1)*.72f;
        V3 roof=b(x,j==1?3.39f:2.88f,.48f-(j/3)*.68f);
        m.box(roof-Y*.71f,{.59f,1.44f,.74f},0xb28964);
        m.rod(roof,roof+Y*(j==1?1.42f:.62f),.73f,.05f,0x20354a,4);
        m.box(roof-Y*.33f+Z*.39f,{.17f,.29f,.091f},light);
    }
}
void keeper(Mesh& m,const Raider& f,const Frame& b,float t){
    float z=t*(f.phase==2?1.66f:.78f);
    Color base=mix(0x403354,gilt,std::min(1.f,f.flash*3.2f));
    m.rod(b(0,-.26f,0),b(0,.66f,0),2.29f,1.57f,base,12);
    disk(m,b(0,.29f,0),2.11f,.165f,bronze,36);
    for(int j=0;j<8;j++){
        V3 d=ray(z+j*tau/8);
        V3 p=b.base+d*2.24f+Y*(.81f+.28f*std::sin(t*3.85f+j));
        V3 spike=p+d*.24f+Y*(j%2?1.08f:2.07f);
        m.rod(p-Y*.74f,spike,.319f,.05f,j%2?bronze:base,5);
        gem(m,spike,.154f,.36f,f.wind>0?light:0xffb872ee);
        m.rod(p,b(0,.37f,0),.106f,.136f,gilt,6);
    }
    V3 core=b(0,1.86f+.21f*std::sin(t*2.34f),0);
    yard::greatBell(m,core,1.35f,f.wind>0?pearl:bronze,.21f*std::sin(3*t));
    for(int i=0;i<3;i++){
        V3 u=ray(t*.55f+i*tau/3);
        orbit(m,core,u*1.99f,Y*1.99f,.048f,i==0?light:0xb58ada,41,.19f,t);
    }
}
}
void leviathan(Mesh& m,const Raider& f,float t,bool steady){
    float time=steady?0:t;
    Frame b(f.p+Y*.093f,f.dir,1);
    switch(f.style){
    case Hull::Pearl:conch(m,f,b,time);break;
    case Hull::Maw:whale(m,f,b,time);break;
    case Hull::Scribe:keeper(m,f,b,time);break;
    case Hull::Queen:lugger(m,f.p,f.dir,1.55f,time,8,0,0,f.flash,true,steady);break;
    default:break;
    }
}
}
