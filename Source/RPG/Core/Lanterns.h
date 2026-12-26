#pragma once
#include "Soundings.h"

namespace tide {
// The rooms belong to the lighthouse underneath an existing sea. They
// never consume one of its 20 site bits or alter the old ASH5 chart.
constexpr int VaultStage=WaterStage+1, ChamberLimit=20;
constexpr V3 ropeWell={-5.62f,0,3.71f};
enum class Stone { Mouth, Shelter, Cable, Tablet, Hoard, Quarry, Kennel, Sentry,
                   Rays, Furnace, Wings, Garden, Twin, Chimes, Hunt, Gatekeeper };
struct Shelf {
    float x,z,r;
    Stone kind;
    const wchar_t* name;
    V3 spot()const{return {x,0,z};}
    bool camp()const{return kind==Stone::Mouth||kind==Stone::Shelter;}
    bool violent()const{return kind==Stone::Quarry||kind==Stone::Kennel||kind==Stone::Sentry||kind==Stone::Gatekeeper;}
    bool puzzle()const{return kind>=Stone::Rays&&kind<=Stone::Hunt;}
    bool boss()const{return kind==Stone::Gatekeeper;}
};
struct Trail {
    int a,b;
    float width=2.34f; // A zero width means an open gap with two winches.
    unsigned requiresMask=0;
    int other(int here)const{return here==a?b:here==b?a:-1;}
    bool cable()const{return width<=0;}
    bool open(unsigned done)const{return (done&requiresMask)==requiresMask;}
};
struct Grotto {
    const wchar_t *name,*hint,*discovery,*memory,*release;
    std::vector<Shelf> rooms;
    std::vector<Trail> paths;
    int last()const{return int(rooms.size())-1;}
    int nearRoom(V3 p,float margin=0)const;
    int closest(V3 p)const;
    bool floor(V3 p,unsigned done)const;
    int towards(int from,int to,unsigned done)const;
    unsigned keyMask()const;
    bool won(unsigned done)const{return (done&mark(last()))!=0;}
};
const Grotto& grotto(int sea);
const wchar_t* runeName(int index);
const wchar_t* runeDetail(int index);
const wchar_t* glyphName(Stone kind);
struct Rubbing {
    unsigned done=1;
    int camp=0;
    bool cleared(int i)const{return i>=0&&(done&mark(i));}
};
struct Scraps {
    int inside=0,ashes=0,rune=0;
    std::array<Rubbing,SeaCount> vaults{};
    bool unlocked(int i)const{return !i||(i>0&&i<=SeaCount&&grotto(i).won(vaults[i-1].done));}
    int total()const{int n=0;for(int i=1;i<=SeaCount;++i)n+=int(unlocked(i));return n;}
};
struct Delve {
    int room=-1,progress=0,round=0,aim=-1,pinned=-1,read=-1,entered=0,last=-1,chain=0;
    float age=0,timer=0,torch=0,travel=0,full=0,lift=0,halo=0,sprint=0,pulse=0;
    V3 from{},to{},cord{},symbol{},haunt{};
    int target=-1;
    bool drop=false,flipped=false,carrying=false;
    bool flying()const{return target>=0;}
};
struct Residue {
    V3 origin{},axis{};
    float delay=0,ward=0,tempo=0,growth=0,interval=0;
    int repeat=0,kind=0;
};
V3 cleat(const Grotto& map,int room,int other);
void cavern(Mesh& m,int sea);
void cavernLive(Mesh& m,const Game& g);
void drawHatch(Mesh& m,const Game& g);
}
