#include "BeforeDawn.h"

namespace tide::story {
void Location::deck()const{
    Stream rnd{1919};
    float tide=.46f+.087f*std::sin(time*1.393f);
    V3 centre=Y*tide;
    auto lay=[&](float x,float y,float z){return centre+X*x+Y*y+Z*z;};
    for(int i=-5;i<=5;i++){
        float z=i*.437f;
        float left=rnd.between(-3.7f,-2.69f),right=rnd.between(2.1f,2.97f);
        if(i>3)right=1.92f;
        Color wood=shade(i%2?oak:0x834833,.82f+.17f*rnd.unitFloat());
        m.box(lay((left+right)*.5f,-.088f,z),{right-left,.166f,.423f},wood);
        for(float x:{-2.43f,1.7f})m.rod(lay(x,0,z),lay(x,.031f,z),.069f,.059f,bronze,5);
        for(int j=0;j<3;j++){
            float x=rnd.between(-1.6f,1.14f),s=rnd.between(.24f,.92f);
            float zz=z+rnd.between(-.15f,.15f);
            m.tri(lay(x,.008f,zz),lay(x+s,.008f,zz+.038f),lay(x-s*.34f,.008f,zz+.016f),rail);
        }
        m.tri(lay(right,-.17f,z+.22f),lay(right,.021f,z-.22f),lay(right+.46f,.014f,z),rail);
    }
    m.box(lay(0,-.213f,.021f),{2.97f,.213f,4.69f},ink);
    m.rod(lay(-2.46f,.031f,-2.11f),lay(-2.81f,2.66f,-2.34f),.148f,.124f,rail);
    m.rod(lay(-2.77f,2.51f,-2.31f),lay(-1.55f,2.39f,-2.12f),.109f,.081f,gilt);
    rope(m,lay(-2.71f,2.23f,-2.32f),lay(1.76f,.39f,-2.07f),1.22f,ink,.031f);
    rope(m,lay(-2.77f,2.07f,-2.22f),lay(-2.21f,.03f,1.83f),.43f,bronze,.038f);
    m.rod(lay(-1.79f,2.43f,-2.24f),lay(-1.79f,2.04f,-2.24f),.029f,.017f,bronze);
    lantern(lay(-1.79f,1.615f,-2.24f),.72f,warm);
    for(int i=0;i<25;i++){
        V3 p={rnd.between(-11,11),.13f,rnd.between(-7.6f,-2.87f)};
        m.box(p+Y*ripple(p.x,p.z,time),{rnd.between(.35f,1.71f),.16f,rnd.between(.16f,.33f)},
            i%2?rail:oak,rnd.between(0,tau));
    }
    // A sword tip taps the rim of the hatch, with a quick recoil after contact.
    // Unlike combat actions the animation never consumes stamina or deals damage.
    bool replied=f.reply>=0;
    float glow=replied?ease((t-f.reply)*.84f):0.f;
    V3 hatch=lay(.54f,.062f,.38f);
    float beat=0;
    for(int j=0;j<(replied?2:1);j++)for(float interval:{0.f,.299f,.795f}){
        float elapsed=t-(j?f.reply:f.knock)-interval;
        if(j==1&&elapsed>=-.11f&&elapsed<=.237f)
            beat=std::max(beat,elapsed<0?ease((elapsed+.11f)/.11f):1-ease((elapsed-.044f)/.193f));
        if(elapsed<0||elapsed>1.06f)continue;
        float k0=ease(elapsed);
        if(!still){
            float r=.19f+1.81f*k0;
            Color c=mix(j?warm:cold,oak,k0);
            V3 p=j?lay(.118f,.093f,1.18f):hatch+Y*.014f;
            disk(m,p,r,.058f*(1-k0),c,52,.078f);
            if(j&&elapsed<.24f)for(int s=0;s<7;s++){
                V3 a=p+(ray(s*tau/7)*1.42f+Y*(3.1f-12.f*elapsed))*elapsed;
                m.rod(a,a+Y*.076f,.021f,0,warm,4);
            }
        }
    }
    for(float side:{-1.f,1.f}){
        band(m,hatch+X*.62f*side-Z*.73f,hatch+X*.62f*side+Z*.73f,.061f,bronze);
        band(m,hatch+Z*.73f*side-X*.62f,hatch+Z*.73f*side+X*.62f,.061f,bronze);
    }
    V3 lamp=hatch+Y*(.362f+.79f*glow)+Z*.071f;
    lantern(lamp,.682f,mix(cold,light,glow));
    disk(m,hatch,.392f,.055f,replied?warm:cold,24,.17f);
    if(!still)for(int i=0;i<27;i++){
        float u=std::fmod(.47913f*i+time*.51f,1.f);
        V3 p=lamp+ray(i*1.741f+time)*(.262f+.348f*u)+Y*(u*1.18f-.26f);
        gem(m,p,.012f,.027f,replied?warm:cold,4);
    }
    auto first=m.faces.size();
    knight(m,{Kind::Hero,Act::Idle,0,0,time,0,1,0,0,still?0.f:beat});
    V3 dir=unit(V3{.81f,0,.65f});
    V3 place=lay(-.667f,.036f,-.23f);
    auto pose=[&](V3 v){return place+cross(dir,Y)*v.x+Y*v.y-dir*v.z;};
    for(size_t i=first;i<m.faces.size();++i){
        Face& a=m.faces[i];
        a.a=pose(a.a);a.b=pose(a.b);a.c=pose(a.c);
    }
}
}
namespace tide {
V3 prologueView(const Game& g,bool offset){
    using namespace story;
    const FirstBell& f=g.film;
    float k=g.save.trip.steady?.5f:ease(f.progress());
    V3 target,eye;
    switch(f.cut()){
    case 0:
        target={-1.85f+3.26f*k,2.223f-.72f*k,-.03f};
        eye={2.61f-2.51f*k,1.3f-.18f*k,10.93f-2.06f*k};
        break;
    case 1:
        target={0,3.63f-.98f*k,0};
        eye={-1.96f+3.76f*k,-.74f+1.52f*k,8.24f+.7f*k};
        break;
    case 2:
        target={0,3.01f+.44f*k,0};
        eye={-3.63f+6.48f*k,2.86f-3.03f*k,11.86f-3.64f*k};
        break;
    default:
        target={.5f-.71f*k,1.07f+.237f*k,0};
        eye={2.11f-2.78f*k,5.03f-4.03f*k,4.91f-.39f*k};
        break;
    }
    return offset?eye:origin+target;
}
void firstBell(Mesh& m,const Game& g){
    story::Location c(m,g);
    c.sky();c.water();
    switch(g.film.cut()){
    case 0:c.shipping();break;
    case 1:c.bronzeBell();break;
    case 2:c.coronation();break;
    default:c.deck();break;
    }
    for(auto& p:m.faces){p.a+=story::origin;p.b+=story::origin;p.c+=story::origin;}
}
}
