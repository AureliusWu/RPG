#include "Carvings.h"

namespace tide::basalt {
namespace {
void stand(Mesh& m,V3 p,Color c,float k){
    m.rod(p,p+Y*.26f*k,.86f*k,.76f*k,0x332b33,8);
    m.rod(p+Y*.28f*k,p+Y*.81f*k,.59f*k,.36f*k,bronze,6);
    m.rod(p+Y*.76f*k,p+Y*1.03f*k,.66f*k,.73f*k,gilt,7);
    gem(m,p+Y*1.59f*k,.37f*k,.71f*k,c,6);
}
void locked(Mesh& m,V3 p,V3 dir,float width){
    V3 side=cross(Y,dir);
    for(float x:{-1.f,1.f}){
        V3 a=p+side*x*width;
        m.rod(a,a+Y*2.77f,.239f,.143f,coal,6);
        gem(m,a+Y*2.87f,.127f,.3f,fire,5);
        rope(m,a+Y*2.14f,p-side*x*width+Y*.41f,.31f,bronze,.091f,7);
    }
    m.box(p+Y*1.1f,{.91f,.95f,.42f},0xb0703d,std::atan2(dir.x,dir.z));
    gem(m,p+Y*1.11f-dir*.26f,.111f,.24f,fire);
}
void crystals(Mesh& m,const Game& g,float t){
    auto& s=g.delve;auto& b=g.cave().rooms[s.room];V3 p=b.spot();
    auto kind=b.kind;auto c=colours(g.land()).lamp;
    disk(m,p+Y*.091f,b.r-.2f,.09f,0xffcd5735,52,.17f);
    if(!b.puzzle())return;
    if(kind==Stone::Chimes){
        for(int j=0;j<4;j++){
            V3 gong=g.glyph(-1-j);
            bool target=length(g.glyph(s.progress)-gong)<1.f;
            yard::greatBell(m,gong+Y*1.1f,.68f,target?light:bronze,t>.1f?.09f*std::sin(t*2+j):0);
            disk(m,gong+Y*.094f,1.42f,.128f,target?light:c,32,.19f);
        }
        return;
    }
    V3 q=g.glyph(s.progress)+Y*.093f;
    if(kind==Stone::Twin){
        V3 mirror=s.flipped?Z:X;
        band(m,p-mirror*b.r+Y*.095f,p+mirror*b.r+Y*.095f,.13f,0xffb58aff);
        auto tile=s.symbol+Y*.18f;
        disk(m,tile,2.11f,.163f,0xffc5e6ff);
        orbit(m,tile,X*1.41f,Z*1.41f,.116f,0xffd8e4ff,4);
        // Use the animated joints of the same knight as the mirrored player.
        size_t begin=m.faces.size();
        knight(m,{Kind::Hero,Act::Idle,.64f,g.hero.moving,t,0,1,0,g.save.weapon});
        auto at=[&](V3 v){
            V3 d=g.hero.dir;
            V3 raw={v.x*-d.z+v.z*-d.x,v.y,v.z*-d.z+v.x*d.x};
            return s.haunt+V3{raw.x*(s.flipped?-1.f:1.f),raw.y,raw.z*(s.flipped?1.f:-1.f)};
        };
        for(size_t j=begin;j<m.faces.size();j++){
            auto& a=m.faces[j];
            V3 tmp=at(a.a);a.a=at(a.b);a.b=tmp;a.c=at(a.c);
            a.color=mix(a.color&0xffffff,0x9eafd7,.75f);
        }
    }else if(kind==Stone::Garden){
        for(int j=s.progress;j<g.glyphCount();j++){
            V3 root=g.glyph(j);Color leaf=j==s.progress?c:0x519b60;
            int spread=j==s.progress?8:4;
            for(int i=0;i<spread;++i){
                V3 d=ray(i*tau/spread),u=cross(Y,d);
                V3 high=root+Y*(1.36f+.28f*std::sin(i+t*2.15f))+d;
                m.tri(root-u*.18f,high,root+u*.18f,leaf);
            }
            gem(m,root+Y*1.48f,.25f,.33f,j==s.progress?light:0xaa6a64);
        }
    }else if(kind==Stone::Hunt){
        for(int i=0;i<8;i++){
            V3 d=ray(t*2.2f+i*2.39f);
            V3 wing=q+d*(.19f*i)+Y*(1.54f+.36f*std::sin(i+t*4.61f));
            gem(m,wing,.116f,.29f,i%2?c:light,4,d);
        }
    }else if(kind==Stone::Wings){
        V3 d=unit(p-q);
        for(float k:{-1.f,1.f}){
            V3 a=q+cross(Y,d)*k*1.32f;
            m.rod(a,a+Y*2.13f,.086f,.049f,bronze,6);
            m.tri(a+Y*2.14f,a+Y*1.1f,a+Y*1.66f+d*.88f,light);
        }
    }else if(kind==Stone::Furnace){
        stand(m,q,light,.85f);
        if(s.carrying)gem(m,g.hero.p+Y*2.71f,.16f,.43f,fire,6);
    }else gem(m,q+Y*1.12f,.38f,.97f,c,6);
    disk(m,q,2.11f,.12f,light,32,.095f);
    orbit(m,q+Y*.015f,X*2.44f,Z*2.44f,.082f,c,12,.43f,t*.43f);
}
void hoist(Mesh& m,const Game& g){
    auto& s=g.delve;
    if(!s.flying())return;
    V3 p=g.hero.p+Y*s.lift;
    rope(m,p+Y*1.34f,s.cord,.082f,s.drop?light:gilt,.049f);
    gem(m,p+Y*1.63f,.13f,.22f,s.drop?fire:gilt);
    disk(m,s.to+Y*.148f,s.drop?8.9f:1.87f,.114f,s.drop?light:foam,36,.149f);
    for(float k:{-1.f,1.f}){
        V3 a=p+cross(Y,g.hero.dir)*(.39f*k)+Y*.81f;
        m.rod(a,a-g.hero.dir*1.84f,.073f,.02f,s.drop?light:foam,5);
    }
}
}
void reading(Mesh& m,const Game& g){
    auto& map=g.cave();auto& log=g.carved();
    float t=g.save.trip.steady?0:g.worldTime;
    Color bulb=colours(g.land()).lamp;
    for(int i=0;i<=map.last();i++){
        const auto& b=map.rooms[i];V3 p=b.spot();
        if(length(p-g.hero.p)>41)continue;
        bool active=log.cleared(i);
        if(b.camp()){
            stand(m,p,active?light:bulb,1.1f);
            orbit(m,p+Y*1.7f,X*1.21f,Y*1.46f,.074f,gilt,16);
        }else if(b.kind==Stone::Tablet){
            for(float k:{-1.f,1.f})m.rod(p+X*k*.59f,p+X*k*.59f+Y*1.4f,.184f,.123f,bronze,6);
            m.box(p+Y*1.29f,{1.11f,1.92f,.44f},active?0x434551:0x3c5160);
            for(int j=0;j<5;j++){
                V3 a=p+Y*(.75f+j*.24f)+Z*.24f;
                m.rod(a-X*.31f,a+X*(j==3?.13f:.31f),.033f,.029f,active?bronze:light,4);
            }
            if(!active)gem(m,p+Y*2.86f,.227f,.53f,light);
        }else if(b.kind==Stone::Hoard){
            m.box(p+Y*.47f,{1.86f,.94f,1.25f},0x864c36);
            m.box(p+Y*(active?1.36f:1.04f)-Z*(active?.56f:0.f),{1.84f,active?.92f:.21f,active?.17f:1.29f},bronze);
            for(float k:{-1.f,1.f})m.box(p+Y*.54f+X*k*.56f,{.13f,1.11f,1.32f},gilt);
            if(!active)gem(m,p+Y*1.93f,.166f,.48f,light);
        }else if(active&&b.boss())yard::greatBell(m,p+Y*1.07f,1.03f,gilt);
        else if(!active&&g.delve.room!=i&&b.violent())yard::anchor(m,p+Y*1.47f,.91f,.67f,fire);
        if(b.camp()||b.kind==Stone::Tablet||b.kind==Stone::Hoard||(b.boss()&&active)){
            disk(m,p+Y*.096f,1.97f,.111f,active?0xd4a763:bulb,20,.31f);
        }
    }
    for(auto& trail:map.paths){
        bool open=trail.open(log.done);
        for(int start:{trail.a,trail.b}){
            auto& b=map.rooms[start];int end=trail.other(start);
            auto d=unit(map.rooms[end].spot()-b.spot());
            V3 at=b.spot()+d*(b.r-.046f);
            if(length(at-g.hero.p)>24)continue;
            if(!open){
                locked(m,at,d,trail.cable()?1.63f:trail.width);
            }else if(trail.cable()){
                V3 base=cleat(map,start,end)+Y*.115f;
                Color c=length(base-g.hero.p)<2.4f?light:bulb;
                disk(m,base,1.92f,.14f,c,29,.086f);
                orbit(m,base+Y*2.87f,X*.53f,Y*.53f,.076f,c,4);
                gem(m,base+Y*(2.88f+.14f*std::sin(2.65f*t)),.185f,.32f,c);
            }
        }
    }
    if(g.delve.room>=0)crystals(m,g,t);
    if(g.ashHere()){
        stand(m,g.save.grave,0xffff752e,.71f);
        gem(m,g.save.grave+Y*2.76f,.32f,.65f,fire);
    }
    if(g.delve.flying())hoist(m,g);
    else if(g.save.trip.tracker&&!g.arena&&g.mobs.empty()){
        auto gap=g.vaultMark()-g.hero.p;
        if(length(gap)>2.71f){
            auto d=unit(gap),normal=cross(Y,d);
            for(int k=0;k<2;k++){
                V3 axis=g.hero.p+Y*.146f+d*(1.96f+.5f*k);
                for(float side:{-1.f,1.f})band(m,axis,axis-d*.38f+normal*(side*.42f),.14f,light);
            }
        }
    }
}
}
namespace tide {
void cavernLive(Mesh& m,const Game& g){basalt::reading(m,g);}
void drawHatch(Mesh& m,const Game& g){
    using namespace basalt;
    if(g.frontier()&&!g.inVault()&&(g.log().seen&mark(Oasis))){
        V3 gate=chart(g.land()).sites[Oasis]+ropeWell;
        if(length(gate-g.hero.p)<29){
            disk(m,gate+Y*.097f,1.66f,1.48f,0x111721,18);
            disk(m,gate+Y*.138f,1.83f,.23f,bronze,18,.042f);
            pulley(m,gate+Z*.96f,-Z,foam,1.22f);
            for(float k:{-1.f,1.f}){
                V3 p=gate+X*(1.28f*k);
                m.rod(p,p+Y*3.38f,.085f,.098f,gilt,6);
                gem(m,p+Y*3.48f,.12f,.31f,foam);
            }
            m.rod(gate-X*1.61f+Y*3.17f,gate+X*1.61f+Y*3.17f,.14f,.14f,0x5b3831,6);
            rope(m,gate+Y*3.17f,gate+Y*.09f,.21f,gilt,.05f,5);
        }
    }
    float t=g.save.trip.steady?0:g.worldTime;
    const auto& a=g.resonance;
    if(a.growth>0){
        disk(m,a.origin+Y*.119f,4.66f,.14f,0xff9ef993,36,.08f);
        for(int i=0;i<29;i++){
            V3 p=a.origin+ray(i*2.36f+t*.26f)*(1.11f+.123f*i)+Y*(.57f+.41f*std::cos(t*3.82f+i));
            gem(m,p,.053f,.153f,0xffbcff95,4);
        }
    }
    if(a.repeat>0&&a.kind==4){
        disk(m,a.origin+Y*.145f,6.85f,.138f,0xff7fe5ff,44,.21f);
        disk(m,a.origin+Y*.154f,std::max(.1f,a.delay*5.35f),.077f,0xff96e7f4,27);
    }
    if(a.ward>0||a.tempo>0){
        auto c=a.ward>0?0xffdf91ce:0xff7799eb;
        orbit(m,g.hero.p+Y*1.13f,X*1.11f,Z*1.1f+Y*.45f,.106f,c,22,.088f,t);
    }
}
}
