#include "Bells.h"

namespace tide {
bool Berth::fight()const{
    return !(refuge()||job==Job::Wheel||job==Job::Ferry||job==Job::Cache||job==Job::Mate||job==Job::Slipway);
}
namespace {
float norm(V3 v){return std::max(std::abs(v.x),std::abs(v.z));}
bool over(const Crossing& s,const Reach& r,V3 p,float margin=0){
    V3 a=r.ports[s.a].pos(),v=r.ports[s.b].pos()-a;
    float k=dot(p-a,v)/dot(v,v);
    return k>=0&&k<=1&&norm(p-a-v*k)<3.14f+margin;
}
}
int Reach::locate(V3 p,float margin)const{
    for(int i=0;i<int(ports.size());i++)
        if(norm(ports[i].pos()-p)<=ports[i].size()-margin)return i;
    return -1;
}
int Reach::nearest(V3 p)const{
    float best=1.e8f;int here=0;
    for(int i=0;i<int(ports.size());i++){
        V3 d=p-ports[i].pos();float dist=dot(d,d);
        if(dist<best){best=dist;here=i;}
    }
    return here;
}
int Reach::find(Job job)const{
    for(int i=0;i<int(ports.size());++i)if(ports[i].job==job)return i;
    return -1;
}
bool spanOpen(const Crossing& street,const PierRecord& state,int answer){
    if((state.done&street.required)!=street.required)return false;
    if(street.state==Span::Names||street.state==Span::Pay)
        return (answer&3)==(street.state==Span::Names?2:3)||state.cleared(street.latch);
    if(street.state>=Span::CrewA&&street.state<=Span::CrewC)
        return (answer&mark(2+int(street.state)-int(Span::CrewA)))||state.cleared(street.latch);
    if(street.latch>=0&&!state.cleared(street.latch))return false;
    switch(street.state){
    case Span::Low:return !state.high;
    case Span::High:return state.high;
    default:return true;
    }
}
bool pierFloor(const Reach& r,const PierRecord& state,int answer,V3 p){
    if(r.locate(p)>=0)return true;
    for(auto& s:r.spans)if(spanOpen(s,state,answer)&&over(s,r,p))return true;
    return false;
}
float pierHeight(const Reach& r,const PierRecord& state,V3 p){
    if(r.locate(p)>=0)return 0;
    for(auto& s:r.spans){
        if(!over(s,r,p,.8f))continue;
        const auto& a=r.ports[s.a];const auto& b=r.ports[s.b];
        float dist=std::min(norm(p-a.pos())-a.size(),norm(p-b.pos())-b.size());
        float grade=s.state==Span::Low?-1.32f:s.state==Span::High&&state.high?.73f:0;
        return grade*std::clamp(dist/3.8f,0.f,1.f);
    }
    return 0;
}
int shortestPier(const Reach& r,const PierRecord& state,int answer,int from,int to,bool anyTide){
    const int n=int(r.ports.size());
    if(from<0||to<0||from>=n||to>=n)return -1;
    int queue[BerthLimit]={},first[BerthLimit]={};
    int read=0,write=1;queue[0]=first[from]=from;
    unsigned seen=mark(from);
    PierRecord other=state;other.high=!state.high;
    while(read<write){
        int i=queue[read++];
        if(i==to)return first[i];
        for(auto& s:r.spans){
            int k=s.other(i);
            if(k<0||(seen&mark(k)))continue;
            if(!spanOpen(s,state,answer)&&!(anyTide&&spanOpen(s,other,answer)))continue;
            queue[write++]=k;first[k]=i==from?k:first[i];seen|=mark(k);
        }
    }
    return -1;
}
}
