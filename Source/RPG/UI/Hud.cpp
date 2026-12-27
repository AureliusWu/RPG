#include "Hud.h"
#include "../Core/Impact.h"
namespace tide {
namespace {
using W=std::wstring;
W num(int n){return std::to_wstring(n);}
constexpr Color paper=0xfff3d8,gold=0xe4bb77,muted=0xb7c6c0,black=0x051013,teal=0x82e1dc,red=0xf36c49;
void diamond(Canvas& d,float x,float y,float r,Color c,float w=1.5f,float a=1){
    for(int i:{-1,1})for(int j:{-1,1})d.line(x+i*r,y,x,y+j*r,c,w,a);
}
void rule(Canvas& d,float x,float y,float r,Color c){
    d.line(x-r,y,x-10,y,c);d.line(x+10,y,x+r,y,c);diamond(d,x,y,5,c);
}
void bar(Canvas& d,float x,float y,float w,float h,float ratio,Color c){
    d.rect(x-2,y-2,w+4,h+4,0x080e12,.91f);d.rect(x,y,w,h,0x352933,.85f);
    ratio=std::clamp(ratio,0.f,1.f);
    if(ratio>0){d.rect(x,y,w*ratio,h,c);d.rect(x,y,w*ratio,2,mix(c,0xffffff,.6f),.8f);}
}
void button(Canvas& d,const Game& g,int index,float y,const W& t,const W& sub=L""){
    bool active=index==g.cursor,title=g.mode==Mode::Title;
    float x=title?126.f:600.f,h=sub.empty()?54.f:85.f;
    Color c=active?paper:muted;
    if(active){
        d.rect(x,y,400,h,0xbb9054,.15f);
        for(float q:{y,y+h})d.line(x,q,x+400,q,gold,1,.65f);
        diamond(d,x+23,y+h*.5f,8,gold);diamond(d,x+23,y+h*.5f,3,gold,4);
    }
    if(!sub.empty())d.text(x+47,y+60,sub,18,muted,-1);
    d.text(x+47,y+27,t,title?27.f:24.f,c,-1,true);
}
void menuLayer(Canvas& d,const Game& g){
    bool title=g.mode==Mode::Title;
    if(title||g.mode==Mode::Confirm||(g.mode==Mode::Guide&&g.previous==Mode::Title)){
        d.art();
        for(int i=0;i<100;i++)d.rect(i*9.f,0,9,900,0x041013,(100-i)*.0048f);
        for(int i=0;i<76;i++){
            float v=std::fmod(i*.618f+g.clock*(.02f+i%5*.004f),1.f);
            float x=std::fmod(i*977.f,1600.f)+std::sin(g.clock+i)*27+v*110;
            float y=900*(1-v);
            d.line(x,y,x+1.5f,y-3-i%5,0xffad52,i%3+1.f,.62f*std::sin(v*3.14159f));
        }
    }
    if(title){
        d.text(133,155,L"A S H T I D E     /     T H E   L A S T   B E L L",17,gold,-1,true);
        d.text(110,251,L"烬 潮",137,paper,-1,true);
        d.text(470,274,L"归 钟",43,gold,-1,true);
        rule(d,326,349,199,gold);
        button(d,g,0,397,g.hasSave?L"继续旅途":g.slotDamaged?L"重建此存档…":L"踏入沉城");
        int i=1;
        if(g.hasSave){button(d,g,1,462,L"新的旅途");i=2;}
        button(d,g,i,397+65.f*i,L"手册  /  试剑场");
        button(d,g,i+1,462+65.f*i,L"退出游戏");
        d.text(131,670,L"‹     存档   0"+num(g.slot+1)+L"  /  03       ›",20,teal,-1);
        if(!g.slotNote.empty())d.text(345,670,g.slotNote,17,gold,-1);
        if(!g.hasSave)d.text(132,708,g.slotDamaged?L"无法读取     ·     按左右键选择其他存档":L"空存档     ·     按左右键切换",19,muted,-1);
        if(g.hasSave)d.text(132,702,L"第 "+num(g.save.cycle)+L" 轮  /  "+(g.inVault()?g.cave().name:g.below()?g.reachMap().name:g.save.won?L"归钟之人":g.frontier()?legend(g.land()).name:g.save.checkpoint?L"悬钟长桥":L"沉潮回廊")+L"  ·  "+num(g.save.kills)+L" 斩",20,muted,-1);
        if(g.hasSave)d.text(132,743,L"灯芯   "+num(g.save.trip.lamps())+L" / 8        心愿   "+num(g.save.trip.returned()+(g.save.quest>=3))+L" / 9        "+num(int(g.save.seconds/60))+L" 分钟",18,gold,-1);
        if(g.hasSave)drawIndexKey(d,g);
        d.text(130,836,g.gamepad?L"上下  选择       左右  存档       A  确认":L"↑ ↓  选择       ← →  存档       ENTER  确认",17,muted,-1);
        d.text(1536,836,L"第 十 七 声 钟    /    v1.0.0",17,paper,1);
        return;
    }
    d.rect(0,0,1600,900,black,g.mode==Mode::Guide?.94f:.79f);
    if(g.mode==Mode::Guide){drawFieldBook(d,g);return;}
    if(g.mode==Mode::Fallen){
        d.text(800,335,L"潮  水  没  顶",88,red,0,true);rule(d,800,427,277,red);
        const W find=g.inVault()?L"在井下灯火旁找回":g.cryptActive?L"在摆渡人身旁找回":L"返回倒下之处即可寻回";
        d.text(800,485,g.save.lost?L"遗落 "+num(g.save.lost)+L" 余烬    ·    "+find:L"灯火尚明    ·    此次没有遗落余烬",24,paper);
        d.text(800,534,g.lesson,21,gold);
        if(g.modeTime>1){
            button(d,g,0,581,L"在灯火旁苏醒");
            if(g.rows()>1){
                button(d,g,1,646,L"开启护航后再战   ·   减伤 42%");
                d.text(800,750,L"护航会提示弹反和翻滚时机，可在暂停菜单随时关闭。",18,muted);
            }
        }
        return;
    }
    if(g.mode==Mode::Victory){
        d.text(800,188,L"T H E    L A S T    B E L L",19,gold,0,true);
        d.text(800,275,L"归  钟  之  人",72,paper,0,true);rule(d,800,348,315,gold);
        d.text(800,398,g.save.quest==3?L"钟声落下，小船已经到了彼岸。":g.save.quest==4?L"海水退尽，剑刃里还有一个孩子的回声。":L"最后一声钟响，海水退到了群山之后。",26,paper,0,true);
        d.text(800,456,L"第 "+num(g.save.cycle)+L" 轮      "+num(g.save.kills)+L" 斩      "+num(g.save.deaths)+L" 次阵亡      "+num(int(g.save.seconds/60))+L" 分 "+num(int(g.save.seconds)%60)+L" 秒",22,gold);
        int promises=g.save.trip.returned()+(g.save.quest>=3);
        d.text(800,498,L"灯芯   "+num(g.save.trip.lamps())+L" / 8       旅人心愿   "+num(promises)+L" / 9       猎星   "+num(g.save.trip.stars())+L" / 8",20,teal);
        button(d,g,0,540,L"回到北桥    ·    继续探索");
        button(d,g,1,605,L"再入潮汐    ·    下一轮");button(d,g,2,670,L"返回标题");
        button(d,g,3,735,L"第十七声钟    ·    前往盐港");
        d.text(800,817,g.save.unlocked?L"已解锁月白披风   ·   可在灯火切换":L"挑战   ·   以燃命誓约击败溺冠王可解锁月白披风",20,gold);return;
    }
    if(g.mode==Mode::Cycle){
        d.text(800,290,L"再入潮汐",54,paper,0,true);
        d.text(800,370,L"下一轮继承属性与已解锁披风，本轮的海图、任务和护符将重置。",23,gold);
        d.text(800,412,L"想补完心愿，可先回到北桥。",20,muted);
        button(d,g,0,460,L"留下并返回");button(d,g,1,525,L"进入下一轮");return;
    }
    if(g.mode==Mode::Confirm){
        d.text(800,290,L"重启旅途",54,paper,0,true);
        d.text(800,381,g.slotDamaged?L"这个存档无法读取。确认后将在此位置开始新旅途。":L"开始后将覆盖现有旅途的存档。",23,gold);
        button(d,g,0,460,L"保留存档并返回");button(d,g,1,525,L"确认重新开始");return;
    }
    if(g.mode==Mode::Choose){
        bool west=(g.save.seals&1)&&!(g.save.choice&3);
        d.text(800,226,west?L"霜  印  入  魂":L"焰  印  入  魂",60,paper,0,true);rule(d,800,294,260,gold);
        d.text(800,349,L"为这一轮旅途选择一份祝福",21,muted);
        button(d,g,0,423,west?L"碎岳":L"集潮",west?L"重击伤害提升 35%":L"每次命中额外积蓄 7 点潮息");
        button(d,g,1,523,west?L"返生":L"息风",west?L"弹反成功时恢复 22 点生命":L"每秒额外恢复 17 点体力");return;
    }
    bool rest=g.mode==Mode::Rest;
    d.text(800,182,rest?L"灯  火  休  整":L"潮  汐  暂  歇",56,paper,0,true);
    rule(d,800,244,218,gold);
    if(rest){
        if(g.save.seals==3)drawInvitation(d,g);
        if(g.mirrorHere())inviteDream(d,g);
        d.text(800,290,L"余烬  "+num(g.save.purse)+L"     /     刻印消耗  "+num(g.cost()),21,gold);
        button(d,g,0,336,L"生机    +24  生命          Lv. "+num(g.save.stats[0]));
        button(d,g,1,401,L"锋芒    +14.5%  攻击     Lv. "+num(g.save.stats[1]));
        button(d,g,2,466,L"耐力    +16  体力          Lv. "+num(g.save.stats[2]));
        button(d,g,3,531,L"离开灯火");
        button(d,g,4,596,g.save.vow?L"燃命誓约     ·    已立誓":L"燃命誓约     ·    未立誓");
        if(g.save.seals==3)button(d,g,5,661,g.below()?L"换乘    ·    返回盐港":L"远航    ·    八海航图");
        if(g.save.unlocked)button(d,g,g.rows()-1,336.f+65*(g.rows()-1),g.save.ivory?L"披风     ·    月白":L"披风     ·    绯红");
        d.text(800,809,g.msgTime>0?g.msg:g.frontier()?L"已记录灯台，药剂补满，点亮的地点不会重置。":L"已记录灯火，药剂补满，寻常敌人重生。",20,g.msgTime>0?gold:muted);
        d.text(800,851,L"燃命誓约使承受伤害与余烬收益各提高 50%。立誓击败溺冠王，可解锁月白披风。",19,gold);
    }else{
        if(g.hasSave)drawIndexKey(d,g);
        auto option=[&](int i,const W& text){button(d,g,i,pauseRow(i),text);};
        option(0,L"继续旅途");option(1,L"手册  /  试剑场");
        option(2,L"音量    ‹    "+num(int(g.volume*100+.5f))+L"%    ›");
        option(3,L"保存并返回标题");
        option(4,g.save.trip.gentle?L"护航    ·    减伤 42%":L"护航    ·    关闭");
        option(5,g.save.trip.tracker?L"寻路指引    ·    开启":L"寻路指引    ·    关闭");
        option(6,g.save.trip.music?L"游戏配乐    ·    开启":L"游戏配乐    ·    关闭");
        option(7,g.save.trip.steady?L"减弱动态效果    ·    开启":L"减弱动态效果    ·    关闭");
        option(8,L"操作与声音    ·    改键");
        if(g.cursor==8)d.text(800,272,L"自定义键盘与手柄操作，分别调整配乐和音效",20,teal);
        else if(g.cursor==4)d.text(800,272,L"护航会减少 42% 受伤，并在危险临近时提示弹反或翻滚",20,teal);
        else if(g.cursor==5)d.text(800,272,L"脚下金色箭头指向下一段路。绘卷可标记其他目的地。",20,teal);
        else if(g.cursor==6)d.text(800,272,L"切换游戏配乐，保留环境和战斗音效",20,teal);
        else if(g.cursor==7)d.text(800,272,L"关闭镜头震动和角色受击闪光，保留攻击范围与伤害数字",20,teal);
        else if(g.cursor==3)d.text(800,272,L"保留已完成的挑战，继续游戏时从记录的灯火出发",20,gold);
        else d.text(800,272,L"本轮  "+num(int(g.save.seconds/60))+L" 分 "+num(int(g.save.seconds)%60)+L" 秒      灯芯  "+num(g.save.trip.lamps())+L" / 8",20,gold);
        d.text(800,810,L"生命 "+num(int(g.hero.cap))+L"     攻击 +"+num(int(g.save.stats[1]*14.5f))+L"%     体力 "+num(int(g.maxStamina()))+L"     阵亡 "+num(g.save.deaths),21,muted);
        W perks=L"潮印    ";if(!g.save.choice)perks+=L"尚未取得";
        if(g.perk(1))perks+=L"碎岳    ";if(g.perk(2))perks+=L"返生    ";if(g.perk(4))perks+=L"集潮";if(g.perk(8))perks+=L"息风";
        d.text(800,847,perks,20,gold);
    }
}
}
void drawFirstBell(Canvas& d,const Game& g);
static void paintHud(Canvas& d,const Game& g){
    if(g.film.active){drawFirstBell(d,g);return;}
    if(g.railMenu()){drawTrains(d,g);return;}
    if(g.aboard()){drawHouse(d,g);return;}
    if(g.mode==Mode::Faces){drawFaces(d,g);return;}
    if(g.practicing()&&!g.playing()){drawSchool(d,g);return;}
    if(g.dreaming()&&!g.playing()){drawDream(d,g);return;}
    if(g.watching()&&!g.playing()){drawWatch(d,g);return;}
    if(g.vaultMenuOpen()){drawVaultMenu(d,g);return;}
    if(g.boatMenuOpen()||(g.afloat()&&g.playing())){drawHelm(d,g);return;}
    if(g.bellMenuOpen()){drawBellMenu(d,g);return;}
    if(g.navigating()){drawNavigation(d,g);return;}
    if(g.mode==Mode::Journal){drawJournal(d,g);return;}
    if(g.mode==Mode::Arsenal||g.mode==Mode::Ferry||g.mode==Mode::Offering){drawQuest(d,g);return;}
    if(g.mode==Mode::Controls){drawControls(d,g);return;}
    if(g.mode!=Mode::Run){menuLayer(d,g);return;}
    auto label=[&](float x,float y,const W& t,float size,Color c,int align=0){
        d.text(x+1,y+2,t,size,black,align);d.text(x,y,t,size,c,align);
    };
    V3 target=cameraTarget(g),cam=target+V3{0,14,15}*cameraScale(g);
    V3 fw=unit(target-cam),up=cross(V3{1,0,0},fw);
    auto proj=[&](V3 p){
        V3 q=p-cam;float z=dot(q,fw),k=HudViewport::focal/std::max(1.f,z);
        return V3{800+q.x*k,450-dot(q,up)*k,z};
    };
    bool overlap=false;
    for(size_t i=0;i<g.mobs.size();i++){
        const auto& e=g.mobs[i];if(e.health<=0)continue;
        bool boss=e.kind==Kind::Boss;
        V3 v=proj(e.p+V3{0,boss?4.15f:e.kind==Kind::Brute?3.05f:2.43f,0});
        if(e.alert&&boss){
            if(length(e.p-g.hero.p)<3.9f)overlap=true;
            W name=g.riding()?g.train.path().conductor:g.dreaming()?(g.dream.room==9?g.tale().officer:L"王庭的先遣官"):g.watching()?L"驮 灯 鲸   ·   阿 槐":g.inVault()?g.cave().rooms.back().name:g.below()?g.reachMap().ports[std::max(g.echo.active,0)].name:g.frontier()?siteName(g.land(),g.run.site):L"溺 冠 王   ·   赫 铎";
            if(g.run.site==Secret)name=L"无灯猎手   ·   "+W(legend(g.land()).name);
            // The anchor chain and the whale's brass ring can cross the type.
            // Keep both the name and the phase legible without shading the full arena.
            const W caption=name+L"     /     "+(e.phase==1?L"初潮":e.phase==2?L"怒潮":L"绝潮");
            float radius=21.f;
            for(wchar_t c:caption)radius+=c==L' '?4.6f:13.5f;
            radius=std::clamp(radius,166.f,370.f);
            d.rect(800-radius,735,2*radius,46,black,.83f);
            for(float edge:{800-radius,800+radius})d.rect(edge-1,748,2,20,gold,.76f);
            label(800,758,caption,27,paper);
            bar(d,345,790,910,13,e.health/e.cap,0xc44735);bar(d,345,809,910,4,e.stagger/e.resist,gold);
        }else if((e.alert||e.seal||int(i)==g.locked)&&v.z>0&&v.x>0&&v.x<1600&&v.y>10&&v.y<900&&!boss){
            float w=e.seal?170.f:94.f;
            if(e.seal)label(v.x,v.y-22,e.seal==1?L"守霜人":L"烬弓祭司",19,gold);
            bar(d,v.x-w/2,v.y,w,7,e.health/e.cap,0xce533c);
            if(e.shield>0)label(v.x,v.y-22,L"重击破盾",17,teal);
            if(!e.structure())bar(d,v.x-w/2,v.y+10,w,3,e.stagger/e.resist,0xe1b66c);
        }
        if(g.borrow.on()&&e.alert&&length(e.p-g.hero.p)<5.8f){
            overlap=true;
            if(e.state==Act::Windup&&e.health>0){
                // A short clock at the top of a covered threat, separate from
                // the reactive "parry now" diamond which stays at our feet.
                float x=v.x,y=v.y-16;
                const float f=std::clamp(1.f-impactIn(e)/(e.duration+contactDelay(e)),0.f,1.f);
                const bool block=reachOf(e).blockable();
                if(reachOf(e).form!=Footprint::NoContact){
                    d.rect(x-39,y-6,78,12,black,.93f);
                    d.rect(x-36,y-2,72*f,4,block?gold:red);
                    if(block)diamond(d,x+38,y,4,gold,2);
                    else {d.line(x+34,y+4,x+38,y-4,red,2);d.line(x+38,y-4,x+42,y+4,red,2);}
                }
            }
        }
        if(int(i)==g.locked)diamond(d,v.x,v.y+43,8,paper,2.4f);
        if(e.broken)label(v.x,v.y-46,L"破防  /  重击",20,teal);
    }
    const V3 player=proj(g.hero.p);
    drawTells(d,g,player,overlap);
    for(auto& e:g.effects)if(e.type==2){
        const V3 v=proj(e.p);
        const float side=v.x+8<player.x?-1.f:1.f;
        const float x=std::clamp(v.x+side*(overlap?88.f:64.f),44.f,1556.f);
        label(x,v.y,num(e.number),26,e.color);
    }
    for(int i=0;i<23;i++){
        d.rect(0,i*6.f,1600,6,black,(23-i)*.027f);d.rect(0,900-(i+1)*4.f,1600,4,black,(23-i)*.029f);
    }
    if(g.bleed>0)for(int i=0;i<30;i++){
        float a=(30-i)*.018f*g.bleed;
        d.rect(i*6.f,0,6,900,0xb61c12,a);d.rect(1594-i*6.f,0,6,900,0xb61c12,a);
    }
    diamond(d,81,79,39,gold,2);diamond(d,81,79,32,gold,1);label(81,78,num(g.flasks),34,paper);
    label(81,139,g.bindLabel(9)+L"  饮药",17,paper);
    bar(d,128,52,311,15,g.hero.health/g.hero.cap,0xdd5039);
    if(g.rally>0){
        float start=g.hero.health/g.hero.cap,end=std::min(1.f,start+g.rally/g.hero.cap);
        if(end>start)d.rect(128+311*start,52,311*(end-start),15,0xffc27d,.77f);
    }
    bar(d,128,76,258,9,g.stamina/g.maxStamina(),0x78c7a0);
    bar(d,128,95,206,6,g.borrow.on()?g.borrow.left/borrowTime:g.spirit/g.skillCost(),g.borrow.on()?aspectOf(g.borrow.active).color:g.spirit>=g.skillCost()?gold:teal);
    label(452,59,num(int(std::ceil(g.hero.health)))+L" / "+num(int(g.hero.cap)),18,paper,-1);
    if(g.dreaming()){drawDream(d,g);return;}
    if(g.borrow.on())label(129,124,W(shapeName(g.borrow.active))+L"     "+num(int(std::ceil(g.borrow.left)))+L" 秒",18,aspectOf(g.borrow.active).color,-1);
    else label(129,124,g.spirit>=g.skillCost()?g.bindLabel(8)+L"   "+(g.save.aspect?shapeName(g.save.aspect):runeName(g.save.scraps.rune))+L"就绪":L"潮息   "+num(int(g.spirit))+L" / "+num(g.skillCost()),17,g.spirit>=g.skillCost()?gold:muted,-1);
    if(g.riding()){drawTrains(d,g);return;}
    if(g.practicing()){drawSchool(d,g);return;}
    if(g.watching()){drawWatch(d,g);return;}
    label(1539,55,(g.save.vow?W(L"燃命   ·   "):W())+L"余烬   "+num(g.save.purse),26,gold,1);
    if(!g.inVault())label(1539,99,g.task(),21,paper,1);
    if(g.save.trip.gentle)label(292,124,L"护航",17,teal,-1);
    drawPet(d,g);
    drawRuin(d,g);
    if(g.frontier()&&!g.inVault()){
        W detail=W(legend(g.land()).name)+L"   ·   灯芯  "+num(g.save.trip.lamps())+L" / 8";
        if(g.run.site>=0){
            const auto type=chart(g.land()).trials[g.run.site];
            if(type==Trial::Lanterns||type==Trial::Circuit){
                detail=(type==Trial::Lanterns?W(g.run.carrying?L"送往光柱":L"拾取灯火"):W(L"按顺序巡火"))+
                    L"    "+num(g.run.step)+L" / "+num(g.lightsNeeded());
            }else if(type==Trial::Watch||type==Trial::Ordeal||type==Trial::Sentinel||type==Trial::Pursuit||g.run.challenged)
                detail=L"击退敌人   ·   第 "+num(g.run.round)+L" / 2 队";
            else if(type==Trial::Siege||type==Trial::Battery){
                int structures=0;
                for(const auto& f:g.mobs)if(f.structure()&&f.health>0)++structures;
                detail=structures?(type==Trial::Siege?W(L"锚石剩余   "):W(L"弩台剩余   "))+num(structures):L"消灭残余守卫";
            }
        }
        label(1539,136,detail,18,teal,1);
        if(g.zone==Harbour){
            V3 dock=chart(g.land()).sites[Harbour];
            for(int i=0;i<2;i++){
                V3 p=dock+(i?mooring:passenger);if(length(g.hero.p-p)>10)continue;
                auto v=proj(p+V3{0,i?2.72f:4.34f,0});
                if(v.y>203&&v.x>=110&&v.x<1460)label(v.x,v.y,i?L"远航":legend(g.land()).npc,18,i?gold:teal);
            }
        }
        drawBearings(d,g);
    }
    if(g.below())drawBellHud(d,g);
    if(g.cryptActive&&g.intermission>0&&g.encounter<3)
        label(800,255,L"潮涌将至    "+num(int(std::ceil(g.intermission))),24,teal);
    if(!g.below()&&!g.frontier()&&!g.cryptActive&&g.save.quest<3&&length(g.hero.p-boatman)<8.9f){
        V3 ferry=proj(boatman+V3{0,2.8f,0});
        label(ferry.x,ferry.y,L"摆渡人",19,teal);
    }
    if(g.borrow.on())aspectKeys(d,g);
    else if(g.paired()){
        const auto& exchange=g.exchange;
        bool ready=exchange.primed>0,link=exchange.offer>0;
        const bool lightOnly=g.save.weapon==2||g.save.weapon==4;
        W follow=lightOnly?g.bindLabel(4):g.bindLabel(4)+L" / "+g.bindLabel(5);
        W name=ready?L"接刃    "+follow:g.bindLabel(14)+(link?L"  换锋！  ":L"   换锋    ")+weapons[g.reserveArm()];
        if(link||ready||exchange.flash>0){
            d.rect(42,674,274,49,black,.84f);
            float value=ready?exchange.primed/1.55f:link?exchange.offer/1.18f:exchange.flash/.36f;
            d.rect(43,718,272*value,3,ready?teal:gold);
        }
        label(54,697,name,18,ready?teal:link?gold:muted,-1);
    }
    if(!g.borrow.on())label(54,806,g.bindLabel(13)+L"   "+weapons[g.save.weapon],19,g.weaponFlow>0?teal:gold,-1);
    if(g.save.bells.craft)label(54,743,W(L"船印   ")+cargo(g.save.bells.craft).token,17,teal,-1);
    if(g.save.trip.charm)label(54,774,W(L"护符   ")+legend(g.save.trip.charm).charm,17,teal,-1);
    if(g.ashHere()&&!g.cryptActive){
        V3 v=proj(g.save.grave);
        label(std::clamp(v.x,100.f,1500.f),std::clamp(v.y-80,160.f,705.f),L"遗烬  "+num(int(length(g.hero.p-g.save.grave)))+L" m",20,red);
    }
    if(g.areaTime>0&&(g.arena||g.locked<0)){
        const wchar_t* names[]={L"沉 潮 回 廊",L"白 霜 墓 园",L"红 叶 祭 坛",L"悬 钟 长 桥",L"王 的 钟 殿",L"潮 骨 地 窖"};
        W where=g.inVault()?W(g.cave().rooms[g.zone].name):g.below()?W(g.reachMap().ports[g.zone].name):g.frontier()?siteName(g.land(),g.zone):W(names[g.zone]);
        if(g.frontier()&&!g.inVault()&&sanctuary(g.zone))where=W(legend(g.land()).name)+L"  ·  "+where;
        label(800,86,where,g.frontier()?28.f:35.f,paper);rule(d,800,121,149,gold);
    }
    int use=g.nearby();
    if(use>=0&&!g.arena){
        W s=L"E     搜寻遗物";
        if(use<2||use==8)s=L"E     灯火休整  /  升级";
        if(use==5)s=L"需要两枚潮印";
        if(use==6)s=L"E     与摆渡人交谈";
        if(use==7||use==12)s=L"E     远航  /  八海航图";
        if(use==9)s=L"E     交谈    ·    "+W(legend(g.land()).npc);
        if(use==10)s=L"E     检查机关";
        if(use==15)s=g.echo.mail?L"E     收回信标":L"E     港口邮筒";
        if(use==14)s=L"E     听船底的钟声";
        if(use==17)s=L"E     海主旧梦    /    "+W(g.tale().story);
        if(use==16)s=L"E     灯下遗迹    /    战技";
        if(use==13)s=L"E     归钟    /    回看结局";
        if(use==11)s=chart(g.land()).trials[g.run.site]==Trial::Circuit?L"E     敲响铜钟":g.run.carrying?L"E     送入灯火":L"E     拾取灯火";
        if(!s.empty()&&s[0]==L'E')s=g.bindLabel(10)+s.substr(1);
        d.rect(600,682,400,49,black,.78f);label(800,706,s,22,paper);
    }
    if(g.msgTime>0){
        float half=std::min(583.f,19.f+11.7f*float(g.msg.size()));
        d.rect(800-half,157,half*2,45,black,.68f);
        label(800,180,g.msg,22,gold);
    }
    else if(!g.frontier()&&!g.arena&&!g.cryptActive&&g.save.trip.tracker&&g.save.cycle==1&&g.save.seconds<60&&g.save.kills==0
            &&!g.mobs.empty()&&g.mobs[0].alert&&g.parryGlow<=0&&g.hero.health>0){
        const W hint=g.mobs[0].broken?L"已经破防   ·   靠近按 "+g.bindLabel(5)+L" 重击":
            L"等金弧快合拢时，按 "+g.bindLabel(6)+L" 弹反";
        d.rect(585,157,430,45,black,.76f);
        label(800,180,hint,22,gold);
    }
    if(g.parryGlow>0)label(800,303,L"完 美 弹 反",28,teal);
    else if(g.dodgeGlow>0)label(800,303,L"踏 浪  ·  体力恢复",24,teal);
    label(55,855,g.footGuide(),18,paper,-1);
    label(1545,855,g.bindLabel(12)+L"  绘卷     "+(g.gamepad?L"菜单键  暂停":L"F1  手册     Esc  暂停"),19,muted,1);
}
void drawHud(Canvas& d,const Game& g){
    if(g.review.active()){drawSecondChance(d,g);return;}
    if(g.logSheet>=0){drawVoyageIndex(d,g);return;}
    paintHud(d,g);
    if(g.review.available(g))drawRewindKey(d,g);
}
}
