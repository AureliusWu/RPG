#include "Shipyard.h"

namespace tide {
namespace arch {
namespace {
void crossing(Mesh& m,V3 center,const Game& g){
    float t=g.worldTime;
    V3 p=center+Y*.081f;
    disk(m,p,1.6f,.082f,gilt,8);disk(m,p,1.33f,.044f,light,16,.24f);
    orbit(m,p,Z*.95f,X*.95f,.073f,foam,24,.18f,t);
    for(int i=0;i<8;i++){
        bool on=g.save.trip.islands[i].won();
        V3 dir=ray(t*.11f+i*tau/8);
        V3 at=p+dir*1.36f+Y*(.3f+.096f*std::sin(i*1.72f+2*t));
        gem(m,at,.114f,.23f,on?lit(legend(i+1).light):bronze);
    }
    V3 crown=p+Y*(1.37f+.13f*std::sin(2*t));
    orbit(m,crown,X*.71f,Y*.71f,.078f,gilt,18);
    orbit(m,crown,ray(t)*.58f,Y*.6f,.068f,foam,24,.09f);
    gem(m,crown,.22f,.46f,light,6);
}
void caster(Mesh& m,V3 p,float t,Color c,bool key){
    p+=Y*.119f;
    disk(m,p,1.57f,.058f,c,24,.177f);
    disk(m,p,1.3f,.086f,gilt,6);
    V3 q=p+Y*(.92f+.17f*std::sin(3*t));
    gem(m,q,key?.29f:.17f,key?.58f:.31f,c);
    for(int k=0;k<5;k++){
        V3 d=ray(t+k*tau/5);
        V3 f=p+d*.93f;
        float top=2.15f+.27f*std::sin(t*5+k*1.73f);
        m.rod(f,f-d*.52f+Y*top,.036f,0,c,4);
        V3 point=f+Y*std::fmod(t+.97f*k,2.9f);
        m.rod(point,point+Y*.3f,.046f,0,c,4);
    }
}
void lockBar(Mesh& m,V3 center,V3 dir,float t,Color c){
    V3 u=cross(Y,dir);
    band(m,center-u*BridgeWidth,center+u*BridgeWidth,.19f,c);
    for(float s:{-1.f,1.f}){
        V3 top=center+u*(BridgeWidth*s)+Y*1.24f;
        m.rod(top,center-u*(BridgeWidth*s),.048f,.038f,bronze,6);
        rope(m,top,top-u*BridgeWidth*s*2,.58f,gilt,.031f);
    }
    for(int i=-12;i<=12;i++){
        V3 at=center+u*(i*.245f);
        float h=.53f+std::cos(t*3+i*.64f)*.38f;
        m.rod(at,at+Y*h,.035f,0,c,4);
    }
    gem(m,center+Y*.91f,.28f,.56f,c);
}
void pilgrim(Mesh& m,V3 p,const Game& g){
    float t=g.worldTime;
    bool ended=g.log().request>=2;
    const Legend& pal=legend(g.land());
    auto first=m.faces.size();
    ferryman(m,p,t,ended);
    for(size_t i=first;i<m.faces.size();i++){
        auto& face=m.faces[i];
        if(!(face.color>>24))face.color=mix(face.color,pal.floor,.37f);
    }
    V3 v=p-Y*.05f+Z*.44f-X*.81f;
    // Each traveler has brought along one keepsake from the voyage.
    if(g.land()==1||g.land()==5){
        m.box(v+Y*.34f,{.84f,.7f,.51f},coal);
        for(float s:{-.31f,.31f})m.box(v+Y*.36f+X*s,{.087f,.72f,.52f},bronze);
        m.rod(v+Y*.55f,v+Y*1.35f,.043f,.066f,gilt,6);
        m.box(v+Y*1.24f,{.44f,.24f,.24f},pal.edge);
    }else if(g.land()==2||g.land()==6){
        V3 apex=p+Y*2.57f;
        m.rod(v,apex,.041f,.041f,gilt,6);
        for(int i=0;i<12;i++){
            V3 a=apex+ray(i*tau/12)*1.63f;
            V3 b=apex+ray((i+1)*tau/12)*1.63f;
            m.tri(apex+Y*.65f,a,b,i%2?pal.floor:pal.edge);
            m.rod(apex+Y*.63f,a,.031f,.027f,gilt,4);
            m.rod(a,a-Y*.22f,.028f,0,fire,4);
        }
    }else if(g.land()==3||g.land()==4){
        m.rod(v,v+Y*.33f,.31f,.53f,pal.edge,8);m.rod(v+Y*.33f,v+Y*.64f,.53f,.29f,pearl,8);
        Stream rnd{4271};foliage(m,g.land(),v+Y*.56f,.94f,rnd);
    }else{
        m.rod(v,v+Y*.87f,.23f,.11f,bronze,6);
        skyDisk(m,v+Y*1.1f,.71f,t*.33f,lit(pal.light));
    }
    Color tint=ended?gilt:foam;
    disk(m,p+Y*.13f,1.24f,.056f,tint,36,.33f);
    if(!ended){
        V3 markAt=p+Y*(3.56f+.12f*std::sin(t*2.5f));
        gem(m,markAt,.2f,.35f,foam,4);
        if(g.log().errands()==3)orbit(m,markAt,X*.47f,Y*.47f,.048f,light,8);
    }
}
void ambient(Mesh& m,const Game& g){
    const auto& pal=legend(g.land());
    float t=g.worldTime;
    bool rain=g.land()==6||g.land()==1,up=g.land()==5||g.land()==7||g.land()==8;
    Stream rn{75193};int count=rain?149:94;
    for(int i=0;i<count;i++){
        float a=rn.between(-11,11),b=rn.between(-11,11);
        float speed=rn.between(.08f,.147f)*(rain?7.4f:1.f);
        float f=std::fmod(t*speed+rn.unitFloat(),1.f);
        V3 at=g.eye+V3{a+f*.73f,b*.02f+(up?f:1-f)*6,b};
        float s=.041f*std::sin(f*3.14159f);
        if(rain){
            V3 stem=Y*(.16f+s*4)-X*.072f;
            m.tri(at,at+stem,at+X*s*.55f,mix(pal.light,pearl,.47f));
        }else{
            V3 d=ray(t*3+i)*s*(up?1.7f:3.f);
            at+=ray(t*.72f+i)*.76f;
            m.tri(at-d,at+d,at+Y*s*1.77f,i%4?pal.edge:lit(pal.light));
        }
    }
}
}
}
void seaEffects(const Game& g,Mesh& m){
    using namespace arch;
    const float t=g.worldTime;
    V3 target{};
    if(g.bearing(target)){
        V3 d=unit(target-g.hero.p),side=cross(Y,d);
        for(int k=0;k<5;k++){
            float a=1.4f+k*1.55f+std::fmod(t*1.57f,1.55f);
            if(a>=length(target-g.hero.p)-.31f)break;
            V3 p=g.hero.p+d*a+Y*.146f;
            for(float s:{-1.f,1.f})band(m,p,p-d*.27f+side*(s*.36f),.083f,k?0xffebae5b:light);
        }
    }
    if(!g.frontier()){
        if(!g.cryptActive&&g.save.seals==3&&!g.arena&&length(g.hero.p-chartStone)<21)
            crossing(m,chartStone,g);
        if(!g.cryptActive&&g.save.trip.aftermath)crossing(m,crownStone,g);
        if(g.arena)for(int i=0;i<SeaCount;i++){
            int type=g.wishLight(i);if(!type)continue;
            V3 at=wishPoint(i)+Y*.147f;
            Color flame=type==1?0xff45ff94:0xffac64ff;
            disk(m,at,1.03f,.073f,flame,16,.13f);
            V3 jewel=at+Y*(.98f+.15f*std::sin(t*2+i));
            gem(m,jewel,.25f,.51f,flame,6);
            orbit(m,jewel,ray(t+i)*.47f,Y*.61f,.034f,gilt,8);
        }
        return;
    }
    const auto& map=chart(g.land());
    const auto& log=g.log();
    ambient(m,g);
    if(g.ashHere()&&length(g.save.grave-g.hero.p)<22)
        caster(m,g.save.grave,t,0xffff5936,true);
    for(int i=0;i<SiteCount;i++){
        V3 p=map.sites[i];
        if(length(p-g.hero.p)>32||!log.allows(i))continue;
        if(i==Harbour){
            if(length(p-g.hero.p)<25)harbourPictures(m,g);
            crossing(m,p+mooring,g);pilgrim(m,p+passenger,g);
            if(g.mailOpen())yard::portLetters(m,p,g);
            if(g.land()==1&&g.save.trip.aftermath){
                disk(m,p+seventeenth+Y*.118f,1.48f,.082f,fire,34,.08f);
                yard::greatBell(m,p+seventeenth+Y*1.83f,.91f,fire,.12f*std::sin(t*2));
                yard::ship(m,p+seventeenth+X*9.f+Z*5.f-Y*.27f,.84f,.97f,yard::pigment(0),true);
            }
        }else if(i==Throne&&log.won()&&!g.run.rematch)crossing(m,p,g);
        else if(!sanctuary(i)){
            if(log.done(i)){
                orbit(m,p+Y*.11f,Z*1.12f,X*1.12f,.074f,foam,26,.16f,t*.52f);
                for(int k=0;k<4;k++)gem(m,p+ray(k*tau/4)*1.14f+Y*.27f,.102f,.21f,gilt);
            }else if(i!=g.run.site){
                bool elite=captain(i)||i==Throne;
                Color tint=errand(i)?foam:i==Secret?0xffdc8eff:elite?0xffff6536:light;
                disk(m,p+Y*.117f,1.48f,.079f,tint,6);
                gem(m,p+Y*(1.56f+.13f*std::sin(t*2)),.33f,.62f,tint);
                if(elite)orbit(m,p+Y*1.61f,ray(t)*1.08f,Y*1.2f,.071f,bronze,8);
            }
        }
        for(int j=0;j<SiteCount;j++){
            if(!map.adjacent(i,j))continue;
            bool closed=!log.allows(j);
            bool fight=i==g.run.site&&(i==Secret||captain(i)||i==Throne);
            if(!closed&&!fight)continue;
            V3 dir=unit(map.sites[j]-p);
            V3 start=p+dir*radius(i)+Y*.122f;
            if(length(start-g.hero.p)<21)lockBar(m,start,dir,t,fight?alarm:0xffe2855a);
        }
    }
    if(g.run.site>=0){
        Trial trial=map.trials[g.run.site];
        if(trial==Trial::Reliquary&&!g.run.challenged){
            V3 p=map.sites[g.run.site];caster(m,p,t,foam,true);
            orbit(m,p+Y*1.57f,ray(t*.61f)*1.03f,Y*1.03f,.11f,bronze,4);
        }else if(trial==Trial::Circuit||trial==Trial::Lanterns){
            bool taking=trial==Trial::Lanterns&&!g.run.carrying;
            caster(m,g.lightPoint(),t,taking?foam:light,true);
            if(g.run.carrying){
                V3 v=g.hero.p+Y*2.4f;gem(m,v,.126f,.32f,light);
                orbit(m,v,X*.38f,Y*.38f,.035f,gilt,8);
            }
        }
    }
}
}
