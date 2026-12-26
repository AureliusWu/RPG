#include "Tide.h"
namespace tide {
int Game::reserveArm()const{
    if(watching()||afloat())return -1;
    if(practicing())
        return school.lesson==Drill::Relay?save.reserve:-1;
    if(save.reserve>=0&&save.reserve!=save.weapon&&armed(save.reserve))return save.reserve;
    // Until the player pins a pair, favour the sword or the first found weapon.
    for(int id=0;id<5;id++)if(id!=save.weapon&&armed(id))return id;
    return -1;
}
bool Game::paired()const{return reserveArm()>=0;}
void Game::setReserve(int id){
    if(!armed(id)||id==save.weapon){cue("warning");return;}
    save.reserve=id;dirty=true;
    exchange={};cue("pawl");
}
void Game::offerEdge(){
    if(!paired()||borrow.on())return;
    exchange.offer=1.18f;
    if(practicing())school.report(bindLabel(14)+L"   现在换锋    ·    再按 "+bindLabel(4)+L" 接刃");
}
void Game::changeArm(float dt){
    auto& e=exchange;
    e.offer=std::max(0.f,e.offer-dt);
    e.primed=std::max(0.f,e.primed-dt);
    e.flash=std::max(0.f,e.flash-dt);
    if(e.request<=0)return;
    e.request=std::max(0.f,e.request-dt);
    const int other=reserveArm();
    if(other<0||delve.flying()){
        if(!watching()&&!practicing()&&!delve.flying())message(L"取得第二把武器后，可以直接换锋",1.4f);
        e.request=0;return;
    }
    // A successful defence or finisher may shorten the tail of the move.
    // Never skip a winding strike, a heal, damage stun or skill recovery.
    const bool timely=e.offer>0;
    auto& h=hero;
    if(h.state!=Act::Idle){
        if(!timely||!h.hit)return;
        if(h.state==Act::Attack&&h.pct()>=.63f){h.act(Act::Idle,1);}
        else if(h.state==Act::Heavy&&h.pct()>=.72f){h.act(Act::Idle,1);}
        else if(h.state==Act::Dodge&&h.pct()>=.59f){h.act(Act::Idle,1);}
        else return;
    }
    save.reserve=save.weapon;save.weapon=other;
    // The auto-save, next menu or close will flush this. A switch on a
    // parry must not force two disk write/readbacks on a combat frame.
    if(!practicing())changedArms=true;
    chain=0;combo=0;weaponFlow=0;
    echo.aimTime=echo.rush=0;
    e={};e.flash=.34f;
    if(timely){
        e.primed=1.55f;
        if(other==0||other>=3)weaponFlow=e.primed;
        wave(h.p,0xff7df6dc,2.05f,.36f);
        cue("glass");
        if(practicing())school.report(bindLabel(4)+L"   出刀命中    ·    接刃");
    }else cue("pawl");
}
int Game::armoryHit(float x,float y)const{
    if(x>=110&&x<=650&&y>=192&&y<192+5*91&&int(y-192)%91<82)return int((y-192)/91);
    if(y>=687&&y<=755){
        if(x>=110&&x<=367)return 10;
        if(x>=381&&x<=650)return 5;
        if(x>=702&&x<=944)return 6;
        if(x>=962&&x<=1211)return 7;
        if(x>=1229&&x<=1490)return 8;
    }
    if(y>=779&&y<=870&&x>=98&&x<=372)return 9;
    return -1;
}
void Game::armoryMenu(Input in){
    int h=armoryHit(in.x,in.y),before=cursor;
    if(in.back||in.armory||(in.click&&h==9)){enter(Mode::Run);cue("click");return;}
    if(in.left||(in.click&&h==10)){
        enter(Mode::Faces);cursor=save.aspect;cue("click");return;
    }
    if(in.right||(in.click&&h==5)){
        enter(Mode::Relics);cursor=save.trip.charm;cue("click");return;
    }
    if((in.mouseMoved||in.click)&&h>=0&&h<5)cursor=h;
    if(in.up||in.down)cursor=(cursor+5+int(in.down)-int(in.up))%5;
    if(before!=cursor)cue("click");
    if(in.journal||(in.click&&h==7)){setReserve(cursor);return;}
    if(in.heavy||(in.click&&h==8)){openSchool();return;}
    if(in.use||in.accept||(in.click&&(h==6||(h>=0&&h<5)))){
        if(armed(cursor))equip(cursor);else cue("warning");
    }
}
}
