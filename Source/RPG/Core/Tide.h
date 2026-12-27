#pragma once
#include "Lanterns.h"
#include "Practice.h"
#include "NightRail.h"
#include "FirstBell.h"
#include "SecondChance.h"
#include "TideScore.h"
#include <string>
#include <array>

namespace tide {
enum class LampPath { None, Here, Busy, Bridge, Blocked, Clear };
enum class Mode { Title, Run, Rest, Choose, Pause, Guide, Fallen, Victory, Confirm, Journal, Ferry, Offering, Arsenal, Atlas, Request, Riddle, Relics, Log, Cycle, Wake, Waybill, Passage, Letter, Coda, Dusk, Station, Ledger, Postcard, Controls, Charter, Wreck, Refit, Landfall, Pilot, VaultDoor, Survey, Reward, Runes, School, Interlude, Report, NightChart, NightRest, NightResult, NightChoice, NightHelp, Deck, Cabinet, Order, Manifest, Faces, Memory, TownPlan, Abandon, Repeat, Verdict, Timetable, TrainDoor, RailGuide, RailPause, Derail, Transfer, Stamp };
struct Input {
    V3 move{};
    bool attack=false, heavy=false, roll=false, parry=false, skill=false, heal=false;
    bool use=false, back=false, lock=false, up=false,down=false,accept=false;
    bool left=false,right=false,click=false,mouseMoved=false,help=false;
    float x=-1,y=-1;
    bool journal=false,armory=false,pad=false;
    int keyCode=-1,padCode=-1;
    bool rightClick=false,switchArm=false;
};
inline constexpr std::array<int,15> usualKeys={22,18,0,3,9,10,28,26,16,17,4,27,12,1,5};
inline constexpr std::array<int,11> usualPad={0,1,2,3,4,5,6,7,8,9,10};
inline constexpr int ControlsRows=18;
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
    bool lord()const{return role==Role::Regent||role==Role::Beast||role==Role::Mariner||role==Role::Double||role==Role::Cantor||role==Role::Whale;}
    bool major()const{return lord()||role==Role::Warden||role==Role::WardenBell;}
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
    BellBook bells{};
    Charts charts{};
    Scraps scraps{};
    Keepsake vigil{};
    House house{};
    Tickets tickets{};
    std::array<DreamPage,SeaCount> past{};
    int aspect=0;
    bool ownsAspect(int id)const{
        return id==0||(id>=1&&id<=SeaCount&&trip.islands[id-1].won());
    }
    bool won=false,vow=false,unlocked=false,ivory=false;
    int quest=0,weapon=0,reserve=-1;
    bool ownsArm(int id)const{
        return id==0||(id>0&&id<=2&&(seals&id)!=0)||(id>=3&&id<=4&&(bells.gifts&mark(id-3)));
    }
};
struct Game {
    Mode mode=Mode::Title,previous=Mode::Title;
    Profile save{};
    Practice school{};
    NightWatch watch{};
    Aboard houseboat{};
    Companion pet{};
    Borrow borrow{};
    OldDream dream{};
    Train train{};
    bool riding()const{return bool(train.ground);}
    bool railMenu()const{return mode>=Mode::Timetable&&mode<=Mode::Stamp;}
    bool lineKnown(int line)const;
    bool checkLine(int destination);
    bool blessing(int id)const;
    Stubs& ticket(){return save.tickets.lines[train.line];}
    const Stubs& ticket()const{return save.tickets.lines[train.line];}
    int railRows()const;
    int railHit(float x,float y)const;
    void chooseTrain(int line,bool depart);
    void board(int stop,int coach);
    void startCar(int n);
    void leaveTrain(bool arrive=false);
    void railInput(Input in);
    void railMode(float dt,Input in);
    void crossTrains();
    void switchRail(float dt,Input in);
    void railRoute(float dt);
    void carFight(float dt);
    void carClear();
    void nextBlock();
    void crash();
    void looseCargo();
    void passingBeam(float dt);
    void driverAI(Fighter& f,float dt);
    void dispatchOrder(const Fighter& driver);
    void hitBrake(bool heavy);
    void fare();
    std::wstring freightHint()const;
    std::wstring railHint()const;
    FirstBell film{};
    SecondChance review{};
    bool actionInput()const{return playing()||review.trial();}
    const Game& visible()const{return review.scene(*this);}
    void advance(float dt,Input in);
    void beginVoyage(bool fresh);
    bool filmStep(float dt,const Input& in);
    bool dreaming()const{return bool(dream.coast);}
    bool mirrorHere()const{return !dreaming()&&frontier()&&!below()&&!inVault()&&!afloat()&&!watching()&&seaSite()==Summit&&run.site<0;}
    const OldTown& town()const{return oldTown(land());}
    const Recollection& tale()const{return recollection(land());}
    const DreamPage& past()const{return save.past[std::max(0,land()-1)];}
    DreamPage& past(){return save.past[std::max(0,land()-1)];}
    V3 dreamCentre()const{return town().sites[std::max(dream.room,0)];}
    int dreamGoal()const;
    V3 dreamPath()const;
    std::wstring dreamHint()const;
    std::wstring dreamHow(int step=0)const;
    int dreamRows()const;
    int dreamHit(float x,float y)const;
    void dreamMenu(Input in);
    void openDream();
    void leaveDream();
    void replayDream(int room);
    void approach(int room);
    void remember(int room);
    void dreamStep(float dt,Input in);
    bool dreamFloor(V3 p)const;
    MemoryGate impressionGate()const;
    bool cooperate()const;
    void dreamTouch(const Impression& hit,int swallowed);
    void nextLock();
    void levy(float dt);
    bool sealed(const Fighter& f)const;

