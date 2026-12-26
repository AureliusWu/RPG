#include "Hud.h"
#include "../Core/Impact.h"

namespace tide {
namespace {
using W=std::wstring;
constexpr Color soot=0x041016,deep=0x10212a,salt=0xd7e4d9,fog=0x9bb7bc,amber=0xebbf77,paper=0xffefd1,
                aqua=0x8ce8d7,peach=0xff956b,ash=0x72929b;
void jewel(Canvas& d,float x,float y,float r,Color c,float w=2){
    for(float s:{1.f,-1.f})for(float t:{1.f,-1.f})d.line(x+s*r,y,x,y+t*r,c,w);
}
const wchar_t* cueFor(const Berth& b){
    switch(b.job){
    case Job::Dock:case Job::Camp:return L"左侧换乘，右侧灯台休整";
    case Job::Wheel:return L"在中央卸下主缆，放下捷径";
    case Job::Slipway:return L"接通两地后，在台心搭乘捷径";
    case Job::Choir:return L"按下白印，在回声散去前按金印";
    case Job::Needle:return L"松开发条，将钟锤引向守卫";
    case Job::Tower:return L"诱使守卫走进钟锤落点";
    case Job::Bastion:return L"三队守军，鸣钟可短暂定住小兵";
    case Job::Orrery:return L"跟随指引转动光镜，绕开聚光线";
    case Job::Carillon:return L"按钟谱的方位，依次敲响排钟";
    case Job::Rescue:return L"打开囚笼，带旅人到对岸";
    case Job::Hunt:return L"追兵会在第一队倒下后现身";
    case Job::Cache:return L"在中央拾取遗物";
    case Job::Mate:return L"交谈并决定旅人的去向";
    case Job::Glass:case Job::Wake:return L"低潮取物，高潮送往浮台";
    case Job::Tow:return L"从中间牵船，依次靠近浮标";
    case Job::Relay:case Job::Flare:return L"依次触碰光柱并击退敌人";
    case Job::Seal:return L"先砸掉锚石解除敌军护甲";
    case Job::Kiln:return L"退潮灼烧敌我，涨潮淹熄火炉";
    case Job::Duel:case Job::LastBell:return L"首领战，胜利后可在场内再战";
    case Job::Ferry:return L"完成带星标的委托后在此登船";
    case Job::Ransom:return L"击败狱卒获得船工遗物";
    case Job::Hull:return L"在船腹找到新武器引潮枪";
    default:return L"击退守卫，打通航道";
    }
}
void diagram(Canvas& d,const Game& g,bool small){
    auto& r=g.reachMap();auto& log=g.sheet();
    auto scale=[&](V3 v){return small?V3{1420+(v.x-534)*.232f,0,618+(v.z-462)*.232f}:v;};
    for(auto& span:r.spans){
        V3 a=scale(billPoint(r,span.a)),b=scale(billPoint(r,span.b));
        bool open=spanOpen(span,log,g.passageKey());
        Color c=open?(span.state==Span::Low?amber:span.state==Span::High?aqua:0xabbbb1):0x59747b;
        float width=small?1.8f:3.1f;
        if(open)d.line(a.x,a.z,b.x,b.z,c,width,.87f);
        else for(int j=0;j<8;j++){
            V3 u=a+(b-a)*(j/8.f),v=u+(b-a)*.068f;
            d.line(u.x,u.z,v.x,v.z,c,width*.64f,.82f);
        }
        if(small||(span.state==Span::Open&&open))continue;
        V3 mid=(a+b)*.5f;
        W desc=span.state==Span::Low?L"退":span.state==Span::High?L"涨":span.state==Span::Pay?L"据":span.state==Span::Names?L"名":L"闸";
        if(span.state>=Span::CrewA)desc=span.state==Span::CrewA?L"七":span.state==Span::CrewB?L"戚":L"荻";
        else if(!open&&(span.required||(span.latch>=0&&!log.cleared(span.latch)&&span.state!=Span::Names&&span.state!=Span::Pay)))desc=L"锁";
        d.rect(mid.x-13,mid.z-14,26,28,deep);
        d.text(mid.x,mid.z,desc,18,open?c:ash);
    }
    int here=r.nearest(g.hero.p),goal=g.bellGoal();
    for(int i=0;i<int(r.ports.size());i++){
        V3 v=scale(billPoint(r,i));const auto& b=r.ports[i];
        bool current=here==i,selected=!small&&g.cursor==i;
        bool done=log.cleared(i)||((log.seen&mark(i))&&b.refuge());
        bool key=r.required&mark(i);
        Color c=current?paper:done?aqua:b.boss()?peach:key||i==goal?amber:ash;
        float k=small?4.3f:15.f;
        d.rect(v.x-k,v.z-k,2*k,2*k,soot,.96f);
        if(selected)jewel(d,v.x,v.z,k+11.f,amber,2.5f);
        jewel(d,v.x,v.z,k,c,small?1.5f:2.f);
        if(small){
            if(current)d.rect(v.x-2,v.z-2,4,4,paper);
            if(goal==i)jewel(d,v.x,v.z,k+3.f,amber,1.5f);
            continue;
        }
        if(done&&!b.refuge()){
            d.line(v.x-7,v.z,v.x-2,v.z+5,c,2.14f);
            d.line(v.x-2,v.z+5,v.x+7,v.z-6,c,2.14f);
        }else if(key&&!b.refuge()&&b.job!=Job::Ferry&&b.job!=Job::Mate&&b.job!=Job::Slipway&&!b.boss()){
            jewel(d,v.x,v.z,7,c,1.88f);d.rect(v.x-1.5f,v.z-1.5f,3,3,c);
        }else{
            W icon=b.refuge()?L"灯":b.job==Job::Ferry?L"船":b.job==Job::Mate?L"人":b.job==Job::Slipway?L"梯":b.boss()?L"王":b.job==Job::Wheel?L"闸":L"·";
            d.text(v.x,v.z,icon,15,c);
        }
        d.rect(v.x-70,v.z+27,140,25,soot,.93f);
        d.text(v.x,v.z+39,b.name,18,selected?paper:c);
        if(current)d.text(v.x,v.z-38,L"所在",16,paper);
        if(g.ashHere()&&r.nearest(g.save.grave)==i)d.text(v.x+31,v.z-21,L"烬",18,peach);
    }
}
void unfolded(Canvas& d,const Game& g){
    auto& r=g.reachMap();const auto& b=r.ports[g.cursor];
    d.rect(0,0,1600,900,soot,.957f);
    d.text(102,90,r.name,43,paper,-1,true);
    d.text(970,96,g.sheet().high?L"涨潮    /    通行浮桥":L"退潮    /    通行海床",22,g.sheet().high?aqua:amber,1);
    d.line(100,146,1500,146,amber,1,.56f);
    d.line(1008,183,1008,753,ash,1,.48f);
    diagram(d,g,false);
    d.text(1070,222,g.save.bells.place>=Belfry?L"倒  悬  钟  城":L"第  十  七  声  钟",18,amber,-1);
    d.text(1070,281,b.name,36,paper,-1,true);
    W cue=cueFor(b);
    if(b.job==Job::Slipway)cue=W(g.save.bells.opened(b.score)?L"直达   ":L"先到   ")+reach(b.score).ports[0].name;
    if(g.save.bells.place==Zenith&&b.job==Job::LastBell&&!g.sheet().cleared(g.cursor))
        cue=L"先拿到缄默钟舌与悬索";
    if(b.job==Job::Wheel&&g.save.bells.place>=Belfry)cue=L"扳动发条，等悬门松开";
    d.text(1070,348,cue,21,fog,-1);
    d.text(1070,418,(r.required&mark(g.cursor))?L"主航路":b.refuge()?L"灯台":L"沿途发现",18,amber,-1);
    d.text(1480,418,g.sheet().cleared(g.cursor)?L"已完成":g.sheet().seen&mark(g.cursor)?L"已到达":L"尚未抵达",18,aqua,1);
    d.line(1070,449,1480,449,ash,1,.46f);
    jewel(d,1079,493,7,amber,2);d.rect(1077,491,4,4,amber);
    d.text(1101,493,L"主航路     ·     虚线暂不可通行",20,salt,-1);
    d.text(1070,539,L"涨   浮船接桥         退   海床露出",19,fog,-1);
    d.text(1070,581,L"锁   需先通过附近试炼或绞轮",19,fog,-1);
    d.text(1070,623,g.save.bells.place>=Belfry?L"七 / 戚 / 荻    旅人留岸可提前开闸":L"名   船头刻名         据   学徒收据",19,fog,-1);
    W action=b.refuge()&&(g.sheet().seen&mark(g.cursor))&&g.echo.active<0?L"传送到灯台":
            g.echo.pin==g.cursor?L"取消标记":L"标记目的地";
    d.rect(1070,673,411,57,amber,.15f);
    d.text(1276,701,action,24,amber);
    W route=g.lampHint(g.cursor);
    if(!route.empty())d.text(1276,764,route,19,g.lampPath(g.cursor)==LampPath::Clear?salt:fog);
    d.text(100,799,r.hint,20,salt,-1);
    d.text(100,851,g.gamepad?L"方向键  选地点       A  确认       B  返回":L"方向键  选地点       Enter  确认       M / Esc  返回",18,fog,-1);
    d.text(1480,851,g.gamepad?L"Y    泊岸手记  /  船印":L"B    泊岸手记  /  船印",20,amber,1);
}
}
void drawBellMenu(Canvas& d,const Game& g){
    if(g.mode==Mode::Waybill){unfolded(d,g);return;}
    drawBellCards(d,g);
}
void drawBellHud(Canvas& d,const Game& g){
    const auto& page=g.sheet();
    W tide=g.echo.shift>0?(page.high?L"正在退潮":L"正在涨潮"):page.high?L"涨 潮    /    浮 桥":L"退 潮    /    海 床";
    d.text(1539,137,tide,20,page.high?aqua:amber,1);
    if(g.echo.active<0&&g.save.trip.tracker){
        d.rect(1300,512,240,229,soot,.77f);
        diagram(d,g,true);
        d.text(1420,710,g.bindLabel(12)+L"  ·  展开航图",16,amber);
    }
    if(g.echo.door>=0||g.echo.shift>0){
        float delay=g.echo.shift>0?g.echo.shift:g.echo.doorTime;
        float full=g.echo.shift>0?(g.save.bells.place>=Belfry?1.16f:.69f):.89f;
        d.rect(1336,157,203,5,deep);
        d.rect(1336,157,203*std::clamp(1.f-delay/full,0.f,1.f),5,amber);
    }
    if(g.echo.active>=0){
        const auto& berth=g.reachMap().ports[g.echo.active];
        Job job=berth.job;
        int step=g.echo.step;
        if(g.echo.protectedFromChime()){
            d.rect(56,163,148,31,soot,.79f);
            d.text(130,179,g.echo.ending?L"归船  ·  挡一次":L"护盾  ·  挡一次锤",17,aqua);
            d.rect(56,194,148*(g.echo.ward?1.f:std::min(1.f,g.echo.shieldTime/2.35f)),2,aqua);
        }
        if(g.echo.armed){
            W clue=cueFor(berth);
            if(g.echo.ending==1)clue=step%2?L"把旅人送上北面的船":L"敲铃接回旅人";
            else if(g.echo.ending==2)clue=step%2?L"涨潮放灯":L"退潮取灯";
            else if(job==Job::Glass||job==Job::Wake)clue=step%2?L"涨潮送铅字":L"退潮取铅字";
            else if(job==Job::Choir)clue=step%2?L"按金印合鸣":L"按白印留下回声";
            else if(job==Job::Rescue)clue=step%2?L"将旅人带到岸边":L"打开囚笼";
            else if(job==Job::Carillon)clue=L"按钟谱敲钟";
            else if(job==Job::Orrery)clue=L"转动光镜";
            else if(job==Job::Needle)clue=L"松发条，避落锤";
            else if(job==Job::Tow)clue=g.echo.channel?L"牵船靠近浮标":L"先到中间牵船";
            else if(job==Job::Relay||job==Job::Flare)clue=L"触碰光柱";
            if(g.wantTide())clue=page.high?L"先鸣钟退潮":L"先鸣钟涨潮";
            d.rect(1230,207,310,41,soot,.81f);
            d.text(1527,227,clue+L"    "+std::to_wstring(step)+L" / "+std::to_wstring(g.stationCount()),20,amber,1);
            if(job==Job::Choir&&step%2&&g.echo.lastStep>0){
                d.rect(1230,249,310,6,deep);
                d.rect(1230,249,310*std::clamp(g.echo.delay/g.echo.lastStep,0.f,1.f),6,paper);
            }
            if(job==Job::Carillon||job==Job::Orrery){
                constexpr const wchar_t* directions[]={L"北",L"西",L"南",L"东"};
                int count=g.stationCount();
                for(int j=0;j<count;j++){
                    int n=job==Job::Carillon?g.noteAt(j):(j*3+berth.score)%4;
                    float x=1564.f-51*(count-j);
                    d.rect(x-23,256,46,42,soot,.86f);
                    d.text(x,277,directions[n],21,j==step?paper:j<step?aqua:ash);
                    if(j==step)d.rect(x-23,298,46,3,amber);
                    if(j<step)d.line(x-17,277,x+17,277,aqua,1.7f);
                }
            }
        }else if(job==Job::Bastion)d.text(1539,221,L"登船守军  "+std::to_wstring(g.echo.round+1)+L" / 3",19,amber,1);
        else if(g.arena&&g.save.trip.tracker&&!g.mobs.empty()){
            const auto& f=g.mobs[0];
            W tip;
            if(f.role==Role::Double)tip=f.phase>1?L"站上白镜出刀，再闪离":L"离开你出刀时的落点";
            if(f.role==Role::Cantor)tip=page.high?L"涨潮横扫  /  鸣钟护身":L"退潮环击  /  鸣钟护身";
            if(f.role==Role::Mariner&&f.phase>1)tip=page.high?L"引锚撞上浮船":L"引锚卡进礁石";
            if(f.role==Role::Mariner&&f.phase>1&&f.state==Act::Windup&&blockedAnchor(g,f,contactTide(g,f))>=0)
                tip=f.pct()<.37f?L"锚线已对准  /  稳住方向":L"锚线已锁  /  准备追击";
            if(!tip.empty()){
                d.rect(1272,210,267,34,soot,.76f);
                d.text(1527,227,tip,18,salt,1);
            }
        }
    }
    W text=g.bellPrompt();
    if(g.arena&&g.echo.active>=0&&g.save.bells.place>=Belfry&&g.save.trip.tracker){
        float due=5.f;
        for(const auto& strike:g.echo.blasts)
            if(strike.kind!=1&&strike.left>0&&length(strike.where-g.hero.p)<=strike.radius)due=std::min(due,strike.left);
        if(due<5.f){
            int tenths=std::max(1,int(std::ceil(due*10)));
            W label=L"落锤   "+std::to_wstring(tenths/10)+L"."+std::to_wstring(tenths%10)+L" 秒";
            bool safe=(g.echo.shieldTime>=due)||(g.echo.shift>0&&g.echo.shift<due&&g.echo.shift+2.35f>due);
            bool ready=!safe&&!text.empty()&&due>1.18f&&g.echo.cool<=0&&g.hero.state==Act::Idle;
            W action=safe?L"护盾抵挡":ready?g.bindLabel(10)+L"   鸣钟挡锤":L"离开落点";
            Color ink=safe?aqua:ready?amber:peach;
            d.rect(1242,252,297,43,soot,.92f);
            d.text(1255,273,label,18,paper,-1);
            d.text(1527,273,action,18,ink,1);
            d.rect(1242,294,297*std::min(1.f,due/3.15f),3,ink);
        }
    }
    if(!text.empty()){
        d.rect(537,684,526,47,soot,.84f);
        d.text(800,707,g.bindLabel(10)+L"    "+text,22,paper);
    }
    int i=g.pier();
    if(g.echo.active<0&&i>=0&&g.reachMap().ports[i].refuge()){
        d.text(800,647,L"左侧青灯  ·  换乘       右侧金灯  ·  休整",18,salt);
    }
}
}
