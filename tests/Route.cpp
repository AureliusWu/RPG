// Compile this file together with Source/RPG/Core/*.cpp as C++20.
// The route at the bottom plays from the title screen using only Game::update.
#include "../Source/RPG/Core/Tide.h"
#include "../Source/RPG/Core/Proof.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace tide;

[[noreturn]] void fail(const char* assertion, int line)
{
    std::fprintf(stderr, "Route.cpp:%d failed: %s\n", line, assertion);
    std::exit(1);
}
#define VERIFY(test) do { if (!(test)) fail(#test, __LINE__); } while(false)

const Game* recorded=nullptr;
std::vector<proof::Frame> recording;

void tick(Game& g, Input keys = {}, float dt = 1.f / 60)
{
    g.update(dt, keys);
    if(recorded==&g)recording.push_back(proof::Frame::sample(dt,keys,g));
    VERIFY(g.hero.health >= 0 && g.hero.health <= g.hero.cap);
    VERIFY(g.stamina >= 0 && g.stamina <= g.maxStamina());
    VERIFY(g.flasks >= 0 && g.flasks <= g.maxFlasks());
    VERIFY(g.spirit >= 0 && g.spirit <= 100);
    VERIFY(g.locked >= -1 && g.locked < int(g.mobs.size()));
    VERIFY(std::isfinite(g.hero.p.x) && std::isfinite(g.hero.p.z));
}

void wait(Game& g, int frames)
{
    while (frames-- > 0) tick(g);
}

void choose(Game& g, int row)
{
    VERIFY(!g.playing() && row >= 0 && row < g.rows());
    for (int i = 0; i < g.rows() && g.cursor != row; ++i)
        tick(g, {.down=true});
    VERIFY(g.cursor == row);
    tick(g, {.accept=true});
}

void opening(){
    for(int fps:{30,60,120,144})for(int j=0;j<2;j++){
        Game g;g.save.trip.steady=j!=0;
        choose(g,0);
        auto start=g.serialize();
        int taps=0,frames=0;
        while(g.film.active){
            Input in;
            if(j&&g.film.listening())in.use=true;
            tick(g,in,1.f/fps);
            taps+=int(std::count(g.sounds.begin(),g.sounds.end(),"pawl"));
            VERIFY(++frames<=33*fps);
            VERIFY(g.playing()&&g.hero.health==g.hero.cap&&g.save.seconds==0);
        }
        VERIFY(frames>=31*fps&&g.serialize()==start&&taps==(j?6:3));
        Game resume;VERIFY(resume.restore(start));choose(resume,0);VERIFY(!resume.film.active);
        tick(g,{.help=true});tick(g,{.journal=true});VERIFY(g.film.active);
        wait(g,12);tick(g,{.back=true});VERIFY(!g.film.active&&g.mode==Mode::Guide&&g.serialize()==start);
        tick(g,{.back=true});VERIFY(g.mode==Mode::Pause);
    }
    Game a;choose(a,1);tick(a,{.journal=true,.pad=true});
    VERIFY(!a.hasSave&&a.film.active);
    while(a.film.active){
        bool reply=a.film.listening();
        tick(a,{.accept=reply,.pad=true},.091f);
        if(reply)VERIFY(a.film.reply>=0);
    }
    VERIFY(!a.hasSave&&a.mode==Mode::Guide);
    tick(a,{.back=true});choose(a,0);VERIFY(a.film.active);
    tick(a,{.move={1,0,0}});VERIFY(!a.film.active&&a.hero.p.x>0);
}
void menus()
{
    Game g;
    VERIFY(g.mode == Mode::Title && !g.hasSave);
    choose(g, 1);
    VERIFY(g.mode == Mode::Guide);
    tick(g, {.back=true});
    VERIFY(g.mode == Mode::Title);
    choose(g, 0);
    VERIFY(g.hasSave && g.playing() && g.mobs.size() == 8);
    tick(g, {.back=true});
    VERIFY(g.mode == Mode::Pause);
    const double seconds = g.save.seconds;
    const float volume = g.volume;
    choose(g, 2);
    VERIFY(g.volume != volume);
    wait(g, 30);
    VERIFY(g.save.seconds == seconds);
    choose(g, 0);
    tick(g, {.use=true});
    VERIFY(g.mode == Mode::Rest);
    choose(g, 0);
    VERIFY(g.save.stats[0] == 0 && g.save.purse == 0);
    g.save.purse = g.cost();
    choose(g, 0);
    VERIFY(g.save.stats[0] == 1 && g.save.purse == 0 && g.hero.cap > 120);
    choose(g, 3);
    tick(g, {.back=true});
    choose(g, 3);
    VERIFY(g.mode == Mode::Title && g.hasSave);
    choose(g, 1);
    VERIFY(g.mode == Mode::Confirm);
    choose(g, 0);
    VERIFY(g.mode == Mode::Title && g.save.stats[0] == 1);
    choose(g, 1);
    choose(g, 1);
    VERIFY(g.playing() && g.save.stats[0] == 0);
}

