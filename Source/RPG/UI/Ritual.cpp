#include "Mariner.h"

namespace tide::ink {
namespace {
// The text before an answer is a possible future. Only a saved reply can
// show its ending as fact. A player may look again without changing it.
void lanternSheet(Canvas& d,const Game& g){
    static const wchar_t* objects[8][2]={
        {L"写在船头的人",L"工棚里的零钱"},
        {L"纸鸟认路",L"没有着火的窗"},
        {L"暖房",L"檐下一棵树"},
        {L"并排的两只茶杯",L"顺水漂走的灯"},
        {L"一口能分给全城的锅",L"叫醒屋顶上的猫"},
        {L"灯下有座",L"摘下面具的人"},
        {L"村庄的名字",L"对岸，听得见吗"},
        {L"重建第一座灯塔",L"握在掌心的港口"}
    };
    static const wchar_t* letters[8][2]={
        {L"“船每回靠岸，码头的人总要先喊一遍船名。”",L"“柜台没关。就算那孩子来得晚，也还领得到工钱。”"},
        {L"“不妨把路画在鸟的翅膀下面，张开就看得见了。”",L"“我记得娘的窗子。她总爱给鸟留一指宽的缝。”"},
        {L"“第一茬叶子不收钱。第二茬，换一张长床。”",L"“这扇窗，七年没晒到过这么好的太阳。”"},
        {L"“从前姐姐喝第一泡，我等它凉一点。”",L"“等到开春，雪水总会经过姐姐住过的那一段河。”"},
        {L"“锅越大越好。睡在堤上的人，比名单上还多。”",L"“要敲得渔船上的人也听得见，连做梦的人也听得见。”"},
        {L"“我留着头排七个座位。他们总是一起进场。”",L"“隔着这层漆，我怎么知道是谁第一个为我鼓掌？”"},
        {L"“书上说星星要以发现者命名。先看见我们的，明明是他们。”",L"“明一下，暗两下。我爹的船进港前，总爱这么打招呼。”"},
        {L"“没有岸也没关系。灯先回来，岸上的人才知道往哪儿搬。”",L"“有些夜路太长了，总得让人把一小片港口带在身上。”"}
    };
    int k=g.run.pavilion;
    bool known=g.log().request>=2,chosen=g.log().request==k+2;
    const Legend& story=legend(g.land());
    Color ink=k?heather:green;
    d.rect(485,33,630,74,dusk,.95f);
    d.text(800,71,W(story.npc)+L"    /    "+story.tale,24,brass,0,true);
    d.rect(138,670,1324,211,dusk,.959f);
    rule(d,172,1428,688,ink);
    d.text(199,730,W(k?L"贰    ":L"壹    ")+objects[g.land()-1][k],28,white,-1,true);
    d.text(1396,727,chosen?L"当年的答复":known?L"若当初选了另一条路":L"灯下的设想    ·    尚未答复",21,ink,1);
    d.text(800,783,chosen?(k?story.closingB:story.closingA):letters[g.land()-1][k],24,white);
    d.text(805,840,g.gamepad?L"←   →     换一盏              B    回到交谈":L"←   →     换一盏              Esc    回到交谈",20,fog);
    for(int i:{0,1}){
        float x=i?1489.f:111.f;
        d.rect(x-38,406,76,88,dusk,.89f);
        for(int s:{-1,1})d.line(x+(i?8.f:-8.f),450,x+(i?-9.f:9.f),450.f+s*16,ink,3);
    }
}
}
void passengerPage(Canvas& d,const Game& g){
    if(g.viewingWish()){lanternSheet(d,g);return;}
    const auto& b=g.log();
    const Legend& story=legend(g.land());
    bool finished=b.request>=2,choose=b.errands()==3&&!finished;
    d.rect(0,0,1600,900,dusk,.887f);
    ring(d,800,132,52,brass,1,.54f,8,g.clock*.074f);
    monogram(d,g.land(),800,132,2.1f,green);
    d.text(800,222,W(story.npc)+L"    /    "+story.tale,34,white,0,true);
    rule(d,387,1213,270);
    d.text(800,332,b.request==2?story.closingA:b.request==3?story.closingB:choose?story.proof:story.intro,24,white,0,true);
    W offer=L"护符   ·   "+W(story.charm)+L"      "+story.power;
    d.text(800,395,finished||choose?offer:W(story.wish),21,fog,0,true);
    for(int i=0;i<3;++i){
        float x=605+195.f*i;
        bool got=b.done(Petition+i);
        if(got)checkMark(d,x-70,455,green);
        else gem(d,x-70,455,6,brass);
        d.text(x,455,story.landmark[i],18,got?green:brass);
    }
    for(int i=0;i<g.rows();i++){
        float y=503+98.f*i;
        W action=finished?L"告别":choose?(i?story.echo:story.mercy):
            i?L"稍后再来":b.request?L"再次标记线索":L"记下心愿    ·    寻找三处线索";
        bool selected=g.cursor==i;
        strip(d,387,y,826,79,selected,brass);
        if(selected)gem(d,435,y+40,9,brass,2.3f);
        d.text(478,choose?y+25:y+40,action,25,selected?white:fog,-1,true);
        if(choose)d.text(478,y+59,i?L"终战    紫灯    ·    回复 55 潮息":L"终战    青灯    ·    回复 45 生命与 24 体力",17,i?heather:green,-1);
    }
    d.text(800,739,choose?L"旅人会在钟殿留下一盏灯。两种选择都可获得护符。":finished?L"这段归途已经写入心愿簿。":L"青色菱形标记线索，集齐后回到初航灯台。",19,brass);
    d.text(650,814,g.gamepad?L"方向键  选择      A  确认      B  返回":L"↑ ↓  选择      Enter  确认      Esc  返回",19,fog);
    d.rect(1002,782,260,67,green,.109f);
    d.text(1132,815,g.gamepad?L"RT    近看两盏走马灯":L"K    近看两盏走马灯",19,green);
}

namespace {
void beams(Canvas& d,const Dial& board){
    int cell=0,dir=1;
    for(int i=0;i<65;i++){
        V3 at=dialTile(cell);
        int out=dir^((board.tiles&mark(cell))?3:1);
        V3 a=at-heading(dir)*54,b=at+heading(out)*54;
        for(V3 end:{a,b}){
            d.line(end.x,end.z,at.x,at.z,green,10,.22f);
            d.line(end.x,end.z,at.x,at.z,green,3.4f);
        }
        dir=out;
        int x=cell%4+int(heading(dir).x),y=cell/4+int(heading(dir).z);
        if(x<0||x>3||y<0||y>3)break;
        cell=y*4+x;
    }
}
void grid(Canvas& d,const Dial& board){
    bool mirror=board.type==Puzzle::Mirrors,light=board.type==Puzzle::Lights,ice=board.type==Puzzle::Ice;
    for(int i=0;i<16;i++){
        V3 p=dialTile(i);float x=p.x,y=p.z;
        bool active=board.selected==i;
        bool lit=(board.tiles&mark(i))!=0;
        Color c=active?brass:steel;
        d.rect(x-50,y-50,100,100,active?brass:steel,active?.15f:.46f);
        for(int s:{-1,1}){
            d.line(x-50,y+s*50,x+50,y+s*50,c,active?2.6f:1.f);
            d.line(x+s*50,y-50,x+s*50,y+50,c,active?2.6f:1.f);
        }
        if(mirror){
            float slope=lit?30.f:-30.f;
            d.line(x-30,y-slope,x+30,y+slope,active?brass:white,5);
            ring(d,x,y,7,brass,1.5f);
            if(i==15)gem(d,x,y,38,brass,2);
        }else if(light){
            ring(d,x,y,32,lit?green:ash,2,.69f,8);
            gem(d,x,y,lit?19.f:9.f,lit?green:ash,lit?4.f:2.f);
            if(lit)gem(d,x,y,8,white,4);
        }else{
            if(board.walls&mark(i)){
                d.rect(x-42,y-42,84,84,ash,.31f);
                for(int j=0;j<5;j++)d.line(x-36,y-35+j*12.f,x+36,y-13+j*12.f,ash,3);
            }else if(i==board.goal){
                gem(d,x,y,32,brass,3);gem(d,x,y,21,brass);
                if(board.stone!=i)d.text(x,y,L"终",17,brass);
            }else if(lit&&!ice&&board.stone!=i)checkMark(d,x,y,green,1.72f);
            if(board.stone==i){
                ring(d,x,y,24,green,4,1,12);
                gem(d,x,y,12,green,5);
            }
        }
    }
    if(mirror){beams(d,board);gem(d,563,282,11,green,3);}
}
}
void puzzlePage(Canvas& d,const Game& g){
    const Dial& board=g.run.dial;
    int i=int(board.type);
    constexpr const wchar_t* names[]={L"折 光",L"长 明",L"滑 冰",L"结 绳"};
    constexpr const wchar_t* rules[]={
        L"旋转镜面，使左上角射入的青光从右下角金色菱形射出。",
        L"敲击一盏灯，连同上下左右的灯一起反转。点亮全部十六盏灯。",
        L"每次滑到边缘或障碍前停下。让冰珠正好停在金色终点上。",
        L"每格只能踩一次。踏过全部格子后，最后一步抵达金色终点。"
    };
    d.rect(0,0,1600,900,dusk,.957f);
    d.text(800,96,L"解 印    /    "+W(names[i]),46,white,0,true);
    d.text(800,169,rules[i],22,fog);rule(d,338,1262,207);
    grid(d,board);
    d.text(337,343,L"机关",19,brass,0,true);
    d.text(337,402,n(board.moves)+L" 步",34,white,0,true);
    if(i==1||i==3)d.text(337,476,n(countBits(board.tiles))+L"   /   16",21,green);
    d.text(1266,344,g.gamepad?L"方向键":L"W A S D  /  方向键",21,brass);
    d.text(1266,392,i<2?L"移动光标":L"移动石子",20,white);
    d.text(1266,482,g.gamepad?L"A":L"Enter  /  E",21,brass);
    d.text(1266,529,i==0?L"旋转镜子":i==1?L"翻转灯盏":L"重新开始",20,white);
    strip(d,620,718,360,64,false,brass);
    rule(d,620,980,718);rule(d,620,980,782);
    d.text(800,750,g.gamepad?L"Y     以武力破印":L"K     以武力破印",23,brass);
    d.text(800,836,g.gamepad?L"B  暂离机关      也可以拔剑迎战两队守卫":L"Esc  暂离机关      也可以拔剑迎战两队守卫",18,fog);
}
}
