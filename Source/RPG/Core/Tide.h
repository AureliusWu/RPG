#pragma once
#include "../Art/Scene.h"
#include <string>
#include <array>

namespace tide {
enum class Mode { Title, Run, Rest, Choose, Pause, Guide, Fallen, Victory, Confirm, Journal, Ferry, Offering, Arsenal };
struct Input {
    V3 move{};
    bool attack=false, heavy=false, roll=false, parry=false, skill=false, heal=false;
    bool use=false, back=false, lock=false, up=false,down=false,accept=false;
    bool left=false,right=false,click=false,mouseMoved=false,help=false;
    float x=-1,y=-1;
    bool journal=false,armory=false,pad=false;
};
struct Fighter {
    Kind kind=Kind::Hero;
    V3 p{},home{},dir={0,0,-1};
    Act state=Act::Idle;
    float elapsed=0,duration=1,health=120,cap=120,stagger=0,resist=60,cool=0,flash=0,moving=0;
    int variant=0,phase=1,turn=0,seal=0;
    bool alert=false,hit=false,broken=false;
    float pct()const{return std::min(1.f,elapsed/duration);}
    void act(Act a,float d){state=a;elapsed=0;duration=d;hit=false;moving=0;}
};
struct Shot { V3 p,velocity; float life; int damage; bool friendly; };
struct Effect { V3 p,velocity; float age,life,size; Color color; int type; int number; };
struct Profile {
    int cycle=1,seals=0,choice=0,checkpoint=0,purse=0,lost=0,deaths=0,loot=0,kills=0;
    std::array<int,3> stats{};
    V3 grave{};
    float seconds=0;
    bool won=false,vow=false,unlocked=false,ivory=false;
    int quest=0,weapon=0;
};
struct Game {
    Mode mode=Mode::Title,previous=Mode::Title;
    Profile save{};
    Fighter hero;
    std::vector<Fighter> mobs;
    std::vector<Shot> shots;
    std::vector<Effect> effects;
    std::vector<std::string> sounds;
    int cursor=0,flasks=3,locked=-1,combo=0;
    float stamina=100,regen=0,spirit=0,inv=0,chain=0,shake=0,freeze=0,bleed=0,steps=0;
    float clock=0,worldTime=0,modeTime=0,msgTime=0,areaTime=0,volume=.75f;
    float buffer=0,parryGlow=0;
    Act queued=Act::Idle;
    V3 eye{},rollDir{};
    std::wstring msg;
    bool hasSave=false,dirty=false,quit=false,arena=false,gamepad=false;
    int zone=0;
    int cost()const;
    bool cryptActive=false;
    int encounter=0;
    float intermission=0,weaponFlow=0;
    int maxFlasks()const{return 3+((save.loot&1)?1:0)+(save.quest==3?1:0);}
    bool armed(int index)const{return index==0||(save.seals&index)!=0;}
    void ferry();
    void challenge();
    void leaveCrypt();
    void cryptStep(float dt);
    void specialMenu(Input in);
    void equip(int index);
    void blastFins(V3 dir);
    float maxStamina()const{return 100.f+save.stats[2]*16.f;}
    int nearby()const;
    int rows()const;
    int hover(float x,float y)const;
    bool perk(int bit)const{return (save.choice&bit)!=0;}
    bool playing()const{return mode==Mode::Run;}
    void enter(Mode next);
    void message(const std::wstring& s,float duration=2.5f);
    void cue(const char* id){sounds.emplace_back(id);}
    void update(float dt,Input in);
    void menu(Input in);
    void reset(bool newRun);
    void spawn();
    void step(float dt,Input in);
    void control(float dt,Input in);
    void think(Fighter& foe,float dt);
    void move(Fighter& f,V3 delta);
    void hurt(Fighter* source,int damage,V3 from,bool blockable);
    void strike(Fighter& f,float damage,float poise,V3 dir);
    void swing();
    void particles(V3 p,Color color,int count,float speed);
    void wave(V3 p,Color color,float radius,float life);
    std::string serialize()const;
    bool restore(const std::string& data);
};
constexpr V3 relics[]={{-29,0,-5},{29,0,5},{5,0,-7}};
constexpr V3 beacons[]={{0,0,8},{0,0,-16}};
constexpr V3 boatman={-5,0,6},landing={0,0,64};
constexpr const wchar_t* weapons[]={L"归钟长剑",L"霜墓重锤",L"烬羽双刀"};
constexpr float menuWidth=400.f;
V3 cameraTarget(const Game& g);
float cameraScale(const Game& g);
void buildFrame(const Game& g,Mesh& out);
}