void recovery()
{
    Game g;
    choose(g, 0);
    tick(g, {.accept=true});
    VERIFY(g.playing() && !g.film.active);
    g.hero.p = {4,0,5};
    g.save.purse = 123;
    g.inv = 0;
    g.shots.push_back({g.hero.p, {}, 1.f, 200, false});
    tick(g);
    VERIFY(g.mode == Mode::Fallen && g.save.lost == 123 && !g.save.purse);
    VERIFY(g.save.deaths == 1 && g.dirty);
    tick(g, {.accept=true});
    VERIFY(g.mode == Mode::Fallen);
    wait(g, 65);
    choose(g, 0);
    VERIFY(g.playing() && g.hero.health == g.hero.cap && g.save.lost == 123);
    for (int i = 0; i < 90 && g.save.lost; ++i)
        tick(g, {.move = g.save.grave - g.hero.p});
    VERIFY(g.save.purse == 123 && !g.save.lost);
    wait(g, 5);
    VERIFY(g.save.purse == 123);

    Game restored;
    VERIFY(restored.restore(g.serialize()));
    VERIFY(restored.save.deaths == 1 && restored.save.purse == 123);
    VERIFY(!restored.restore("corrupt"));
    VERIFY(!restored.restore(g.serialize().substr(0,14)));
    VERIFY(restored.save.purse == 123);
    choose(restored, 0);
    VERIFY(restored.playing() && restored.save.purse == 123);
}

void oath()
{
    Game g;
    choose(g,0);tick(g,{.use=true});choose(g,4);
    VERIFY(g.save.vow && g.dirty);
    choose(g,3);g.inv=0;
    g.hurt(nullptr,20,g.hero.p,false);
    VERIFY(g.hero.health==90);
    g.strike(g.mobs.front(),900,30,{0,0,-1});
    VERIFY(g.save.purse==48 && g.dirty);
    g.save.seals=3;g.save.choice=5;
    for(auto& sea:g.save.trip.islands){
        sea.cleared=0xbF7E;sea.seen=sea.cleared|mark(Harbour)|mark(Oasis)|mark(Summit);
    }
    g.strike(g.mobs.back(),9999,30,{0,0,-1});
    Game saved;
    VERIFY(saved.restore(g.serialize()) && saved.save.unlocked);
    choose(saved,0);choose(saved,1);choose(saved,1);
    VERIFY(saved.save.ivory && !saved.save.vow && saved.hero.phase==2);
    tick(saved,{.use=true});choose(saved,5);
    VERIFY(!saved.save.ivory && saved.hero.phase==1);
    saved.save.loot=99;
    VERIFY(!g.restore(saved.serialize()));
}

