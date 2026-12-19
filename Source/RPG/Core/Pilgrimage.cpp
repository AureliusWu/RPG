#include "Tide.h"
#include <sstream>

namespace tide {
int Game::cost()const{int n=save.stats[0]+save.stats[1]+save.stats[2];return 45+25*n;}
int Game::nearby()const{
    if(cryptActive)return -1;
    if(length(hero.p-boatman)<2.35f)return 6;
    for(int i=0;i<2;i++) if(length(hero.p-beacons[i])<2.45f)return i;
    for(int i=0;i<3;i++) if(!(save.loot&(1<<i))&&length(hero.p-relics[i])<2)return 2+i;
    if(save.seals!=3&&length(hero.p-V3{0,0,-11})<3)return 5;
    return -1;
}
void Game::enter(Mode next){
    mode=next;cursor=0;modeTime=0;buffer=0;
}
void Game::message(const std::wstring& s,float duration){msg=s;msgTime=duration;}
void Game::spawn(){
    mobs.clear();shots.clear();effects.clear();locked=-1;
    auto add=[&](Kind k,float x,float z,float hp,int mark=0){
        if(mark&&(save.seals&mark))return;
        Fighter e;
        e.kind=k;e.home=e.p={x,0,z};e.seal=mark;e.cap=e.health=hp*(1+.28f*(save.cycle-1));
        e.resist=k==Kind::Boss?155.f:k==Kind::Brute?91.f:mark?75.f:48.f;
        e.dir={0,0,1};mobs.push_back(e);
    };
    add(Kind::Guard,.5f,-1.8f,68);
    add(Kind::Guard,-12,1,76);add(Kind::Brute,-25,0,258,1);add(Kind::Guard,-28,-5,78);
    add(Kind::Guard,12,-1,72);add(Kind::Archer,24,-1,190,2);add(Kind::Guard,28,5,90);
    add(Kind::Boss,0,-31,720);
}
void Game::reset(bool newRun){
    if(newRun){bool unlocked=save.unlocked;save={};save.unlocked=unlocked;}
    cryptActive=false;encounter=0;intermission=weaponFlow=0;
    spawn();hasSave=true;hero=Fighter{};
    hero.cap=hero.health=120.f+save.stats[0]*24.f;
    hero.p=beacons[save.checkpoint]+V3{0,0,-1.45f}; eye=hero.p;
    stamina=maxStamina();regen=0;flasks=maxFlasks();spirit=0;inv=1.0f;
    chain=shake=bleed=freeze=msgTime=parryGlow=steps=0;combo=0;
    arena=false;dirty=true;zone=save.checkpoint?3:0;areaTime=3;
    hero.phase=save.ivory?2:1;
    enter(Mode::Run);
    if(save.won) enter(Mode::Victory);
    else if(save.quest==2) enter(Mode::Offering);
    else if(((save.seals&1)&&!(save.choice&3))||((save.seals&2)&&!(save.choice&12)))enter(Mode::Choose);
}
std::string Game::serialize()const{
    std::ostringstream s;
    s<<"ASH4 "<<save.cycle<<' '<<save.seals<<' '<<save.choice<<' '<<save.checkpoint<<' '<<save.purse<<' '<<save.lost
      <<' '<<save.deaths<<' '<<save.loot<<' '<<save.kills<<' '<<save.stats[0]<<' '<<save.stats[1]<<' '<<save.stats[2]
      <<' '<<save.grave.x<<' '<<save.grave.z<<' '<<save.seconds<<' '<<save.won<<' '<<volume
      <<' '<<save.vow<<' '<<save.unlocked<<' '<<save.ivory<<' '<<save.quest<<' '<<save.weapon;
    return s.str();
}
bool Game::restore(const std::string& data){
    std::istringstream s(data);std::string tag;Profile p;float vol=0;
    if(!(s>>tag>>p.cycle>>p.seals>>p.choice>>p.checkpoint>>p.purse>>p.lost>>p.deaths>>p.loot>>p.kills
        >>p.stats[0]>>p.stats[1]>>p.stats[2]>>p.grave.x>>p.grave.z>>p.seconds>>p.won>>vol)||(tag!="ASH3"&&tag!="ASH4"))return false;
    if(!(s>>p.vow>>p.unlocked>>p.ivory))return false;
    if(tag=="ASH4"&&!(s>>p.quest>>p.weapon))return false;
    if(p.weapon<0||p.weapon>2||(p.weapon&&!(p.weapon&p.seals))||
        p.quest<0||p.quest>4||(p.quest>1&&p.seals==0))return false;
    if(p.cycle<1||p.cycle>10000||p.seals<0||p.seals>3||p.checkpoint<0||p.checkpoint>1||
        (p.checkpoint&&p.seals!=3)||p.purse<0||p.lost<0||p.seconds<0||vol<0||vol>1)return false;
    if(p.choice<0||p.choice>15||(p.choice&3)==3||(p.choice&12)==12||
        ((p.choice&3)&&!(p.seals&1))||((p.choice&12)&&!(p.seals&2))||p.loot<0||p.loot>7||
        p.deaths<0||p.kills<0||(p.won&&p.seals!=3)||(p.ivory&&!p.unlocked)||
        std::abs(p.grave.x)>32||std::abs(p.grave.z)>40||p.purse>100000000||p.lost>100000000)return false;
    for(int v:p.stats)if(v<0||v>8)return false;
    save=p;volume=vol;hasSave=true;return true;
}
int Game::rows()const{
    switch(mode){
    case Mode::Title:return hasSave?4:3;
    case Mode::Arsenal:return 3;
    case Mode::Journal:return 1;
    case Mode::Offering:return 2;
    case Mode::Ferry:return save.seals&&save.quest==1?2:1;
    case Mode::Rest:return save.unlocked?6:5;
    case Mode::Pause:return 4;
    case Mode::Choose:case Mode::Confirm:case Mode::Victory:return 2;
    case Mode::Fallen:case Mode::Guide:return 1;
    default:return 0;
    }
}
int Game::hover(float x,float y)const{
    if(mode==Mode::Journal)return x>=600&&x<=1000&&y>=795&&y<=855?0:-1;
    if(mode==Mode::Ferry||mode==Mode::Offering||mode==Mode::Arsenal){
        float top=mode==Mode::Arsenal?295.f:492.f;
        float jump=mode==Mode::Arsenal?135.f:94.f;
        if(x<405||x>1195||y<top||y>=top+rows()*jump)return -1;
        return int((y-top)/jump);
    }
    bool title=mode==Mode::Title;
    float dx=x-(title?126.f:600.f);
    float top=title?397.f:mode==Mode::Guide?748.f:mode==Mode::Fallen?581.f:mode==Mode::Victory?540.f:mode==Mode::Choose?423.f:mode==Mode::Confirm?460.f:336.f;
    float stride=mode==Mode::Choose?100.f:65.f;
    if(dx<0||dx>menuWidth||y<top||y>=top+rows()*stride)return -1;
    return int((y-top)/stride);
}
void Game::menu(Input in){
    if(mode==Mode::Journal||mode==Mode::Arsenal||mode==Mode::Ferry||mode==Mode::Offering){specialMenu(in);return;}
    if(mode==Mode::Fallen&&modeTime<1.f)return;
    int h=hover(in.x,in.y),n=rows();
    int old=cursor;
    if((in.mouseMoved||in.click)&&h>=0) cursor=h;
    if(in.down)cursor=(cursor+1)%n;
    if(in.up)cursor=(cursor+n-1)%n;
    if(old!=cursor)cue("click");
    bool choose=in.accept||in.use||(in.click&&h>=0);
    if(in.back&&mode==Mode::Pause){enter(Mode::Run);return;}
    if(in.back&&mode==Mode::Rest){enter(Mode::Run);return;}
    if(mode==Mode::Guide&&(in.back||choose||in.help)){enter(previous);return;}
    if(in.back&&mode==Mode::Confirm){enter(Mode::Title);return;}
    if(mode==Mode::Pause&&cursor==2&&(choose||in.left||in.right)){
        volume=std::round(volume*10.f+(in.left?-1:1))/10.f;
        if(volume>1)volume=0;else if(volume<0)volume=1;
        cue("click");dirty=true;return;
    }
    if(!choose)return;
    cue("click");
    switch(mode){
    case Mode::Title:
        if(cursor==0){reset(!hasSave);cue("start");}
        else if(cursor==n-1)quit=true;
        else if(cursor==n-2){previous=mode;enter(Mode::Guide);}
        else enter(Mode::Confirm);
        break;
    case Mode::Confirm:if(cursor==0)enter(Mode::Title);else{reset(true);cue("start");}break;
    case Mode::Pause:
        if(cursor==0)enter(Mode::Run);
        else if(cursor==1){previous=mode;enter(Mode::Guide);}
        else if(cursor==3){dirty=true;enter(Mode::Title);}
        break;
    case Mode::Rest:
        if(cursor==3)enter(Mode::Run);
        else if(cursor==4){
            save.vow=!save.vow;dirty=true;cue("seal");
            message(save.vow?L"燃命誓约已生效":L"燃命誓约已解除");
        }
        else if(cursor==5){
            save.ivory=!save.ivory;hero.phase=save.ivory?2:1;dirty=true;cue("level");
            message(save.ivory?L"披风已换为月白":L"披风已换为绯红");
        }
        else if(save.stats[cursor]>=8)message(L"此项已达上限");
        else if(save.purse<cost())message(L"余烬不足，再去狩猎吧");
        else{
            save.purse-=cost();save.stats[cursor]++;
            hero.health=hero.cap=120.f+save.stats[0]*24.f;
            stamina=maxStamina();cue("level");dirty=true;message(L"刻印已加深",1.4f);
        }
        break;
    case Mode::Choose:{
        bool west=(save.seals&1)&&!(save.choice&3);
        save.choice|=(west?1:4)<<cursor;
        cue("level");dirty=true;enter(Mode::Run);
        message(std::wstring(west?L"霜墓重锤":L"烬羽双刀")+L"已解锁   ·   B 换装   /   M 绘卷",3.7f);
        break;}
    case Mode::Fallen:reset(false);cue("shrine");break;
    case Mode::Victory:
        if(cursor==0){
            int cycle=save.cycle+1;auto stats=save.stats;bool unlocked=save.unlocked;
            save={};save.cycle=cycle;save.stats=stats;save.unlocked=unlocked;save.ivory=unlocked;
            reset(false);cue("start");
        }
        else enter(Mode::Title);
        break;
    default:break;
    }
}
void Game::update(float dt,Input in){
    sounds.clear();
    if(in.pad)gamepad=true;
    else if(in.attack||in.heavy||in.roll||in.parry||in.heal||in.skill||in.back||in.use||in.lock||
        in.up||in.down||in.left||in.right||in.accept||in.journal||in.armory||in.help||in.mouseMoved||
        in.click||length(in.move)>.02f)gamepad=false;
    dt=std::clamp(dt,0.f,.1f);clock+=dt;modeTime+=dt;msgTime-=dt;
    if(!playing()){menu(in);return;}
    if(in.back){enter(Mode::Pause);return;}
    if(in.journal){enter(Mode::Journal);cue("click");return;}
    if(in.armory){
        if(hero.state!=Act::Idle){message(L"请先收招，再切换武器",1.3f);return;}
        enter(Mode::Arsenal);cursor=save.weapon;cue("click");return;
    }
    if(in.help){previous=Mode::Pause;enter(Mode::Guide);return;}
    int count=std::max(1,int(std::ceil(dt*100)));
    for(int i=0;i<count&&playing();i++){
        step(dt/count,in);
        V3 d=in.move;in={};in.move=d;
    }
}
}
