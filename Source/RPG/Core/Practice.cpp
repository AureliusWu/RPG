#include "Practice.h"
#include "Tide.h"

namespace tide {
int Practice::result()const{
    switch(lesson){
    case Drill::Guard:return parries-rebounds;
    case Drill::Counter:return finishes;
    case Drill::Archer:return rebounds;
    case Drill::Surge:return sidesteps;
    case Drill::Lock:return std::min(1,retargets)+std::min(3,defeats);
    case Drill::Gauntlet:return defeats;
    case Drill::Relay:return relays;
    default:return 0;
    }
}
int Practice::goal()const{
    constexpr int need[]={3,2,3,3,4,6,2};
    return need[int(lesson)];
}
void Practice::report(const std::wstring& note){
    feedback=note;flash=2.18f;
}
void Game::readBook(Input in){
    if(in.back||in.help){enter(previous);return;}
    if(in.journal||(in.click&&in.y>=830&&in.y<886&&in.x>=592&&in.x<1172)){
        film={true};cue("start");return;
    }
    const bool bottom=in.click&&in.y>=747&&in.y<=815;
    if(in.heavy||in.armory||(bottom&&in.x>=850&&in.x<=1310)){openSchool();return;}
    int dir=int(in.right)-int(in.left);
    if(in.click&&in.y>=133&&in.y<199&&in.x>=176&&in.x<1424){
        bookPage=int((in.x-176)/312);cue("click");return;
    }
    if(dir){bookPage=(bookPage+dir+bookSheets)%bookSheets;cue("click");return;}
    if(in.accept||in.use||(bottom&&in.x>=290&&in.x<750)){enter(previous);cue("click");}
}
void Game::openSchool(){
    const bool fromRack=mode==Mode::Arsenal;
    if(practicing()||(!fromRack&&mode!=Mode::Guide))return;
    const int selected=fromRack?cursor:save.weapon;
    auto preserved=std::make_shared<const Game>(*this);
    Game arenaGame;
    arenaGame.keys=keys;arenaGame.pads=pads;arenaGame.gamepad=gamepad;
    arenaGame.volume=volume;arenaGame.effectsVolume=effectsVolume;arenaGame.musicVolume=musicVolume;
    arenaGame.save.trip.music=save.trip.music;arenaGame.save.trip.steady=save.trip.steady;
    arenaGame.save.trip.tracker=false;
    arenaGame.school.bookmark=std::move(preserved);
    arenaGame.school.weapon=selected;
    arenaGame.slot=slot;arenaGame.clock=clock;
    *this=std::move(arenaGame);
    enter(Mode::School);cue("glass");
    if(fromRack)cursor=int(Drill::Relay);
}
void Game::closeSchool(){
    if(!practicing())return;
    auto original=school.bookmark;
    const bool onPad=gamepad;
    *this=*original;
    gamepad=onPad;sounds.clear();
    if(mode!=Mode::Arsenal&&mode!=Mode::Faces)enter(previous);
    cue("click");
}
int Game::drillHit(float x,float y)const{
    if(mode==Mode::School){
        if(x>=146&&x<=735&&y>=202&&y<202+drillCount*76)return int((y-202)/76);
        if(x>=859&&x<=1459&&y>=293&&y<=364)return x<1160?10:11;
        if(x>=860&&x<=1458&&y>=656&&y<=724)return 12;
        if(x>=105&&x<=464&&y>=776&&y<=847)return 13;
    }else if((mode==Mode::Interlude||mode==Mode::Report)&&x>=481&&x<=1119&&y>=465&&y<737)
        return int((y-465)/68);
    return -1;
}
void Game::drillMenu(Input in){
    if(in.back){
        if(mode==Mode::School||(school.aspect&&mode==Mode::Report))closeSchool();
        else if(mode==Mode::Interlude)enter(Mode::Run);
        else{enter(Mode::School);cursor=int(school.lesson);}
        return;
    }
    int hit=drillHit(in.x,in.y),n=rows(),before=cursor;
    if((in.click||in.mouseMoved)&&hit>=0&&hit<n)cursor=hit;
    if(in.up||in.down)cursor=(cursor+n+(in.down?1:-1))%n;
    if(before!=cursor)cue("click");
    if(mode==Mode::School){
        if(in.click&&hit==13){closeSchool();return;}
        const int swap=int(in.right||(in.click&&hit==11))-int(in.left||(in.click&&hit==10));
        if(swap){school.weapon=(school.weapon+5+swap)%5;cue("pawl");return;}
    }
    if(!(in.accept||in.use||(in.click&&(hit==12||(hit>=0&&hit<n)))))return;
    if(mode==Mode::School){beginDrill(cursor);return;}
    if(school.aspect){
        if(!cursor&&mode==Mode::Interlude)enter(Mode::Run);
        else if(cursor==0||cursor==1){
            if(cursor==1&&mode==Mode::Report)school.aspect=1+school.aspect%SeaCount;
            beginDrill(int(Drill::Gauntlet));
        }else if(cursor==2){
            school.aspect=1+(school.aspect+SeaCount-2)%SeaCount;
            beginDrill(int(Drill::Gauntlet));
        }else closeSchool();
        return;
    }
    if(cursor==0){
        if(mode==Mode::Interlude){enter(Mode::Run);cue("click");}
        else if(school.passed){enter(Mode::School);cursor=(int(school.lesson)+1)%drillCount;}
        else beginDrill(int(school.lesson));
    }else if(cursor==1){
        if(mode==Mode::Report&&!school.passed){
            enter(Mode::School);cursor=int(school.lesson);school.weapon=(school.weapon+1)%5;
        }else beginDrill(int(school.lesson));
    }else if(cursor==2){enter(Mode::School);cursor=int(school.lesson);}
    else closeSchool();
}
void Game::beginDrill(int index){
    if(!practicing()||index<0||index>=drillCount)return;
    int steel=school.weapon,face=school.aspect;
    auto bookmark=school.bookmark;
    auto best=school.best;
    if(face!=save.aspect)best={};
    school={};school.bookmark=std::move(bookmark);school.best=best;
    school.lesson=Drill(index);school.weapon=steel;school.aspect=face;
    reset(true);
    save.weapon=steel;
    if(school.lesson==Drill::Relay)save.reserve=steel==0?1:0;
    save.trip.gentle=false;save.trip.tracker=false;
    hasSave=false;dirty=false;
    cryptActive=true;zone=5;areaTime=0;inv=0;
    hero.p={0,0,58.2f};eye={0,0,56.8f};
    spirit=0;save.aspect=face;
    drillWave();cue("start");
}
void Game::drillWave(){
    shots.clear();mobs.clear();locked=-1;
    school.round++;school.delay=0;
    if(school.aspect){borrow={};hero.act(Act::Idle,1);buffer=0;spirit=100;stamina=maxStamina();}
    auto add=[&](Kind model,V3 p,float hp,float wait){
        if(length(p-hero.p)<1.5f)p={-p.x,0,112-p.z};
        Fighter e;
        e.kind=model;e.p=e.home=p;e.dir=unit(hero.p-p);
        e.alert=true;e.cool=wait;e.health=e.cap=hp;e.resist=model==Kind::Brute?94.f:45.f;
        mobs.push_back(e);wave(p,0x6bdcca,1.4f,.36f);
    };
    switch(school.lesson){
    case Drill::Relay:add(Kind::Guard,{0,0,56.15f},218,.76f);break;
    case Drill::Guard:add(Kind::Guard,{0,0,56.15f},135,.66f);break;
    case Drill::Counter:add(Kind::Brute,{0,0,55.55f},242,.81f);break;
    case Drill::Archer:add(Kind::Archer,{0,0,50.8f},194,.58f);break;
    case Drill::Surge:school.delay=.57f;break;
    case Drill::Lock:
        add(Kind::Guard,{-4.8f,0,55},76,.94f);
        add(Kind::Guard,{4.8f,0,55},76,1.87f);
        add(Kind::Archer,{0,0,50.5f},62,2.64f);
        break;
    case Drill::Gauntlet:
        if(school.round==1)add(Kind::Guard,{0,0,54.35f},93,.67f);
        if(school.round==2){
            add(Kind::Brute,{-2.55f,0,54.71f},148,.87f);
            add(Kind::Archer,{3.05f,0,50.2f},72,1.34f);
        }
        if(school.round==3){
            add(Kind::Guard,{4.1f,0,56.f},80,.63f);
            add(Kind::Brute,{-4.01f,0,54.f},178,1.27f);
            add(Kind::Archer,{.4f,0,49.7f},81,1.95f);
        }
        break;
    default:break;
    }
    if(mobs.size()==1)locked=0;
}
void Game::endDrill(bool win){
    school.passed=win;
    if(win){
        auto& best=school.best[int(school.lesson)];
        if(!best||school.elapsed<best)best=school.elapsed;
    }
    enter(Mode::Report);cue(win?"seal":"glass");
}
void Game::drillTick(float dt,Input in){
    if(in.help||in.armory||in.journal){enter(Mode::Interlude);return;}
    school.flash=std::max(0.f,school.flash-dt);school.elapsed+=dt;
    if(school.lesson==Drill::Surge){
        if((school.delay-=dt)<=0){
            warned(HazardKind::Pool,hero.p,{},4.58f,0,1.02f,19);
            school.delay=2.36f;cue("warning");
        }
    }
    const int count=std::max(1,int(std::ceil(dt*100)));
    for(int k=0;k<count&&playing();++k){
        step(dt/count,in);
        V3 moveDir=in.move;in={};in.move=moveDir;
        if(!playing())return;
        if(school.result()>=school.goal()){endDrill(true);return;}
    }
    if(school.lesson==Drill::Surge)return;
    for(auto& foe:mobs)if(foe.health>0)return;
    if(school.delay<=0){
        if(school.lesson==Drill::Lock&&!school.retargets){
            endDrill(false);return;
        }
        school.delay=1.13f;shots.clear();cue("glass");
    }else if((school.delay-=dt)<=0)drillWave();
}
std::wstring Game::drillHint(int index)const{
    switch(Drill(index)){
    case Drill::Relay:return L"弹反后按 "+bindLabel(14)+L" 换锋，再按 "+bindLabel(4)+L" 命中。两次接刃即可。";
    case Drill::Guard:return L"等金弧快合拢时按 "+bindLabel(6)+L"。弹反三次。";
    case Drill::Counter:return L"打空架势或弹反。出现「破防」时按 "+bindLabel(5)+L"。";
    case Drill::Archer:return L"飞箭快碰到披风时按 "+bindLabel(6)+L"，把箭送回去。";
    case Drill::Surge:return L"红圈收紧时按 "+bindLabel(7)+L"，用翻滚穿过浪头。";
    case Drill::Lock:return L"按 "+bindLabel(11)+L" 锁定。朝另一人移动时再按一次。";
    case Drill::Gauntlet:return L"连过三阵。受伤后立刻反击可夺回浅色生命。";
    default:return {};
    }
}
}
