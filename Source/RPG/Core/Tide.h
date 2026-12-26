#pragma once
#include "Seas.h"
#include <string>
#include <array>

namespace tide {
enum class Mode { Title, Run, Rest, Choose, Pause, Guide, Fallen, Victory, Confirm, Journal, Ferry, Offering, Arsenal, Atlas, Request, Riddle, Relics, Log, Cycle };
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
    Role role=Role::Normal;
    Pattern pattern=Pattern::Slash;
    int aspect=0,number=0;
    V3 aim{};
    float shield=0,shift=0;
    bool lord()const{return role==Role::Regent||role==Role::Beast;}
    bool major()const{return lord()||role==Role::Warden;}
    bool structure()const{return role==Role::Gun||role==Role::Anchor;}
    float pct()const{return std::min(1.f,elapsed/duration);}
    void act(Act a,float d){state=a;elapsed=0;duration=d;hit=false;moving=0;}
};
struct Shot { V3 p,velocity; float life; int damage; bool friendly; };
struct Effect { V3 p,velocity; float age,life,size; Color color; int type; int number; };
struct Profile {
    int cycle=1,seals=0,choice=0,checkpoint=0,purse=0,lost=0,deaths=0,loot=0,kills=0;
    std::array<int,3> stats{};
    V3 grave{};
    double seconds=0;
    Journey trip{};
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
    std::wstring msg,lesson;
    bool hasSave=false,dirty=false,quit=false,arena=false,gamepad=false;
    int zone=0;
    Expedition run{};
    int dockChoice=0;
    float charmTime=0,saveClock=0,dodgeGlow=0,rally=0,rallyLeft=0;
    bool veil=false;
    int land()const{return save.trip.sea;}
    const TravelLog& log()const{return save.trip.islands[std::max(0,land()-1)];}
    TravelLog& log(){return save.trip.islands[std::max(0,land()-1)];}
    bool charm(int i)const{return save.trip.charm==i;}
    bool seaComplete()const{return save.trip.lamps()==SeaCount;}
    bool frontier()const{return land()!=0;}
    int seaSite()const;
    V3 homePoint()const;
    int recommend()const;
    int guideStep(int goal)const;
    bool bearing(V3& target)const;
    std::wstring task()const;
    bool navigating()const;
    void chartMenu(Input in);
    int chartRows()const;
    int chartHover(float x,float y)const;
    void embark(int sea,int camp);
    void challengeAgain(int sea);
    void atSea(float dt,Input in);
    bool inBounds(const Fighter& f,V3 point)const;
    void engage(int site);
    void startRound();
    void complete();
    void quitEncounter();
    void grant(int amount);
    void atHarbour(int site);
    void addMarine(Role role,V3 pos,int number);
    void marineAI(Fighter& enemy,float dt);
    void attackPattern(Fighter& enemy);
    void seaChange(Fighter& enemy);
    void warned(HazardKind kind,V3 p,V3 axis,float radius,float span,float delay,int damage,float linger=0);
    void hazards(float dt);
    void breakWave(V3 origin,int count,float speed,int damage,float offset=0);
    int skillCost()const{return charm(7)?80:100;}
    int maxHealth()const{return 120+save.stats[0]*24+save.trip.stars()*5;}
    V3 lightPoint()const;
    int lightsNeeded()const;
    bool shrineReady(int i)const;
    int chartSelection(int sea)const;
    void refreshPin();
    bool isMarked(int i)const;
    void claimQuest(int ending);
    int wishLight(int i)const;
    void collectWishes();
    void challengeRiddle();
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
    float maxStamina()const{return 100.f+save.stats[2]*16.f+3.f*save.trip.stars();}
    int nearby()const;
    int rows()const;
    int hover(float x,float y)const;
    bool perk(int bit)const{return (save.choice&bit)!=0;}
    bool playing()const{return mode==Mode::Run;}
    bool duelMusic()const{return save.trip.music&&playing()&&(arena||captain(run.site)||run.site==Secret);}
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
constexpr float pauseRow(int i){return 322.f+58.f*i;}
V3 cameraTarget(const Game& g);
float cameraScale(const Game& g);
void buildFrame(const Game& g,Mesh& out,Mesh* foreground=nullptr);
void buildStatic(int land,Mesh& out);
void seascape(int land,Mesh& out);
void seaEffects(const Game& g,Mesh& m);
void marineModel(Mesh& m,const Fighter& f,const Game& g);
void attackSign(Mesh& m,const Fighter& f);
bool hazardCovers(const Hazard& h,V3 p);
constexpr const wchar_t* voyageFile=L"eight-seas.sav";
}
