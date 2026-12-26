#include "Tide.h"

namespace tide {
bool Game::lineKnown(int line)const{
    return line>=0&&line<RailLines&&save.bells.defeated(nightLine(line).pier);
}
bool Game::checkLine(int target){
    int line=serviceTo(target);
    if(!below()||!lineKnown(line)||!canDepart()||save.tickets.lines[line].arrived())return false;
    // A remote slipway can reveal a hidden port before anyone has set foot
    // on its quays. Keep that shortcut and the independent station ride.
    if(save.bells.opened(target)){
        const auto& visits=save.bells.maps[target];
        if(target<LookingGlass||visits.done||visits.seen!=1)return false;
    }
    chooseTrain(line,true);return true;
}
bool Game::blessing(int id)const{
    return save.tickets.benefit==id&&!dreaming()&&!practicing()&&!watching();
}
int Game::railRows()const{
    switch(mode){
    case Mode::Timetable:return RailLines;
    case Mode::TrainDoor:case Mode::RailPause:return 4;
    case Mode::Derail:case Mode::Transfer:case Mode::Stamp:return 3;
    default:return 1;
    }
}
int Game::railHit(float x,float y)const{
    if(mode==Mode::Timetable){
        if(x<149||x>1451||y<177||y>=737)return -1;
        return int((y-177)/80);
    }
    if(mode==Mode::RailGuide)return x>592&&x<1008&&y>=749&&y<814?0:-1;
    if(x<463||x>1137||y<485||y>=485+railRows()*70)return -1;
    return int((y-485)/70);
}
void Game::chooseTrain(int id,bool depart){
    if(!below()||!lineKnown(id)||riding())return;
    train={};train.line=id;
    train.timetable=!depart;
    if(depart)train.route=train.path().to;
    train.stop=ticket().arrived()?0:ticket().platform();
    enter(Mode::TrainDoor);
    cue("reeve");
}
void Game::board(int stop,int coach){
    if(!lineKnown(train.line)||stop<0||stop>=RailStops||coach<0||coach>=Cars||stop*Cars+coach>ticket().progress)return;
    if(!riding()){
        if(!below()||mode!=Mode::TrainDoor)return;
        train.ground=std::make_shared<Game>(*this);
        borrow={};exchange={};echo={};run={};pet={};resonance={};
        cryptActive=false;encounter=0;
    }
    auto before=train;
    auto& book=save.tickets;
    book.pending=before.line;book.through=before.route>=0;
    train={};train.ground=before.ground;
    train.line=before.line;train.route=before.route;train.stop=stop;train.timetable=before.timetable;
    train.staff=before.staff;train.first=coach;
    train.wasClear=ticket().delivered(stop);
    train.attempts=before.attempts;
    train.picked=train.parcel=coach>0&&(before.stop==stop?before.parcel:false);
    if(coach>0&&ticket().progress==stop*Cars+coach)train.picked=train.parcel=ticket().carrying;
    arena=false;zone=-1;locked=-1;areaTime=0;
    hero={};hero.phase=save.ivory?2:1;
    hero.cap=hero.health=float(maxHealth());
    hero.dir={1,0,0};hero.p=coachPoint(coach,1,0,-4.41f);
    eye=hero.p;
    inv=1.14f;flasks=maxFlasks();stamina=maxStamina();spirit=64;
    combo=0;charmTime=weaponFlow=regen=chain=steps=dodgeGlow=rally=rallyLeft=parryGlow=0;
    shake=bleed=freeze=msgTime=0;veil=charm(4);
    borrow={};exchange={};pet={};resonance={};
    enter(Mode::Run);startCar(coach);
    cue("start");dirty=true;
}
void Game::leaveTrain(bool arrive){
    const int id=train.line,to=train.route;
    const bool table=train.timetable,arrived=arrive&&ticket().arrived()&&to>=0;
    if(riding()){
        Game copy=*train.ground;
        copy.save.tickets=save.tickets;copy.save.seconds=save.seconds;copy.save.purse=save.purse;
        copy.clock=clock;copy.gamepad=gamepad;
        *this=std::move(copy);
    }
    train={};save.tickets.pending=-1;save.tickets.through=false;dirty=true;
    if(arrived){sailTo(to);return;}
    if(table){enter(Mode::Timetable);cursor=id;}
    else enter(Mode::Run);
    cue("click");
}
void Game::nextBlock(){
    const int last=train.stop;
    if(last+1>=RailStops){
        leaveTrain(true);return;
    }
    board(last+1,0);
}
void Game::crash(){
    save.tickets.mishaps=std::min(save.tickets.mishaps+1,1000000);
    ++train.attempts;dirty=true;cue("death");enter(Mode::Derail);
}
void Game::railInput(Input in){
    auto& r=train;
    if(mode==Mode::RailGuide){
        if(in.back||in.help||in.journal||in.use||in.accept||(in.click&&railHit(in.x,in.y)>=0)){
            enter(riding()?Mode::RailPause:Mode::TrainDoor);cue("click");
        }
        return;
    }
    if((in.help||in.journal)&&(mode==Mode::TrainDoor||mode==Mode::RailPause)){
        enter(Mode::RailGuide);cue("click");return;
    }
    if(in.back){
        if(mode==Mode::Timetable){openPassage();return;}
        if(mode==Mode::RailPause){enter(Mode::Run);return;}
        if(mode==Mode::Stamp){leaveTrain(true);return;}
        leaveTrain();return;
    }
    const int before=cursor;
    if(in.up)cursor=(cursor+rows()-1)%rows();
    if(in.down)cursor=(cursor+1)%rows();
    int hit=railHit(in.x,in.y);
    if((in.mouseMoved||in.click)&&hit>=0)cursor=hit;
    if(cursor!=before)cue("click");
    if((mode==Mode::TrainDoor||mode==Mode::Timetable||mode==Mode::Transfer)&&in.heavy){
        const int id=(mode==Mode::Timetable?cursor:r.line)+1;
        if(!save.tickets.canWear(id)){cue("warning");return;}
        save.tickets.benefit=save.tickets.benefit==id?0:id;
        dirty=true;cue("seal");return;
    }
    if(mode==Mode::TrainDoor&&(in.left||in.right)){
        int n=ticket().platform()+1;
        r.stop=(r.stop+n+int(in.right)-int(in.left))%n;
        cursor=0;cue("click");return;
    }
    if(!in.accept&&!in.use&&!(in.click&&hit>=0))return;
    cue("click");
    if(mode==Mode::Timetable){
        if(lineKnown(cursor))chooseTrain(cursor,false);
        else cue("warning");
    }else if(mode==Mode::TrainDoor){
        if(cursor==0){
            const int coach=r.stop==ticket().platform()&&!ticket().arrived()?ticket().progress%Cars:0;
            board(r.stop,coach);
        }else if(cursor==1)board(r.stop,0);
        else if(cursor==2)enter(Mode::RailGuide);
        else leaveTrain();
    }else if(mode==Mode::RailPause){
        if(!cursor)enter(Mode::Run);
        else if(cursor==1)enter(Mode::RailGuide);
        else if(cursor==2)board(r.stop,r.car);
        else leaveTrain();
    }else if(mode==Mode::Derail){
        if(!cursor)board(r.stop,r.car);
        else if(cursor==1)board(r.stop,0);
        else leaveTrain();
    }else if(mode==Mode::Transfer){
        if(cursor==0)nextBlock();
        else if(cursor==1)board(r.stop,0);
        else leaveTrain();
    }else if(mode==Mode::Stamp){
        if(cursor==0)nextBlock();
        else if(cursor==1){
            const int id=r.line+1;
            if(!save.tickets.canWear(id)){cue("warning");return;}
            save.tickets.benefit=save.tickets.benefit==id?0:id;
            dirty=true;cue("seal");
        }else board(r.stop,0);
    }
}
void Game::railMode(float dt,Input in){
    if(in.back){enter(Mode::RailPause);return;}
    if(in.journal||in.armory||in.help){enter(Mode::RailGuide);cue("click");return;}
    int n=std::max(1,int(std::ceil(dt*100)));
    for(int j=0;j<n&&riding()&&playing();j++){
        step(dt/n,in);
        V3 held=in.move;in={};in.move=held;
    }
}
}
