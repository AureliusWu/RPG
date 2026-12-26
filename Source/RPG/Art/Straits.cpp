#include "FarShore.h"

namespace tide {
namespace sail {
namespace {
void rocks(Mesh& m,V3 p,float r,float h,int seed,bool salt=false){
    Stream random{unsigned(seed*13319+311)};
    Color stone=salt?0x925938:0x283448;
    float lean=random.between(-.35f,.36f);
    for(int j=0;j<6;j++){
        V3 foot=p+ray(tau*j/5)*r*(j?.56f:0);
        float size=r*(j?.39f:.62f);
        float rise=h*(j?random.between(.25f,.83f):1);
        V3 head=foot+V3{lean*size,rise,0};
        m.rod(foot-Y*.46f,head,size*1.24f,size*.64f,shade(stone,random.between(.68f,1.17f)),5);
        m.rod(head,head+Y*size*.24f,size*.66f,size*.41f,salt?gilt:0x4a6976,5);
        if(!j&&salt)gem(m,head+Y*.42f,.143f,.46f,fire);
    }
    disk(m,p+Y*.081f,r*1.32f,r*.138f,salt?0xda8e44:0x669da8,23,.08f);
}
void watchman(Mesh& m,V3 p,float height){
    m.rod(p,p+Y*height,1.24f,.86f,0x9e7d58,8);
    for(int i=0;i<4;i++){
        float size=1.19f-.071f*i;
        m.rod(p+Y*(height*(.16f+i*.23f)),p+Y*(height*(.24f+i*.23f)),size,size,0x664343,8);
    }
    p+=Y*height;
    m.rod(p,p+Y*.28f,1.18f,1.3f,coal,8);
    m.rod(p+Y*.36f,p+Y*1.5f,.62f,.62f,0xffffa650,8);
    for(int j=0;j<6;j++){
        auto k=p+ray(j*tau/6)*.65f;
        m.rod(k+Y*.26f,k+Y*1.57f,.086f,.086f,coal,4);
    }
    m.rod(p+Y*1.5f,p+Y*2.77f,1.37f,.16f,0x274054,8);
    m.rod(p+Y*2.77f,p+Y*3.46f,.16f,.03f,gilt);
}
void saline(Mesh& m,const Inlet& water){
    Stream r{4371};
    const float size=1.54f;
    auto profile=[&](int x,int z){
        float relief=.11f*std::sin(x*.66f+z*.41f)+.07f*std::sin(z*.462f-x*.51f);
        float dx=std::sin(1.837f*x+.81f*z)*.276f;
        float dz=std::sin(1.42f*z+x*.579f)*.163f;
        V3 p{(x+(z%2)*.226f+dx)*size,relief*.36f-.102f,(z+dz)*size};
        float d=length(p);
        if(d>23)p.y-=.038f*(d-23);
        return p;
    };
    for(int z=-48;z<=35;z++)for(int x=-45;x<=45;x++){
        V3 p=profile(x,z),q=profile(x+1,z),u=profile(x,z+1),v=profile(x+1,z+1);
        float d=length(p);
        float noise=std::sin(.39f*p.x+p.z*.82f)+.51f*std::sin(p.x*.58f-p.z);
        float sheen=std::clamp(.41f+.15f*noise+.039f*(d-11),.04f,.99f);
        Color a=mix(water.channel,water.shallows,sheen);
        if(d>22)a=mix(a,water.depth,ease((d-22)*.14f));
        m.tri(p,u,q,shade(a,r.between(.92f,1.071f)));
        m.tri(u,v,q,shade(a,r.between(.94f,1.082f)));
        if(d<23&&r.unitFloat()>.918f){
            V3 across=V3{.16f+r.unitFloat()*.94f,0,r.between(-.11f,.146f)};
            m.tri(p+Y*.09f,p+Z*.061f+Y*.09f,p+across+Y*.09f,mix(a,0x76b8c6,r.between(.16f,.6f)));
        }
    }
}
void coast(Mesh& m,int id){
    const auto& env=inlet(id);
    saline(m,env);
    Stream r{1906u+unsigned(id*113)};
    for(int j=0;j<42;++j){
        float arc=j*tau/42;
        V3 axis=ray(arc);
        float nearEdge=axis.z>.12f?.52f:1.f;
        V3 p=axis*r.between(27.6f,34.8f);
        float peak=r.between(2.67f,9.64f)*nearEdge;
        rocks(m,p,r.between(2.25f,4.4f),peak,j);
        if(j%6==1)watchman(m,p+Y*(peak-.76f),nearEdge*6.41f);
        else if(j%3==2){
            V3 origin=p+Y*(peak*.83f);
            for(int k=-1;k<2;++k){
                V3 a=origin+cross(Y,axis)*(k*.83f);
                m.box(a,{.83f,3.62f,1.29f},0x2e3840);
                m.rod(a+Y*1.85f,a+Y*(k?3.2f:4.9f),.91f,.083f,0x201a27,4);
                m.box(a-axis*.69f+Y*.82f,{.28f,.63f,.28f},0xffd37536);
            }
        }
        if(axis.z<.45f){
            V3 far=axis*r.between(40.f,68.f);
            m.rod(far-Y*2,far+Y*r.between(5,23)+X*3,11.6f,.86f,0x182635,6);
        }
    }
    for(int i=0;i<36;++i){
        V3 d=ray(i*tau/36),p=d*22.37f;
        float h=i%3==0?1.31f:.49f;
        m.rod(p-Y*.1f,p+Y*.32f,.38f,.29f,coal,6);
        m.rod(p+Y*.32f,p+Y*h,.073f,.047f,bronze,5);
        gem(m,p+Y*h,i%3==0?.17f:.092f,i%3==0?.31f:.127f,i%3==0?light:0x79b9b2);
    }
    harbourWorks(m,env,id);
    disk(m,Y*.025f,OpenRadius,.21f,mix(0x547581,env.shallows,.5f),144,.18f);
    disk(m,Y*.026f,OpenRadius-.23f,.06f,0x54878f,144);
    disk(m,Y*.013f,14,.074f,shade(env.shallows,.77f),96,.13f);
}
}
void marking(Mesh& m,const Tender& s,float t,bool steady,Color color){
    float time=steady?0:t;
    Stream r{9438u+unsigned(s.route*112+17*s.leg)};
    auto wind=s.current;
    auto normal=cross(Y,wind);
    bool gale=s.now().type==ReachTask::Towboat||s.now().type==ReachTask::Current;
    for(int i=0;i<(gale?122:84);++i){
        float lengthwise=std::fmod(r.unitFloat()*44.f+time*(gale?3.36f:.61f),44.f)-22.f;
        V3 p=normal*r.between(-21.f,21.f)+wind*(lengthwise*(s.high?1.f:-1.f));
        if(length(p)>22.f)continue;
        const float crest=std::sin(time*1.84f+i*.41f);
        Color c=mix(0x184956,color,.084f+.106f*(crest+1));
        V3 dir=(gale?normal:wind)*r.between(.24f,.96f);
        V3 along=(gale?wind:normal)*(.13f+.085f*crest)*(s.high?1.f:-1.f);
        p+=Y*.04f;
        m.tri(p-dir,p+Y*.038f+along,p+dir,c);
        m.tri(p-dir,p+dir,p-along*.42f,shade(c,.77f));
    }
    const auto& env=inlet(s.route);
    for(int i=0;i<29;i++){
        V3 d=ray(tau*i/29),across=cross(Y,d);
        V3 start=d*21.82f;
        // Broken stretches of reflected light, fading toward deep water.
        for(int j=0;j<9;j++){
            float k=.82f*std::sin(2.23f*time+i*13.53f+j*8.67f);
            V3 p=start-d*(.42f*j+.074f*k)+across*k*.205f;
            float wide=(.83f-.066f*j)*(.84f+k*.41f);
            Color tint=mix(env.shallows,env.sparks,(1-j*.109f)*(.38f+k*.21f));
            m.tri(p-across*wide,p+across*wide,p+d*(.19f-.013f*j),tint);
        }
    }
    for(int j=0;j<27;j++){
        float spin=tau*j/27+time*.028f;
        V3 p=ray(spin)*(18.76f+.83f*std::sin(j*1.372f+time*.72f));
        float k=.79f+.68f*std::sin(j*.72f+t*.57f);
        if(!steady&&j%2==1)gem(m,p+Y*k,.047f,.082f,color,4);
        if(env.coast==3){
            V3 q=p*.72f+Y*std::fmod(time*2.58f+j*1.461f,6.4f);
            m.rod(q,q+Y*.8f,.023f,.009f,0x75b9e3,3);
        }else if(env.coast==6)gem(m,p*.96f+Y*k,.047f,.17f,j%2?env.sparks:pearl);
        else if(env.coast==4&&j%2){
            V3 q=p+Y*(k+.16f);
            m.rod(q,q+Y*.26f,.15f,.16f,env.sparks,6);
            m.rod(q+Y*.26f,q+Y*.36f,.184f,.075f,gilt,6);
        }
    }
    for(auto& a:s.rocks)if(a.r>0){
        rocks(m,a.p,a.r,a.r*1.34f,int(52+a.p.x),a.breaks);
        if(a.breaks)disk(m,a.p+Y*.11f,a.r+.67f,.077f,0xffe4974f,12,.43f);
    }
}
}
void buildCurrent(Mesh& m,int id){sail::coast(m,id);}
}
