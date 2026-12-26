#include "Seas.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace tide {
namespace {
// A..G first shore, H..N far shore, O final lamp, P ruler, Q/R/S
// personal errand, T optional hunter. Letters on adjoining tiles share
// a causeway. The same graph generates collision, the journal and meshes.
Trial symbol(char c){
    switch(c){
    case 'D':return Trial::Watch;
    case 'K':return Trial::Siege;
    case 'B':return Trial::Battery;
    case 'W':return Trial::Ordeal;
    case 'P':return Trial::Lanterns;
    case 'L':return Trial::Circuit;
    case 'M':return Trial::Reliquary;
    case 'F':return Trial::Pursuit;
    case 'S':return Trial::Sentinel;
    case 'X':return Trial::Champion;
    case 'Y':return Trial::Sovereign;
    default:return Trial::Rest;
    }
}
Chart lay(std::initializer_list<const char*> rows,const char* events,float spacing){
    int z=0,w=0;
    Chart map;
    for(const char* row:rows){
        for(int x=0;row[x];++x){
            if(row[x]=='.')continue;
            map.sites[row[x]-'A']={x*spacing,0,z*spacing};
            w=std::max(w,x);
        }
        ++z;
    }
    map.width=w*spacing;map.height=(z-1)*spacing;map.spacing=spacing;
    for(int i=0;i<SiteCount;i++){
        map.trials[i]=symbol(events[i]);
        for(int j=0;j<SiteCount;j++){
            if(i==j||((i==Throne||j==Throne)&&i+j!=Summit+Throne))continue;
            if(length(map.sites[i]-map.sites[j])<spacing+.01f)map.links[i]|=mark(j);
        }
    }
    return map;
}
}

const Chart& chart(int sea){
    static const Chart maps[SeaCount]={
        lay({"...P..","...O..","TLMNK.",".JHIS.",".GCEF.","QDABR."},".DKBWPX.LMWFSX.YKBLX",36.f),
        lay({"....P","....O","SIJKN",".H.LM","QGD.T",".FCAB",".ER.."},".LFSMDX.PKBWLX.YDPSX",38.f),
        lay({"..Q...","ABCG..","R.EDH.","..FJI.","..TMKS","...LN.","....OP"},".MPLKFX.WBSMDX.YFBKX",39.f),
        lay({".BCR..",".ADG..",".QEF..","..HIMT","..J.K.","PON.LS"},".SMDLPX.FKBWSX.YLDMX",37.f),
        lay({".T.P..","MILO..","JHKNS.","GDFE..","CQ.BAR"},".WKDBSX.LFPKMX.YSPBX",40.f),
        lay({"P..T...","OIKLM..","NJ.HS..","..DGFE.","..B.AC.","..RQ..."},".BPLMSX.FKWPDX.YFKMX",38.f),
        lay({"..T..S","POLMNK","...IHJ","..QFG.","..ADE.","..BCR."},".PKSBWX.DMFLPX.YDLKX",41.f),
        lay({"...P...","..NO...","TIMLK..","..HJS..",".DGFEBQ",".C..AR."},".FDBSKX.MBWLPX.YKPFX",40.f)
    };
    return maps[std::clamp(sea,1,SeaCount)-1];
}