    int shapeHit(float x,float y)const;
    void shapeMenu(Input in);
    void tryShape(int id);
    void become(int id);
    void shed();
    void wearTick(float dt);
    void imprint(const Impression& hit);
    void shapeSwing();
    V3 aimAt(float range)const;
    bool aboard()const{return mode>=Mode::Deck&&mode<=Mode::Manifest;}
    int shoreScene()const{return below()?SeaCount+1+save.bells.place:land();}
    void boardHome();
    void homeUpdate(float dt,Input in);
    int homeHit(float x,float y)const;
    int homeRows()const;
    int orderCost()const;
    bool canOrder()const;
    bool attend()const;
    void invite(int id);
    void helpPet(Pet signal);
    void petStep(float dt);
    float petRadius()const;
    bool watching()const{return bool(watch.home);}
    bool onDuty()const{return watching()&&mode!=Mode::NightChart;}
    void openWatch();
    void leaveWatch();
    void prepareWatch(int chapter);
    void watchMenu(Input in);
    int watchHover(float x,float y)const;
    int watchRows()const;
    void watchRound(int round,bool retry=false);
    void watchPatrol(int kind);
    void watchTarget();
    void watchStep(float dt,Input in);
    void watchSwing();
    void watchDeflect();
    void watchDefense(float dt);
    void watchWeather(float dt);
    void watchFinish(bool success);
    void whaleAI(Fighter& f,float dt);
    void unmoor();
    bool tangled(const Fighter& f)const{return watching()&&f.role==Role::Whale&&watch.wards>0;}
    void lightWatch(int choice);
    int bookPage=0;
    int logSheet=-1,logRow=0;
    bool readDirectory(Input in);
    bool practicing()const{return bool(school.bookmark);}
    void openSchool();
    void closeSchool();
    void beginDrill(int index);
    void drillWave();
    void endDrill(bool win);
    void drillTick(float dt,Input in);
    void drillMenu(Input in);
    int drillHit(float x,float y)const;
    std::wstring drillHint(int index)const;
    void readBook(Input in);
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
    bool changedArms=false;
    int zone=0;
    Expedition run{};
    bool viewingWish()const{return mode==Mode::Request&&run.pavilion>=0&&frontier();}
    Resonance echo{};
    Delve delve{};
    Residue resonance{};
    bool inVault()const{return save.scraps.inside!=0;}
    bool vaultMenuOpen()const{return mode>=Mode::VaultDoor&&mode<=Mode::Runes;}
    const Grotto& cave()const{return grotto(land());}
    const Rubbing& carved()const{return save.scraps.vaults[std::max(land()-1,0)];}
    Rubbing& carved(){return save.scraps.vaults[std::max(land()-1,0)];}
    V3 siteCentre()const{return dreaming()?dreamCentre():inVault()?cave().rooms[std::max(0,delve.room)].spot():chart(land()).sites[std::max(0,run.site)];}
    int vaultRows()const;
    int vaultHit(float x,float y)const;
    void vaultMenu(Input in);
    void descend();
    void leaveCave();
    void underfoot(float dt,Input& in);
    void carve(int i);
    void enterShelf(int i);
    void cliffFight(float dt,Input in);
    bool tether(int from,int dest);
    int tetherEnd()const;
    int vaultGoal()const;
    V3 vaultMark()const;
    V3 glyph(int i)const;
    int glyphCount()const;
    std::wstring nextGoal()const;
    std::wstring cliffPrompt()const;
    bool cliffFloor(const Fighter& f,V3 p)const;
    void releaseRune(float& power,float& radius);
    void runeStep(float dt);
    Tender boat{};
    bool afloat()const{return boat.active;}
    bool boatMenuOpen()const{return mode>=Mode::Charter&&mode<=Mode::Pilot;}
    int boatRows()const;
    int boatHit(float x,float y)const;
    void boatMenu(Input in);
    void offerCrossing(int id);
    void startLeg(int leg);
    void endLeg();
    void returnToPier(bool arrived);
    void helm(float dt,Input in);
    void flotilla(float dt);
    void breakwater(float dt);
    void cannon(float dt,Input in);
    void shipHit(float damage,V3 point);
    void sink(int index,float damage,V3 from);
    void spawnBoats(int wave);
    void mist(V3 p,Color color,float radius,float duration,V3 v={});
    void swell(V3 p,V3 dir,float radius,float span,float delay,float damage,int kind);
    void bolt(V3 p,V3 to,float speed,float damage,int type=0);
    void rigDeck();
    void seaWeather(float dt);
    void salvage(float dt);
    void helmRing();
    void changeSail(int direction);
    void bankWindfall(int option);
    float musicVolume=.75f,effectsVolume=1.f;
    std::array<int,15> keys=usualKeys;
    std::array<int,11> pads=usualPad;
    int assigning=-1;
    bool bindingPad=false,confirmDefaults=false;
    std::wstring controlTip;
    void bindPress(Input& in,int code)const;
    void controlsMenu(Input in);
    int controlsHit(float x,float y)const;
    std::wstring binding(int action,bool pad)const;
    std::wstring bindLabel(int action)const{return binding(action,gamepad);}
    std::wstring footGuide()const;
    std::wstring directionKeys()const;
    bool below()const{return save.bells.place>=0&&!watching()&&!riding();}
    int stage()const{return riding()?RailStage:dreaming()?DreamStage:aboard()?HomeStage:watching()?WatchStage:afloat()?WaterStage:inVault()?VaultStage:below()?SeaCount+1+save.bells.place:land();}
    int scenery()const{return riding()?RailScenery+train.line:dreaming()?DreamScenery+land()-1:aboard()?HomeScenery:watching()?WatchScenery+watch.chapter:afloat()?WaterStage+boat.route:inVault()?WaterStage+CourseCount+land()-1:stage();}
    int saltChoice()const{return save.trip.islands[0].request;}
    int passageKey()const{
        int key=saltChoice();
        for(int i=0;i<3;i++)if(save.bells.vows[i]==2)key|=mark(2+i);
        return key;
    }
    const Reach& reachMap()const{return reach(save.bells.place);}
    PierRecord& sheet(){return save.bells.maps[std::max(save.bells.place,0)];}
    const PierRecord& sheet()const{return save.bells.maps[std::max(save.bells.place,0)];}
    int pier()const{return reachMap().locate(hero.p);}
    V3 center()const{return reachMap().ports[std::max(0,echo.active)].pos();}
    bool ashHere()const{return !riding()&&!dreaming()&&save.lost>0&&save.scraps.ashes==save.scraps.inside&&save.bells.ashes==save.bells.place&&land()==save.trip.graveSea;}
    bool canDepart()const{return (sheet().done&reachMap().required)==reachMap().required;}
    bool bellMenuOpen()const{return mode>=Mode::Wake&&mode<=Mode::Postcard;}
    void sailTo(int area);
    void meetShip();
    void belowStep(float dt,Input in);
    bool wharfOpen(const Fighter& f,V3 p)const;
    void bellMenu(Input in);
    int bellRows()const;
    int bellHit(float x,float y)const;
    void ringBell();
    int bellGoal()const;
    int nextPier(int start,int goal)const;
    bool changeNeeded(int start,int to)const;
    V3 routeMark()const;
    std::wstring objective()const;
    std::wstring bellPrompt()const;
    void pierClear(int id);
    void castOff();
    void bellFight(int i,bool again=false);
    void deploy();
    void bellTrial(float dt,Input in);
    void finishFight();
    void bellAI(Fighter& e,float dt);
    void bellBlow(Fighter& e);
    void bellBait(Fighter& e);
    void bellFoe(Role role,int line,int pos);
    void note(const std::wstring& t);
    bool sideDial(int id)const;
    bool wantTide()const;
    V3 bellTarget()const;
    int stationCount()const;
    int noteAt(int step)const;
    V3 notePos(int note)const;
    V3 clockTarget()const;
    void startClockwork();
    void echoMark(V3 where,float delay,float radius,int kind);
    void strikingClock(float dt);
    bool tryNote();
    void cityPulse(float dt);
    void cityConductor(float dt);
    void echoSwing();
    void beginFarewell(int path);
    void farewellTick(float dt,Input in);
    V3 farewellTarget()const;
    void finishStory();
    void finishLetter(int who);
    void openLedger();
    void readPostcard(int index);
    bool mailOpen()const{return frontier()&&save.trip.aftermath&&save.bells.defeated(Breakwater);}
    int mailCount()const{return 4+(land()-1)%3;}
    V3 mailPoint()const;
    void lettersAtSea(float dt,Input in);
    bool tryStation(int port);
    void ledgerOffer(int passenger);
    void chooseLetter(int choice);
    void openPassage();
    int dockChoice=0;
    int slot=0,slotRequest=-1;
    bool slotDamaged=false;
    std::wstring slotNote;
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
    LampPath lampPath(int to)const;
    std::wstring lampHint(int to)const;
    void followLights(int to);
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
    int skillCost()const{return (charm(7)?80:100)-(save.bells.craft==7?10:0);}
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
    int maxFlasks()const{return 3+int(dreaming()&&past().remembers(3))+(save.bells.craft==4?1:0)+((save.loot&1)?1:0)+(save.quest==3?1:0);}
    bool armed(int index)const{return save.ownsArm(index);}
    // Reserve goes in the profile. Buffered input and counter windows never do.
    struct Edge {
        float request=0,offer=0,primed=0,flash=0;
        bool special=false;
    } exchange;
    bool paired()const;
    int reserveArm()const;
    void setReserve(int id);
    void offerEdge();
    void changeArm(float dt);
    void armoryMenu(Input in);
    int armoryHit(float x,float y)const;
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
    bool playing()const{return mode==Mode::Run||mode==Mode::Deck;}
    int soundtrack()const{
        if(!save.trip.music||mode==Mode::Title)return score::Coast;
        if(film.active)return score::Swell;
        if(riding())return arena?score::Duel:train.stop%2?score::Spire:score::Swell;
        if(dreaming())return arena?score::Duel:land()%2?score::Spire:score::Shore;
        if(aboard())return houseboat.radio?houseboat.radio:score::Shore;
        if(afloat())return boat.now().lord()?score::Duel:score::Swell;
        if(inVault())return arena?score::Duel:land()%2?score::Harbor:score::Spire;
        if(watching())return score::Watch;
        if(!below()){
            if(duelMusic())return score::Duel;
            // Let wind, waves and footfalls carry the exposed stretches.
            bool hearth=frontier()?sanctuary(seaSite()):hero.p.z>3.f&&std::abs(hero.p.x)<10.f;
            return hearth&&!practicing()?score::Shore:score::Coast;
        }
        if(arena&&save.bells.place==Breakwater)return score::Duel;
        return save.bells.place<Belfry?score::Harbor:score::Spire;
    }
    bool duelMusic()const{return save.trip.music&&playing()&&(arena||echo.active>=0||captain(run.site)||run.site==Secret);}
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
    void strike(Fighter& f,float damage,float poise,V3 dir,bool companion=false);
    void swing();
    void particles(V3 p,Color color,int count,float speed);
    void wave(V3 p,Color color,float radius,float life);
    std::string serialize()const;
    bool restore(const std::string& data);
};
constexpr V3 relics[]={{-29,0,-5},{29,0,5},{5,0,-7}};
constexpr V3 beacons[]={{0,0,8},{0,0,-16}};
constexpr V3 boatman={-5,0,6},landing={0,0,64};
constexpr const wchar_t* weapons[]={L"归钟长剑",L"霜墓重锤",L"烬羽双刀",L"引潮枪",L"折帆刃"};
constexpr float menuWidth=400.f;
constexpr float pauseRow(int i){return 298.f+54.f*i;}
V3 cameraTarget(const Game& g);
float cameraScale(const Game& g);
V3 cameraOffset(const Game& g);
void buildFrame(const Game& g,Mesh& out,Mesh* foreground=nullptr);
void buildStatic(int land,Mesh& out);
void seascape(int land,Mesh& out);
void seaEffects(const Game& g,Mesh& m);
void marineModel(Mesh& m,const Fighter& f,const Game& g);
void attackSign(Mesh& m,const Fighter& f,const Game& g);
bool hazardCovers(const Hazard& h,V3 p);
constexpr const wchar_t* voyageFile=L"bell-01.sav";
}
