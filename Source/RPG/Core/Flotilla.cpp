#include "Tide.h"

namespace tide {
namespace {
using JobAtSea=ReachTask;
constexpr float circuit=6.283185307f;
V3 polar(float radians){return {std::sin(radians),0,std::cos(radians)};}
V3 side(V3 v){return {v.z,0,-v.x};}
V3 boundary(V3 p,float r){return length(p)>r?unit(p)*r:p;}
}
void Game::spawnBoats(int wave){
    auto& s=boat;
    auto type=s.now().type;
    int variant=s.now().variant;
    s.enemies.clear();s.focus=-1;
    float direction=variant*.37f+s.route*.461f+wave*2.63f;
    auto launch=[&](Hull role,V3 where,float hp,float radius=1.13f){
        int index=int(s.enemies.size());
        Raider f;
        f.p=where;f.dir=unit(s.p-where);f.radius=radius;
        f.hp=f.cap=hp;f.style=role;
        f.ready=.76f+.54f*index;
        f.orbit=(index+variant+wave)%2?1.f:-1.f;
        if(role==Hull::Pearl)f.guard=105;
        if(role==Hull::Bastion&&type==JobAtSea::Chain)f.guard=100000;
        if(role==Hull::Queen)f.attack=1;
        if(role==Hull::Scribe)f.attack=variant%3;
        s.enemies.push_back(f);
    };
    auto boatAt=[&](float angle){
        for(int j=0;j<18;++j){
            V3 p=polar(angle+j*.39f)*16.69f;
            bool vacant=length(p-s.p)>10.f;
            for(const auto& a:s.enemies)if(length(p-a.p)<4.3f)vacant=false;
            for(const auto& a:s.rocks)if(length(p-a.p)<4.38f)vacant=false;
            if(vacant)return p;
        }
        return unit(-s.p)*12;
    };
    if(s.now().lord()){
        const float offset=variant%2?4.68f:-3.76f;
        V3 centre={offset,0,-9.7f};
        if(type==JobAtSea::Conch)launch(Hull::Pearl,centre,1040,2.29f);
        if(type==JobAtSea::Hydra)launch(Hull::Maw,centre,1320,2.4f);
        if(type==JobAtSea::Sounder)launch(Hull::Scribe,centre,1230,1.98f);
        if(type==JobAtSea::Monarch){
            launch(Hull::Queen,centre,1120,2.07f);
            launch(Hull::Cutter,{-11,0,-1.43f},146);
            launch(Hull::Cutter,{11,0,-1.43f},146);
        }
        if(s.offShore()){
            if(variant%2)launch(Hull::Mortar,boatAt(direction),154);
            else launch(Hull::Wraith,boatAt(direction),145);
        }
        return;
    }
    if(type==JobAtSea::Chain){
        for(auto& mark:s.marks)launch(Hull::Bastion,mark.p*1.55f,182,1.42f);
        if(s.offShore())launch(Hull::Sculler,boatAt(-direction),117);
        return;
    }
    if(type==JobAtSea::Patrol||type==JobAtSea::Customs){
        int n=type==JobAtSea::Patrol?3+wave:3;
        if(!s.route)n=2;
        if(s.offShore())++n;
        for(int i=0;i<n;++i){
            Hull deck[]={Hull::Cutter,Hull::Sculler,Hull::Mortar,Hull::Wraith,Hull::Bastion};
            Hull role=deck[(i+variant+wave)%5];
            launch(role,boatAt(direction+i*circuit/n),role==Hull::Bastion?198.f:role==Hull::Mortar?116.f:152.f);
        }
        return;
    }
    if(!s.route&&s.leg<3)return;
    if(type==JobAtSea::Fishery||type==JobAtSea::Drifters){
        launch(Hull::Sculler,boatAt(direction),144);
    }else if(type==JobAtSea::Current||type==JobAtSea::Towboat){
        launch(Hull::Mortar,boatAt(direction+2.36f),123);
    }else if(type==JobAtSea::Lantern){
        launch(Hull::Cutter,boatAt(direction+3.74f),144);
        launch(Hull::Sculler,boatAt(direction),138);
    }else launch(s.route&&variant%2?Hull::Wraith:Hull::Cutter,boatAt(direction),151);
    if(s.offShore()||s.route>=4)launch(variant%2?Hull::Bastion:Hull::Wraith,boatAt(2.85f-direction),167);
}

void Game::flotilla(float dt){
    auto& s=boat;
    for(auto& f:s.enemies){
        if(f.hp<=0)continue;
        f.flash=std::max(0.f,f.flash-dt);
        if(f.rest>0){f.rest-=dt;f.velocity={};continue;}
        auto role=f.style;
        bool boss=f.boss();
        V3 delta=s.p-f.p;
        float distance=length(delta);
        V3 to=distance>.0001f?unit(delta):f.dir;
        if(boss&&f.phase==1&&f.hp<=f.cap*.53f){
            f.phase=2;f.orbit*=-1;cue("peal");
            mist(f.p,0xffed8463,5.23f,.61f);
            if(role==Hull::Pearl)f.guard=119;
            if(role==Hull::Queen)f.ready=0;
        }
        bool angry=f.phase==2;
        bool gliding=role==Hull::Wraith;
        bool fixed=role==Hull::Bastion;
        bool oars=role==Hull::Sculler;
        float ideal=boss?9.2f:gliding?11.4f:oars?6.71f:role==Hull::Mortar?15.27f:9.65f;
        float speed=fixed?0.f:boss?3.61f:oars?4.76f:gliding?4.18f:2.58f;
        if(f.surge>0){
            f.surge=std::max(0.f,f.surge-dt);
            if(!f.surge){f.rest=.49f;f.velocity={};}
        }else{
            f.dir=to;
            V3 desired=to*std::clamp((distance-ideal)*.3f,-.85f,1.f)+side(to)*(f.orbit*(gliding?.92f:.56f));
            if(f.wind>0)desired=desired*.14f;
            f.velocity+=(boundary(desired,1)*speed-f.velocity)*std::min(1.f,dt*4.f);
        }
        f.p+=f.velocity*dt;
        if(!fixed){
            for(auto& rock:s.rocks){
                if(rock.r<=0)continue;
                V3 v=f.p-rock.p;
                if(length(v)<rock.r+f.radius)f.p=rock.p+unit(v)*(rock.r+f.radius);
            }
            for(auto& other:s.enemies){
                if(&other==&f||other.hp<=0||boss)continue;
                V3 gap=f.p-other.p;
                float limit=f.radius+other.radius+.34f;
                if(length(gap)<limit)f.p+=unit(gap)*std::min(3.1f*dt,limit-length(gap));
            }
            f.p=boundary(f.p,OpenRadius-f.radius*.64f);
        }
        if(f.surge>0)continue;
        if(f.wind<=0){
            f.ready-=dt;
            if(f.ready>0)continue;
            // All airborne salvos commit to a bearing. Ground strikes are
            // represented by Chops, including the whale's landing and wake.
            f.wind=boss?1.18f:gliding?.62f:.87f;
            f.pattern=f.attack++%(angry?4:3);
            if(role==Hull::Mortar)f.pattern=1;
            f.aim=boundary(s.p+boundary(s.v*(boss?.34f:.21f),2.18f),OpenRadius);
            V3 line=unit(f.aim-f.p);
            if(length(line)<.1f)line=f.dir;
            if(role==Hull::Maw&&f.pattern!=1){
                f.wind=1.39f;
                swell(f.aim,{},4.21f,0,f.wind,38,0);
                if(angry)swell(f.aim,{},10.7f,5.46f,f.wind+.78f,29,2);
            }else if(role==Hull::Scribe&&f.pattern!=2){
                for(int i=0;i<(angry?4:3);++i){
                    float a=.48f*i*f.orbit;
                    V3 dir=line*std::cos(a)+side(line)*std::sin(a);
                    swell(f.aim,dir,1.89f,28.f,1.14f+i*.56f,29,1);
                }
            }else if(role==Hull::Queen&&(f.pattern==0||f.pattern==3)){
                swell(f.aim,line,2.36f,32.f,f.wind,34,1);
                if(angry)swell(f.aim,side(line),2.1f,32.f,f.wind+.72f,27,1);
            }else if(role==Hull::Mortar||(fixed&&f.pattern==1)){
                swell(f.aim,{},3.22f,0,1.47f,22,0);
            }else if(oars&&f.pattern==1){
                V3 end=boundary(f.p+line*10.5f,OpenRadius-f.radius);
                swell((end+f.p)*.5f,line,1.65f,length(end-f.p)*.5f,f.wind,21,1);
            }else if(role==Hull::Pearl&&f.pattern==1){
                swell(f.p,{},14.36f,6.14f,f.wind+.38f,31,2);
                if(angry)swell(f.p,{},5.38f,0,f.wind+1.1f,31,0);
            }else if(boss)cue("drag");
            continue;
        }
        f.wind-=dt;
        if(f.wind>0)continue;
        f.orbit*=-1;
        f.ready=(boss?(angry?1.07f:1.6f):fixed?2.47f:gliding?1.57f:2.4f)+(s.route?0.f:.67f);
        V3 aim=length(f.aim-f.p)>.1f?unit(f.aim-f.p):f.dir;
        auto fan=[&](int pairs,float interval,float velocity,float damage){
            for(int j=-pairs;j<=pairs;j++){
                float a=interval*j;
                bolt(f.p,f.p+aim*std::cos(a)+side(aim)*std::sin(a),velocity,damage);
            }
            cue("fan");
        };
        if(role==Hull::Maw&&f.pattern!=1){
            mist(f.p,0xff84cac7,3.65f,.77f);
            f.p=boundary(f.aim,OpenRadius-2.f);f.velocity={};f.rest=.91f;
            mist(f.p,0xffe2efdd,4.2f,.94f);
        }else if(role==Hull::Mortar||(fixed&&f.pattern==1)){
            cue("wave");
        }else if((role==Hull::Queen&&(f.pattern==0||f.pattern==3))||(oars&&f.pattern==1)){
            f.surge=boss?.92f:.69f;f.velocity=aim*(boss?24.f:15.23f);
            f.dir=aim;cue("reeve");
        }else if(role==Hull::Pearl&&f.pattern==1)f.guard=87;
        else if(role==Hull::Scribe&&f.pattern!=2){
            if(angry)fan(1,.32f,8.65f,17);
        }else if(boss&&f.pattern==2){
            int n=angry?19:13;
            for(int j=0;j<n;j++)bolt(f.p,f.p+polar(circuit*j/n+s.t),7.17f,19);
            cue("peal");
        }else if(boss)fan(angry?4:3,.235f,role==Hull::Pearl?8.72f:10.21f,22);
        else fan(fixed||f.pattern==2?1:0,.27f,gliding?13.2f:9.8f,gliding?16.f:19.f);
    }
}
void Game::seaWeather(float dt){
    auto& s=boat;
    if(!s.route||s.now().lord())return;
    s.storm-=dt;
    if(s.storm>0)return;
    const auto task=s.now().type;
    bool crosswind=task==JobAtSea::Current||task==JobAtSea::Towboat;
    bool waves=task==JobAtSea::Fishery||task==JobAtSea::Rescue||task==JobAtSea::Slalom;
    if(crosswind||waves){
        V3 d=polar(s.t*.917f+s.leg);
        V3 p=boundary(s.p+boundary(s.v*.378f,2.25f),OpenRadius);
        if(crosswind)swell(p,d,1.85f,26.f,1.69f,23,1);
        else swell(p,{},s.high?3.98f:2.93f,0,1.57f,23,0);
    }
    s.storm=s.offShore()?3.89f:5.37f;
}
}