void defense()
{
    Game g;
    choose(g,0);
    g.inv = 0;
    tick(g,{.skill=true});
    VERIFY(g.hero.state == Act::Idle);
    tick(g,{.heal=true});
    VERIFY(g.hero.state == Act::Idle && g.flasks == 3);
    g.shots.push_back({g.hero.p, {0,0,8}, 1, 21, false});
    tick(g,{.parry=true});
    VERIFY(g.hero.health == g.hero.cap && g.spirit > 0 && g.shots.size() == 1);
    VERIFY(g.shots.front().friendly && g.shots.front().velocity.z < 0);
    g.shots.clear();
    wait(g,45);
    g.shots.push_back({g.hero.p, {}, 1, 21, false});
    tick(g,{.move={1,0,0}, .roll=true});
    VERIFY(g.hero.state == Act::Dodge && g.stamina < g.maxStamina());
    VERIFY(g.hero.health == g.hero.cap);
    wait(g,50);
    g.shots.push_back({g.hero.p, {}, 1, 21, false});
    tick(g);
    VERIFY(g.hero.health == g.hero.cap-21);
    wait(g,30);
    tick(g,{.heal=true});
    VERIFY(g.hero.state == Act::Heal && g.flasks == 3);
    wait(g,75);
    VERIFY(g.flasks == 2 && g.hero.health == g.hero.cap);
    g.hero.p = {0,0,-10};
    for (int i=0; i<20; ++i) tick(g, {.move={0,0,-1}});
    VERIFY(g.hero.p.z >= -10.61f && !g.arena && g.nearby()==5);
}

// Autoplayer. Observe windups, react to projectiles and punish broken posture.
// It can see enemy state but never modifies any simulation state.
void reflection(Game& g,int fps);
struct Route
{
    Game g;
    const int fps;
    int parries = 0;
    bool phaseTwo = false,study=false;

    explicit Route(int rate) : fps(rate) {}

    void advance(Input keys)
    {
        tick(g, keys, 1.f / fps);
        for (const auto& sound : g.sounds)
            if (sound == "parry") ++parries;
        if (!g.mobs.empty() && g.mobs.back().phase == 2) phaseTwo = true;
        if (g.mode == Mode::Fallen) report("player died");
    }

    [[noreturn]] void report(const char* reason) const
    {
        std::fprintf(stderr, "%s at %.2fs, xz=(%.1f,%.1f) HP %.0f kills %d seals %d\n",
            reason, g.save.seconds, g.hero.p.x, g.hero.p.z, g.hero.health, g.save.kills, g.save.seals);
        for (const auto& e : g.mobs)
            if (e.health > 0 && e.alert)
                std::fprintf(stderr, "  kind %d at (%.2f,%.2f) HP %.0f state %d\n",
                    int(e.kind), e.p.x, e.p.z, e.health, int(e.state));
        std::exit(1);
    }

    void travel(V3 point)
    {
        for (int i=0; i<600 && g.playing(); ++i)
        {
            const V3 delta = point - g.hero.p;
            if (length(delta)<.21f && g.hero.state==Act::Idle && g.freeze<=0) return;
            advance({.move=delta});
        }
        report("path blocked");
    }

    void pickup(int index)
    {
        travel(relics[index]);
        advance({.use=true});
        VERIFY((g.save.loot & (1<<index))!=0);
        const int balance = g.save.purse;
        const int bottles = g.flasks;
        advance({.use=true});
        VERIFY(g.save.purse == balance && g.flasks == bottles);
    }

