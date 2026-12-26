#include "Hud.h"

namespace tide {
namespace express {
using W=std::wstring;
constexpr Color page=0x051014,ink=0x0d232c,milk=0xffecd1,fog=0xadbfbc,salt=0x7bebe5,
                amber=0xe9b568,alarm=0xff9460,line=0x47615d;
W number(int n){return std::to_wstring(n);}
void jewel(Canvas& d,float x,float y,float size,Color c,bool active){
    for(int i:{1,-1})for(int j:{1,-1})d.line(x+i*size,y,x,y+j*size,c,1.74f);
    if(active)d.rect(x-size*.34f,y-size*.34f,size*.68f,size*.68f,c);
}
void row(Canvas& d,const Game& g,int id,const W& label,bool open=true){
    float y=485.f+70*id;
    bool lit=id==g.cursor;
    Color dye=lit?(open?amber:alarm):open?milk:fog;
    d.rect(463,y,674,59,lit?dye:ink,lit?.14f:.62f);
    d.line(463,y+59,1137,y+59,lit?dye:line,lit?2.f:1.f,.76f);
    if(lit)jewel(d,497,y+29,7,dye,true);
    d.text(800,y+29,label,24,dye,0,true);
}
void guide(Canvas& d,const Game& g){
    d.text(800,97,L"两列夜车，向右开",47,milk,0,true);
    const W leap=g.bindLabel(10);
    W headings[]={L"南北两车",L"过横梁",L"信号与门锁",L"免费托运",L"下车与回程"};
    W copy[][2]={
        {leap+L" 勾住另一列车。越过车缝的一刻可以避开横梁和敌袭。",L"走到亮圈点灯，或击退本节守卫。连桥打开后向右走。"},
        {L"交叉线出现的那列车即将迎来横梁，打在玩家和敌人身上。",L"等刻度接近右端时跃轨，回潮更快，也能让横梁打得更重。"},
        {L"接力灯需要连着踩。救人时跟随下一道亮圈即可。",g.bindLabel(4)+L" 轻击第一只箱扣，换车后用 "+g.bindLabel(5)+L" 重击第二只。"},
        {L"每站第一节北车左端都有一件行李。第一节过完前，靠近金箱接单。",L"受击掉落后可拾回。四站全部送到，可佩戴乘客送的车章。"},
        {L"每清一节车厢记一次进度。阵亡可重试本节，不会遗失岸上的遗烬。",L"回到灯台换乘，按 "+g.bindLabel(5)+L" 选车次。可以补送行李，旧奖励不重复领。"}
    };
    for(int i=0;i<5;i++){
        float y=178+106.f*i;
        d.line(207,y,1393,y,line);
        d.text(319,y+50,headings[i],27,amber,0,true);
        for(int j=0;j<2;j++)d.text(480,y+33+j*37,copy[i][j],22,j?fog:milk,-1);
    }
    d.rect(592,749,416,65,amber,.13f);
    d.text(800,782,g.gamepad?L"B   返回":L"Esc   返回",22,amber);
}
void table(Canvas& d,const Game& g){
    const auto& t=g.save.tickets;
    d.text(168,91,L"天 尽 夜 车",44,milk,-1,true);
    d.text(1431,99,L"通车  "+number(t.complete())+L" / 7     托运  "+number(t.total())+L" / 28",22,amber,1);
    d.line(148,147,1450,147,amber);
    for(int i=0;i<RailLines;i++){
        float y=177+i*80.f;
        auto& route=nightLine(i);
        const auto& v=t.lines[i];
        bool open=g.lineKnown(i),lit=i==g.cursor;
        Color c=lit?amber:open?milk:fog;
        if(lit)d.rect(149,y,1302,74,amber,.112f);
        d.line(149,y+74,1451,y+74,lit?amber:line);
        jewel(d,187,y+37,9,c,lit);
        d.text(221,y+37,route.name,26,c,-1,true);
        d.text(641,y+37,route.traveller,21,open?salt:fog,-1);
        for(int n=0;n<4;n++)jewel(d,968+n*31.f,y+37,8,v.delivered(n)?amber:line,v.delivered(n));
        W status=!open?L"尚未通车":v.arrived()?L"已抵达":L"已过  "+number(v.progress)+L" / 20";
        d.text(1404,y+37,t.benefit==i+1?L"已佩章    "+status:status,21,c,1);
    }
    int index=g.cursor;
    auto& service=nightLine(index);
    W text=g.lineKnown(index)?W(service.blessing):W(L"先通过  ·  ")+reach(service.pier).name;
    d.text(798,782,text,22,salt);
    if(t.canWear(index+1))d.text(798,839,g.bindLabel(5)+(t.benefit==index+1?L"   取下车章":L"   佩戴车章"),21,amber);
}
}
void drawTrains(Canvas& d,const Game& g){
    using namespace express;
    const auto& r=g.train;
    auto& path=r.path();
    auto& v=g.ticket();
    if(g.railMenu()){
        d.rect(0,0,1600,900,page,.927f);
        if(g.mode==Mode::RailGuide){guide(d,g);return;}
        if(g.mode==Mode::Timetable)table(d,g);
        else{
            d.text(800,102,L"天  尽  夜  车    /    "+W(path.name),23,amber,0,true);
            d.line(314,151,1286,151,line);
            bool door=g.mode==Mode::TrainDoor,receipt=g.mode==Mode::Stamp;
            W title=door?r.block().title:receipt?path.traveller:g.mode==Mode::RailPause?L"挂起车灯":g.mode==Mode::Derail?L"失足坠海":L"这一站到了";
            d.text(800,214,title,45,milk,0,true);
            W text=door?path.text:receipt?v.parcels()==RailStops?path.delivered:path.unfinished:
                L"第 "+number(r.stop+1)+L" 站     "+r.block().title+L"     /     第 "+number(r.car+1)+L" 节";
            d.text(800,293,text,23,milk);
            W sub=door?W(path.traveller)+L"    "+path.request:receipt?W(path.blessing):
                W(r.wasClear?L"本站已送达":r.parcel?L"行李在手":L"尚未托运")+L"      跃轨  "+number(r.leaps)+L"      擦梁  "+number(r.shifts)+L"      击中守卫  "+number(r.broken);
            d.text(800,345,sub,21,salt);
            for(int i=0;i<RailStops;i++){
                float x=666+i*89.f;
                if(i<3)d.line(x+14,405,x+75,405,line);
                jewel(d,x,405,11,i==r.stop?milk:v.delivered(i)?amber:line,v.delivered(i));
                d.text(x,443,number(i+1),17,i==r.stop?milk:fog);
            }
            if(door){
                int at=r.stop==v.platform()&&!v.arrived()?v.progress%Cars:0;
                row(d,g,0,L"上车    /    第 "+number(r.stop+1)+L" 站    ·    第 "+number(at+1)+L" 节");
                row(d,g,1,L"从本站第一节上车   /   代送行李");
                row(d,g,2,L"查看跃轨、托运与回程");row(d,g,3,L"先不上车");
            }else if(g.mode==Mode::RailPause){
                row(d,g,0,L"继续行车");row(d,g,1,L"行车手册");row(d,g,2,L"重试当前一节");row(d,g,3,L"保留进度，回到岸上");
            }else if(g.mode==Mode::Derail){
                row(d,g,0,L"重试当前一节");row(d,g,1,L"重试本站");row(d,g,2,L"保留进度，回到岸上");
            }else if(receipt){
                row(d,g,0,r.route>=0?W(L"下车    /    ")+reach(r.route).name:W(L"回到时刻表"));
                bool own=g.save.tickets.canWear(r.line+1);
                row(d,g,1,!own?L"送齐四件行李后可领章":g.save.tickets.benefit==r.line+1?L"取下车章":L"佩戴这枚车章",own);
                row(d,g,2,L"再乘一次末站");
            }else{
                row(d,g,0,L"下一站    /    "+W(path.stops[std::min(r.stop+1,3)].title));
                row(d,g,1,L"再乘本站   /   补送行李");row(d,g,2,L"下车休息");
            }
            if(door)d.text(800,799,(g.gamepad?W(L"方向键左右"):W(L"←   →"))+L"    选择已到过的站      /      "+g.bindLabel(10)+L"   跃到另一列夜车",18,amber);
            if((door||g.mode==Mode::Transfer)&&g.save.tickets.canWear(r.line+1)){
                W toggle=g.save.tickets.benefit==r.line+1?L"  取下车章":L"  佩戴车章";
                d.text(800,847,W(path.blessing)+L"     /     "+g.bindLabel(5)+toggle,20,salt);
            }
        }
        d.text(148,852,g.gamepad?L"B   返回":L"Esc   返回",19,fog,-1);
        d.text(1450,852,g.gamepad?L"A   确定":L"Enter   确定",19,milk,1);return;
    }
    d.rect(599,29,402,87,page,.734f);
    d.text(800,56,W(r.block().title)+L"    /    "+number(r.stop+1)+L" · 4",21,milk,0,true);
    for(int k=0;k<5;k++){
        float x=683+k*58.5f;
        if(k<4)d.line(x+10,91,x+48,91,line,2.f);
        jewel(d,x,91,8,k<=r.car?amber:line,k<r.car||(k==r.car&&r.cleared));
    }
    d.text(1547,58,path.name,25,milk,1,true);
    W bag=r.wasClear||r.stamped?L"已送达":r.parcel?path.gift:r.dropped?L"行李掉落":L"行李   "+number(v.parcels())+L" / 4";
    d.text(1547,100,bag,19,r.dropped?alarm:amber,1);
    W hint=g.railHint();
    if(!hint.empty()){
        float w=std::max(255.f,32.f+11.55f*float(hint.size()));
        d.rect(800-w,139,w*2,45,page,.91f);
        d.text(800,161,hint,21,r.beam?alarm:r.recent>0?salt:amber);
        if(r.beam)d.rect(800-w,182,2*w*(1-r.alarm/r.duration),3,alarm);
    }
    d.rect(44,750,254,67,page,.844f);
    d.text(64,780,g.bindLabel(10)+L"   跃轨   /   "+(r.rail<0?L"北车":L"南车"),21,r.cool>0?fog:salt,-1);
    d.rect(45,813,252*std::clamp(1-r.cool/.925f,0.f,1.f),3,salt);
    W detail=g.freightHint();
    if(r.needed()&&!r.cleared)detail+=L"     "+number(r.signal)+L" / "+number(r.needed());
    d.rect(367,830,866,50,page,.847f);
    d.text(800,855,detail,21,r.cleared?amber:milk);
    if(r.charge>0&&!r.cleared)d.rect(367,877,866*r.charge/(g.save.trip.gentle?10.4f:5.67f),3,amber);
    d.text(47,854,g.gamepad?L"菜单键   暂停":L"Esc   暂停",19,fog,-1);
    d.text(1547,854,g.bindLabel(12)+L"   行车手册",19,milk,1);
    if(g.paired())d.text(1547,804,g.bindLabel(14)+L"   "+weapons[g.reserveArm()],19,g.exchange.offer>0?salt:amber,1);
}
}
