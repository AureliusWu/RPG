#include "Tide.h"

namespace tide {
namespace {
float offsetOn(V3 p,V3 a,V3 b){
    V3 line=b-a;
    float k=dot(p-a,line)/std::max(.01f,dot(line,line));
    return length(p-a-line*std::clamp(k,0.f,1.f));
}
}
int Grotto::nearRoom(V3 p,float margin)const{
    for(int i=0;i<=last();++i)
        if(length(p-rooms[i].spot())<=rooms[i].r-margin)return i;
    return -1;
}
int Grotto::closest(V3 p)const{
    float best=1e8f;int nearest=0;
    for(int i=0;i<=last();++i){
        float d=length(p-rooms[i].spot())-rooms[i].r;
        if(d<best){best=d;nearest=i;}
    }
    return nearest;
}
bool Grotto::floor(V3 p,unsigned done)const{
    if(nearRoom(p)>=0)return true;
    for(const auto& path:paths){
        if(path.cable()||!path.open(done))continue;
        if(offsetOn(p,rooms[path.a].spot(),rooms[path.b].spot())<=path.width)return true;
    }
    return false;
}
int Grotto::towards(int a,int b,unsigned done)const{
    if(a<0||b<0||a>last()||b>last())return -1;
    int queue[ChamberLimit]={},first[ChamberLimit]={};
    queue[0]=first[a]=a;
    int start=0,end=1;
    unsigned seen=mark(a);
    while(start<end){
        int i=queue[start++];
        if(i==b)return first[i];
        for(auto& path:paths){
            int j=path.other(i);
            if(j<0||(seen&mark(j))||!path.open(done))continue;
            seen|=mark(j);queue[end++]=j;first[j]=i==a?j:first[i];
        }
    }
    return -1;
}
unsigned Grotto::keyMask()const{
    unsigned need=0;
    for(auto& edge:paths)if(edge.other(last())>=0)need|=edge.requiresMask;
    return need;
}
V3 cleat(const Grotto& map,int room,int other){
    auto& start=map.rooms[room];
    return start.spot()+unit(map.rooms[other].spot()-start.spot())*(start.r-2.43f);
}
bool Game::cliffFloor(const Fighter& f,V3 p)const{
    if(delve.room>=0){
        const Shelf& here=cave().rooms[delve.room];
        return length(p-here.spot())<=here.r-.18f;
    }
    return &f==&hero&&cave().floor(p,carved().done);
}
int Game::tetherEnd()const{
    if(!inVault()||delve.room>=0||delve.flying())return -1;
    auto& map=cave();int room=map.nearRoom(hero.p);
    if(room<0)return -1;
    int next=-1;float radius=2.32f;
    for(auto& edge:map.paths){
        int to=edge.other(room);
        if(to<0||!edge.cable()||!edge.open(carved().done))continue;
        float d=length(hero.p-cleat(map,room,to));
        if(d<radius){next=to;radius=d;}
    }
    return next;
}
bool Game::tether(int from,int dest){
    if(!inVault()||from<0||dest<0||delve.room>=0||delve.flying())return false;
    auto& map=cave();
    if(map.nearRoom(hero.p)!=from||tetherEnd()!=dest)return false;
    delve.target=dest;delve.from=hero.p;
    delve.to=cleat(map,dest,from);
    delve.cord=(delve.to+delve.from)*.5f+V3{0,7.89f,0};
    delve.travel=0;delve.drop=false;delve.full=.34f+length(delve.to-delve.from)/21.4f;
    hero.dir=unit(delve.to-delve.from);hero.act(Act::Idle,1);
    inv=delve.full+.45f;cue("drag");return true;
}
int Game::vaultGoal()const{
    if(delve.room>=0)return delve.room;
    auto& map=cave();const auto& record=carved();
    if(delve.pinned>=0&&map.towards(zone,delve.pinned,record.done)>=0)return delve.pinned;
    if(map.won(record.done))return record.camp;
    int nearest=-1,best=10000000;
    // Prefer unfinished faces of the two locks. The only detours are
    // visible treasure branches and the refuge behind a shortcut.
    for(int i=1;i<=map.last();++i){
        if(record.cleared(i)||map.rooms[i].kind==Stone::Hoard)continue;
        int n=zone,score=0;
        while(n>=0&&n!=i&&score<ChamberLimit){
            n=map.towards(n,i,record.done);++score;
        }
        if(n!=i)continue;
        if(map.rooms[i].boss())score-=50;
        if(map.rooms[i].kind==Stone::Tablet)score-=1;
        if(score<best){best=score;nearest=i;}
    }
    return nearest>=0?nearest:record.camp;
}
V3 Game::vaultMark()const{
    auto& map=cave();
    if(delve.flying())return delve.to;
    if(delve.room>=0){
        if(map.rooms[delve.room].puzzle())return glyph(delve.progress);
        for(auto& f:mobs)if(f.health>0)return f.p;
        return siteCentre();
    }
    int here=map.nearRoom(hero.p);
    V3 p=map.rooms[zone].spot();
    int next=map.towards(zone,vaultGoal(),carved().done);
    if(next<0||next==zone)return p;
    V3 target=map.rooms[next].spot();
    for(auto& edge:map.paths)if(edge.other(zone)==next&&edge.cable())return cleat(map,zone,next);
    const auto dir=unit(target-p);
    if(here<0&&dot(dir,unit(hero.p-p))<.91f)return p;
    if(here==zone&&std::abs(dot(hero.p-p,cross(V3{0,1,0},dir)))>1.36f)
        return p+dir*(map.rooms[zone].r-2.17f);
    return target;
}
const wchar_t* glyphName(Stone kind){
    switch(kind){
    case Stone::Rays:return L"按亮起的顺序触碰镜面，躲开扫过的光";
    case Stone::Furnace:return L"拾取火种，送到另一座火炉";
    case Stone::Wings:return L"穿过风门，获取短暂加速";
    case Stone::Garden:return L"摘取药苗，提防脚下长出的针刺";
    case Stone::Twin:return L"站到金印，让镜影压住对面的白印";
    case Stone::Chimes:return L"读上方顺序，敲响对应方位的石钟";
    case Stone::Hunt:return L"追上游动的萤火";
    case Stone::Tablet:return L"拾起刻痕";
    case Stone::Hoard:return L"打开匣子";
    case Stone::Shelter:case Stone::Mouth:return L"在灯火前休整";
    case Stone::Gatekeeper:return L"击败守灯者";
    default:return L"清除守卫";
    }
}
std::wstring Game::nextGoal()const{
    using W=std::wstring;
    auto& map=cave();
    if(delve.flying())return delve.drop?L"已准备落地突袭":bindLabel(4)+L"   飞渡中蓄力，落地时震敌";
    if(delve.room>=0){
        auto& b=map.rooms[delve.room];
        if(b.violent()&&b.boss()){
            constexpr const wchar_t* advice[]={L"拖锚将至，侧滚到他背后",L"把连落的火羽引向场边",L"站在盛开的花环内侧",
                 L"两束白光先后落下",L"翻过扫来的炉火",L"戏影会复现刚才的攻势",L"寻找星轨之间的空隙",L"避开先后扩散的两轮鲸浪"};
            return advice[land()-1];
        }
        if(b.puzzle())return W(glyphName(b.kind))+L"   "+std::to_wstring(delve.progress)+L"/"+std::to_wstring(glyphCount());
        return glyphName(b.kind);
    }
    if(map.won(carved().done)&&delve.pinned<0)return bindLabel(12)+L"   展开地形图，可直接回灯台";
    return W(L"前往   ")+map.rooms[vaultGoal()].name;
}
std::wstring Game::cliffPrompt()const{
    if(delve.flying())return {};
    const int i=cave().nearRoom(hero.p);
    if(i<0)return {};
    const auto& b=cave().rooms[i];
    if(delve.room>=0){
        if(b.kind==Stone::Twin)return L"旋转镜面";
        if(b.kind==Stone::Chimes){
            for(int j=0;j<4;j++)if(length(hero.p-glyph(-j-1))<2.82f)return L"敲石钟";
        }
        if(b.kind==Stone::Furnace&&length(hero.p-glyph(delve.progress))<3.13f)
            return delve.progress%2?L"点燃火炉":L"取火";
        return {};
    }
    int dest=tetherEnd();
    if(dest>=0)return std::wstring(L"钩索飞渡   ·   ")+cave().rooms[dest].name;
    if(length(b.spot()-hero.p)>2.73f)return {};
    if(b.camp())return carved().camp==i?L"灯火休整   /   返回地面":L"点亮灯火";
    if(b.kind==Stone::Hoard||b.kind==Stone::Tablet){
        if(carved().cleared(i))return L"重读碑文";
        return glyphName(b.kind);
    }
    if(b.boss()&&carved().cleared(i))return L"查看战技";
    return {};
}
}