    void duel(int index)
    {
        const auto& target = g.mobs[index];
        for (int i=0; i<3600 && g.playing() && target.health>0; ++i)
        {
            const V3 to = target.p - g.hero.p;
            const float dist = length(to);
            Input keys{};
            if (dist>1.93f) keys.move = to;
            if (g.hero.state == Act::Idle && g.freeze<=0)
            {
                for (const auto& shot : g.shots)
                    if (!shot.friendly && length(shot.p-g.hero.p)<1.46f && g.inv<=0)
                        keys.parry=true;
                for (const auto& e : g.mobs)
                {
                    if (!e.alert || e.health<=0 || e.kind==Kind::Archer) continue;
                    if (e.state==Act::Attack && !e.hit && length(e.p-g.hero.p)<6)
                    {
                        if (e.kind==Kind::Boss && e.variant==2)
                        {
                            keys.roll=true;
                            keys.move=e.p-g.hero.p;
                        }
                        else keys.parry=true;
                    }
                }
                if (!keys.parry && !keys.roll)
                {
                    if (target.broken && dist<3.1f && g.stamina>=31) keys.heavy=true;
                    else if (g.spirit>=100 && dist<5.8f) keys.skill=true;
                    else if (target.kind==Kind::Archer && dist<2.8f && g.stamina>=16) keys.attack=true;
                    else if (target.state==Act::Stun && dist<2.75f && g.stamina>=26) keys.attack=true;
                    else if (target.state==Act::Windup && target.duration-target.elapsed>.55f &&
                             dist<2.75f && g.stamina>=27) keys.attack=true;
                    else if (target.state==Act::Idle && dist<2.75f && g.stamina>=27) keys.attack=true;
                }
            }
            advance(keys);
        }
        if (target.health>0) report("duel timed out");
    }

    void rest(int beacon)
    {
        travel(beacons[beacon]);
        advance({.use=true});
        VERIFY(g.mode == Mode::Rest && g.save.checkpoint==beacon);
        while (g.save.purse >= g.cost() && g.save.stats[1]<8) choose(g,1);
        choose(g,3);
        VERIFY(g.playing() && g.flasks==g.maxFlasks());
    }

    void sideTrip(int decision)
    {
        travel(boatman);
        advance({.use=true});
        VERIFY(g.mode==Mode::Ferry && g.save.quest==1);
        choose(g,0);
        VERIFY(g.cryptActive && length(g.hero.p-landing)<.1f);
        for (int round=1;round<=3;round++)
        {
            for (int n=0;n<fps*6 && g.encounter<round;n++) advance({});
            VERIFY(g.encounter==round && !g.mobs.empty());
            for (;;)
            {
                int enemy=-1;
                float best=1000;
                for (int j=0;j<int(g.mobs.size());++j)
                {
                    if(g.mobs[j].health<=0)continue;
                    float d=length(g.mobs[j].p-g.hero.p);
                    if(d<best){best=d;enemy=j;}
                }
                if(enemy<0)break;
                duel(enemy);
            }
        }
        for(int i=0;i<fps*3&&g.playing();++i)advance({});
        VERIFY(g.mode==Mode::Offering && g.save.quest==2);
        Game resumed;
        VERIFY(resumed.restore(g.serialize()));
        choose(resumed,0);
        VERIFY(resumed.mode==Mode::Offering);
        choose(resumed,1-decision);
        VERIFY(resumed.playing() && resumed.save.quest==4-decision);
        int n=g.maxFlasks();
        choose(g,decision);
        VERIFY(g.playing() && !g.cryptActive && g.save.quest==3+decision && g.maxFlasks()==n+1-decision);
        rest(0);
    }

