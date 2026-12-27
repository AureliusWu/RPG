#include "Mariner.h"
#include "../Core/VoyageIndex.h"

namespace tide {
namespace {
using namespace ink;
W fraction(int have,int total){return n(have)+L" / "+n(total);}
W number(int i){return (i<10?L"0":L"")+n(i);}
void token(Canvas& d,float x,float y,bool done,Color c=green){
    if(done){ring(d,x,y,12,c,1.3f,.72f,8,tau/16);checkMark(d,x,y,c,.82f);}
    else gem(d,x,y,5,ash,1.5f,.84f);
}
void tip(Canvas& d,const W& heading,const W& copy,const W& next,const W& small){
    d.text(1089,308,heading,30,white,-1,true);
    rule(d,1090,1450,352,brass);
    wrap(d,1089,402,copy,16,21,fog);
    gem(d,1097,555,6,brass);
    d.text(1120,555,small,19,brass,-1);
    wrap(d,1089,606,next,17,20,white);
}
void row(Canvas& d,const Game& g,int i,const W& name,Color tone=white){
    float y=directory::centerY(i);
    bool hot=g.logRow==i;
    strip(d,95,y-27,915,54,hot,hot?brass:green);
    d.text(132,y,number(i+1),18,hot?brass:fog);
    d.text(177,y,name,24,hot?white:tone,-1,true);
}
void courseTips(Canvas& d,const Profile& p,int k){
    const auto& b=p.bells;
    const auto badge=[](const BellBook& book,int path){return (book.gifts&mark(12+path))!=0||book.finish==path;};
    switch(k){
    case 0:tip(d,L"回廊的两座桥",p.seals==3?L"潮印已经齐了。沿回廊北桥走，在星盘上展开八海航图。":p.seals==1?L"过东桥到红叶祭坛。等刀口露出红光，翻到守印人身后。":p.seals==2?L"西桥通往白霜墓园。翻过第一击，留足体力应付下一刀。":L"从回廊中央向两侧走。西岸是白霜墓园，东岸是红叶祭坛。可任选其一。",p.quest>=3?L"你已经答复了摆渡人。":L"持有一枚潮印，就能去回廊西南角找摆渡人。",L"岸上的心愿");break;
    case 1:tip(d,L"带回八盏火",L"每片海分前湾、深湾。每湾通过五处，其中一处必须是红冠守门人。由海门灯台进入海主的领地。",L"海主落败后可在场中央换乘。翻到八海页可找回遗漏的灯芯。",L"少走一趟");break;
    case 2:tip(d,L"北桥尽头",L"集齐八枚灯芯，乘航图回沉潮回廊，沿北桥一路走进钟殿。",L"钟响后选前往盐港。想多逛逛也行，空船会停在鲸骨盐港灯火的南边。",L"钟声之后");break;
    case 3:case 4:{
        int start=k==3?0:Belfry,end=k==3?Breakwater:Zenith-1,j=start;
        while(j<=end&&b.defeated(j))j++;
        if(j>end){
            if(k==3)tip(d,L"回信的季节",L"收锚人已退。回到八海任一初航灯台，在东北侧的邮筒接信。",L"交完信再打开回信页，就能亲自掌舵，出发去找那一港的船旗。",L"归岸来信   "+fraction(countBits(b.post),SeaCount));
            else tip(d,L"最后的站台",L"在涨潮总站乘车前往缄默钟庭，或先绕去镜海与无名港再回程。",L"找剧院后台或邮塔的升降梯。也能在总站乘夜车走支线。",L"另外两条路");
        }else if(!b.opened(j)){
            W where=j?W(L"到「")+reach(j-1).name+L"」的渡口换乘。走过的地方能从灯台直达。":L"钟殿战后，到鲸骨盐港的初航灯台往南，在空船前回应敲击。";
            tip(d,reach(j).name,where,L"走到灯台左下的水晶旁换乘。海上与车上已经通过的关卡都会保留。",L"换乘");
        }else tip(d,reach(j).name,reach(j).hint,L"在本区展开航图，确认已亮的灯台可以直接回去。",L"回程");
        break;
    }
    case 5:tip(d,b.finish?L"钟声还在":L"走进钟庭",b.finish?L"留在钟庭或从灯台换乘回来。回到掌舵处可以亲手走完另一种终曲。":L"从涨潮总站乘天尽线，找回钟舌和悬索，再去钟庭挑战唱钟人。",b.finish?(badge(b,1)&&badge(b,2)?L"你已经走过两条路。选择下一轮前记得先完成余下的心愿。":L"第二次掌舵不会抹去第一次走过的路。"):L"两种答复都要亲自付诸行动。可以留到以后再选。",b.finish?L"走过的终曲   "+fraction(int(badge(b,1))+int(badge(b,2)),2):L"最后一班船");break;
    case 6:tip(d,L"回信与约定",L"阿七、戚婶和荻各有两处约定地点。在一处答复之后，到另一处收信，才能收到他们的援助。",L"在新区域展开航图，从泊岸手记标记同区旅人。让旅人分守船岸，看看会发生什么。",L"泊岸手记");break;
    default:{
        const int done=p.vigil.complete();
        int harsh=0;for(int t:p.vigil.harsh)harsh+=t>0;
        tip(d,done<Vigils?W(L"第 ")+n(done+1)+L" 夜   "+watchIsland(done).name:L"六夜已明",L"终曲之后可在新区域的换乘页选择借影灯塔。每一夜分四更。让灯影留在另一头，和你一起出刀。",L"可单独选择夜次重返灯塔。开局前可换灯芯和武器。",L"风暴守夜   "+fraction(harsh,Vigils));
    }}
}
void journey(Canvas& d,const Game& g){
    const Profile& p=g.save;
    constexpr const wchar_t* labels[]={L"沉潮回廊",L"八海灯芯",L"归钟之人",L"沉舟坞",L"倒悬钟城",L"最后一班船",L"泊岸回信",L"借影灯塔"};
    constexpr const wchar_t* items[]={L"潮印",L"海主",L"钟殿",L"港区",L"街区",L"终曲",L"旅人",L"夜次"};
    d.text(107,186,L"这一轮的航迹",19,brass,-1);
    d.text(992,186,L"完成终曲后仍可回访",18,fog,1);
    for(int i=0;i<8;i++){
        int v=directory::progress(p,i),max=directory::needed(i);
        float y=directory::centerY(i);
        row(d,g,i,labels[i]);d.text(445,y,items[i],19,fog);
        for(int j=0;j<max;j++){
            float width=247.f/max;
            d.rect(534+width*j,y-3,width-5,7,j<v?green:steel);
        }
        d.text(869,y,fraction(v,max),21,v==max?green:white);
        token(d,960,y,v==max);
    }
    courseTips(d,p,g.logRow);
}
void islands(Canvas& d,const Game& g){
    const Profile& p=g.save;
    constexpr const wchar_t* headers[]={L"灯芯",L"心愿",L"猎星",L"刻印",L"旧梦",L"舱室",L"回信",L"船旗"};
    d.text(107,186,L"八海拾遗",19,brass,-1);
    int totals[8]{};
    for(int i=0;i<SeaCount;i++){
        const int id=i+1;
        const auto& book=p.trip.islands[i];
        row(d,g,i,legend(id).name,p.seals==3&&p.trip.unlocked(id)?white:ash);
        const bool flags[]={book.won(),book.request>=2,book.done(Secret),p.scraps.unlocked(id),
                            p.past[i].decree!=0,p.house.built(id),(p.bells.post&mark(i))!=0,p.charts.finished(Crossings+i)};
        for(int j=0;j<8;j++){
            float x=406.f+79*j;
            if(!i)d.text(x,186,headers[j],19,fog);
            if(j==5&&p.house.tuned(id))token(d,x,directory::centerY(i),true,brass);
            else token(d,x,directory::centerY(i),flags[j]);
            totals[j]+=int(flags[j]);
        }
    }
    d.text(178,742,L"已收集",18,brass,-1);
    for(int j=0;j<8;j++)d.text(406.f+79*j,742,fraction(totals[j],SeaCount),18,totals[j]==SeaCount?green:fog);
    int k=g.logRow,id=k+1;
    auto& l=p.trip.islands[k];
    const Legend& sea=legend(id);
    W target,hint;
    if(p.seals!=3)target=L"先拿齐两枚潮印，在北桥的星盘上选择航线。";
    else if(!p.trip.unlocked(id))target=L"八海航图上需要 "+n(sea.cost)+L" 枚灯芯，才能前往这座港口。";
    else if(!l.won()){
        if(!l.opens(0)||!l.opens(1)){
            int wing=int(l.opens(0));
            target=W(wing?L"深湾":L"前湾")+L"已通过 "+n(l.count(wing))+L" 处。通过五处，且击败"+(wing?sea.last:sea.first)+L"。";
        }else target=W(L"海门灯台已经可达。准备好后，前往高处挑战")+sea.ruler+L"。";
    }else if(!p.scraps.unlocked(id))target=L"到中庭灯台西南方的竖井，击败井底守灯者，取回刻印。";
    else if(!p.past[k].decree)target=L"在海门灯台休整时照镜。走过旧街，击败征收官，留下王令。";
    else if(!l.done(Secret))target=L"在海图上标记紫色猎场，去找隐秘的对手。";
    else target=L"海主、猎星、灯下刻印和旧梦都已记录。仍可在镜前更改王令。";
    if(l.request<2)hint=W(L"初航灯台西侧找")+sea.npc+L"。线索已寻得 "+fraction(l.errands(),3)+L"。";
    else if(!p.house.built(id))hint=W(L"灯台休整时登候鸟号，修建")+cabin(id).room+L"，让"+cabin(id).pet+L"同行。";
    else if(!p.house.tuned(id))hint=W(L"回候鸟号精制")+cabin(id).room+L"。精制过的舱室会留下金色记号。";
    else if(!p.bells.defeated(Breakwater))hint=L"过了封港堤，再回到初航灯台看看。有人给你寄了信。";
    else if(!(p.bells.post&mark(k)))hint=L"到初航灯台东北的邮筒领取委托，取回这一港的船印。";
    else if(!p.charts.finished(Crossings+k))hint=W(L"在邮筒的回信页选择远航，航向「")+course(Crossings+k).name+L"」。";
    else hint=W(cabin(id).pet)+L"在候鸟号等你。去柜台前，听听老朋友的消息。";
    tip(d,sea.name,target,hint,L"伙伴与港口");
    monogram(d,id,1402,288,2.f,sea.light);
}
void trains(Canvas& d,const Game& g){
    const auto& t=g.save.tickets;
    d.text(107,186,L"行李托送",19,brass,-1);
    d.text(533,186,L"车厢",19,fog);
    for(int i=0;i<RailStops;i++)d.text(666.f+i*93,186,L"第 "+n(i+1)+L" 站",18,fog);
    for(int i=0;i<RailLines;i++){
        const auto& line=nightLine(i);
        auto& stamps=t.lines[i];
        row(d,g,i,W(line.name).substr(4),g.lineKnown(i)?white:ash);
        float y=directory::centerY(i);
        d.text(533,y,g.lineKnown(i)?fraction(stamps.progress,RailStops*Cars):L"未通车",19,g.lineKnown(i)?white:ash);
        for(int j=0;j<RailStops;j++){
            const float x=666.f+j*93;
            if(stamps.delivered(j))token(d,x,y,true,brass);
            else if(stamps.carrying&&j==stamps.platform())d.text(x,y,L"在途",18,green);
            else token(d,x,y,false);
        }
    }
    d.text(125,695,L"通车抵达    "+fraction(t.complete(),RailLines)+L"             行李签收    "+fraction(t.total(),RailLines*RailStops),22,brass,-1,true);
    d.text(125,740,L"每站上车先去北车左端接单。交齐四件，才能佩戴这一线的车章。",20,fog,-1);
    int k=g.logRow;
    auto& line=nightLine(k);
    auto& ticket=t.lines[k];int missing=0;
    while(missing<RailStops&&ticket.delivered(missing))missing++;
    W note;
    if(!g.lineKnown(k))note=W(L"先通过「")+reach(line.pier).name+L"」的关键地点，开通前往「"+reach(line.to).name+L"」的夜车。";
    else if(missing==RailStops)note=W(line.traveller)+L"的四件行李都送到了。重乘不会重复计数。";
    else note=L"第 "+n(missing+1)+L" 站「"+line.stops[missing].title+L"」还缺一个邮戳。到换乘页查看时刻表，选线后在车票上左右选站。";
    tip(d,W(line.name).substr(4),note,line.blessing,missing==RailStops?L"已获车章":L"全线送达奖励");
}
}
void drawIndexKey(Canvas& d,const Game& g){
    using namespace ink;
    W key=g.gamepad?L"RT":L"K";
    if(g.mode==Mode::Title){
        strip(d,127,764,393,45,false,green);gem(d,148,787,7,green);
        d.text(173,787,key+L"    归航簿      ·      查看本轮进度",20,green,-1);
    }else{
        d.rect(1072,402,376,166,dusk,.88f);rule(d,1074,1446,402,brass);rule(d,1074,1446,568,brass);
        d.text(1260,450,key+L"    归 航 簿",27,white,0,true);
        d.text(1260,498,L"下一站   /   八海   /   夜车",20,green);
        d.text(1260,534,L"查漏补缺，翻页不会离开此地",18,fog);
    }
}
void drawVoyageIndex(Canvas& d,const Game& g){
    using namespace ink;
    d.art();d.rect(0,0,1600,900,dusk,.958f);
    d.text(97,106,L"归 航 簿",44,white,-1,true);
    d.text(343,111,L"存档  "+number(g.slot+1)+L"      第 "+n(g.save.cycle)+L" 轮",20,brass,-1);
    for(int i=0;i<directory::Sheets;i++){
        const float x=directory::tabX(i);
        strip(d,x,76,277,71,g.logSheet==i,brass);
        d.text(x+138,111,i==0?L"航迹":i==1?L"八海":L"夜车",25,i==g.logSheet?white:fog,0,true);
    }
    d.rect(1044,212,466,546,0x193139,.63f);rule(d,1045,1508,212);rule(d,1045,1508,758);
    d.text(1089,248,g.logSheet==2?L"行 李 票 根":g.logSheet==1?L"重 访 提 示":L"旅 途 提 示",17,brass,-1);
    if(g.logSheet==0)journey(d,g);
    else if(g.logSheet==1)islands(d,g);
    else trains(d,g);
    d.text(97,820,g.gamepad?L"左右   翻页          上下   选行":L"← →    翻页         ↑ ↓    选行",21,white,-1);
    strip(d,1204,782,307,75,false,brass);
    d.text(1358,820,g.gamepad?L"B   收起归航簿":L"Esc    收起归航簿",21,brass);
}
}
