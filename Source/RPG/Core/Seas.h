#pragma once
#include "../Art/Scene.h"
#include <array>
#include <string>

namespace tide {
// Index 0 is the old, continuous city map. The eight sea charts share one
// compact coordinate system. Nothing outside the current chart needs meshes.
constexpr int SeaCount=8, SiteCount=20;
constexpr int Harbour=0, FirstWarden=6, Oasis=7, LastWarden=13, Summit=14, Throne=15;
constexpr int Petition=16, Secret=19;
constexpr float BridgeWidth=3.25f;
constexpr unsigned mark(int i){return 1u<<i;}
constexpr bool sanctuary(int i){return i==Harbour||i==Oasis||i==Summit;}
constexpr bool captain(int i){return i==FirstWarden||i==LastWarden;}
constexpr bool errand(int i){return i>=Petition&&i<Secret;}
constexpr bool district(int i,int row){
    return row==0?(i>=1&&i<=6):(i>=8&&i<=13);
}
constexpr float radius(int site){return site==Throne?14.4f:captain(site)||site==Secret?11.7f:10.5f;}
constexpr int countBits(unsigned bits){int n=0;while(bits){bits&=bits-1;++n;}return n;}

enum class Trial {
    Rest, Watch, Siege, Ordeal, Lanterns, Circuit, Battery, Reliquary,
    Champion, Sovereign, Pursuit, Sentinel
};
enum class Role {
    Normal, Lancer, Fencer, Bulwark, Seer, Bellkeeper, Cannoneer, Anchor, Gun,
    Warden, Beast, Regent, Chainhand, Sapper, Harrier, Scribe, Widow, Drummer, WardenBell, Mariner, Double, Cantor, Whale
};
enum class Pattern {
    Slash, Sweep, Charge, Volley, Rupture, Cones, Wheel, Barrage, Dive, Sickle,
    Quake, Focus, Corsair, Tide, Bloom, Rime, Hammer, Phantom, Orbit, Maw, Dispatch
};
enum class HazardKind { Pool, Beam, Halo, Spokes, Echo };
struct Hazard {
    HazardKind kind=HazardKind::Pool;
    V3 p{},dir{};
    float radius=1,span=0,life=1,delay=1,linger=0;
    int damage=20;
    bool fired=false;
};
struct TravelLog {
    unsigned cleared=0,seen=1;
    int camp=0,request=0; // unknown, accepted, or one of two resolutions
    bool done(int i)const{return (cleared&mark(i))!=0;}
    bool won()const{return done(Throne);}
    int count(int row)const;
    int errands()const{return countBits((cleared>>Petition)&7);}
    bool opens(int row)const{return count(row)>=5&&done(row?LastWarden:FirstWarden);}
    bool allows(int site)const;
};
struct Journey {
    std::array<TravelLog,SeaCount> islands{};
    int sea=0,graveSea=0,charm=0;
    bool gentle=false,tracker=true,music=true,aftermath=false,steady=false;
    int lamps()const;
    int returned()const;
    int stars()const;
    bool unlocked(int land)const;
    bool owns(int id)const{return id==0||(id>0&&id<=SeaCount&&islands[id-1].request>=2);}
};
struct Legend {
    const wchar_t *name,*ruler,*first,*last,*npc,*tale,*charm,*power;
    const wchar_t *intro,*wish,*proof,*mercy,*echo,*closingA,*closingB;
    const wchar_t *landmark[3];
    const wchar_t *danger;
    Color floor,edge,light,water;
    int cost; // number of lit beacons required for first entry
};
struct Chart {
    std::array<V3,SiteCount> sites{};
    std::array<Trial,SiteCount> trials{};
    std::array<unsigned,SiteCount> links{};
    float width=0,height=0,spacing=0;
    bool adjacent(int a,int b)const{return (links[a]&mark(b))!=0;}
    int nearest(V3 p)const;
    int inside(V3 p,float inset=0)const;
    bool walkable(V3 p,const TravelLog& log)const;
    int towards(int start,int finish,const TravelLog& log)const;
};
const Legend& legend(int sea);
const wchar_t* evidence(int sea,int piece);
V3 wishPoint(int i);
const Chart& chart(int sea);
const wchar_t* trialName(Trial type);
const wchar_t* trialHint(Trial type);
std::wstring siteName(int land,int site);
constexpr V3 chartStone={0,0,-12.7f},crownStone={0,0,-30};
constexpr V3 passenger={-5,0,1.6f};
constexpr V3 mooring={4.8f,0,1.6f};

// A board is operated entirely through the same input path as a fight.
// Its solution isn't part of the save. A closed board can be reopened or
// the player can defeat its sentinel by force instead.
enum class Puzzle { Mirrors, Lights, Ice, Knots };
struct Dial {
    Puzzle type=Puzzle::Mirrors;
    int selected=0,moves=0,stone=0,goal=0;
    unsigned tiles=0,initial=0,walls=0,target=0,trace=0;
    void prepare(int sea,int site);
    bool turn(int button);
    bool solved()const;
    int route(unsigned flags,unsigned& path)const;
    static unsigned toggle(int i);
};
struct Expedition {
    int site=-1,round=0,step=0;
    int pavilion=-1; // non-persistent close-up on the traveler page
    int pin=-1; // optional player-selected chart destination
    float time=0,fieldTime=0;
    unsigned collected=0;
    bool carrying=false,challenged=false,rematch=false;
    V3 parcel{};
    std::vector<Hazard> dangers;
    Dial dial;
};
}
