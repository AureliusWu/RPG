#include "Navigation.h"

namespace tide {
int Game::seaSite()const{return frontier()&&!inVault()?chart(land()).inside(hero.p):-1;}
V3 Game::homePoint()const{
    if(inVault())return cave().rooms[carved().camp].spot()+V3{0,0,1.27f};
    if(below())return reachMap().ports[sheet().rest].pos()+V3{0,0,1.8f};
    return (frontier()?chart(land()).sites[log().camp]:beacons[save.checkpoint])+V3{0,0,-1.45f};
}
bool Game::inBounds(const Fighter& f,V3 p)const{
    if(inVault())return cliffFloor(f,p);
    const Chart& map=chart(land());
    if(run.site>=0){
        const bool confined=run.site==Throne||captain(run.site)||run.site==Secret;
        if(&f!=&hero||confined){
            V3 gap=p-map.sites[run.site];
            return std::max(std::abs(gap.x),std::abs(gap.z))<radius(run.site)-.05f;
        }
    }
    return map.walkable(p,log());
}
bool Game::isMarked(int i)const{
    if(i<0||!frontier()||!log().allows(i)||log().done(i))return false;
    const auto& book=log();
    if(!book.opens(0))return district(i,0)&&(book.count(0)<5||i==FirstWarden);
    if(!book.opens(1))return district(i,1)&&(book.count(1)<5||i==LastWarden);
    return i==Throne&&!book.won();
}
int Game::recommend()const{
    if(!frontier())return -1;
    if(run.pin>=0&&log().allows(run.pin))return run.pin;
    auto& map=chart(land());int start=map.nearest(hero.p);
    // Prefer a newly accessible lamp. It provides a guaranteed restart and
    // fast travel, even when the player doesn't enter the upgrade menu.
    if(log().opens(0)&&!(log().seen&mark(Oasis)))return Oasis;
    if(log().opens(1)&&!(log().seen&mark(Summit)))return Summit;
    if(log().won())return log().request==1&&log().errands()==3?Harbour:Throne;
    int best=-1;float cost=1e7f;
    for(int i=1;i<=Throne;i++){
        if(!isMarked(i))continue;
        int at=start,n=0;
        while(at>=0&&at!=i&&n<SiteCount){at=map.towards(at,i,log());n++;}
        if(at<0)continue;
        float d=n*1000.f+length(hero.p-map.sites[i])-(captain(i)?1.f:0.f);
        if(d<cost){cost=d;best=i;}
    }
    return best;
}
int Game::guideStep(int goal)const{
    if(!frontier()||goal<0)return -1;
    auto& map=chart(land());int i=map.nearest(hero.p);
    if(i==goal||map.inside(hero.p)<0){
        if(i==goal)return i;
        // When halfway across a bridge, point down the causeway instead
        // of asking the player to turn early and walk into the parapet.
        int to=map.towards(i,goal,log());
        if(to<0)return i;
        V3 edge=map.sites[to]-map.sites[i];
        return dot(unit(edge),hero.p-map.sites[i])>BridgeWidth?to:i;
    }
    return map.towards(i,goal,log());
}
bool Game::bearing(V3& target)const{
    if(!save.trip.tracker||arena||cryptActive)return false;
    if(echo.mail){target=mailPoint();return length(target-hero.p)>1.4f;}
    if(below()){target=routeMark();return length(target-hero.p)>1.4f;}
    if(!frontier()){
        if(save.seals==3){
            target=seaComplete()?crownStone:chartStone;
            if(std::abs(hero.p.x)>7.f)target={0,0,0};
            else if(std::abs(hero.p.x)>2.4f&&hero.p.z>-10.f)target={0,0,-7.3f};
        }
        else{
            target=V3{save.seals==1||(save.seals==0&&hero.p.x>3)?24.f:-25.f,0,0};
            if(std::abs(hero.p.z)>3.1f&&std::abs(hero.p.x)<9.f)target={0,0,0};
        }
        return length(target-hero.p)>2.3f;
    }
    const auto& map=chart(land());
    if(run.site>=0){
        Trial trial=map.trials[run.site];
        if(trial==Trial::Lanterns||trial==Trial::Circuit)target=lightPoint();
        else if(trial==Trial::Reliquary&&!run.challenged)target=map.sites[run.site];
        else return false;
        return length(target-hero.p)>2.2f;
    }
    int goal=recommend(),step=guideStep(goal);
    if(step<0)return false;
    int here=map.nearest(hero.p);
    target=map.sites[step];
    if(step==Harbour&&goal==Harbour&&log().request==1)target+=passenger;
    if(step==here&&goal==here&&log().won()&&here==Throne)target=map.sites[Throne];
    if(step!=here&&map.inside(hero.p)>=0){
        V3 gate=map.sites[here]+unit(target-map.sites[here])*(radius(here)-.7f);
        if(length(gate-hero.p)>2.1f)target=gate;
    }
    return length(target-hero.p)>1.55f;
}
void Game::refreshPin(){
    if(run.pin>=0&&(log().done(run.pin)||(sanctuary(run.pin)&&seaSite()==run.pin)))run.pin=-1;
}
std::wstring Game::task()const{
    if(inVault())return nextGoal();
    if(below())return objective();
    if(echo.mail)return std::wstring(cargo(land()).name)+L"    "+std::to_wstring(echo.step)+L" / "+std::to_wstring(mailCount());
    if(mailOpen()&&zone==Harbour&&!(save.bells.post&mark(land()-1)))return L"归岸来信    ·    港口东北的邮筒";
    if(save.trip.aftermath&&land()==1&&zone==Harbour)return L"第十七声钟    ·    南侧的空船";
    using W=std::wstring;
    if(!frontier()){
        if(cryptActive)return L"潮骨地窖    /    第 "+std::to_wstring(std::max(1,encounter))+L" 波，共 3 波";
        if(arena)return L"击败溺冠王";
        if(save.seals!=3)return save.seals==2?L"向西夺回霜印":save.seals==1?L"向东夺回焰印":L"夺回潮印     西 · 霜    /    东 · 焰";
        if(save.trip.aftermath)return L"星盘远航    /    钟殿回看结局";
        if(seaComplete())return L"八盏已明   ·   向北进入钟殿";
        return L"北桥乘船   ·   灯芯 "+std::to_wstring(save.trip.lamps())+L" / 8";
    }
    if(run.rematch)return L"再战   ·   "+siteName(land(),Throne);
    if(run.site>=0)return siteName(land(),run.site);
    if(run.pin>=0)return L"标记   ·   "+siteName(land(),run.pin);
    if(log().won())return L"灯芯已归   ·   在灯台换乘";
    if(log().opens(1))return W(L"海主   ·   ")+legend(land()).ruler;
    int half=log().opens(0)?1:0;
    return W(half?L"深湾  ":L"前湾  ")+std::to_wstring(std::min(5,log().count(half)))+
        L" / 5    "+(log().done(half?LastWarden:FirstWarden)?L"守门人已破":L"须击败守门人");
}
void Game::embark(int sea,int camp){
    if(save.seals!=3||!save.trip.unlocked(sea))return;
    if(sea){
        const auto& book=save.trip.islands[sea-1];
        if(!sanctuary(camp)||!(book.seen&mark(camp))||!book.allows(camp))return;
    }
    save.scraps.inside=0;save.bells.place=-1;
    save.trip.sea=sea;save.checkpoint=1;
    if(sea)log().camp=camp;
    reset(false);cue("start");
    if(mailOpen()&&!(save.bells.post&mark(land()-1)))message(L"归岸来信   ·   "+std::wstring(cargo(land()).name)+L"   /   东北侧邮筒",4.2f);
    else if(sea)message(L"每湾点亮五处，须含守门人   ·   打开绘卷选路",4.2f);
    else message(seaComplete()?L"城门已开   ·   向北敲响归钟":L"可在北桥的星盘前继续远航",3.f);
}
void Game::challengeAgain(int sea){
    if(sea<1||sea>SeaCount||!save.trip.islands[sea-1].won())return;
    embark(sea,Summit);
    if(land()!=sea)return;
    zone=Throne;areaTime=2.2f;
    hero.p=chart(sea).sites[Throne]+V3{0,0,7.f};
    eye=hero.p;
    engage(Throne);run.rematch=true;
    message(L"海主回响    ·    再战不重复结算灯芯与余烬",3.6f);
}
int Game::chartSelection(int sea)const{
    if(sea<=0||sea>SeaCount)return 0;
    const auto& book=save.trip.islands[sea-1];
    return dockIndex(book.camp);
}
bool Game::shrineReady(int i)const{
    if(cursor<=0||cursor>SeaCount)return false;
    const auto& book=save.trip.islands[cursor-1];
    if(i==3)return book.won();
    return i>=0&&i<=2&&(book.seen&mark(dockSite(i)))&&book.allows(dockSite(i));
}
bool Game::navigating()const{
    return (mode==Mode::Journal&&frontier())||mode==Mode::Log||mode==Mode::Relics||
           mode==Mode::Atlas||mode==Mode::Request||mode==Mode::Riddle;
}
int Game::chartRows()const{
    switch(mode){
    case Mode::Request:return log().request>=2?1:log().errands()==3?2:log().request?1:2;
    case Mode::Atlas:case Mode::Relics:case Mode::Log:return 9;
    case Mode::Riddle:return 16;
    default:return 0;
    }
}
int Game::chartHover(float x,float y)const{
    if(mode==Mode::Journal&&frontier()){
        if(x>=1050&&x<=1505&&y>=758&&y<=827)return 21;
        const auto& map=chart(land());
        for(int i=0;i<SiteCount;++i)if(length(projectSite(map,map.sites[i])-V3{x,0,y})<=33)return i;
    }else if(mode==Mode::Request){
        if(x>=387&&x<=1213&&y>=503&&y<503+rows()*98)return int((y-503)/98);
    }else if(mode==Mode::Riddle){
        if(x>=620&&x<=980&&y>=718&&y<=782)return 20;
        for(int i=0;i<16;i++){
            V3 v=dialTile(i);
            if(std::abs(x-v.x)<52&&std::abs(y-v.z)<52)return i;
        }
    }else if(mode==Mode::Atlas||mode==Mode::Log||mode==Mode::Relics){
        if(x>=145&&x<=700&&y>=176&&y<176+9*66)return int((y-176)/66);
        if(mode==Mode::Atlas&&x>=818&&x<1400&&y>=565&&y<=622){
            int k=int((x-818)*(shrineReady(3)?4:3)/582);
            return k==3?14:10+k;
        }
        if(x>=818&&x<1400&&y>=664&&y<=727)return 13;
    }
    return -1;
}
void Game::claimQuest(int ending){
    auto& book=log();
    if(book.errands()!=3||book.request>=2)return;
    book.request=2+ending;
    if(!save.trip.charm)save.trip.charm=land();
    grant(165+land()*15);dirty=true;cue("level");enter(Mode::Run);
    const Legend& story=legend(land());
    if(run.pin==Harbour||errand(run.pin))run.pin=-1;
    message(std::wstring(ending?story.closingB:story.closingA)+L"   ·   获得护符「"+story.charm+L"」",5.1f);
}
void Game::challengeRiddle(){
    if(run.site<0)return;
    enter(Mode::Run);run.challenged=true;run.round=0;startRound();
    message(L"机关惊醒了守卫   ·   以武力破印",2.3f);
}
void Game::chartMenu(Input in){
    if(viewingWish()){
        bool arrows=in.click&&in.y>=406&&in.y<=494&&
            ((in.x>=73&&in.x<=149)||(in.x>=1451&&in.x<=1527));
        if(in.left||in.right||in.up||in.down||arrows){
            run.pavilion=1-run.pavilion;modeTime=0;cue("glass");
        }else if(in.back||in.use||in.heavy||in.accept||in.click){
            run.pavilion=-1;modeTime=0;cue("click");
        }
        return;
    }
    if(mode==Mode::Request&&(in.heavy||(in.click&&in.y>=782&&in.y<=849&&in.x>=1002&&in.x<=1262))){
        run.pavilion=log().request>=2?log().request-2:log().errands()==3?cursor:0;
        modeTime=0;cue("glass");return;
    }
    int hit=chartHover(in.x,in.y);
    bool accept=in.accept||in.use||(in.click&&hit>=0);
    const int dir=compass(int(in.right)-int(in.left),int(in.down)-int(in.up));
    if(in.back||((mode==Mode::Journal||mode==Mode::Log)&&in.journal)||(mode==Mode::Relics&&in.armory)){
        enter(Mode::Run);return;
    }
    if(mode==Mode::Riddle){
        if(in.heavy||in.armory||(in.click&&hit==20)){challengeRiddle();return;}
        auto& dial=run.dial;
        int button=accept?4:dir;
        if(in.click&&hit>=0&&hit<16){
            if(dial.type==Puzzle::Mirrors||dial.type==Puzzle::Lights)dial.selected=hit;
            else if(hit!=dial.stone){
                int dx=hit%4-dial.stone%4,dy=hit/4-dial.stone/4;
                button=dx&&dy?-1:compass(dx,dy);
            }
        }
        if(button>=0){
            cue("click");
            if(dial.turn(button)){enter(Mode::Run);complete();}
        }
        return;
    }
    if(mode==Mode::Journal){
        const auto& map=chart(land());
        if(in.armory||in.help||(in.click&&hit==21)){enter(Mode::Log);cursor=land();return;}
        if((in.mouseMoved||in.click||in.rightClick)&&hit>=0&&hit<SiteCount)cursor=hit;
        if(in.heavy){
            if(!in.rightClick||(hit>=0&&hit<SiteCount))followLights(cursor);
            return;
        }
        if(dir>=0){
            V3 towards=heading(dir);int chosen=cursor;float nearest=1e8f;
            for(int i=0;i<SiteCount;i++){
                V3 delta=map.sites[i]-map.sites[cursor];
                float forward=dot(towards,delta);
                if(forward<=0)continue;
                float gap=length(delta-towards*forward)*4+forward;
                if(gap<nearest){nearest=gap;chosen=i;}
            }
            cursor=chosen;cue("click");
        }
        if(accept&&cursor>=0&&cursor<SiteCount){
            if(!log().allows(cursor)){cue("warning");return;}
            if(sanctuary(cursor)&&(log().seen&mark(cursor))&&run.site<0){
                embark(land(),cursor);message(L"已沿灯火返回   ·   "+siteName(land(),cursor),2.1f);return;
            }
            run.pin=run.pin==cursor?-1:cursor;enter(Mode::Run);cue("click");
        }
        return;
    }
    int before=cursor;
    if((in.mouseMoved||in.click)&&hit>=0&&hit<rows())cursor=hit;
    if(in.down)cursor=(cursor+1)%rows();
    if(in.up)cursor=(cursor+rows()-1)%rows();
    if(cursor!=before){cue("click");dockChoice=chartSelection(cursor);}
    if(mode==Mode::Atlas){
        if(in.click&&hit==14&&shrineReady(3)){dockChoice=3;cue("click");return;}
        if(in.click&&hit>=10&&hit<=12){
            if(shrineReady(hit-10)){dockChoice=hit-10;cue("click");}
            return;
        }
        if(cursor>0&&(in.left||in.right))for(int j=1;j<=4;j++){
            int candidate=(dockChoice+(in.right?j:-j)+4)%4;
            if(shrineReady(candidate)){dockChoice=candidate;cue("click");break;}
        }
        if(!accept)return;
        if(!save.trip.unlocked(cursor)){cue("warning");return;}
        if(dockChoice==3&&shrineReady(3))challengeAgain(cursor);
        else embark(cursor,dockSite(dockChoice));
        return;
    }
    if(mode==Mode::Relics){
        if(in.left||in.right){enter(Mode::Arsenal);cursor=save.weapon;return;}
        if(!accept)return;
        if(!save.trip.owns(cursor)){cue("warning");return;}
        if(save.trip.charm!=cursor){
            save.trip.charm=cursor;veil=false;charmTime=4;dirty=true;
        }
        enter(Mode::Run);cue("seal");return;
    }
    if(mode==Mode::Log){
        if(accept||in.left||in.right){
            enter(Mode::Journal);cursor=frontier()?std::max(0,recommend()):0;
        }
        return;
    }
    if(mode==Mode::Request&&accept){
        if(log().request>=2){enter(Mode::Run);return;}
        if(log().errands()==3){claimQuest(cursor);return;}
        if(cursor==0){
            log().request=1;dirty=true;cue("pickup");
            for(int i=Petition;i<Secret;i++)if(!log().done(i)&&log().allows(i)){run.pin=i;break;}
            message(L"已记录心愿   ·   青色菱形标出三处线索",3.4f);
        }
        enter(Mode::Run);
    }
}
}
