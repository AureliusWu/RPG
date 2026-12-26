#include "Mariner.h"

namespace tide {
namespace ink {
namespace {
W requestState(const TravelLog& b){
    if(b.request>=2)return L"心愿已了";
    if(b.errands()==3)return L"回去交付";
    if(!b.request&&!b.errands())return L"未相识";
    return L"线索   "+n(b.errands())+L" / 3";
}
void routeBook(Canvas& d,const Game& g){
    const auto& p=g.save;
    const auto& journey=p.trip;
    const int pick=g.cursor;
    bool atlas=g.mode==Mode::Atlas,talismanPage=g.mode==Mode::Relics;
    const Legend& story=legend(pick);
    bool canLand=journey.unlocked(pick);
    bool equipped=journey.owns(pick);
    Color hue=pick?mix(story.light,white,.34f):brass;
    if(atlas&&!canLand)hue=ash;
    d.rect(0,0,1600,900,dusk,.98f);
    d.rect(760,125,695,639,hue,.033f);
    for(int i=0;i<4;i++)ring(d,1347,214,74+12.f*i,hue,1,.086f,32);
    for(float s:{-1.f,1.f})gem(d,1347+s*88,214,4,hue,1.7f,.46f);
    monogram(d,pick,1347,214,2.78f,hue);
    ring(d,1347,214,54,hue,1.3f,.7f,8,g.clock*.074f);
    d.text(143,76,atlas?L"八 海 航 图":talismanPage?L"随 身 护 符":L"心 愿 簿",45,white,-1,true);
    d.text(483,80,atlas?L"C R O S S I N G S":talismanPage?L"T A L I S M A N S":L"L E T T E R S",17,brass,-1,true);
    d.text(1451,79,L"灯芯   "+n(journey.lamps())+L" / 8        心愿   "+n(journey.returned()+(p.quest>=3))+L" / 9        猎星   "+n(journey.stars())+L" / 8",21,brass,1);
    rule(d,145,1454,123);
    d.text(149,149,atlas?L"目的地":talismanPage?L"护符":L"旅人",18,fog,-1);
    d.text(680,149,atlas?L"海域进度":talismanPage?L"持有情况":L"线索",18,fog,1);
    for(int i=0;i<=SeaCount;i++){
        bool active=i==pick;
        bool open=atlas?journey.unlocked(i):talismanPage?journey.owns(i):!i||journey.unlocked(i);
        const auto& page=legend(i);
        float y=176+66.f*i;
        Color c=open?(active?white:fog):ash;
        Color inkColor=active?hue:open?brass:ash;
        if(active)strip(d,145,y,555,58,true,inkColor);
        else d.line(159,y+59,688,y+59,steel,1,.56f);
        monogram(d,i,180,y+29,1,inkColor);
        W name=atlas?location(i):talismanPage?(i?page.charm:L"卸下护符"):(i?page.npc:L"摆渡人");
        W state;
        if(!i)state=atlas?(g.seaComplete()?L"钟殿已开":L"北桥"):talismanPage?(journey.charm==0?L"已卸下":L"无加成"):
            p.quest>=3?L"心愿已了":p.quest?L"已相识":L"未相识";
        else{
            const TravelLog& b=journey.islands[i-1];
            if(atlas){
                if(!open)state=L"需灯芯   "+n(page.cost);
                else if(b.won())state=L"灯芯已归";
                else state=n(std::min(5,b.count(0))+std::min(5,b.count(1)))+L" / 10";
            }else if(talismanPage)state=i==journey.charm?L"已佩戴":open?L"可佩戴":L"未获得";
            else state=requestState(b);
            if((atlas&&b.won())||(talismanPage&&journey.charm==i)||(!atlas&&!talismanPage&&b.request>=2))inkColor=green;
        }
        d.text(218,y+29,name,25,c,-1,true);
        if(atlas&&i==g.land())d.text(432,y+30,L"所在",17,green,-1);
        if(atlas&&p.lost>0&&i==journey.graveSea)d.text(497,y+30,L"遗烬",17,rose,-1);
        d.text(675,y+29,state,19,inkColor,1);
    }
    const auto& log=journey.islands[std::max(0,pick-1)];
    d.text(818,186,region(pick)+L"   /   "+(pick?location(pick):W(L"故城")),18,hue,-1);
    W name=atlas?location(pick):talismanPage?(pick?story.charm:L"空系结"):(pick?story.tale:L"无名的渡客");
    d.text(818,248,name,41,white,-1,true);
    rule(d,818,1396,313,hue,.54f);
    W action;
    if(atlas){
        if(pick){
            d.text(818,358,W(L"海主    ")+story.ruler,25,white,-1,true);
            wrap(d,818,404,story.danger,27,20,fog);
            d.text(818,503,L"心愿    "+W(story.tale)+L"    ·    "+requestState(log),20,green,-1);
            int stops=log.won()?4:3;
            float width=582.f/stops;
            for(int i=0;i<stops;++i){
                float x=818+width*i;
                bool ready=canLand&&g.shrineReady(i);
                strip(d,x,565,width-8,57,i==g.dockChoice&&ready,hue);
                d.text(x+width*.5f-4,594,ready?(i==3?L"再战海主":dockName(i)):i==0?L"尚未开航":L"未点亮",20,ready?hue:ash);
            }
            action=g.dockChoice==3?prompt(g)+L"再战海主    ·    不重复领奖":canLand?prompt(g)+L"出发    ·    "+dockName(g.dockChoice):
                L"还需 "+n(story.cost-journey.lamps())+L" 枚灯芯";
        }else{
            d.text(818,358,L"悬钟长桥    ·    最后的钟殿",23,white,-1,true);
            d.text(818,416,p.trip.aftermath?L"钟殿里的星盘可以回看结局或开启下一轮。":g.seaComplete()?L"八座海灯同时亮起。溺冠王在长桥北端等你。":L"击败八位海主，集齐灯芯，照亮钟殿。",20,fog,-1);
            for(int i=1;i<=SeaCount;i++){
                float x=852+72.f*(i-1);
                bool won=journey.islands[i-1].won();
                gem(d,x,503,25,won?green:ash,1.5f);
                monogram(d,i,x,503,.9f,won?green:ash);
            }
            d.text(818,588,p.quest>=3?L"摆渡人的小船已经远去。":L"回到南边的灯火，可拜访摆渡人。",20,green,-1);
            action=prompt(g)+L"返回北桥";
        }
    }else if(talismanPage){
        if(pick){
            d.text(818,361,L"护符之力",23,hue,-1,true);
            wrap(d,818,414,story.power,23,23,white);
            d.text(818,532,W(L"心愿    ")+story.tale,22,green,-1);
            d.text(818,588,W(story.npc)+L"    /    "+(equipped?L"已赠予":L"在初航灯台西侧等你"),19,fog,-1);
            action=equipped?prompt(g)+(pick==journey.charm?L"已佩戴，返回旅途":L"佩戴护符"):L"完成此地心愿后获得";
        }else{
            d.text(818,369,L"身上的结只能系住一件信物。",25,white,-1,true);
            d.text(818,431,L"各地旅人的心愿完成后，会留下独有的护符。",20,fog,-1);
            d.text(818,494,L"已持有    "+n(journey.returned())+L" / 8",21,green,-1);
            action=prompt(g)+L"卸下护符";
        }
    }else{
        if(pick){
            d.text(818,351,W(story.npc)+L"    /    "+requestState(log),22,hue,-1);
            wrap(d,818,403,log.request==2?story.closingA:log.request==3?story.closingB:log.request?story.wish:story.intro,27,20,white,-1,true);
            if(log.request>=2)d.text(1395,353,log.request==2?L"青灯  /  生命":L"紫灯  /  潮息",17,log.request==2?green:heather,1);
            for(int i=0;i<3;i++){
                int index=Petition+i;
                float y=504+43.f*i;
                bool got=log.done(index);
                if(got)checkMark(d,833,y,green);else gem(d,833,y,7,green);
                d.text(858,y,story.landmark[i],20,got?green:white,-1);
                if(got)d.text(1395,y,evidence(pick,i),16,fog,1);
                else d.text(1389,y,i==2?L"深湾":L"前湾",18,fog,1);
            }
        }else{
            d.text(818,358,L"摆渡人    /    沉潮回廊西岸",23,hue,-1);
            d.text(818,421,p.quest>=3?L"在潮骨地窖里，你找到了失踪的孩子。":L"取得任意潮印，去找渡船上的老人。",22,white,-1,true);
            d.text(818,493,p.quest==3?L"归海    ·    药剂上限增加一瓶":p.quest==4?L"铸锋    ·    三连斩挥出潮刃":L"乘船进入潮骨地窖，击败三波亡魂。",20,green,-1);
        }
        action=prompt(g)+L"返回本地绘卷";
    }
    bool ready=atlas?canLand:!talismanPage||equipped;
    strip(d,818,664,582,63,ready,ready?brass:ash);
    d.text(1109,695,action,23,ready?white:ash,0,true);
    rule(d,145,1454,777);
    d.text(148,827,atlas?L"↑ ↓   选择海域        ← →   切换灯台":talismanPage?L"↑ ↓   选择护符        ← →   武器":L"↑ ↓   翻阅心愿        ← →   绘卷",20,brass,-1);
    d.text(1451,827,g.gamepad?L"A   确认         B   返回":L"Enter   确认         Esc   返回",19,fog,1);
}
}
}
void drawNavigation(Canvas& d,const Game& g){
    if(g.mode==Mode::Journal)ink::islandPage(d,g);
    else if(g.mode==Mode::Request)ink::passengerPage(d,g);
    else if(g.mode==Mode::Riddle)ink::puzzlePage(d,g);
    else ink::routeBook(d,g);
}
}
