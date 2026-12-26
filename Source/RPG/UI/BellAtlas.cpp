#include "Hud.h"

namespace tide {
namespace {
using W=std::wstring;
constexpr Color soot=0x041016,deep=0x10212a,salt=0xd7e4d9,fog=0x9bb7bc,amber=0xebbf77,paper=0xffefd1,
                aqua=0x8ce8d7,peach=0xff956b,ash=0x72929b;
void jewel(Canvas& d,float x,float y,float r,Color c,float w=2){
    for(float s:{1.f,-1.f})for(float t:{1.f,-1.f})d.line(x+s*r,y,x,y+t*r,c,w);
}
void dash(Canvas& d,float x,float y,float length,Color c){
    d.line(x-length,y,x-12,y,c,1,.68f);d.line(x+12,y,x+length,y,c,1,.68f);
    jewel(d,x,y,5,c,2);
}
void card(Canvas& d,const Game& g,int id,const W& title,const W& help){
    float y=490.f+id*86;
    const bool active=g.cursor==id;
    if(active){
        d.rect(410,y,780,77,amber,.105f);
        for(float a:{y,y+77})d.line(410,a,1190,a,amber,1.15f,.7f);
        jewel(d,443,y+38,8,amber,2);jewel(d,443,y+38,3,amber,3);
    }
    d.text(474,y+24,title,24,active?paper:salt,-1,true);
    d.text(474,y+56,help,18,active?amber:fog,-1);
}
const wchar_t* cueFor(const Berth& b){
    switch(b.job){
    case Job::Dock:case Job::Camp:return L"左侧换乘，右侧灯台休整";
    case Job::Wheel:return L"在中央卸下主缆，放下捷径";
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
        bool open=spanOpen(span,log,g.saltChoice());
        Color c=open?(span.state==Span::Low?amber:span.state==Span::High?aqua:0xabbbb1):0x59747b;
        float width=small?1.8f:3.1f;
        if(open)d.line(a.x,a.z,b.x,b.z,c,width,.87f);
        else for(int j=0;j<8;j++){
            V3 u=a+(b-a)*(j/8.f),v=u+(b-a)*.068f;
            d.line(u.x,u.z,v.x,v.z,c,width*.64f,.82f);
        }
        if(small||span.state==Span::Open)continue;
        V3 mid=(a+b)*.5f;
        W desc=span.state==Span::Low?L"退":span.state==Span::High?L"涨":span.state==Span::Pay?L"据":span.state==Span::Names?L"名":L"闸";
        if(!open&&span.latch>=0&&!log.cleared(span.latch)&&span.state!=Span::Names&&span.state!=Span::Pay)desc=L"锁";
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
        float k=small?4.6f:15.f;
        d.rect(v.x-k,v.z-k,2*k,2*k,soot,.96f);
        if(selected)jewel(d,v.x,v.z,k+11.f,amber,2.5f);
        jewel(d,v.x,v.z,k,c,small?1.5f:2.f);
        if(small){
            if(current)d.rect(v.x-2,v.z-2,4,4,paper);
            if(goal==i)jewel(d,v.x,v.z,k+3.f,amber,1.5f);
            continue;
        }
        W icon=b.refuge()?L"灯":done?L"✓":b.job==Job::Ferry?L"船":b.job==Job::Mate?L"人":b.boss()?L"王":key?L"✦":b.job==Job::Wheel?L"闸":L"·";
        d.text(v.x,v.z,icon,15,c);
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
    d.text(1070,222,L"第  十  七  声  钟",18,amber,-1);
    d.text(1070,281,b.name,36,paper,-1,true);
    d.text(1070,348,cueFor(b),21,fog,-1);
    d.text(1070,418,(r.required&mark(g.cursor))?L"主航路":b.refuge()?L"灯台":L"沿途发现",18,amber,-1);
    d.text(1480,418,g.sheet().cleared(g.cursor)?L"已完成":g.sheet().seen&mark(g.cursor)?L"已到达":L"尚未抵达",18,aqua,1);
    d.line(1070,449,1480,449,ash,1,.46f);
    d.text(1070,493,L"✦   主航路     ·     虚线暂不可通行",20,salt,-1);
    d.text(1070,539,L"涨   浮船接桥         退   海床露出",19,fog,-1);
    d.text(1070,581,L"锁   需先通过附近试炼或绞轮",19,fog,-1);
    d.text(1070,623,L"名   船头刻名         据   学徒收据",19,fog,-1);
    W action=b.refuge()&&(g.sheet().seen&mark(g.cursor))&&g.echo.active<0?L"传送到灯台":
            g.echo.pin==g.cursor?L"取消标记":L"标记目的地";
    d.rect(1070,673,411,57,amber,.15f);
    d.text(1276,701,action,24,amber);
    d.text(100,799,r.hint,20,salt,-1);
    d.text(100,851,g.gamepad?L"方向键  选地点       A  确认       B  返回":L"方向键  选地点       Enter  确认       M / Esc  返回",18,ash,-1);
}
}
void drawBellMenu(Canvas& d,const Game& g){
    if(g.mode==Mode::Waybill){unfolded(d,g);return;}
    d.rect(0,0,1600,900,soot,.89f);
    auto& book=g.save.bells;
    if(g.mode==Mode::Passage){
        d.text(800,85,L"灯   台   换   乘",43,paper,0,true);dash(d,800,150,273,amber);
        for(int i=0;i<g.rows();i++){
            bool selected=i==g.cursor,ready=!i||book.opened(i-1);
            float x=i<9?170.f:800.f,y=204.f+60*(i%9);
            if(selected){
                d.rect(x,y,610,54,amber,.12f);jewel(d,x+21,y+27,7,amber);
            }
            d.text(x+46,y+26,i?reach(i-1).name:L"返回鲸骨盐港  ·  八海自由探索",22,selected?paper:ready?salt:ash,-1);
            d.text(x+574,y+26,!ready?L"未至":i==book.place+1?L"所在":L"启程",17,ready?aqua:ash,1);
        }
    }else if(g.mode==Mode::Wake){
        d.text(800,115,L"A S H T I D E     /     X V I I",19,amber);
        d.text(800,206,L"第 十 七 声 钟",64,paper,0,true);dash(d,800,275,253,amber);
        d.text(800,336,L"一艘空船驶回鲸骨盐港。岸上的下船铃响了十六次。",26,salt,0,true);
        d.text(800,398,L"第十七声，从你脚下传来。",29,amber,0,true);
        card(d,g,0,book.discovered?W(L"重返  ·  ")+reach(book.last).name:W(L"下海  ·  沉舟坞"),
            g.saltChoice()==2?L"船头有你刻下的名字。西边的领航船认得你。":
            g.saltChoice()==3?L"收据上的印章还在。东边的闸门会为你打开。":L"顺着敲击声找到铜钟，敲钟退潮，海床会露出一条路。");
        card(d,g,1,L"稍后登船",L"在盐港自由探索。再来时，在初航灯台南侧的铜钟旁交互。");
    }else if(g.mode==Mode::Letter){
        int id=g.echo.dialog;
        constexpr const wchar_t* who[]={L"刻船人  ·  沛",L"守闸人  ·  苓",L"报时童  ·  十七"};
        constexpr const wchar_t* line[]={L"“字我认得。可那条船，已经沉了七年。”",L"“闸后还困着一条街。开闸的话，这批活字就毁了。”",L"“钟楼要我每天只敲十六声。我偏要多敲一下。”"};
        constexpr const wchar_t* left[]={L"修好那条船",L"开闸救人",L"把绳子留给孩子"};
        constexpr const wchar_t* right[]={L"把木板送给守闸人",L"先保住字模",L"把钟声带回人间"};
        d.text(800,176,who[id],47,paper,0,true);dash(d,800,247,211,amber);
        d.text(800,342,line[id],27,salt,0,true);
        int result=book.vows[id];
        if(result>=2)card(d,g,0,L"告别",result==2?left[id]:right[id]);
        else{
            card(d,g,0,left[id],L"青灯  ·  让留下的人照亮归路。");
            card(d,g,1,right[id],L"紫焰  ·  让出海的人带走火种。");
            card(d,g,2,L"再想一想",L"可以回来。");
        }
    }
    d.text(800,816,g.gamepad?L"方向键  选择           A  确认           B  返回":L"方向键  选择           Enter  确认           Esc  返回",19,fog);
}
void drawBellHud(Canvas& d,const Game& g){
    const auto& page=g.sheet();
    W tide=g.echo.shift>0?(page.high?L"正在退潮":L"正在涨潮"):page.high?L"涨 潮    /    浮 桥":L"退 潮    /    海 床";
    d.text(1539,137,tide,20,page.high?aqua:amber,1);
    if(g.echo.active<0&&g.save.trip.tracker){
        d.rect(1300,512,240,229,soot,.77f);
        diagram(d,g,true);
        d.text(1420,710,g.gamepad?L"视图键  ·  展开":L"M  ·  展开航图",16,amber);
    }
    if(g.echo.active>=0&&g.echo.armed){
        auto job=g.reachMap().ports[g.echo.active].job;
        W clue=cueFor(g.reachMap().ports[g.echo.active]);
        if(job==Job::Glass||job==Job::Wake)clue=g.echo.step%2?L"涨潮后将铅字送往浮台":L"退潮后取出铅字";
        d.text(1539,213,clue+L"    "+std::to_wstring(g.echo.step)+L" / "+(job==Job::Glass||job==Job::Flare?L"4":L"3"),20,amber,1);
    }
    W text=g.bellPrompt();
    if(!text.empty()){
        d.rect(537,684,526,47,soot,.84f);
        d.text(800,707,(g.gamepad?W(L"A    "):W(L"E    "))+text,22,paper);
    }
    int i=g.pier();
    if(g.echo.active<0&&i>=0&&g.reachMap().ports[i].refuge()){
        d.text(800,647,L"左侧青灯  ·  换乘       右侧金灯  ·  休整",18,salt);
    }
}
}
