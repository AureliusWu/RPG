#include "Tide.h"

namespace tide {
namespace {
using R=ReachTask;
constexpr float tau=6.283185307f;
V3 spoke(float a){return {std::sin(a),0,std::cos(a)};}
bool anyOrder(R type){return type==R::Drifters||type==R::Fishery||type==R::Chain;}
bool rhythmic(R type){return type==R::Beacons||type==R::Gate||type==R::Lantern;}
bool moving(R type){return type==R::Drifters||type==R::Fishery;}
bool demandsBattle(R type){return type==R::Chain||type==R::Patrol||type==R::Customs;}
}
bool Chop::hits(V3 point)const{
    const V3 v=point-p;
    float d=length(v);
    if(kind==1)return std::abs(dot(v,dir))<=span&&std::abs(dot(v,cross(V3{0,1,0},dir)))<=radius;
    return kind==2?d>=span&&d<=radius:d<=radius;
}
int Tender::standing()const{
    int n=0;for(auto& f:enemies)n+=int(f.hp>0);return n;
}
int Tender::target()const{
    if(focus>=0&&focus<int(enemies.size())&&enemies[focus].hp>0&&length(enemies[focus].p-p)<=gunRange()+2)return focus;
    float closest=1.e7f;int chosen=-1;
    for(int i=0;i<int(enemies.size());++i){
        auto& f=enemies[i];if(f.hp<=0)continue;
        float d=length(f.p-p)+(f.guard>0?3.f:0.f);
        if(d<closest){closest=d;chosen=i;}
    }
    return chosen;
}
int Tender::nextMark()const{
    int nearest=-1;float bound=1.e7f;
    for(int i=0;i<int(marks.size());++i){
        if(marks[i].done)continue;
        if(!anyOrder(now().type))return i;
        float gap=length(marks[i].p-p);
        if(gap<bound){nearest=i;bound=gap;}
    }
    return nearest;
}
bool Tender::wantsBell()const{
    int i=nextMark();
    return i>=0&&rhythmic(now().type)&&bool(marks[i].code)!=high;
}
V3 Tender::guide()const{
    int next=nextMark();
    if(next>=0)return marks[next].p;
    const int k=target();
    return k>=0?enemies[k].p:p;
}
std::wstring Tender::objective()const{
    using W=std::wstring;
    R type=now().type;
    if(now().lord()){
        if(type==R::Hydra)return L"躲开鲸跃，追击浮上来的头部";
        if(type==R::Conch)return L"水泡能反射，重弩能碎壳";
        if(type==R::Sounder)return L"避开延迟到来的钟浪";
        return L"击中挂着长旗的主舰";
    }
    if(nextMark()<0){
        W count=type==R::Patrol?L"船队  "+std::to_wstring(round+1)+L" / 2  ·  ":L"";
        return count+L"击沉敌船   "+std::to_wstring(standing());
    }
    if(wantsBell())return high?L"敲舷钟，退潮再过金门":L"敲舷钟，涨潮再过青门";
    W instruction;
    switch(type){
    case R::Rescue:instruction=towing?L"送到避风港":L"接近落水者";break;
    case R::Towboat:instruction=towing?L"护送驳船穿过浮标":L"接上驳船的缆绳";break;
    case R::Fishery:instruction=L"追上发光的鱼群";break;
    case R::Chain:instruction=L"切断浮锁，解除炮台装甲";break;
    case R::Lantern:instruction=L"跟随萤火点灯";break;
    case R::Drifters:instruction=L"打捞漂流物";break;
    case R::Gate:instruction=L"靠近发光的水门";break;
    default:instruction=L"穿过亮起的浮标";break;
    }
    return instruction+L"    "+std::to_wstring(step)+L" / "+std::to_wstring(marks.size());
}

void Game::rigDeck(){
    auto& s=boat;
    const auto& leg=s.now();R type=leg.type;
    const int variant=leg.variant;
    const float base=.78f+variant*.629f+boat.route*.413f;
    s.current=spoke(base);
    auto add=[&](V3 p,int code=0,float radius=2.49f){
        s.marks.push_back({p,unit(p),radius,code,false});
    };
    const int extra=s.offShore()?1:0;
    if(type==R::Slalom||type==R::Current){
        int n=(type==R::Current?8:6)+extra;
        for(int i=0;i<n;i++){
            float angle=(i+1)*tau/(n+1);
            if(variant%2)angle*=-1;
            if(i>=4&&variant>0)angle+=.57f;
            add(spoke(angle)*(i%2?6.13f:16.f));
        }
    }else if(type==R::Rescue){
        const int n=(variant?3:2)+extra;
        for(int i=0;i<n;i++){
            V3 v=spoke(base+i*tau/n);
            add(v*16.66f,0,2.95f);add(v*-9.78f,1,3.2f);
        }
    }else if(type==R::Towboat){
        add({-6.62f,0,8.71f},0,2.83f);
        for(int i=0;i<6+extra;i++)add(spoke(base+i*.94f)*(i%2?15.83f:9.46f),1,3.f);
        s.passengerP=s.marks.front().p;
    }else if(type==R::Gate||type==R::Lantern||type==R::Beacons){
        int n=type==R::Gate?7:type==R::Lantern?6:5;
        n+=extra;
        for(int i=0;i<n;i++){
            float a=base+i*(type==R::Gate?2.391f:type==R::Lantern?1.721f:1.166f);
            V3 p=spoke(a)*((i+variant)%3==0?9.36f:16.64f);
            int tide=int(s.high)^((i/2+variant+i)%2);
            add(p,tide,2.86f);
        }
    }else if(moving(type)){
        int n=(type==R::Drifters?6:7)+extra;
        for(int i=0;i<n;i++){
            V3 v=spoke(base+i*tau/n);
            add(v*(i%2?9.5f:15.98f),i,2.71f);
        }
    }else if(type==R::Chain){
        for(int i=0;i<3;i++)add(spoke(base+tau*i/3)*11.48f,i);
    }
    // Leave a continuous navigable ring around each reef. Each one is
    // tested against the actual pickup positions and the launch berth.
    if(!leg.lord()&&!moving(type)){
        int n=type==R::Current?6:3+(variant%3);
        for(int i=0;i<n&&s.route!=0;i++){
            V3 p=spoke(-base+i*tau/n)*(i%2?7.43f:14.56f);
            float r=1.44f+.18f*(i%3);
            bool safe=length(p-s.p)>r+3.8f;
            for(auto& q:s.marks)if(length(q.p-p)<r+3.9f)safe=false;
            if(safe)s.rocks.push_back({p,r,(i%3)==1});
        }
    }
}

void Game::salvage(float dt){
    auto& s=boat;
    const R type=s.now().type;
    if(moving(type)){
        for(auto& m:s.marks)if(!m.done){
            float sign=m.code%2?1.f:-1.f;
            float alpha=std::atan2(m.dir.x,m.dir.z)+sign*s.t*(type==R::Fishery?.181f:.089f);
            m.p=spoke(alpha)*((m.code%2?9.5f:15.98f)+1.26f*std::sin(.983f*s.t+m.code));
        }
    }
    int j=s.nextMark();
    if(j>=0){
        auto& item=s.marks[j];
        bool within=length(s.p-item.p)<item.reach;
        if(within&&s.wantsBell()){
            if(s.change<=0&&s.bell<=0&&msgTime<.01f)
                message(bindLabel(10)+L"   鸣钟换潮   ·   青门要涨潮，金门要退潮",1.46f);
        }else if(within){
            item.done=true;++s.step;s.last=j;
            s.wind=100;s.spirit=std::min(100.f,s.spirit+12);
            mist(item.p,0xffaefff0,2.86f,.58f);cue("pickup");
            if(type==R::Rescue||type==R::Towboat){
                if(!s.towing){s.passengerP=item.p;s.towing=true;cue("glass");}
                else if(type==R::Rescue||s.nextMark()<0){
                    s.towing=false;++s.deliveries;
                    s.hp=std::min(s.hpMax,s.hp+18.f);cue("shrine");
                }
            }
            if(type==R::Gate){
                swell(item.p,{},3.14f,0,1.46f,27,0);
            }else if(type==R::Lantern){
                swell(item.p,{},5.25f,0,.18f,55,3);
            }else if(type==R::Current){
                s.tailwind=1.15f;
            }else if(type==R::Chain){
                if(j<int(s.enemies.size()))s.enemies[j].guard=0;
                cue("reeve");
            }
        }
    }
    if(s.towing){
        V3 delta=s.p-s.passengerP;
        if(length(delta)>2.9f)s.passengerP+=delta*std::min(1.f,dt*3.29f);
    }
    if(!s.standing()&&type==R::Patrol&&s.round==0){
        s.round=1;spawnBoats(1);message(L"援船抵达   ·   第二队正在包抄",2.16f);cue("drag");return;
    }
    if(s.nextMark()<0&&(!demandsBattle(type)&&!s.now().lord()?true:
        s.now().lord()?(!s.enemies.empty()&&s.enemies.front().hp<=0):s.standing()==0)){
        endLeg();
    }
}
}
