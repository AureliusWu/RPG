#include "Hud.h"

namespace tide {
void helmMenu(Canvas& d,const Game& g);
namespace {
using W=std::wstring;
constexpr Color ink=0x041219,gray=0xa8bfc1,salt=0xfff2d1,red=0xff8662,blue=0x85e8d5,amber=0xf1c079;
W number(int value){return std::to_wstring(value);}
void rhombus(Canvas& d,float x,float y,float width,Color hue,float weight=1.79f){
    for(float dx:{1.f,-1.f})for(float dy:{1.f,-1.f})d.line(x+dx*width,y,x,y+dy*width,hue,weight);
}
void sonar(Canvas& d,const Tender& s){
    float x=1430,y=158;
    auto loc=[&](V3 p){return V3{x+p.x*4.35f,0,y+p.z*4.35f};};
    d.rect(x-115,y-115,230,230,ink,.77f);
    for(int j=0;j<40;j++){
        V3 a=loc({22*std::sin(j*.15708f),0,22*std::cos(j*.15708f)}),
           b=loc({22*std::sin((j+1)*.15708f),0,22*std::cos((j+1)*.15708f)});
        d.line(a.x,a.z,b.x,b.z,gray,1.08f,.57f);
    }
    d.line(x,y-92,x,y+92,gray,1,.23f);d.line(x-92,y,x+92,y,gray,1,.23f);
    d.text(x,y-99,L"北",14,salt);
    V3 p=loc(s.p),q=loc(s.guide());
    int j=s.nextMark();
    for(auto& r:s.rocks){
        if(r.r<=0)continue;
        V3 v=loc(r.p);
        d.rect(v.x-r.r*3.6f,v.z-r.r*3.6f,r.r*7.2f,r.r*7.2f,r.breaks?amber:gray,.56f);
    }
    for(auto& f:s.enemies)if(f.hp>0){
        V3 v=loc(f.p);float width=f.boss()?5.f:3.1f;
        d.rect(v.x-width,v.z-width,width*2,width*2,red);
    }
    for(auto& h:s.marks)if(!h.done){
        V3 v=loc(h.p);d.rect(v.x-2,v.z-2,4,4,gray);
    }
    d.line(p.x,p.z,q.x,q.z,amber,1.47f,.66f);
    rhombus(d,q.x,q.z,8,j>=0?amber:red,2.51f);
    V3 along=unit(s.dir),across={-along.z,0,along.x};
    for(float k:{1.f,-1.f}){
        V3 a=p+along*9,b=p-along*5+across*k*5;
        d.line(a.x,a.z,b.x,b.z,blue,3);
    }
    d.rect(p.x-2,p.z-2,4,4,salt);
}
void statuses(Canvas& d,const Game& g){
    auto& s=g.boat;
    V3 aim=cameraTarget(g),eye=aim+V3{0,14,15}*cameraScale(g);
    V3 fwd=unit(aim-eye),up=cross(V3{1,0,0},fwd);
    auto point=[&](V3 v){
        auto q=v-eye;float z=dot(q,fwd),k=1236.36f/std::max(1.f,z);
        return V3{800+q.x*k,0,450-dot(q,up)*k};
    };
    int target=s.target();
    for(int j=0;j<int(s.enemies.size());j++){
        auto& f=s.enemies[j];if(f.hp<=0)continue;
        if(f.boss()){
            d.rect(493,30,614,73,ink,.87f);
            W stage=f.phase==1?L"初潮":L"怒潮";
            d.text(800,55,W(s.now().title)+L"    /    "+stage,25,salt,0,true);
            d.rect(512,81,576,9,0x66313b);d.rect(512,81,576*f.hp/f.cap,9,red);
            if(f.guard>0)d.rect(512,92,576,4,0xc69aea);
        }
        V3 a=point(f.p+V3{0,f.boss()?4.95f:3.34f,0});
        if(a.x<54||a.x>1546||a.z<112||a.z>733||f.boss())continue;
        if(a.x<435&&a.z<203)continue;
        d.rect(a.x-38,a.z-5,76,10,ink,.86f);
        d.rect(a.x-35,a.z-2,70*f.hp/f.cap,4,f.guard>0?0xbd93fb:red);
        if(j==target&&length(f.p-s.p)<=s.gunRange()+f.radius)rhombus(d,a.x-46,a.z,4,amber);
    }
    {
        // The glyph direction also distinguishes gates when the audio is off.
        if(s.nextMark()>=0&&(s.now().type==ReachTask::Gate||s.now().type==ReachTask::Beacons||s.now().type==ReachTask::Lantern)){
            auto& mark=s.marks[s.nextMark()];
            auto p=point(mark.p+V3{0,3.98f,0});
            if(p.x>80&&p.x<1470&&p.z>218&&p.z<711&&length(mark.p-s.p)>3.f){
                d.rect(p.x-36,p.z-15,72,30,ink,.87f);d.text(p.x,p.z,mark.code?L"涨潮":L"退潮",18,mark.code?blue:amber);
            }
        }
    }
    // Show a pulse train rather than four simultaneous full-width lines.
    std::vector<float> crests;
    for(auto& h:s.swells)if(h.kind==1)crests.push_back(h.time);
    if(s.now().type==ReachTask::Sounder&&!crests.empty()&&g.msgTime<=0){
        std::sort(crests.begin(),crests.end());
        d.rect(651,123,298,46,ink,.89f);
        d.text(675,146,L"钟浪",19,salt,-1);
        for(int i=0;i<4&&i<int(crests.size());i++){
            float x=757.f+i*46;
            Color c=!i?red:gray;
            d.rect(x-16,140,32,12,0x594049);
            d.rect(x-16,140,32*std::clamp(1-crests[i]/2.86f,0.f,1.f),12,c);
            if(!i)rhombus(d,x,132,3,amber,1.5f);
        }
    }
    bool danger=false;
    for(auto& wave:s.swells)if(wave.kind!=3&&wave.hits(s.p)&&wave.time<.9f&&wave.time>s.safe)danger=true;
    if(danger){
        V3 p=point(s.p);
        d.rect(p.x-72,p.z+65,144,33,ink,.98f);d.text(p.x,p.z+81,L"驶离浪区",20,red);
    }
}
W tip(const Game& g){
    auto& s=g.boat;
    if(s.change>0)return s.high?L"正在退潮":L"正在涨潮";
    if(s.wantsBell())return s.bell>0?L"舷钟蓄力中":g.bindLabel(10)+L"    鸣钟切换水位";
    if(s.now().type==ReachTask::Current||s.now().type==ReachTask::Towboat)
        return g.bindLabel(10)+L"    换潮反转水流";
    if(s.now().type==ReachTask::Chain&&s.nextMark()>=0)return L"先找金色菱形，再击沉炮台";
    if(s.now().type==ReachTask::Lantern)return L"点灯震伤附近敌船";
    if(s.now().type==ReachTask::Gate)return L"穿门后迅速驶离";
    if(s.now().type==ReachTask::Slalom)return g.directionKeys()+L"   跟随船边箭头";
    if(s.now().type==ReachTask::Rescue)return L"送回一人可修复船体";
    if(s.now().type==ReachTask::Fishery)return L"靠近鱼群即可点亮";
    if(s.nextMark()>=0)return L"靠近发光水圈即可收取";
    if(s.now().type==ReachTask::Conch&&!s.enemies.empty()&&s.enemies.front().guard>0)return g.bindLabel(5)+L"    击碎外壳";
    return s.t<5?L"射程内自动开火    ·    齐射可追加":g.bindLabel(6)+L"    金弹贴身时弹反";
}
}
void drawHelm(Canvas& d,const Game& g){
    if(!g.playing()){helmMenu(d,g);return;}
    auto& s=g.boat;
    statuses(d,g);
    if(s.hurt>0){
        float strength=s.hurt*(g.save.trip.steady?.43f:1.14f);
        d.rect(0,0,1600,12,red,strength);d.rect(0,888,1600,12,red,strength);
    }
    d.rect(43,37,403,159,ink,.83f);
    d.text(66,63,W(s.area().name)+L"   /   "+number(s.leg+1)+L" · "+number(int(s.area().legs.size())),20,amber,-1);
    d.text(66,102,s.now().title,30,salt,-1,true);
    auto tide=s.high?L"涨潮":L"退潮";
    d.text(418,101,tide,19,s.high?blue:amber,1);
    d.text(66,142,s.objective(),20,s.wantsBell()?amber:salt,-1);
    d.text(66,174,tip(g),18,gray,-1);
    sonar(d,s);
    if(g.msgTime>0){
        d.rect(475,128,650,41,ink,.89f);d.text(800,148,g.msg,20,salt);
    }
    d.rect(43,730,387,126,ink,.88f);
    d.text(64,754,rigName(s.rig),20,salt,-1,true);
    d.text(408,754,number(int(std::ceil(s.hp)))+L" / "+number(int(s.hpMax)),19,s.hp>s.hpMax*.33f?salt:red,1);
    auto bar=[&](float y,float value,Color color){
        d.rect(65,y,342,10,0x334452);d.rect(65,y,342*std::clamp(value,0.f,1.f),10,color);
    };
    bar(778,s.hp/s.hpMax,red);bar(800,s.wind*.01f,blue);bar(822,s.spirit*.01f,amber);
    if(s.fury>0){d.rect(45,682,164,36,ink,.88f);d.text(125,700,L"回潮铃护盾",19,blue);}
    struct Command {int button;W label;float ready,period;bool disabled;};
    Command icons[]={
        {4,L"齐射",s.shot,1.81f,false},{5,L"重弩",s.blast,2.91f,s.wind<(s.flag==8?30.4f:38.f)},
        {7,L"冲浪",s.dash,.75f,s.wind<(s.rig==0?19.f:27.f)*(s.flag==8?.8f:1.f)},
        {6,L"弹反",s.braceWait,.78f,false},{10,L"换潮",s.bell,s.rig==2?2.1f:3.1f,false},
        {8,L"归潮",100-s.spirit,100,false},{9,L"修补 "+number(s.patches),s.repair,2.31f,!s.patches}};
    d.rect(451,762,1106,94,ink,.89f);
    for(int j=0;j<7;j++){
        auto& ability=icons[j];
        float x=530.f+158*j;
        bool available=!ability.disabled&&ability.ready<=0;
        Color c=available?(j==4&&s.wantsBell()?amber:salt):gray;
        d.text(x,789,g.bindLabel(ability.button),18,available?blue:gray);
        d.text(x,820,ability.label,20,c);
        d.rect(x-54,841,108,3,0x354959);
        if(!ability.disabled)d.rect(x-54,841,108*(1-ability.ready/ability.period),3,available?amber:blue);
    }
    d.rect(1190,698,367,43,ink,.76f);
    d.text(1373,719,g.bindLabel(11)+L"  切换目标        "+g.bindLabel(12)+L"  操船手记",18,salt);
}
}
