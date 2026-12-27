#include "Tide.h"

namespace tide {
int Game::cost()const{int n=save.stats[0]+save.stats[1]+save.stats[2];return 45+25*n+5*std::max(0,n-4)*std::max(0,n-4);}
int Game::nearby()const{
    if(riding()||cryptActive||below()||inVault()||watching()||dreaming())return -1;
    if(frontier()){
        int i=seaSite();
        if(i<0)return -1;
        V3 p=hero.p-chart(land()).sites[i];
        if(i==Harbour&&mailOpen()&&length(hero.p-mailPoint())<2.42f)return 15;
        if(echo.mail)return -1;
        if(i==Harbour&&land()==1&&save.trip.aftermath&&length(p-seventeenth)<2.27f)return 14;
        if(i==Harbour&&length(p-passenger)<2.55f)return 9;
        if(i==Harbour&&length(p-mooring)<2.55f)return 7;
        if(i==Oasis&&length(p-ropeWell)<2.5f)return 16;
        if(i==Summit&&length(p-lookingGlass)<2.58f)return 17;
        if(sanctuary(i)&&length(p)<2.55f)return 8;
        if(run.site>=0){
            Trial type=chart(land()).trials[run.site];
            if(type==Trial::Reliquary&&!run.challenged&&length(p)<2.7f)return 10;
            if((type==Trial::Lanterns||type==Trial::Circuit)&&length(hero.p-lightPoint())<2.65f)return 11;
        }
        if(i==Throne&&log().won()&&run.site<0&&length(p)<3.1f)return 7;
        return -1;
    }
    if(save.trip.aftermath&&length(hero.p-crownStone)<3.f)return 13;
    if(save.seals==3&&!arena&&length(hero.p-chartStone)<2.05f)return 7;
    if(save.seals==3&&!seaComplete()&&hero.p.z<-17.05f)return 12;
    if(length(hero.p-boatman)<2.35f)return 6;
    for(int i=0;i<2;i++) if(length(hero.p-beacons[i])<2.45f)return i;
    for(int i=0;i<3;i++) if(!(save.loot&(1<<i))&&length(hero.p-relics[i])<2)return 2+i;
    if(save.seals!=3&&length(hero.p-V3{0,0,-11})<3)return 5;
    return -1;
}
void Game::enter(Mode next){
    film={};
    if(riding()&&next==Mode::Pause)next=Mode::RailPause;
    if(aboard()&&next==Mode::Pause)next=Mode::Rest;
    if(practicing()&&next==Mode::Pause)next=Mode::Interlude;
    if(dreaming()&&next==Mode::Pause)next=Mode::Abandon;
    if(watching()&&next==Mode::Pause)next=Mode::NightRest;
    logSheet=-1;logRow=0;
    run.pavilion=-1;
    mode=next;cursor=0;modeTime=0;buffer=0;exchange.request=0;
}
void Game::message(const std::wstring& s,float duration){msg=s;msgTime=duration;}
void Game::spawn(){
    mobs.clear();shots.clear();effects.clear();locked=-1;
    if(frontier()||below())return;
    auto add=[&](Kind k,float x,float z,float hp,int mark=0){
        if(mark&&(save.seals&mark))return;
        Fighter e;
        e.kind=k;e.home=e.p={x,0,z};e.seal=mark;e.cap=e.health=hp*(1+.28f*(save.cycle-1));
        e.resist=k==Kind::Boss?155.f:k==Kind::Brute?91.f:mark?75.f:48.f;
        e.dir={0,0,1};mobs.push_back(e);
    };
    add(Kind::Guard,.5f,-1.8f,68);
    add(Kind::Guard,-12,1,76);add(Kind::Brute,-25,0,258,1);add(Kind::Guard,-28,-5,78);
    add(Kind::Guard,12,-1,72);add(Kind::Archer,24,-1,190,2);add(Kind::Guard,28,5,90);
    add(Kind::Boss,0,-31,720);
    if(seaComplete()){
        Fighter& ruler=mobs.back();ruler.role=Role::Regent;ruler.aspect=9;
        ruler.cap=ruler.health=6100.f*(1+.28f*(save.cycle-1));ruler.resist=355.f;
        if(save.trip.aftermath){ruler.health=0;ruler.elapsed=2;ruler.state=Act::Dead;}
    }
}
void Game::reset(bool newRun){
    train={};pet={};houseboat={};borrow={};review={};
    exchange={};
    if(newRun){
        const bool unlocked=save.unlocked;
        const bool steady=save.trip.steady,tracker=save.trip.tracker,music=save.trip.music;
        save={};save.unlocked=unlocked;
        save.trip.steady=steady;save.trip.tracker=tracker;save.trip.music=music;
    }
    cryptActive=false;encounter=0;intermission=weaponFlow=0;
    delve={};resonance={};boat={};echo={};if(below())echo.crest=sheet().high?1.f:0.f;
    run={};dodgeGlow=rally=rallyLeft=charmTime=saveClock=0;veil=charm(4);
    spawn();hasSave=true;hero=Fighter{};
    hero.cap=hero.health=float(maxHealth());
    hero.p=homePoint();eye=hero.p;
    stamina=maxStamina();regen=0;flasks=maxFlasks();spirit=0;inv=1.0f;
    chain=shake=bleed=freeze=msgTime=parryGlow=steps=0;combo=0;
    arena=false;dirty=true;zone=save.checkpoint?3:0;areaTime=3;
    hero.phase=save.ivory?2:1;
    enter(Mode::Run);
    if(frontier()){zone=log().camp;log().seen|=mark(zone);}
    if(below())zone=sheet().rest;
    if(inVault())zone=carved().camp;
    if(save.won){enter(Mode::Victory);cursor=3;}
    else if(save.quest==2) enter(Mode::Offering);
    else if(((save.seals&1)&&!(save.choice&3))||((save.seals&2)&&!(save.choice&12)))enter(Mode::Choose);
}
int Game::rows()const{
    if(railMenu())return railRows();
    if(aboard())return homeRows();
    if(dreaming())return dreamRows();
    if(watching())return watchRows();
    if(mode==Mode::School)return drillCount;
    if(mode==Mode::Interlude||mode==Mode::Report)return 4;
    if(vaultMenuOpen())return vaultRows();
    if(boatMenuOpen())return boatRows();
    if(mode==Mode::Controls)return ControlsRows;
    if(bellMenuOpen())return bellRows();
    switch(mode){
    case Mode::Title:return hasSave?4:3;
    case Mode::Faces:return 9;
    case Mode::Arsenal:return 5;
    case Mode::Journal:return 1;
    case Mode::Offering:return 2;
    case Mode::Ferry:return save.seals&&save.quest==1?2:1;
    case Mode::Rest:return 5+(save.seals==3?1:0)+(save.unlocked?1:0);
    case Mode::Pause:return 9;
    case Mode::Victory:return 4;
    case Mode::Choose:case Mode::Confirm:case Mode::Cycle:return 2;
    case Mode::Fallen:return save.deaths>=2&&!save.trip.gentle?2:1;
    case Mode::Guide:return 1;
    default:return chartRows();
    }
}
int Game::hover(float x,float y)const{
    if(railMenu())return railHit(x,y);
    if(aboard())return homeHit(x,y);
    if(dreaming())return dreamHit(x,y);
    if(watching())return watchHover(x,y);
    if(practicing())return drillHit(x,y);
    if(mode==Mode::Guide)return x>=290&&x<750&&y>=747&&y<=815?0:-1;
    if(vaultMenuOpen())return vaultHit(x,y);
    if(boatMenuOpen())return boatHit(x,y);
    if(mode==Mode::Controls)return controlsHit(x,y);
    if(bellMenuOpen())return bellHit(x,y);
    if(navigating())return chartHover(x,y);
    if(mode==Mode::Journal)return x>=600&&x<=1000&&y>=795&&y<=855?0:-1;
    if(mode==Mode::Faces)return shapeHit(x,y);
    if(mode==Mode::Arsenal)return armoryHit(x,y);
    if(mode==Mode::Ferry||mode==Mode::Offering){
        float top=492.f;
        float jump=94.f;
        if(x<405||x>1195||y<top||y>=top+rows()*jump)return -1;
        return int((y-top)/jump);
    }
    bool title=mode==Mode::Title;
    float dx=x-(title?126.f:600.f);
    float top=title?397.f:mode==Mode::Fallen?581.f:mode==Mode::Victory?540.f:mode==Mode::Choose?423.f:(mode==Mode::Confirm||mode==Mode::Cycle)?460.f:336.f;
    float stride=mode==Mode::Choose?100.f:65.f;
    if(mode==Mode::Pause){top=pauseRow(0);stride=pauseRow(1)-top;}
    if(dx<0||dx>menuWidth||y<top||y>=top+rows()*stride)return -1;
    return int((y-top)/stride);
}
void Game::menu(Input in){
    if(readDirectory(in))return;
    if(railMenu()){railInput(in);return;}
    if(practicing()){drillMenu(in);return;}
    if(watching()){watchMenu(in);return;}
    if(dreaming()){dreamMenu(in);return;}
    if(mode==Mode::Rest&&mirrorHere()&&(in.heavy||(in.click&&in.x>=173&&in.x<=543&&in.y>=410&&in.y<=594))){
        openDream();return;
    }
    if(mode==Mode::Guide){readBook(in);return;}
    if(mode==Mode::Rest&&save.seals==3&&(in.journal||(in.click&&in.x>=1057&&in.x<=1427&&in.y>=410&&in.y<=594))){
        boardHome();return;
    }
    if(mode==Mode::Title&&in.help){previous=mode;enter(Mode::Guide);return;}
    if(vaultMenuOpen()){vaultMenu(in);return;}
    if(boatMenuOpen()){boatMenu(in);return;}
    if(mode==Mode::Controls){controlsMenu(in);return;}
    if(bellMenuOpen()){bellMenu(in);return;}
    if(mode==Mode::Title&&(in.left||in.right||(in.click&&in.y>=644&&in.y<694&&in.x>=126&&in.x<=526))){
        slotRequest=(slot+((in.left||(in.click&&in.x<326))?2:1))%3;cue("click");return;
    }
    if(navigating()){chartMenu(in);return;}
    if(mode==Mode::Faces){shapeMenu(in);return;}
    if(mode==Mode::Arsenal){armoryMenu(in);return;}
    if(mode==Mode::Journal&&(in.left||in.right)){enter(Mode::Log);cursor=0;return;}
    if(mode==Mode::Journal||mode==Mode::Ferry||mode==Mode::Offering){specialMenu(in);return;}
    if(mode==Mode::Fallen&&modeTime<1.f)return;
    int h=hover(in.x,in.y),n=rows();
    int old=cursor;
    if((in.mouseMoved||in.click)&&h>=0) cursor=h;
    if(in.down)cursor=(cursor+1)%n;
    if(in.up)cursor=(cursor+n-1)%n;
    if(old!=cursor)cue("click");
    bool choose=in.accept||in.use||(in.click&&h>=0);
    if(in.back&&mode==Mode::Pause){enter(Mode::Run);return;}
    if(in.back&&mode==Mode::Rest){enter(Mode::Run);return;}
    if(in.back&&mode==Mode::Confirm){enter(Mode::Title);return;}
    if(in.back&&mode==Mode::Cycle){enter(below()?Mode::Dusk:Mode::Victory);return;}
    if(mode==Mode::Pause&&cursor==2&&(choose||in.left||in.right)){
        volume=std::round(volume*10.f+(in.left?-1:1))/10.f;
        if(volume>1)volume=0;else if(volume<0)volume=1;
        cue("click");dirty=true;return;
    }
    if(!choose)return;
    cue("click");
    switch(mode){
    case Mode::Title:
        if(cursor==0&&slotDamaged&&!hasSave)enter(Mode::Confirm);
        else if(cursor==0){beginVoyage(!hasSave);}
        else if(cursor==n-1)quit=true;
        else if(cursor==n-2){previous=mode;enter(Mode::Guide);}
        else enter(Mode::Confirm);
        break;
    case Mode::Confirm:if(cursor==0)enter(Mode::Title);else beginVoyage(true);break;
    case Mode::Pause:
        if(cursor==0)enter(Mode::Run);
        else if(cursor==1){previous=mode;enter(Mode::Guide);}
        else if(cursor==3){dirty=true;enter(Mode::Title);}
        else if(cursor==4){save.trip.gentle=!save.trip.gentle;dirty=true;}
        else if(cursor==5){save.trip.tracker=!save.trip.tracker;dirty=true;}
        else if(cursor==6){save.trip.music=!save.trip.music;dirty=true;}
        else if(cursor==7){save.trip.steady=!save.trip.steady;dirty=true;}
        else if(cursor==8){enter(Mode::Controls);assigning=-1;confirmDefaults=false;controlTip.clear();}
        break;
    case Mode::Rest:
        if(cursor==3)enter(Mode::Run);
        else if(cursor==4){
            save.vow=!save.vow;dirty=true;cue("seal");
            message(save.vow?L"燃命誓约已生效":L"燃命誓约已解除");
        }
        else if(cursor==5&&save.seals==3&&below())openPassage();
        else if(cursor==5&&save.seals==3){enter(Mode::Atlas);cursor=land();dockChoice=chartSelection(cursor);}
        else if(save.unlocked&&cursor>=5){
            save.ivory=!save.ivory;hero.phase=save.ivory?2:1;dirty=true;cue("level");
            message(save.ivory?L"披风已换为月白":L"披风已换为绯红");
        }
        else if(save.stats[cursor]>=8)message(L"此项已达上限");
        else if(save.purse<cost())message(L"余烬不足，再去狩猎吧");
        else{
            save.purse-=cost();save.stats[cursor]++;
            hero.health=hero.cap=float(maxHealth());
            stamina=maxStamina();cue("level");dirty=true;message(L"刻印已加深",1.4f);
        }
        break;
    case Mode::Choose:{
        bool west=(save.seals&1)&&!(save.choice&3);
        save.choice|=(west?1:4)<<cursor;
        cue("level");dirty=true;enter(Mode::Run);
        message(std::wstring(west?L"霜墓重锤":L"烬羽双刀")+L"已解锁   ·   "+bindLabel(13)+L" 换装   /   "+bindLabel(12)+L" 绘卷",3.7f);
        break;}
    case Mode::Fallen:
        if(cursor==1)save.trip.gentle=true;
        reset(false);cue("shrine");break;
    case Mode::Victory:
        if(cursor==0){
            save.won=false;save.trip.aftermath=true;save.checkpoint=1;
            reset(false);cue("shrine");
            message(L"可在星盘补完旅途   ·   北边钟殿可回看结局",4.8f);
        }else if(cursor==3)meetShip();
        else if(cursor==1)enter(Mode::Cycle);
        else enter(Mode::Title);
        break;
    case Mode::Cycle:
        if(cursor==1){
            int cycle=std::min(10000,save.cycle+1);auto stats=save.stats;bool unlocked=save.unlocked;
            bool ease=save.trip.gentle,track=save.trip.tracker,soundtrack=save.trip.music,steady=save.trip.steady;
            save={};save.trip.gentle=ease;save.trip.tracker=track;save.trip.music=soundtrack;save.trip.steady=steady;
            save.cycle=cycle;save.stats=stats;save.unlocked=unlocked;save.ivory=unlocked;
            reset(false);cue("start");
        }
        else enter(below()?Mode::Dusk:Mode::Victory);
        break;
    default:break;
    }
}
void Game::advance(float dt,Input in){
    sounds.clear();
    if(in.pad)gamepad=true;
    else if(in.attack||in.heavy||in.roll||in.parry||in.heal||in.skill||in.back||in.use||in.lock||
        in.up||in.down||in.left||in.right||in.accept||in.journal||in.armory||in.help||in.mouseMoved||
        in.click||in.switchArm||length(in.move)>.02f)gamepad=false;
    dt=std::clamp(dt,0.f,.1f);clock+=dt;modeTime+=dt;msgTime-=dt;
    if(filmStep(dt,in))return;
    if(aboard()){homeUpdate(dt,in);return;}
    if(!playing()){menu(in);return;}
    if(riding()){railMode(dt,in);return;}
    if(in.back){enter(Mode::Pause);return;}
    if(practicing()){drillTick(dt,in);return;}
    if(dreaming()){
        if(in.help||in.journal||in.armory){
            enter(Mode::TownPlan);cursor=dreamGoal();cue("click");return;
        }
        int beats=std::max(1,int(std::ceil(dt*100)));
        for(int i=0;i<beats&&playing()&&dreaming();i++){
            step(dt/beats,in);
            V3 stick=in.move;in={};in.move=stick;
        }
        return;
    }
    if(watching()){
        if(in.help||in.journal||in.armory){enter(Mode::NightHelp);cue("click");return;}
        int parts=std::max(1,int(std::ceil(dt*100)));
        for(int i=0;i<parts&&playing();i++){
            step(dt/parts,in);
            V3 stick=in.move;in={};in.move=stick;
        }
        return;
    }
    if(afloat()){
        if(in.journal||in.armory||in.help){enter(Mode::Pilot);cue("click");return;}
        int substeps=std::max(1,int(std::ceil(dt*100)));
        for(int i=0;i<substeps&&playing()&&afloat();i++){
            helm(dt/substeps,in);
            V3 stick=in.move;in={};in.move=stick;
        }
        return;
    }
    if(in.journal){
        if(inVault()){enter(Mode::Survey);cue("glass");return;}
        if(below()){
            enter(Mode::Waybill);cursor=bellGoal();cue("click");return;
        }
        enter(Mode::Journal);cue("click");
        if(frontier()){cursor=run.pin>=0?run.pin:recommend();if(cursor<0)cursor=chart(land()).nearest(hero.p);}
        return;
    }
    if(in.armory){
        if(borrow.on()){message(bindLabel(8)+L"  收回借相后可使用武库",1.4f);return;}
        if(hero.state!=Act::Idle){message(L"请先收招，再切换武器",1.3f);return;}
        enter(Mode::Arsenal);cursor=save.weapon;cue("click");return;
    }
    if(in.help){previous=Mode::Pause;enter(Mode::Guide);return;}
    int count=std::max(1,int(std::ceil(dt*100)));
    for(int i=0;i<count&&playing();i++){
        step(dt/count,in);
        V3 d=in.move;in={};in.move=d;
    }
}
}
