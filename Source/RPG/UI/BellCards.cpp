#include "Hud.h"
#include "../Core/CardLayout.h"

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
    float y=cardTop+id*rowSpacing(g.mode),x=cardLeft(g.mode);
    const bool active=g.cursor==id;
    if(active){
        d.rect(x,y,cardWidth,77,amber,.127f);
        for(float a:{y,y+77})d.line(x,a,x+cardWidth,a,amber,1.15f,.7f);
        jewel(d,x+33,y+38,8,amber,2);jewel(d,x+33,y+38,3,amber,3);
    }
    d.text(x+64,y+24,title,24,active?paper:salt,-1,true);
    d.text(x+64,y+56,help,18,active?amber:fog,-1);
}

struct Passenger {
    const wchar_t *name,*title,*ask,*reply,*stay,*board,*land,*sail,*a,*b;
    int first,second;
};
constexpr Passenger crew[]={
    {L"沛的学徒  ·  阿七",L"多出来的板",L"“少一块板，船就没底。可要补在这儿，师傅就永远没法下船了。”",
     L"“我不想再替人造一条只能上、不能下的船。”",L"把船板铺成跳板",L"送一扇会开的舱门给守闸人",
     L"阿七在岸上钉了第一级台阶。木头里还留着沛的手印。",L"阿七撑开舱门。船里的人头一回看见了天空。",
     L"十七号泊位  /  修船铺",L"排钟学坊  /  留给阿七的灯",0,6},
    {L"守闸人  ·  戚婶",L"最后一排座位",L"“闸顶的戏票是给工友留的。锣都敲过三遍了，谁也没来。”",
     L"“他们总说等收工再看一出。拖着拖着，戏班子都得散了。”",L"守住闸口，给迟到的人留灯",L"上船去接最后一班工友",
     L"守闸人把票根钉在堤上，给每一个晚归的人照亮了台阶。",L"雨衣底下有人在笑。戚婶撕完了最后一张票。",
     L"潮下印厂  /  看守人的铺位",L"纸翼剧院  /  未领的座票",2,9},
    {L"报时女孩  ·  荻",L"空白的挂号信",L"“钟楼不许敲第十七下。可我的哥哥明明还没有上岸。”",
     L"“我写了一封信，只有寄信人的名字。能找到他吗？”",L"把灯留在岸上，让他认得回来的路",L"带走钟绳，亲自到海上去找他",
     L"荻把灯挂得很低。很久以后，湿脚印一直踩到了门口。",L"空白的信里多出一行歪歪扭扭的字。『我也在找你。』",
     L"水面之下  /  听声室",L"未寄邮塔  /  荻的空白信",5,10}
};
void masthead(Canvas& d,const W& tag,const W& title,const W& line,const W& sub){
    d.text(800,105,tag,20,amber);
    d.text(800,183,title,50,paper,0,true);dash(d,800,250,231,amber);
    d.text(800,328,line,26,salt,0,true);
    d.text(800,396,sub,21,fog);
}
W crossTalk(const Game& g,int id){
    const auto& book=g.save.bells;
    if(id==0){
        if(book.vows[2]==2)return L"岸边那盏矮灯在新木头上投下一道影子。阿七照着影子刻好了下一级。";
        if(book.vows[2]==3)return L"荻在海上敲了三下。阿七第一次听见自己的船有了回声。";
        return g.saltChoice()==2?L"沛刻在船头的名字还在。阿七用袖子擦去了最后一层盐。":
            g.saltChoice()==3?L"阿七认得那张收据。工钱一枚没少，他把最后两枚做成了铰链。":L"木板背面，十六个人的名字挤在一起。最底下一行是空的。";
    }
    if(id==1)return book.vows[0]==2?L"戚婶的闸门通向阿七刚铺好的跳板。木头上已经有了脚印。":
        book.vows[0]==3?L"阿七送来的门推开了。门那头是等戏的人，手里捏着发了潮的票。":L"一张票只印了半个姓。等戏的人把另一半攥在手里。";
    return book.vows[1]==2?L"戚婶留下的灯排成一行。荻把最小的一盏捧在了手心。":
        book.vows[1]==3?L"戚婶带回一件雨衣。荻摸了摸口袋，里面还有她小时候缝的那块布。":L"荻说，那天有人在船底敲了三下。她就把钟也多敲了一下。";
}
void letter(Canvas& d,const Game& g){
    const int id=g.echo.dialog%3;
    auto& book=g.save.bells;const auto& a=crew[id];
    bool answered=book.answered(id),stay=book.vows[id]==2;
    int other=g.save.bells.place==a.first?a.second:a.first;
    bool gotOther=false;
    const auto& ports=reach(other).ports;
    for(int k=0;k<int(ports.size());++k)if(ports[k].job==Job::Mate&&ports[k].score%3==id)
        gotOther=book.maps[other].cleared(k);
    W next=other==a.first?a.a:a.b;
    bool closing=book.vows[id]>=2;
    const Plate portrait=static_cast<Plate>(int(Plate::Apprentice)+id);
    constexpr float px=109.f,py=98.f,pw=450.f,ph=675.f;
    d.rect(82,72,1436,756,deep,.44f);
    d.rect(px,py,pw,ph,soot,.93f);
    d.picture(portrait,px,py,pw,ph);
    for(int ix:{0,1})for(int iy:{0,1}){
        float x=px-5+ix*(pw+10),y=py-5+iy*(ph+10);
        d.line(x,y,x+(ix?-34.f:34.f),y,amber,1.7f);
        d.line(x,y,x,y+(iy?-34.f:34.f),amber,1.7f);
    }
    const float x=cardLeft(g.mode);
    d.text(x,134,W(L"泊  岸  手  记      /      ")+a.title,21,amber,-1);
    d.text(x,209,a.name,49,paper,-1,true);
    d.line(x,269,x+cardWidth,269,amber,1,.46f);jewel(d,x+cardWidth,269,5,amber);
    W words=answered?(stay?a.land:a.sail):closing?a.reply:a.ask;
    W clue=crossTalk(g,id);
    d.text(x,329,words,std::min(25.f,792.f/float(words.size())),salt,-1,true);
    d.text(x,397,clue,std::min(21.f,798.f/float(clue.size())),fog,-1);
    if(closing){
        if(answered)card(d,g,0,L"道别",stay?L"回信已收下，终战中会有人为你点灯。":L"回信已收下，终战中会有人为你还击。");
        else if(gotOther)card(d,g,0,L"收下回信   ·   "+W(stay?L"岸上的灯":L"船上的铃"),stay?a.land:a.sail);
        else card(d,g,0,stay?a.stay:a.board,L"赴约取回信   ·   "+next);
    }else{
        card(d,g,0,a.stay,L"留岸    /    提前打开一条闸桥。收下回信后，终战中会有人为你恢复生命。");
        card(d,g,1,a.board,L"随船    /    亲自打开闸桥。收下回信后，终战中会有人击打敌人，补充潮息。");
        card(d,g,2,L"再想一想",L"答复后，本周目将一直记得这个选择。");
    }
}
void ledger(Canvas& d,const Game& g){
    auto& book=g.save.bells;
    d.rect(0,0,1600,900,soot,.71f);
    d.text(139,92,L"泊 岸 手 记",42,paper,-1,true);
    d.text(1462,96,L"回信   "+std::to_wstring(book.stories())+L" / 3      ·      船印   "+
        (book.craft?W(cargo(book.craft).token):W(L"未装备")),22,amber,1);
    d.line(140,146,1462,146,amber,1,.64f);d.line(765,193,765,756,ash,1,.65f);
    for(int i=0;i<11;i++){
        float y=185.f+i*53;
        bool active=g.cursor==i,person=i<3;
        bool acquired=person?book.answered(i):(book.post&mark(i-3))!=0;
        if(i==3)d.line(140,y,722,y,ash,1,.46f);
        if(active){d.rect(140,y,582,52,amber,.14f);jewel(d,161,y+26,6,amber);}
        W state=person?(acquired?L"已回信":book.vows[i]>1?L"待赴约":book.vows[i]?L"未答复":L"寻人"):
            acquired?(book.craft==i-2?L"已佩戴":cargo(i-2).token):L"未领取";
        d.text(185,y+26,person?W(crew[i].name):W(legend(i-2).name)+L"   /   "+cargo(i-2).name,20,
               active?paper:person||acquired?salt:fog,-1);
        d.text(699,y+26,state,18,acquired?aqua:ash,1);
    }
    auto row=[&](float y,const W& line,Color c=fog){d.text(830,y,line,21,c,-1);};
    int i=g.cursor;
    W action;
    if(i<3){
        auto& a=crew[i];bool picked=book.vows[i]>=2,stay=book.vows[i]==2;
        row(209,a.name,amber);
        d.text(830,287,a.title,37,paper,-1,true);
        row(367,picked?(stay?a.stay:a.board):L"在两处相约的地点见面，收下回信。",salt);
        for(int k=0;k<2;k++){
            int district=k?a.second:a.first;
            bool done=book.maps[district].cleared(reach(district).find(Job::Mate));
            row(451.f+k*50,W(done?L"已见   ·   ":L"寻访   ·   ")+(k?a.b:a.a),done?aqua:fog);
        }
        row(566,book.answered(i)?(stay?a.land:a.sail):picked?(stay?L"终战援助   /   点灯回血与防护":L"终战援助   /   回响追击与补充潮息"):L"留岸可提前解锁闸桥，随船可为终战添一只铃。",amber);
        if(book.answered(i)){
            int next=(i+1)%3;
            constexpr const wchar_t* links[]={L"阿七与戚婶   ·   救人开笼时获得落锤护盾",L"戚婶与荻   ·   双印合鸣多出 1.6 秒",L"荻与阿七   ·   终战援助更频繁"};
            d.text(830,610,(book.relay(i,next)?W(L"连携   /   "):W(L"分守船岸   /   "))+links[i],18,book.relay(i,next)?aqua:ash,-1);
        }
        action=book.place==a.first||book.place==a.second?L"标记此地的旅人":L"前往灯台左侧换乘，到当地再标记";
    }else{
        const int sea=i-2;
        auto& letterInfo=cargo(sea);
        bool owned=book.post&mark(sea-1);
        row(209,legend(sea).name,amber);d.text(830,287,letterInfo.name,37,paper,-1,true);
        row(367,owned?letterInfo.ending:letterInfo.intro,salt);
        row(456,W(L"船印   /   ")+letterInfo.token,aqua);
        row(502,letterInfo.bonus);
        row(582,L"船印只能携带一枚，可随时更换。",amber);
        action=owned?(book.craft==sea?L"卸下船印":L"佩戴船印"):!book.defeated(Breakwater)?
            L"击败收锚人后，八海的邮筒重新启用":L"回到该海域的港口，寻找东北角的邮筒";
    }
    d.rect(830,656,633,68,amber,.14f);
    d.text(1146,690,action,23,amber);
    d.text(140,828,g.gamepad?L"方向键  选择       A  确认       B  返回航图":L"方向键  选择       Enter  确认       Esc  返回航图",19,fog,-1);
}
}
void drawBellCards(Canvas& d,const Game& g){
    if(g.mode==Mode::Wake||g.mode==Mode::Dusk){
        Plate scene=g.mode==Mode::Wake?Plate::EmptyHull:
            g.save.bells.finish==1?Plate::Homecoming:Plate::Watchlights;
        d.picture(scene,0,0,1600,900);
        for(int i=0;i<117;i++){
            float shadeLevel=i<61?.75f:.75f*(117-i)/56;
            d.rect(10.f*i,0,10.1f,900,soot,shadeLevel);
        }
    }else d.rect(0,0,1600,900,soot,.919f);
    auto& book=g.save.bells;
    if(g.mode==Mode::Ledger){ledger(d,g);return;}
    if(g.mode==Mode::Passage){
        d.rect(519,743,562,49,amber,.118f);
        d.text(800,767,g.gamepad?L"RT    天尽夜车   /   车次与行李":L"K    天尽夜车   /   车次与行李",22,amber);
        d.text(800,85,L"灯   台   换   乘",43,paper,0,true);dash(d,800,150,273,amber);
        for(int i=0;i<g.rows();i++){
            bool night=i==maxDistrict+2;
            bool selected=i==g.cursor,ready=!i||night||book.opened(i-1);
            float x=i<9?170.f:800.f,y=204.f+60*(i%9);
            if(selected){
                d.rect(x,y,610,54,amber,.12f);jewel(d,x+21,y+27,7,amber);
            }
            d.text(x+46,y+26,night?L"借影灯塔   /   守夜":i?reach(i-1).name:L"返回鲸骨盐港  ·  八海自由探索",22,selected?paper:ready?salt:ash,-1);
            d.text(x+574,y+26,!ready?L"未至":i==book.place+1?L"所在":L"启程",17,ready?aqua:ash,1);
        }
    }else if(g.mode==Mode::Wake){
        float x=cardLeft(g.mode);
        d.text(x,115,L"A S H T I D E     /     X V I I",19,amber,-1);
        d.text(x,206,L"第 十 七 声 钟",64,paper,-1,true);
        dash(d,x+245,275,245,amber);
        d.text(x,336,L"一艘空船驶回鲸骨盐港。岸上的下船铃响了十六次。",26,salt,-1,true);
        d.text(x,398,L"第十七声，从你脚下传来。",29,amber,-1,true);
        card(d,g,0,book.discovered?W(L"重返  ·  ")+reach(book.last).name:W(L"下海  ·  沉舟坞"),
            g.saltChoice()==2?L"船头有你刻下的名字。西边的领航船认得你。":
            g.saltChoice()==3?L"收据上的印章还在。东边的闸门会为你打开。":L"顺着敲击声找到铜钟，敲钟退潮，海床会露出一条路。");
        card(d,g,1,L"稍后登船",L"在盐港自由探索。再来时，在初航灯台南侧的铜钟旁交互。");
    }else if(g.mode==Mode::Letter)letter(d,g);
    else if(g.mode==Mode::Station){
        masthead(d,L"涨  潮  总  站     /     十  二  号  月  台",L"等候发船",
                 L"站牌被水泡得发白。最后两行，是有人用指甲刻上去的。",
                 L"可先去支线港口。每一站都有灯台，可以换乘返回。");
        for(int i=0;i<3;i++){
            int dest=Zenith+i;
            if(dest==book.place)card(d,g,i,L"回到总站",L"十二号月台   /   选择另一条航线。");
            else card(d,g,i,reach(dest).name,i==0?L"主线   /   找回钟舌与悬索。最后一次，为船上的人鸣钟。":
                i==1?L"支线   /   一场迟来一拍的决斗。让自己的倒影成为终战的同伴。":
                L"支线   /   为船工点灯。无名港的船将在终曲中替你挡下第一次落锤或潮涌。");
        }
    }else if(g.mode==Mode::Postcard){
        const auto& letterInfo=cargo(g.land());
        bool done=book.post&mark(g.land()-1);
        masthead(d,W(legend(g.land()).name)+L"     /     港  口  来  信",letterInfo.name,
                 done?letterInfo.ending:letterInfo.intro,done?W(L"船印    ")+letterInfo.token+L"     /     "+letterInfo.bonus:
                 W(L"完成港口的委托后，可获得船印    ")+letterInfo.token);
        if(done){
            card(d,g,0,book.craft==g.land()?L"船印已佩戴":L"船印已收进手记",L"回到岸上。在沉舟坞或倒悬钟城展开航图，进入泊岸手记更换船印。");
            const int id=Crossings+g.land()-1;
            const bool crossed=g.save.charts.finished(id);
            card(d,g,1,W(crossed?L"重游    /    ":L"远航    /    ")+course(id).name,
                 crossed?W(L"船旗已收取    ·    重游时可以试试别的装配。"):
                         W(L"取得「")+course(id).token+L"」船旗   ·   "+stow(g.land()));
        }
        else{
            card(d,g,0,L"寄出回信",L"沿港口逐一收回亮起的信标，留意海风。离开后可重新接取。");
            card(d,g,1,L"合上信纸",L"稍后再来。");
        }
    }else if(g.mode==Mode::Coda){
        masthead(d,L"缄  默  钟  庭     /     终  曲",L"最后一班船",
                 L"“要是再没有人替我们敲钟，明天的船会认得这里吗？”",
                 L"接下来由你亲自掌舵。抵达后仍可回到这里，走另一条航路。");
        card(d,g,0,L"送他们上岸   ·   摆渡",L"摇响五座栈桥的铃，避开落锤，把旅人接到北侧的归船上。");
        card(d,g,1,L"为迟到的人留灯   ·   守望",L"敲钟换潮。低潮时取灯，高潮时把灯放回海上，为后来人指路。");
    }else if(g.mode==Mode::Dusk){
        bool home=book.finish==1;
        W post=book.answered(2)?(book.vows[2]==2?crew[2].land:crew[2].sail):
               book.answered(1)?(book.vows[1]==2?crew[1].land:crew[1].sail):
               book.answered(0)?(book.vows[0]==2?crew[0].land:crew[0].sail):
               home?L"沛数了两遍，收起了名单。港口终于有人喊了一声他的名字。":L"沛擦去名单上的墨。明天一早，他要把纸叠成第十七条船。";
        float x=cardLeft(g.mode);
        d.text(x,104,L"A S H T I D E     /     归   钟",19,amber,-1);
        d.text(x,184,home?L"第十七个人":L"给明天的灯",57,paper,-1,true);
        dash(d,x+196,253,196,amber);
        d.text(x,311,home?L"最后一个人下了船。岸上没有响起铃声，":L"海上多出一条路。它既不通往王座，",25,salt,-1,true);
        d.text(x,351,home?L"只有许多双脚踩上木板的声音。":L"也不通往坟墓，只通往一盏盏灯。",25,salt,-1,true);
        d.text(x,427,post,20,fog,-1);
        card(d,g,0,L"留在钟庭",L"保留本周目的所有选择。可补完支线、再次挑战首领或体验另一段终曲。");
        card(d,g,1,L"回到鲸骨盐港",home?L"去看看从五座栈桥回来的旅人。":L"回去看看照亮盐港的归船灯。");
        card(d,g,2,L"下一周目",L"查看重启旅途的说明，确认后再启程。");
        card(d,g,3,L"守夜   ·   借影灯塔",L"留下与你一同出刀的影子。也可从灯台换乘进入。");
    }
    d.text(cardCentre(g.mode),g.mode==Mode::Letter?788.f:817.f,g.gamepad?(g.mode==Mode::Dusk?L"方向键  选择           A  确认":L"方向键  选择           A  确认           B  返回"):
        (g.mode==Mode::Dusk?L"方向键  选择           Enter  确认":L"方向键  选择           Enter  确认           Esc  返回"),19,fog);
}
}
