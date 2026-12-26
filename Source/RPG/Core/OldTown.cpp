#include "OldTides.h"

namespace tide {
bool DreamPage::valid(const TravelLog& book)const{
    if(camp<0||camp>=OldStreets||decree<0||decree>2||visited>=mark(OldStreets))return false;
    if(!visited)return !camp&&!decree;
    if(!(book.seen&mark(Summit))||!remembers(0)||!remembers(camp))return false;
    if((visited&~3u)&&!remembers(1))return false;
    if((visited&~7u)&&!remembers(2))return false;
    if(remembers(5)&&!remembers(3)&&!remembers(4))return false;
    if((visited&~63u)&&!remembers(5))return false;
    if(remembers(8)&&!remembers(6)&&!remembers(7))return false;
    if(remembers(9)&&(!remembers(6)||!remembers(7)))return false;
    if(remembers(10)&&!remembers(9))return false;
    return remembers(10)==(decree!=0);
}
namespace {
OldTown layOut(int land){
    OldTown town;
    auto& p=town.sites;
    // An old canal, two competing ways into the market, then the court.
    // Every successive pair has room for both banks and a visible gap.
    p={V3{0,0,94},{0,0,63},{0,0,31},{-32,0,17},{32,0,18},
       {0,0,0},{-33,0,-26},{0,0,-34},{35,0,-26},{0,0,-72},{0,0,-106}};
    switch(land){
    case 1:p[0].x=-25;p[4].z=3;p[8].z=-36;p[10].x=23;break;
    case 2:p[0].z=59;p[0].x=-46;p[1].x=-9;p[4].z=33;p[7].x=8;p[8].x=42;p[8].z=-38;p[9].x=-11;p[10].x=-42;p[10].z=-72;break;
    case 3:p[1].x=16;p[3].z=1;p[6].z=-37;p[8].x=42;p[9].x=15;p[10].x=-16;break;
    case 4:p[0].x=-30;p[1].x=10;p[3].z=33;p[4].z=33;p[6].z=-42;p[8].z=-42;p[10].x=30;break;
    case 5:p[0].x=47;p[0].z=66;p[3].x=-46;p[6].x=-41;p[6].z=-12;p[8].x=41;p[8].z=-38;p[9].x=-21;p[10].x=-21;break;
    case 6:p[1].x=-19;p[3].z=26;p[4].z=11;p[6].z=-34;p[8].z=-51;p[10].x=-41;p[10].z=-60;break;
    case 7:p[0].x=32;p[0].z=85;p[1].x=-7;p[3].z=0;p[6].z=-36;p[8].x=42;p[8].z=-40;p[9].x=-25;p[10].x=13;p[10].z=-80;break;
    case 8:p[1].x=-9;p[4].z=34;p[6].z=-45;p[7].x=5;p[8].x=43;p[8].z=-34;p[9].x=11;p[10].x=44;p[10].z=-69;break;
    }
    for(auto& q:p){
        if(land%2==0)q.x=-q.x;
        if(land==3||land==6)q={q.z,0,-q.x};
        else if(land==2||land==7)q={-q.z,0,q.x};
        else if(land==5||land==8)q=-q;
    }
    auto join=[&](int a,int b){town.gates[a]|=mark(b);town.gates[b]|=mark(a);};
    join(0,1);join(1,2);join(2,3);join(2,4);join(3,5);join(4,5);
    join(2,5);join(5,6);join(5,7);join(6,7);join(7,8);
    if(land%3==0)join(4,8);
    else join(5,8);
    join(6,9);join(7,9);join(8,9);join(9,10);
    return town;
}
}
const OldTown& oldTown(int land){
    static const OldTown towns[]={layOut(1),layOut(2),layOut(3),layOut(4),layOut(5),layOut(6),layOut(7),layOut(8)};
    return towns[std::clamp(land,1,SeaCount)-1];
}
bool OldTown::walk(int a,int b,const DreamPage& page)const{
    if(a<0||b<0||!connected(a,b))return false;
    if(a>b)std::swap(a,b);
    if(b==5&&a==2)return page.remembers(5);
    if(b==5)return page.remembers(a)||page.remembers(5);
    if(a==6&&b==7)return page.remembers(6)||page.remembers(7);
    if(b==8)return page.remembers(5)&&(page.remembers(6)||page.remembers(7))&&(a!=4||page.remembers(4));
    if(b==9)return page.remembers(6)&&page.remembers(7)&&(a!=8||page.remembers(8));
    return page.remembers(a);
}
int OldTown::nearest(V3 point)const{
    float best=1e8f;int id=0;
    for(int i=0;i<OldStreets;i++){
        float d=length(point-sites[i]);
        if(d<best){id=i;best=d;}
    }
    return id;
}
int OldTown::locate(V3 point,float margin)const{
    for(int i=0;i<OldStreets;i++)if(plotDistance(point-sites[i])<=plotSize(i)-margin)return i;
    return -1;
}
bool OldTown::floor(V3 p,const DreamPage& page)const{
    int here=locate(p,.25f);
    if(here>=0)return true;
    for(int a=0;a<OldStreets;a++){
        for(int b=a+1;b<OldStreets;b++){
            if(!walk(a,b,page))continue;
            auto link=sites[b]-sites[a];auto step=p-sites[a];
            float t=std::clamp(dot(step,link)/dot(link,link),0.f,1.f);
            if(length(step-link*t)<=walkWidth-.2f)return true;
        }
    }
    return false;
}
int OldTown::next(int a,int b,const DreamPage& page)const{
    if(a==b||a<0||b<0)return a;
    int from[OldStreets]{},q[OldStreets]{},tail=1;
    unsigned seen=mark(a);q[0]=a;
    for(int i=0;i<tail;i++){
        int at=q[i];
        if(at!=a&&!page.remembers(at))continue;
        for(int to=0;to<OldStreets;to++){
            if((seen&mark(to))||!walk(at,to,page))continue;
            from[to]=at==a?to:from[at];
            if(to==b)return from[to];
            q[tail++]=to;seen|=mark(to);
        }
    }
    return -1;
}
}