    void run(bool side=false,bool seeIntro=false,bool reply=false)
    {
        choose(g,0);
        if(seeIntro){
            VERIFY(g.film.active);
            int frames=0;bool heard=false;
            while(g.film.active){
                bool answer=reply&&g.film.listening()&&g.film.at>=25.1f;
                advance({.use=answer});heard|=answer;
                VERIFY(++frames<fps*34);
            }
            VERIFY(heard==reply&&g.playing()&&g.save.seconds==0);
        }
        if(study)reflection(g,fps);
        duel(0);
        travel({7,0,0});
        duel(4);
        travel({16,0,0});
        duel(5);
        VERIFY(g.mode==Mode::Choose && g.save.seals==2);
        choose(g,1);
        VERIFY(g.perk(8));
        duel(6);
        pickup(1);
        travel({18,0,0});
        travel({7,0,0});
        rest(0);
        if(side)sideTrip(fps==60?0:1);

        duel(0);
        travel({-7,0,0});
        duel(1);
        travel({-16,0,0});
        duel(2);
        VERIFY(g.mode==Mode::Choose && g.save.seals==3);
        Game resumed;
        VERIFY(resumed.restore(g.serialize()));
        choose(resumed,0);
        VERIFY(resumed.mode==Mode::Choose);
        choose(resumed,0);
        VERIFY(resumed.perk(1));
        choose(g,1);
        VERIFY(g.perk(2));
        duel(3);
        pickup(0);
        VERIFY(g.maxFlasks()==(side&&fps==60?5:4));
        travel({-18,0,0});
        travel({-7,0,0});
        pickup(2);
        travel({0,0,-8});
        rest(1);
        VERIFY(g.save.stats[1]>=2 && g.mobs.size()==6);
        VERIFY(!g.arena && !g.seaComplete());
        std::printf("%d Hz - prologue (crypt %d) in %.2f game seconds.\n",fps,side,g.save.seconds);
    }
};
}

void equipment()
{
    Game g;choose(g,0);
    tick(g,{.journal=true});VERIFY(g.mode==Mode::Journal);
    tick(g,{.journal=true});VERIFY(g.playing());
    tick(g,{.armory=true});choose(g,2);
    VERIFY(g.mode==Mode::Arsenal&&g.save.weapon==0);
    tick(g,{.back=true});
    g.hero.p=boatman;tick(g,{.use=true});VERIFY(g.mode==Mode::Ferry);
    choose(g,0);VERIFY(!g.cryptActive&&g.save.quest==1);
    g.save.seals=3;g.save.choice=5;
    tick(g,{.armory=true});choose(g,1);
    tick(g,{.heavy=true});VERIFY(g.hero.duration>1&&g.stamina==60);
    wait(g,120);
    tick(g,{.armory=true});choose(g,2);
    tick(g,{.attack=true});VERIFY(g.hero.duration<.32f&&g.stamina==88);
    g.save.quest=4;
    for(int i=0;i<2;i++){wait(g,20);tick(g,{.attack=true});}
    wait(g,11);VERIFY(g.shots.size()==3&&g.shots[0].friendly);
    Game save;VERIFY(save.restore(g.serialize())&&save.save.weapon==2&&save.save.quest==4);
    g.save.quest=1;g.save.purse=152;g.challenge();g.inv=0;g.hurt(nullptr,200,g.hero.p,false);
    VERIFY(g.mode==Mode::Fallen&&length(g.save.grave-boatman)<1.6f);
    wait(g,75);choose(g,0);VERIFY(!g.cryptActive);
    g.hero.p=boatman;tick(g);VERIFY(g.save.purse==152&&g.save.lost==0);
}

void controlTests(){
    Game g;g.reset(true);
    tick(g,{.back=true});choose(g,8);
    VERIFY(g.mode==Mode::Controls&&g.cursor==0);
    tick(g,{.left=true});tick(g,{.down=true});tick(g,{.left=true});
    VERIFY(std::abs(g.musicVolume-.7f)<.001f&&std::abs(g.effectsVolume-.9f)<.001f);
    tick(g,{.down=true});tick(g,{.accept=true});
    VERIFY(g.assigning==0);
    Input z;g.bindPress(z,25);tick(g,z);VERIFY(g.keys[0]==25);
    choose(g,6);tick(g,{.keyCode=10});
    VERIFY(g.keys[4]==10&&g.keys[5]==9&&g.assigning==-1);
    tick(g,{.accept=true,.pad=true,.padCode=6});tick(g,{.back=true,.pad=true,.padCode=3});
    VERIFY(g.pads[0]==3&&g.pads[3]==0&&g.assigning==-1);
    tick(g,{.back=true});VERIFY(g.cursor==8);tick(g,{.back=true});
    VERIFY(g.playing());
    Input attack;g.bindPress(attack,10);VERIFY(attack.attack&&!attack.heavy);
    Game again;VERIFY(again.restore(g.serialize())&&again.pads==g.pads&&again.keys==g.keys);
    VERIFY(std::abs(again.effectsVolume-.9f)<.001f);
    tick(g,{.back=true});choose(g,8);choose(g,16);
    VERIFY(g.keys[0]==25);tick(g,{.accept=true});VERIFY(g.keys==usualKeys&&g.pads==usualPad);
    std::puts("Action swaps, volume controls, controller remap, menu safety and reset passed.");
}

