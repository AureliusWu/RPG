#include "Scene.h"
#include "../Core/Impact.h"
#include "Shipyard.h"
#include "Houseboat.h"
#include "Counterpart.h"

namespace tide {
void dreamLife(Mesh& m,const Game& g);
void trainLive(Mesh& m,const Game& g);
void firstBell(Mesh& m,const Game& g);
V3 prologueView(const Game& g,bool delta);
V3 cameraOffset(const Game& g){
    if(g.viewingWish())return {0,4.75f,8.85f};
    return g.film.active?prologueView(g,true):V3{0,14,15}*cameraScale(g);
}
void tideMirror(Mesh& m,const Game& g,V3 p);
namespace {
constexpr float turn=6.2831853f;
V3 polar(float angle){return {std::sin(angle),0,std::cos(angle)};}
void ring(Mesh& m,V3 p,float r,float width,Color col,float a=0,float arc=turn,int n=48){
    p.y+=.095f;
    for(int i=0;i<n;i++){
        V3 v=polar(a+arc*i/n),w=polar(a+arc*(i+1)/n);
        m.quad(p+v*r,p+w*r,p+w*(r-width),p+v*(r-width),col);
    }
}
void wakeLight(Mesh& m,const Game& g){
    using namespace arch;
    // This is the light the other keeper hands back. It follows the hero
    // outside combat; it can never be mistaken for a hazard or a lock.
    if(!g.save.vigil.light||g.arena||g.echo.active>=0||g.inVault()||
       g.run.site>=0||g.watching()||g.dreaming()||g.practicing()||g.hero.health<=0)return;
    for(const auto& e:g.mobs)if(e.health>0&&e.alert)return;
    const float t=g.save.trip.steady?0:g.worldTime;
    const bool shore=g.save.vigil.light==1;
    V3 p=g.hero.p+V3{1.13f+.12f*std::cos(1.57f*t),1.22f+.18f*std::sin(3*t),.61f};
    if(g.below())p.y+=pierHeight(g.reachMap(),g.sheet(),g.hero.p);
    if(shore){
        m.rod(p-Y*.27f,p+Y*.27f,.214f,.214f,fire,6);
        for(float s:{-1.f,1.f})m.rod(p+Y*s*.21f,p+Y*s*.38f,.31f,.074f,gilt,6);
        orbit(m,p+Y*.46f,X*.128f,Y*.162f,.032f,bronze,12);
        for(int i=0;i<6;i++){
            V3 q=p+ray(tau*i/6)*.213f;
            m.rod(q-Y*.24f,q+Y*.24f,.021f,.021f,bronze,4);
        }
    }else{
        gem(m,p,.204f,.426f,foam);
        orbit(m,p,X*.38f,unit(Y+Z*.57f)*.38f,.041f,0xff9ceaff,4);
        orbit(m,p,X*.33f,unit(Y-Z*.57f)*.33f,.032f,pearl,4);
    }
    if(g.save.trip.steady)return;
    for(int i=0;i<7;i++){
        float k=std::fmod(i*.381966f+t*.57f,1.f);
        float size=.054f*(1-k);
        V3 q=p+ray(i*2.4f+t)*(.24f+.23f*k)+Y*(.2f+.65f*k);
        m.ball(q,{size,size,size},shore?fire:foam,4,2);
    }
}
void model(Mesh& m,const Game& g,const Fighter& f){
    if(f.health<=0&&f.elapsed>1)return;
    bool hero=f.kind==Kind::Hero,boss=f.kind==Kind::Boss;
    if(!hero&&!g.watching()&&length(f.p-g.hero.p)>18)return;
    float t=g.worldTime;
    float pct=f.state==Act::Dead&&hero?std::min(g.modeTime*1.6f,1.f):f.pct();
    size_t b=m.faces.size();
    if(hero&&g.borrow.on()&&f.health>0)counterpart(m,g);
    else if(g.watching()&&f.role==Role::Whale)nightWhale(m,g,f);
    else if(g.below()&&!hero)yard::belledKnight(m,g,f);
    else if(f.role!=Role::Normal)marineModel(m,f,g);
    else knight(m,{f.kind,f.state,pct,f.moving,t,f.variant,f.phase,g.save.trip.steady?0.f:f.flash,hero?g.save.weapon:0,
        0.f,hero&&g.riding()&&g.train.commuting()?1.f-g.train.jump/.372f:0.f});
    float s=-f.dir.x,c=-f.dir.z;
    float height=hero&&g.riding()?g.train.lift():hero&&g.inVault()?g.delve.lift:g.below()&&hero?pierHeight(g.reachMap(),g.sheet(),f.p):0.f;
    auto place=[&](V3 p){return V3{p.x*c+p.z*s,p.y+height,p.z*c-p.x*s}+f.p;};
    for(size_t i=b;i<m.faces.size();i++){
        auto& fce=m.faces[i];fce.a=place(fce.a);fce.b=place(fce.b);fce.c=place(fce.c);
    }
    if(f.state==Act::Dead)return;
    if(f.state==Act::Windup&&f.role!=Role::Normal)attackSign(m,f,g);
    else if(f.state==Act::Windup){
        const auto area=reachOf(f);
        bool nova=area.form==Footprint::Burst;
        float r=area.radius;
        Color tint=nova?0xffff2d22:0xffffbf54;
        float a=std::atan2(f.dir.x,f.dir.z);
        float half=std::acos(area.cosine);
        if(f.kind==Kind::Archer){
            for(int i=-1;i<=1;i++){
                V3 dir=unit(f.dir+V3{f.dir.z,0,-f.dir.x}*(i*.31f));
                V3 start=f.p+V3{0,.12f,0};
                m.rod(start,start+dir*(3+8*pct),.029f,.017f,tint,4);
            }
        }else{
            ring(m,f.p,r,.044f,tint,a-half,half*2);
            ring(m,f.p,r*pct,.11f,nova?0xffff5b3a:0xffffeb9a,a-half,half*2);
            if(!nova)for(int i:{-1,1})m.rod(f.p+V3{0,.1f,0},f.p+polar(a+half*i)*r+V3{0,.1f,0},.027f,.022f,tint,5);
        }
        if(pct>.75f){
            V3 p=f.p+V3{0,boss?3.2f:2.f,0};float q=std::sin((pct-.75f)*12.56f);
            m.ball(p,{q*.63f,.042f,.046f},0xfffffbdf);
        }
    }
    if(f.broken)ring(m,f.p,boss?1.8f:.89f,.055f,0xff91fbf9);
    if(hero&&(f.state==Act::Parry||g.parryGlow>0)){
        ring(m,f.p+V3{0,.72f,0},1.15f,.085f,0xff99ffef,std::atan2(f.dir.x,f.dir.z)-1.4f,2.8f);
    }
    if(hero&&g.dodgeGlow>0)ring(m,f.p,1.42f-g.dodgeGlow,.068f,0xff4bece5,t,turn*.92f);
    if(hero&&g.veil&&g.charm(4))ring(m,f.p,.88f,.028f,0xffd6eaff,-t,turn*.77f);
    if(hero&&g.spirit>=g.skillCost())ring(m,f.p,.68f,.035f,0xffffbd53,t,4.58f);
}
void altar(Mesh& m,V3 p,float t,Color hot){
    m.rod(p,p+V3{0,.16f,0},.75f,.62f,0x393635,8);
    m.rod(p+V3{0,.16f,0},p+V3{0,.72f,0},.44f,.22f,0x8c6842);
    m.rod(p+V3{0,.69f,0},p+V3{0,.9f,0},.28f,.54f,0xc69758);
    for(int i=0;i<11;i++){
        V3 v=polar(i*2.4f)*(.18f*(1+std::sin(23.f*i)));
        m.rod(p+v+V3{0,.89f,0},p+v*.71f+V3{.08f*std::sin(t*6+i),1.22f+.3f*std::sin(31.f*i+5*t)+.6f/(i+1),0},.135f,0,i%3?hot:0xffffecc3,5);
    }
    ring(m,p,1.1f,.024f,hot,t,turn*.81f);ring(m,p,1.27f,.025f,0xd2ac64);
}
}
V3 cameraTarget(const Game& g){
    if(g.film.active)return prologueView(g,false);
    if(g.viewingWish())return arch::pictureOrigin(g.land(),g.run.pavilion)+V3{0,1.23f,0};
    if(g.riding()){
        float q=g.save.trip.steady?0.f:g.shake*.118f;
        // Track the whole journey, including the couplings. Clamping to
        // each individual car used to lurch forward as the lock opened.
        float x=std::clamp(g.eye.x* .98f+1.42f,-2.62f,(Cars-1)*coachLength+1.22f);
        return {x+q*std::sin(g.clock*81),.52f,.64f+q*std::cos(g.clock*61)};
    }
    if(g.aboard())return deckCamera(g);
    if(g.watching()){
        V3 middle=g.hero.p*(g.watch.hasShade?.22f:.31f);
        if(g.watch.hasShade)middle+=g.watch.shade*.09f;
        float shock=g.save.trip.steady?0:g.shake*.164f;
        return middle+V3{shock*std::cos(g.clock*81),.57f+shock*std::sin(g.clock*59),.96f};
    }
    if(g.afloat()){
        auto& s=g.boat;
        float q=g.save.trip.steady?0.f:s.shake*.182f;
        V3 lead=g.save.trip.steady?V3{}:s.v*std::min(.18f,1.37f/(length(s.v)+.01f));
        return s.p*.86f+lead+V3{q*std::cos(s.t*78),.69f+q*std::sin(s.t*89),-.92f};
    }
    if(g.delve.flying())return g.eye+V3{0,.48f+g.delve.lift*.84f,0};
    float q=g.save.trip.steady?0.f:g.shake*.255f;
    return g.eye+V3{q*std::cos(g.clock*119),.38f+q*std::sin(g.clock*83),0};
}
float cameraScale(const Game& g){
    if(g.riding())return 1.37f;
    if(g.aboard())return portraitView(g)?.56f:.945f;
    if(g.dreaming())return g.arena?1.46f:g.dream.room<0?1.22f:1.28f;
    if(g.watching())return g.arena?1.78f:1.73f;
    if(g.afloat())return g.boat.now().lord()?1.92f:1.68f;
    if(g.inVault())return g.arena?1.36f:1.23f+(g.save.trip.steady?0.f:g.delve.lift*.039f);
    if(g.below())return g.arena?1.33f:g.echo.active>=0?1.16f:1.13f+.27f*arch::ease(g.areaTime*.48f);
    if(g.frontier()){
        float reveal=sanctuary(g.zone)&&g.run.site<0?.29f*arch::ease((g.areaTime-.4f)/2.35f):0.f;
        return g.arena?1.22f:g.run.site>=0?1.09f:1.01f+reveal;
    }
    return g.arena?1.16f:g.cryptActive?1.075f:.89f;
}
namespace {
// Viewed from the south, tall adversaries can fully hide the player's
// attack pose. Keep the physical mesh for shadows, then re-project its
// triangles along their exact eye rays in a shadowless foreground pass.
void showThrough(const Game& g,const Mesh& world,size_t begin,size_t end,Mesh& front){
    if(g.hero.health<=0)return;
    bool masked=g.below()&&g.pier()>=0&&length(g.hero.p-g.reachMap().ports[g.pier()].pos())<2.8f;
    if(g.below()&&g.save.bells.place>=Belfry&&g.pier()>=0){
        auto& berth=g.reachMap().ports[g.pier()];
        V3 local=g.hero.p-berth.pos();
        masked|=std::abs(local.x)>berth.size()-1.61f||std::abs(local.z)>berth.size()-1.61f;
        if(g.echo.armed)masked|=length(g.hero.p-g.bellTarget())<3.1f;
    }
    for(const Fighter& foe:g.mobs){
        if(foe.health<=0&&foe.elapsed>.78f)continue;
        const V3 gap=foe.p-g.hero.p;
        const bool large=foe.major()||foe.kind==Kind::Boss;
        if(gap.z<-.3f||gap.z>(foe.role==Role::Cantor?7.2f:large?5.4f:3.2f)||std::abs(gap.x)>(foe.role==Role::Cantor?3.9f:large?2.64f:1.31f))continue;
        masked=true;break;
    }
    if(g.inVault()&&(g.delve.flying()||g.delve.room<0))masked=true;
    if(g.watching()&&g.arena)masked=true;
    if(!masked)return;
    const V3 eye=cameraTarget(g)+V3{0,14,15}*cameraScale(g);
    const V3 view=unit(eye-g.hero.p);
    auto bringForward=[&](V3 p){return p+(eye-p)*.34f;};
    front.faces.reserve(end-begin);
    for(size_t i=begin;i<end;++i){
        const auto& f=world.faces[i];
        const V3 normal=unit(cross(f.b-f.a,f.c-f.a));
        const float rim=1.f-std::abs(dot(normal,view));
        const Color tint=mix(f.color,0x8ff5dc,.56f*rim*rim*rim);
        front.tri(bringForward(f.a),bringForward(f.b),bringForward(f.c),tint);
    }
}
}
void buildFrame(const Game& g,Mesh& m,Mesh* foreground){
    if(foreground)foreground->faces.clear();
    m.faces.clear();
    if(g.film.active){firstBell(m,g);return;}
    if(g.viewingWish()){arch::harbourPictures(m,g);return;}
    if(g.aboard()){deckLife(m,g);return;}
    if(g.mode==Mode::Title||g.mode==Mode::Confirm||(!g.riding()&&!g.watching()&&!g.frontier()&&!g.below()&&!g.cryptActive&&g.mobs.empty()))return;
    float t=g.worldTime;
    if(g.afloat()){skiffLive(m,g,foreground);return;}
    if(g.riding())trainLive(m,g);
    else if(g.dreaming())dreamLife(m,g);
    else if(g.watching())watchLive(m,g);
    else if(g.inVault())cavernLive(m,g);
    else if(g.below())wharfLive(g,m);else seaEffects(g,m);
    if(!g.riding()&&!g.watching()&&!g.dreaming())drawHatch(m,g);
    arch::spellIndicators(g,m);
    if(g.riding()){
        if(g.mode==Mode::Transfer||g.mode==Mode::Stamp)return;
    }else if(g.dreaming()){
        if(g.mode==Mode::Memory)return;
    }else if(g.watching()){
        if(g.mode==Mode::NightChart)return;
    }else if(g.below()){
        if(g.echo.aimTime>0)ring(m,g.hero.p,1.85f-g.echo.aimTime,.087f,0xff7affd6,t,4.3f);
    }else if(g.inVault()){
        if(g.ashHere())ring(m,g.save.grave,1.07f,.14f,0xffff9237,t);
    }else if(g.frontier()){
        for(int i:{Harbour,Oasis,Summit}){
            V3 p=chart(g.land()).sites[i];
            if(i==Summit&&g.log().allows(i)&&length(p-g.hero.p)<25)tideMirror(m,g,p+lookingGlass);
            if(g.log().allows(i)&&length(p-g.hero.p)<23)
                altar(m,p,t,(g.log().seen&mark(i))?0xffff8c34:0xff78dfeb);
        }
    }else if(g.cryptActive){
        if(g.practicing()){
            const auto& p=g.school;
            for(int i=0;i<p.goal();++i){
                V3 pos=V3{0,.35f,56}+polar(turn*(i+.5f)/p.goal())*9.42f;
                Color ink=i<p.result()?0xff77ffce:0xff896d4e;
                ring(m,pos,.41f,.041f,ink,t);
                m.ball(pos+V3{0,.20f+.07f*std::sin(t*3+i),0},{.13f,.29f,.13f},ink,5,2);
                if(i<p.result())ring(m,pos,.62f,.043f,ink,t,turn*.65f);
            }
        }
        for(int i=0;i<100;i++){
            float a=i*2.39996f+t*.14f,k=std::fmod(i*.3215f+t*.23f,1.f);
            V3 p=V3{0,4.6f*k,56}+polar(a)*(2+9.8f*std::abs(std::sin(i*12.47f)));
            float s=.018f+.019f*std::sin(3.14159f*k);
            m.ball(p,{s,2*s,s},0xffd8abff,4,2);
        }
        if(g.intermission>0)ring(m,{0,0,56},2.2f+g.intermission,.059f,0xffc089ff,t,turn*.91f);
    }else{
    tideEffects(m,g.hero.p,t,g.save.seals,g.mobs.back().phase);
    if(length(g.hero.p-boatman)<18){
        ferryman(m,boatman,t,g.save.quest>2);
        ring(m,boatman,.87f,.026f,0xff8fdadf,t,turn*.83f);
    }
    for(auto p:beacons)if(length(p-g.hero.p)<20)altar(m,p,t,0xffff8324);
    if(!g.seaComplete()||g.arena){
        float z=g.save.seals!=3?-11.f:-18.f;
        for(int i=-21;i<=21;i++){
            V3 p={i*.135f,0,z};
            float top=1.64f+.47f*std::cos(3*t+i*.48f);
            m.rod(p,p+V3{0,top,0},.049f,0,i%4?0x5b9498:0xff8ee7de,4);
        }
    }
    for(int i=0;i<4;i++){
        if(i==3?!g.ashHere():(g.save.loot&(1<<i))!=0)continue;
        V3 p=i==3?g.save.grave:relics[i];
        Color c=i==3?0xffff5e31:0xff88ffff;
        ring(m,p,.57f,.035f,c);
        V3 v=p+V3{0,.93f+.16f*std::sin(3*t),0};
        m.rod(v-V3{0,.38f,0},v,0,.22f,c,4);m.rod(v,v+V3{0,.38f,0},.22f,0,c,4);
        for(int j=0;j<7;j++)m.ball(p+polar(j*1.7f+t)*.42f+V3{0,std::fmod(j*.81f+t,1.9f),0},{.02f,.08f,.02f},c,4,2);
    }
    }
    for(auto& e:g.mobs)model(m,g,e);
    wakeLight(m,g);
    if(g.attend())companionLive(m,g);
    if(g.borrow.on()||!g.borrow.traces.empty())spiritStrokes(m,g);
    const size_t heroStart=m.faces.size();
    model(m,g,g.hero);
    if(foreground)showThrough(g,m,heroStart,m.faces.size(),*foreground);
    for(auto& s:g.shots){
        V3 p=s.p+V3{0,1,0};Color c=s.friendly?0xff93faff:g.dreaming()&&s.damage<=9?0xffffc144:0xffff5530;
        m.rod(p-unit(s.velocity)*1.24f,p,0,.135f,c,6);
        m.ball(p,{.15f,.15f,.15f},0xffffedb8);
    }
    for(auto& e:g.effects){
        float k=e.age/e.life;
        if(e.type==0)m.rod(e.p,e.p-e.velocity*.044f,e.size*(1-k),0,e.color,4);
        if(e.type==1){
            ring(m,e.p,e.size*std::sqrt(k),.15f*(1-k),e.color);
            ring(m,e.p+V3{0,.55f*(1-k),0},e.size*k,.23f*(1-k),e.color);
        }
    }
}
}