int TravelLog::count(int row)const{
    return countBits((cleared>>(row==0?1:8))&63u);
}
bool TravelLog::allows(int i)const{
    if(i==Throne||i==Summit)return opens(1)&&opens(0);
    if((i>=Oasis&&i<=LastWarden)||i>=18)return opens(0);
    return true;
}
int Journey::lamps()const{
    int n=0;for(const auto& log:islands)n+=log.won();return n;
}
int Journey::returned()const{
    int n=0;for(const auto& log:islands)n+=log.request>=2;return n;
}
int Journey::stars()const{
    int n=0;for(const auto& log:islands)n+=log.done(Secret);return n;
}
bool Journey::unlocked(int land)const{
    return land==0||(land>=1&&land<=SeaCount&&lamps()>=legend(land).cost);
}
int Chart::nearest(V3 p)const{
    int best=0;float d=1e8f;
    for(int i=0;i<SiteCount;i++){
        V3 diff=p-sites[i];float q=dot(diff,diff);
        if(q<d){d=q;best=i;}
    }
    return best;
}
int Chart::inside(V3 p,float inset)const{
    int i=nearest(p);V3 q=p-sites[i];
    return std::max(std::abs(q.x),std::abs(q.z))<=radius(i)-inset?i:-1;
}
bool Chart::walkable(V3 p,const TravelLog& log)const{
    int i=nearest(p);
    V3 diff=p-sites[i];
    if(std::max(std::abs(diff.x),std::abs(diff.z))<=radius(i))return log.allows(i);
    for(int j=0;j<SiteCount;j++)if(adjacent(i,j)){
        V3 d=sites[j]-sites[i];
        float u=dot(d,diff)/(spacing*spacing);
        if(u<=0||u>=1||length(diff-d*u)>BridgeWidth)continue;
        if(!log.allows(i)||!log.allows(j))return false;
        return true;
    }
    return false;
}
int Chart::towards(int start,int finish,const TravelLog& log)const{
    if(start==finish)return start;
    std::array<int,SiteCount> queue{},first{};
    unsigned seen=mark(start);
    queue[0]=start;
    int tail=1;
    for(int h=0;h<tail;h++){
        int i=queue[h];
        for(int j=0;j<SiteCount;j++){
            if((seen&mark(j))||!adjacent(i,j)||!log.allows(j))continue;
            first[j]=i==start?j:first[i];
            if(j==finish)return first[j];
            seen|=mark(j);queue[tail++]=j;
        }
    }
    return -1;
}
const wchar_t* trialName(Trial t){
    switch(t){
    case Trial::Rest:return L"灯火";
    case Trial::Watch:return L"截击";
    case Trial::Siege:return L"断锁";
    case Trial::Ordeal:return L"潮阵";
    case Trial::Lanterns:return L"引灯";
    case Trial::Circuit:return L"巡火";
    case Trial::Battery:return L"返矢";
    case Trial::Reliquary:return L"解印";
    case Trial::Champion:return L"守门人";
    case Trial::Sovereign:return L"海主";
    case Trial::Pursuit:return L"追猎";
    case Trial::Sentinel:return L"镇守";
    }
    return L"";
}
const wchar_t* trialHint(Trial t){
    switch(t){
    case Trial::Rest:return L"靠近火盆休整或换乘";
    case Trial::Watch:return L"击退伏兵，小心身后的第二队";
    case Trial::Siege:return L"击碎三座锚石，消灭护卫";
    case Trial::Ordeal:return L"避开交叉潮纹，击退两队入侵者";
    case Trial::Lanterns:return L"取中央灯火送到亮起的灯盏，受击会掉落";
    case Trial::Circuit:return L"按光柱的顺序逐个敲响铜钟";
    case Trial::Battery:return L"弹回弩矢或近身拆掉弩台";
    case Trial::Reliquary:return L"触碰中央机关，可解谜或迎战";
    case Trial::Champion:return L"击败守门人，红色攻击不可弹反";
    case Trial::Sovereign:return L"击败海主，取回灯芯";
    case Trial::Pursuit:return L"追上遁影，打断其远程施法";
    case Trial::Sentinel:return L"击溃盾卫，重击和弹反可破盾";
    }
    return L"";
}
std::wstring siteName(int land,int site){
    const Legend& book=legend(land);
    const Chart& map=chart(land);
    if(site==Harbour)return L"初航灯台";
    if(site==Oasis)return L"中庭灯台";
    if(site==Summit)return L"海门灯台";
    if(site==Throne)return book.ruler;
    if(site==FirstWarden)return book.first;
    if(site==LastWarden)return book.last;
    if(site==Secret)return L"无灯猎场";
    if(errand(site))return book.landmark[site-Petition];
    return std::wstring(site<7?L"前湾 ":L"深湾 ")+std::to_wstring(site<7?site:site-7)
            +L"  ·  "+trialName(map.trials[site]);
}
}