#include "Crossing.inl"
#include "Harbour.inl"
#include "BellSpec.inl"
#include "CitySpec.inl"
#include "SkiffSpec.inl"
#include "RuinSpec.inl"
#include "LamplitSpec.inl"
#include "PracticeSpec.inl"
#include "Balance.inl"
#include "ImpactSpec.inl"
#include "WatchSpec.inl"
#include "EdgeSpec.inl"
#include "HouseSpec.inl"
#include "ShapeSpec.inl"
#include "CourtSpec.inl"
#include "TrainSpec.inl"
#include "RecallSpec.inl"

// Materialise only a state the main executable can actually reach. This
// helper is not linked into the game or added to distribution archives.
int waypoint(const char* source,const char* district,const char* path){
    std::string label=district;
    const bool shaft=label.starts_with("well-"),deck=label.starts_with("deck-");
    const bool memory=label.starts_with("tale-"),train=label.starts_with("rail-");
    const bool night=label=="dusk"||label.starts_with("night-");
    size_t skip=(shaft||deck||memory||train)?5:night?6:0;
    if(label!="dusk"&&(label.size()<=skip||label.size()>skip+2||label.find_first_not_of("0123456789",skip)!=std::string::npos))return 2;
    int d=label=="dusk"?1:std::atoi(district+skip);
    if(night&&(d<1||d>Vigils))return 2;
    if((shaft||memory)&&(d<1||d>SeaCount))return 2;
    if(deck&&(d<0||d>SeaCount))return 2;
    if(train&&(d<0||d>=RailLines))return 2;
    std::ifstream read(source,std::ios::binary);
    if(!read||d<0||d>maxDistrict||std::filesystem::exists(path))return 2;
    std::string raw(std::istreambuf_iterator<char>(read),{});
    proof::Playback player;
    VERIFY(player.read(raw.data(),raw.size()));
    Game g;
    while(!player.done()){
        VERIFY(player.step(g));
        if(train){
            if(!g.riding()||!g.playing()||g.train.line!=d||g.train.number()||g.ticket().progress)continue;
        }else if(memory){
            if(g.mode!=Mode::Memory||g.land()!=d||g.past().visited)continue;
        }else if(deck){
            if(g.mode!=Mode::Deck||countBits(g.save.house.berths)!=d)continue;
            if(d==8&&g.save.house.brass!=255)continue;
            if(d==0&&g.save.purse<360)continue;
        }else if(night){
            if(g.mode!=Mode::Dusk&&g.mode!=Mode::NightChart)continue;
            if(!g.save.bells.finish||g.save.vigil.complete()!=d-1)continue;
        }else if(!g.playing()||g.afloat())continue;
        else if(shaft){
            if(!g.inVault()||g.land()!=d||g.delve.room>=0||g.delve.flying())continue;
        }else if(g.save.bells.place!=d||g.echo.active>=0)continue;
        Game loaded;
        VERIFY(loaded.restore(g.serialize()));choose(loaded,0);
        VERIFY(train?loaded.mode==Mode::TrainDoor:loaded.playing());
        if(train){
            VERIFY(loaded.train.line==d&&loaded.save.tickets.through);
            Game hold=loaded;
            choose(hold,0);VERIFY(hold.riding()&&hold.train.number()==0);
            tick(hold,{.use=true});VERIFY(hold.train.commuting());
        }else if(memory){
            VERIFY(loaded.land()==d&&loaded.zone==Summit&&loaded.nearby()==8);
            Game hold=loaded;
            tick(hold,{.use=true});VERIFY(hold.mode==Mode::Rest);
            tick(hold,{.heavy=true});VERIFY(hold.mode==Mode::Memory);
            choose(hold,0);VERIFY(hold.dreaming()&&hold.borrow.active==d&&hold.dream.last==0);
        }else if(deck){
            VERIFY(loaded.serialize()==g.serialize());
            VERIFY(loaded.save.house.friendId==g.save.house.friendId);
            V3 target=loaded.below()?loaded.reachMap().ports[loaded.sheet().rest].pos()+wardPost(1):loaded.homePoint();
            for(int k=0;k<150&&length(target-loaded.hero.p)>.24f;k++)tick(loaded,{.move=unit(target-loaded.hero.p)});
            tick(loaded,{.use=true});VERIFY(loaded.mode==Mode::Rest);
            tick(loaded,{.journal=true});VERIFY(loaded.mode==Mode::Deck&&loaded.stage()==HomeStage);
            std::printf("Deck shore=%d ash=%d rooms=%u gear=%u active=%d\n",g.below()?g.save.bells.place:g.land(),g.save.purse,
                g.save.house.berths,g.save.house.brass,g.save.house.friendId);
        }else if(night){
            VERIFY(loaded.below()&&loaded.save.bells.finish);
            loaded.openPassage();choose(loaded,17);
            VERIFY(loaded.mode==Mode::NightChart&&loaded.cursor==d-1);
        }else if(shaft){
            VERIFY(loaded.inVault()&&loaded.land()==d&&loaded.zone==g.carved().camp);
            VERIFY(length(loaded.hero.p-loaded.cave().rooms[loaded.zone].spot())<4.f);
        }else VERIFY(loaded.save.bells.place==d&&loaded.sheet().rest==g.sheet().rest);
        if(!deck)VERIFY(loaded.serialize()==g.serialize());
        std::ofstream file(path,std::ios::binary);file<<g.serialize();file.close();
        VERIFY(file.good());
        std::printf("Verified arrival at %s after %zu inputs (%.3fs)\n",district,player.index,player.elapsed);
        return 0;
    }
    return 3;
}

int main(int argc, char** argv)
{
    if(argc==2&&std::string(argv[1])=="balance")return compareArms();
    if(argc==2&&std::string(argv[1])=="aspects")return compareArms(false,true);
    if(argc==2&&std::string(argv[1])=="pairs")return compareArms(true);
    if(argc==5&&std::string(argv[1])=="waypoint")return waypoint(argv[2],argv[3],argv[4]);
    if(argc==3&&std::string(argv[1])=="disk")return fileChecks(argv[2]);
    if(argc==3&&std::string(argv[1])=="inspect")return inspectTrack(argv[2]);
    if(argc==3&&std::string(argv[1])=="profile")return checkOldSave(argv[2]);
    if(argc>1)return campaign(argc,argv);
    harbourChecks();impactSpec();watchChecks();edgeSpecs();houseChecks();companionChecks();borrowedSpec();courtChecks();railChecks();rewindChecks();
    bellChecks();cityChecks();skiffChecks();ruinChecks();lampChecks();schoolChecks();controlTests();
    opening();menus();
    recovery();
    defense();
    oath();
    for (int fps : {30, 60, 120, 144}) Route(fps).run();
    equipment();
    Route(60).run(true);Route(144).run(true);
    std::puts("Route checks passed.");
}
