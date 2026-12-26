#include "Tide.h"

namespace tide {
namespace {
constexpr float circle=6.283185307f;
V3 radial(float a){return {std::sin(a),0,std::cos(a)};}
float extent(V3 p){return std::max(std::abs(p.x),std::abs(p.z));}
bool runningLights(Trial type){return type==Trial::Lanterns||type==Trial::Circuit;}
}

void Game::grant(int amount){
    if(save.vow)amount+=amount/2;
    save.purse=std::min(100000000,save.purse+amount);dirty=true;
}
int Game::lightsNeeded()const{
    return chart(land()).trials[run.site]==Trial::Lanterns?3:5;
}
V3 Game::lightPoint()const{
    const auto& map=chart(land());
    V3 base=map.sites[run.site];
    bool relay=map.trials[run.site]==Trial::Lanterns;
    if(relay&&!run.carrying)return run.parcel;
    return base+radial(.54f*land()+run.site*.81f+run.step*(relay?circle/3.f:circle*.4f))*7.45f;
}
void Game::quitEncounter(){
    int pin=run.pin;run={};run.pin=pin;
    arena=false;locked=-1;shots.clear();mobs.clear();effects.clear();
}
void Game::engage(int site){
    quitEncounter();run.site=site;
    run.parcel=chart(land()).sites[site];
    auto trial=chart(land()).trials[site];
    veil=charm(4);
    run.fieldTime=2.6f;
    arena=site==Throne;
    if(trial==Trial::Reliquary)run.dial.prepare(land(),site);
    else startRound();
    if(arena){
        cue("roar");shake=.33f;locked=0;message(legend(land()).danger,4.1f);
    }else{
        cue(captain(site)||site==Secret?"roar":"warning");
        message(trialHint(trial),2.8f);
    }
}
void Game::addMarine(Role role,V3 p,int number){
    Fighter f;
    f.role=role;f.aspect=land();f.number=number;f.p=f.home=p;f.dir=unit(hero.p-p);
    if(length(f.dir)<.1f)f.dir={0,0,1};
    f.cool=.64f+number*.38f;f.alert=true;
    f.kind=Kind::Guard;
    float hp=196,resist=88;
    switch(role){
    case Role::Lancer:hp=230;resist=93;break;
    case Role::Fencer:hp=185;resist=72;break;
    case Role::Bulwark:hp=292;resist=147;f.kind=Kind::Brute;break;
    case Role::Seer:hp=164;resist=70;f.kind=Kind::Archer;break;
    case Role::Bellkeeper:hp=210;resist=96;f.kind=Kind::Archer;break;
    case Role::Cannoneer:hp=228;resist=86;f.kind=Kind::Archer;break;
    case Role::Anchor:hp=155;resist=1000;f.kind=Kind::Brute;break;
    case Role::Gun:hp=270;resist=1000;f.kind=Kind::Archer;break;
    case Role::Warden:
        hp=run.site==Secret?1550.f:run.site==FirstWarden?950.f:1170.f;
        f.kind=Kind::Boss;resist=212;break;
    case Role::Beast:hp=2450;resist=312;f.kind=Kind::Boss;break;
    default:break;
    }
    float grade=1.f+.112f*(land()-1);
    hp*=grade*(1+.23f*(save.cycle-1));
    f.cap=f.health=std::round(hp);f.resist=resist+land()*4;
    if(role==Role::Anchor||role==Role::Gun)f.dir={0,0,1};
    mobs.push_back(f);
    wave(p,0xffd98147,f.major()?2.5f:1.25f,.56f);
}
void Game::startRound(){
    mobs.clear();locked=-1;shots.clear();run.round++;
    const Chart& map=chart(land());
    const int i=run.site;
    const Trial trial=map.trials[i];
    const V3 origin=map.sites[i];
    const float facing=std::atan2(hero.p.x-origin.x,hero.p.z-origin.z)+circle*.5f;
    auto foe=[&](Role role,float turn,float range=5.6f){
        V3 p=origin+radial(facing+turn)*range;
        if(length(p-hero.p)<3.8f)p=origin-radial(facing+turn)*range;
        addMarine(role,p,int(mobs.size()));
    };
    constexpr Role assault[]={Role::Lancer,Role::Fencer,Role::Bulwark};
    constexpr Role support[]={Role::Seer,Role::Cannoneer,Role::Bellkeeper};
    Role fighter=assault[(i+land()+run.round)%3],ranged=support[(2*i+land()+run.round)%3];
    switch(trial){
    case Trial::Champion:foe(Role::Warden,0,3);break;
    case Trial::Sovereign:foe(Role::Beast,0,3);break;
    case Trial::Watch:
        foe(fighter,-.58f);foe(ranged,.73f);break;
    case Trial::Ordeal:
        foe(run.round==1?Role::Fencer:Role::Bulwark,0);
        foe(run.round==1?Role::Lancer:ranged,1.66f);break;
    case Trial::Siege:
        for(int id=0;id<3;id++)addMarine(Role::Anchor,origin+radial(.72f*land()+id*(circle/3))*7.25f,id);
        foe(fighter,.34f,3.8f);foe(Role::Lancer,-.93f,4.8f);break;
    case Trial::Lanterns:foe(Role::Seer,.8f);foe(Role::Fencer,-.85f);break;
    case Trial::Circuit:foe(Role::Cannoneer,.1f,4.f);foe(fighter,-1.27f);break;
    case Trial::Battery:
        foe(Role::Gun,.97f,7.8f);foe(Role::Gun,-.97f,7.8f);foe(Role::Bulwark,0,2.3f);break;
    case Trial::Reliquary:
        foe(run.round==1?ranged:Role::Bellkeeper,1.04f);foe(fighter,-.65f);break;
    case Trial::Pursuit:
        foe(Role::Bellkeeper,0,7.f);foe(Role::Fencer,-1.35f,4.f);
        if(run.round>1)foe(Role::Lancer,1.4f,4.f);break;
    case Trial::Sentinel:
        foe(Role::Bulwark,-.64f);foe(run.round==1?ranged:Role::Bulwark,.7f);break;
    default:break;
    }
}
void Game::complete(){
    int i=run.site;
    if(i==Throne&&run.rematch){
        quitEncounter();cue("win");
        hero.health=hero.cap;flasks=maxFlasks();
        message(L"回响平息    ·    场中星盘可继续远航",3.2f);return;
    }
    if(i<0||log().done(i))return;
    auto& book=log();bool early=book.opens(0),late=book.opens(1);
    book.cleared|=mark(i);book.seen|=mark(i);
    quitEncounter();refreshPin();
    int reward=(i==Throne?290:i==Secret?210:captain(i)?140:72)+land()*8;
    grant(reward*save.cycle);
    if(i==Secret)hero.cap=float(maxHealth());
    hero.health=std::min(hero.cap,hero.health+hero.cap*(captain(i)||i==Throne?.7f:.235f));
    flasks=std::min(maxFlasks(),flasks+(captain(i)?2:1));
    stamina=maxStamina();rally=rallyLeft=0;
    cue(i==Throne?"win":"seal");
    if(i==Throne){
        message(std::wstring(L"收复灯芯    /    ")+shapeName(land())+L"    ·    "+bindLabel(13)+L" 武库向左借相    ·    场中可换乘",5.2f);
        book.camp=Summit;book.seen|=mark(Summit);
    }else if(!early&&book.opens(0))message(L"通往深湾的桥已亮起   ·   前往中庭灯台",3.8f);
    else if(!late&&book.opens(1))message(L"走过海门灯台   ·   挑战此地海主",3.8f);
    else if(errand(i)){
        std::wstring piece=evidence(land(),i-Petition);
        message(piece+L"   ·   "+(book.errands()==3?std::wstring(L"线索已齐，回初航灯台"):L"心愿线索 "+std::to_wstring(book.errands())+L" / 3"),4.7f);
        if(book.request==1&&run.pin<0){
            if(book.errands()==3)run.pin=Harbour;
            else for(int j=Petition;j<Secret;++j)if(!book.done(j)&&book.allows(j)){run.pin=j;break;}
        }
    }else if(i==Secret)message(L"猎星入手    ·    生命上限 +5    体力上限 +3",3.f);
    else message(L"灯火已亮    ·    恢复生命与药剂",2.f);
    wave(hero.p,0xff8affde,5,.8f);
    particles(hero.p+V3{0,.4f,0},0xffffdc81,43,4.f);
}
void Game::atHarbour(int site){
    auto& book=log();
    book.seen|=mark(site);book.camp=site;
    dirty=true;
    hero.health=hero.cap;flasks=maxFlasks();stamina=maxStamina();inv=1;
    if(site==Summit)message(bindLabel(5)+L"  灯下入梦    ·    回到海主领命那天",3.1f);
    else message(L"灯台已记录    ·    可在航图中直接抵达",2.7f);
    cue("shrine");
}
void Game::atSea(float dt,Input in){
    const auto& map=chart(land());
    int here=map.inside(hero.p);
    if(here>=0&&here!=zone){
        zone=here;areaTime=2.4f;
        if(!(log().seen&mark(here))){
            log().seen|=mark(here);dirty=true;
            if(sanctuary(here))atHarbour(here);
        }
        if(run.pin==here&&(sanctuary(here)||log().done(here)))run.pin=-1;
    }
    if(run.site>=0&&run.site!=here){
        if(extent(hero.p-map.sites[run.site])>radius(run.site)+1.f){
            quitEncounter();message(L"离开了交战区   ·   未完成的挑战会重置",2.f);
        }
    }
    if(here>=0&&run.site<0&&!sanctuary(here)&&!log().done(here)&&
        extent(hero.p-map.sites[here])<radius(here)-1.2f)engage(here);

    if(echo.mail){lettersAtSea(dt,in);return;}
    if(in.use&&hero.state==Act::Idle){
        int near=nearby();
        if(near==17){openDream();return;}
        if(near==16){enter(Mode::VaultDoor);cue("glass");return;}
        if(near==15){enter(Mode::Postcard);cue("glass");return;}
        if(near==14){enter(Mode::Wake);cue("seal");return;}
        if(near==7){enter(Mode::Atlas);cursor=land();dockChoice=chartSelection(cursor);cue("click");return;}
        if(near==8){
            atHarbour(here);enter(Mode::Rest);return;
        }
        if(near==9){enter(Mode::Request);cue("click");return;}
        if(near==10){enter(Mode::Riddle);cue("click");return;}
        if(near==11){
            if(map.trials[run.site]==Trial::Lanterns&&!run.carrying){
                run.carrying=true;cue("pickup");message(L"携带灯火   ·   前往金色光柱",1.5f);
            }else{
                if(++run.step>=lightsNeeded()){complete();return;}
                run.parcel=map.sites[run.site];run.carrying=false;
                wave(hero.p,0xffadffff,3,.42f);cue("level");
            }
        }
    }
    if(run.site<0)return;
    int i=run.site;Trial trial=map.trials[i];
    if(trial==Trial::Reliquary&&!run.challenged)return;
    run.time+=dt;
    if(!runningLights(trial)){
        bool alive=false;
        for(const Fighter& f:mobs)if(f.health>0){alive=true;break;}
        if(!alive){
            if(run.round==1&&(trial==Trial::Watch||trial==Trial::Sentinel||
               trial==Trial::Pursuit||trial==Trial::Ordeal||trial==Trial::Reliquary)){
                startRound();cue("warning");message(L"第二队已到   ·   当心侧翼",1.55f);
            }else {complete();return;}
        }
    }
    // The hazards never require waiting. Their full footprint is drawn
    // before the active frame, including the inner edge of annular effects.
    run.fieldTime-=dt;
    if(run.fieldTime>0||captain(i)||i==Secret||i==Throne)return;
    const bool gauntlet=trial==Trial::Ordeal||runningLights(trial);
    if(!gauntlet&&land()<3)return;
    run.fieldTime=gauntlet?3.55f:6.8f;
    V3 core=map.sites[i],axis=radial(.43f*land()+run.time*.91f);
    if(trial==Trial::Ordeal){
        warned(HazardKind::Beam,core-axis*14,axis,1.28f,28,1.55f,18);
        axis={-axis.z,0,axis.x};warned(HazardKind::Beam,core-axis*14,axis,1.24f,28,2.15f,19);
        return;
    }
    V3 side={-axis.z,0,axis.x};
    switch(land()){
    case 1: // The salt quay is hit by a single falling anchor.
        warned(HazardKind::Pool,hero.p,{},2.27f,0,1.59f,17);break;
    case 2: // A second burning feather falls behind the first.
        warned(HazardKind::Pool,hero.p,{},1.95f,0,1.32f,17);
        warned(HazardKind::Pool,hero.p+axis*3.54f,{},1.95f,0,1.92f,17);break;
    case 3:
        for(int j=-1;j<=1;j++)warned(HazardKind::Pool,core+axis*(4.3f*j),{},2.f,0,1.32f+.33f*(j+1),17,.78f);
        break;
    case 4: // The ice mirrors a line on the far side.
        for(int s:{-1,1})warned(HazardKind::Beam,core-axis*14+side*(s*3.8f),axis,1.48f,28,s<0?1.23f:1.98f,18);
        break;
    case 5:
        warned(HazardKind::Beam,core-axis*14,axis,1.77f,28,1.45f,20,.65f);break;
    case 6:
        for(int s:{-1,1}){
            V3 place=core+axis*(s*8.7f),look=hero.p-place;
            warned(HazardKind::Echo,place,length(look)<.2f?-axis:unit(look),0,0,s<0?1.29f:2.05f,15);
        }
        break;
    case 7:
        warned(HazardKind::Spokes,core,axis,1.17f,15,1.6f,17);break;
    case 8:
        warned(HazardKind::Halo,core,{},6.3f,2.8f,1.23f,17);
        warned(HazardKind::Halo,core,{},9.9f,6.3f,2.03f,18);break;
    }
}
}
