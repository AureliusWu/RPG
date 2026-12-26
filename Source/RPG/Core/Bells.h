#pragma once
#include "Seas.h"

namespace tide {
// This chart lives outside the eight original ASH5 island records.
// The persisted keys are chapter and berth IDs, never array offsets into Journey.
constexpr int ReachCount=16, BerthLimit=18;
constexpr int Breakwater=4, Belfry=5, Zenith=13, LookingGlass=14, HiddenPort=15;
constexpr float PierSpacing=32.f;
constexpr V3 seventeenth={0.f,0.f,6.3f};
constexpr V3 quaySign={-4.6f,0,2.4f}, bellStand={0,0,0};
enum class Job {
    Dock, Camp, Wheel, Ferry, Hull, Cache, Guard, Hunt, Relay, Choir, Glass, Flare,
    Tow, Kiln, Ransom, Seal, Wake, Needle, Tower, Mate, Duel, LastBell, Slipway
};
enum class Span { Open, Low, High, Ratchet, Names, Pay, After };
struct Berth {
    int x=0,z=0;
    Job job=Job::Dock;
    const wchar_t* name=L"";
    int score=0; // Encounter / melody / passenger (depends on job).
    V3 pos()const{return {PierSpacing*x,0,PierSpacing*z};}
    bool refuge()const{return job==Job::Dock||job==Job::Camp;}
    bool boss()const{return job==Job::Duel||job==Job::LastBell;}
    float size()const{return boss()?14.1f:refuge()?8.4f:job==Job::Ferry||job==Job::Wheel?8.1f:11.9f;}
    bool fight()const;
};
struct Crossing {
    int a,b;
    Span state=Span::Open;
    int latch=-1;
    int other(int here)const{return a==here?b:b==here?a:-1;}
};
struct Reach {
    const wchar_t *name,*arrival,*hint;
    std::vector<Berth> ports;
    std::vector<Crossing> spans;
    unsigned required;
    int next;
    int locate(V3 p,float margin=0)const;
    int nearest(V3 p)const;
    int find(Job j)const;
};
const Reach& reach(int index);
V3 billPoint(const Reach& area,int i);
struct PierRecord {
    unsigned done=0,seen=1;
    int rest=0;
    bool high=true;
    bool cleared(int i)const{return i>=0&&(done&mark(i));}
};
struct BellBook {
    int place=-1,last=0,ashes=-1; // -1 means the old world.
    unsigned discovered=0,gifts=0,post=0;
    std::array<int,3> vows{};
    int finish=0,craft=0;
    std::array<PierRecord,ReachCount> maps{};
    bool opened(int i)const{return i>=0&&i<ReachCount&&(discovered&mark(i));}
    int stories()const{return int(vows[0]>=2)+int(vows[1]>=2)+int(vows[2]>=2);}
};
struct Resonance {
    int active=-1,step=0,round=0,pin=-1,dialog=0,option=0;
    bool rematch=false,armed=false,channel=false;
    float crest=1,shift=0,age=0,warning=0,pulse=0,melody=0,cool=0;
    V3 object{},trail{};
    unsigned switches=0;
    float rush=0,aimTime=0,shieldTime=0;
    V3 rushDir{};
    std::vector<V3> memory;
};
bool spanOpen(const Crossing& street,const PierRecord& state,int answer);
bool pierFloor(const Reach& r,const PierRecord& state,int answer,V3 p);
float pierHeight(const Reach& r,const PierRecord& state,V3 p);
int shortestPier(const Reach& r,const PierRecord& state,int answer,int from,int to,bool anyTide);
constexpr V3 sideBell={0,0,5.24f};
constexpr V3 wardPost(int which){return which?V3{4.6f,0,-2.2f}:V3{-4.6f,0,2.2f};}
constexpr int maxDistrict=Breakwater; // Highest open district in the first playable build.
struct Game;
V3 catchPoint(int id,bool high);
void buildWharf(int area,Mesh& m);
void wharfLive(const Game& g,Mesh& m);
void bellActor(const Game& g,Mesh& m);
}
