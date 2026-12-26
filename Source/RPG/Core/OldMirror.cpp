#include "Tide.h"

namespace tide {
void Game::openDream(){
    if(!mirrorHere()||!(log().seen&mark(Summit)))return;
    auto coast=std::make_shared<const Game>(*this);
    dream={};dream.coast=std::move(coast);
    save.house.friendId=0;save.aspect=0;borrow={};pet={};
    exchange={};echo={};run={};delve={};resonance={};
    hero={};eye=town().sites[past().camp];hero.p=eye;
    hero.cap=hero.health=float(maxHealth());hero.phase=save.ivory?2:1;
    freeze=shake=bleed=msgTime=areaTime=0;arena=false;
    shots.clear();mobs.clear();effects.clear();locked=-1;
    enter(Mode::Memory);cue("glass");
}
void Game::leaveDream(){
    if(!dreaming())return;
    auto coast=dream.coast;
    const auto pages=save.past;
    double elapsed=save.seconds;
    const bool pad=gamepad;
    *this=*coast;
    save.past=pages;save.seconds=elapsed;
    gamepad=pad;dirty=true;
    sounds.clear();cue("glass");buffer=0;msgTime=0;
}
int Game::dreamRows()const{
    switch(mode){
    case Mode::TownPlan:return OldStreets;
    case Mode::Abandon:return 4;
    case Mode::Repeat:return 2;
    case Mode::Verdict:return 2;
    case Mode::Memory:return past().decree?3:2;
    default:return 0;
    }
}
int Game::dreamHit(float x,float y)const{
    if(mode==Mode::TownPlan){
        if(x>=918&&x<1510&&y>=182&&y<182+47*OldStreets)return int((y-182)/47);
        if(x>=103&&x<691&&y>=756&&y<844)return 12;
        return -1;
    }
    float top=mode==Mode::Verdict?478.f:mode==Mode::Abandon?424.f:526.f;
    if(x>=253&&x<=1347&&y>=top&&y<top+dreamRows()*78&&int(y-top)%78<70)return int((y-top)/78);
    return -1;
}
void Game::dreamMenu(Input in){
    int hovered=dreamHit(in.x,in.y);
    bool pick=in.accept||in.use||(in.click&&hovered>=0&&hovered<dreamRows());
    int before=cursor;
    if((in.mouseMoved||in.click)&&hovered>=0&&hovered<dreamRows())cursor=hovered;
    if(in.down||in.up)cursor=(cursor+dreamRows()+int(in.down)-int(in.up))%dreamRows();
    if(before!=cursor)cue("click");
    if(mode==Mode::Memory){
        if(in.back||(pick&&cursor==dreamRows()-1)){leaveDream();return;}
        if(pick&&cursor==1){enter(Mode::Verdict);cursor=past().decree-1;return;}
        if(!pick)return;
        if(!past().visited){past().visited=1;dirty=true;}
        replayDream(-1);return;
    }
    if(mode==Mode::TownPlan){
        if(in.back||in.journal||in.help||in.armory||(in.click&&hovered==12)){enter(Mode::Run);return;}
        if(!pick)return;
        // Redirection only uses paths already walked. Selecting a lit lamp
        // is also a way to skip a long return through cleared alleys.
        if(dream.room>=0){enter(Mode::Run);return;}
        if(past().remembers(cursor)){
            if(cursor==10){enter(Mode::Verdict);cursor=past().decree-1;return;}
            past().camp=cursor;replayDream(-1);dirty=true;return;
        }
        if(town().next(dream.last,cursor,past())<0){cue("warning");return;}
        dream.pin=cursor;enter(Mode::Run);cue("click");return;
    }
    if(mode==Mode::Verdict){
        if(in.back){leaveDream();return;}
        if(!pick)return;
        int choice=cursor+1;
        past().visited|=mark(10);past().camp=9;past().decree=choice;
        leaveDream();cue("win");
        message(choice==1?L"还刃    ·    借相收势时可以换锋接刃":L"回灯    ·    每次借相首次弹反恢复 20 生命",4.3f);
        return;
    }
    if(mode==Mode::Abandon){
        if(in.back||(pick&&cursor==0)){enter(Mode::Run);return;}
        if(!pick)return;
        if(cursor==1){enter(Mode::TownPlan);cursor=dreamGoal();return;}
        if(cursor==2){replayDream(dream.room);return;}
        leaveDream();return;
    }
    if(mode==Mode::Repeat&&modeTime>.3f){
        if(in.back||(pick&&cursor==1)){leaveDream();return;}
        if(pick)replayDream(dream.room);
    }
}
void Game::replayDream(int room){
    int prior=dream.failed;
    auto coast=dream.coast;
    V3 retry=dream.entrance;
    dream={};dream.coast=std::move(coast);dream.failed=prior;
    dream.last=past().camp;
    hero={};hero.cap=hero.health=float(maxHealth());hero.phase=save.ivory?2:1;
    hero.p=room<0?town().sites[dream.last]:retry;eye=hero.p;
    hero.dir=unit(town().sites[room>=0?room:dreamGoal()]-hero.p);
    if(length(hero.dir)<.1f)hero.dir={0,0,-1};
    stamina=maxStamina();flasks=maxFlasks();spirit=0;inv=1.28f;
    run={};mobs.clear();shots.clear();effects.clear();locked=-1;
    freeze=areaTime=msgTime=bleed=shake=rally=rallyLeft=parryGlow=dodgeGlow=charmTime=0;
    veil=charm(4);arena=false;enter(Mode::Run);become(land());
    if(room>=0)approach(room);
    else message(tale().street[past().camp],1.55f);
}
int Game::dreamGoal()const{
    if(dream.room>=0)return dream.room;
    auto& p=past();
    if(dream.pin>=0&&!p.remembers(dream.pin))return dream.pin;
    if(!p.remembers(2))return p.remembers(1)?2:1;
    if(!p.remembers(3)&&!p.remembers(4))return 3;
    if(!p.remembers(5))return 5;
    for(int id:{6,7,9,10,8,3,4})if(!p.remembers(id))return id;
    return 10;
}
V3 Game::dreamPath()const{
    if(dream.room>=0){
        if(!dream.puzzle())return dreamCentre();
        auto g=impressionGate();
        if(land()==6&&borrow.paired&&g.on(borrow.post))return g.target;
        if(land()==4&&dream.part)return g.target;
        if(land()==3&&dream.part)return g.target;
        if(land()==7&&dream.part)return g.foot-g.axis*3.4f;
        return g.foot;
    }
    int next=town().next(dream.last,dreamGoal(),past());
    const V3 start=town().sites[dream.last];
    if(next<0||next==dream.last)return start;
    V3 finish=town().sites[next];
    V3 axis=unit(finish-start);
    float along=dot(hero.p-start,axis);
    if(length(hero.p-start)>1.23f&&(along<0||length(hero.p-start-axis*along)>1.55f))return start;
    return finish;
}
bool Game::dreamFloor(V3 p)const{
    if(dream.room>=0)return plotDistance(p-dreamCentre())<=plotSize(dream.room)-.41f;
    return town().floor(p,past());
}
}
