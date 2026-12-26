#include "Tide.h"
namespace tide {
namespace {
int unlockedWeapon(const Game& g,int step){
    int i=g.watch.weapon;
    for(int n=0;n<5;n++){
        i=(i+step+5)%5;
        if(g.armed(i))return i;
    }
    return 0;
}
}
void Game::openWatch(){
    if(watching()||!save.bells.finish||!below()||(mode!=Mode::Dusk&&mode!=Mode::Passage))return;
    // The cleared shore is immutable. Retry, death, or quitting midway
    // only carries the ledger and time back to the original checkpoint.
    auto coast=std::make_shared<const Game>(*this);
    watch={};exchange={};watch.home=std::move(coast);
    watch.weapon=save.weapon;
    // Ashore Q is replaceable. Watch Q must always command the shadow.
    // The immutable coast still carries the original form and its clock.
    save.aspect=0;borrow={};
    echo={};run={};boat={};delve={};resonance={};arena=false;
    shots.clear();mobs.clear();effects.clear();locked=-1;
    hero=Fighter{};eye={};freeze=shake=bleed=0;
    msgTime=areaTime=0;dirty=true;
    enter(Mode::NightChart);cursor=std::min(save.vigil.complete(),Vigils-1);
    watch.chapter=cursor;cue("glass");
}
void Game::leaveWatch(){
    if(!watching())return;
    auto coast=watch.home;
    const auto logbook=save.vigil;
    const double duration=save.seconds;
    const bool pad=gamepad;
    *this=*coast;
    save.vigil=logbook;save.seconds=duration;
    gamepad=pad;dirty=true;buffer=0;
    sounds.clear();cue("click");
}
int Game::watchRows()const{
    if(mode==Mode::NightChart)return Vigils;
    if(mode==Mode::NightRest)return 4;
    if(mode==Mode::NightResult)return 3;
    if(mode==Mode::NightChoice)return 2;
    return 1;
}
int Game::watchHover(float x,float y)const{
    if(mode==Mode::NightChart){
        if(x>=110&&x<=700&&y>=199&&y<199+86*Vigils)return int((y-199)/86);
        if(x>=785&&x<=1492&&y>=421&&y<487)return x<1138?10:11;
        if(x>=785&&x<=1492&&y>=497&&y<564)return 12;
        if(x>=785&&x<=1492&&y>=574&&y<635)return 13;
        if(x>=785&&x<=1492&&y>=655&&y<=724)return 14;
        if(x>=84&&x<=439&&y>=768&&y<=850)return 15;
        if(save.vigil.complete()==Vigils&&x>=480&&x<=812&&y>=768&&y<=850)return 16;
    }else if(mode==Mode::NightHelp){
        if(x>=510&&x<=1090&&y>=754&&y<=846)return 0;
    }else if(mode==Mode::NightChoice){
        if(x>=103&&x<=800&&y>=461&&y<609&&int(y-461)%74<66)return int((y-461)/74);
    }else if(x>=394&&x<=1206&&y>=461&&y<461+watchRows()*74)return int((y-461)/74);
    return -1;
}
void Game::prepareWatch(int chapter){
    if(!watching()||!save.vigil.open(chapter)||!armed(watch.weapon)){cue("warning");return;}
    if(!save.vigil.times[chapter])watch.harsh=false;
    watch.chapter=chapter;watch.elapsed=0;watch.links=watch.hits=watch.missed=0;
    watch.newRecord=watch.passed=false;
    save.weapon=watch.weapon;watchRound(0,true);
}
void Game::watchMenu(Input in){
    int h=watchHover(in.x,in.y);
    bool pressed=in.accept||in.use||(in.click&&h>=0&&h<rows());
    int was=cursor;
    if((in.mouseMoved||in.click)&&h>=0&&h<rows())cursor=h;
    if(in.up||in.down)cursor=(cursor+rows()+int(in.down)-int(in.up))%rows();
    if(cursor!=was)cue("click");
    if(mode==Mode::NightChart){
        if(in.back||(in.click&&h==15)){leaveWatch();return;}
        if((in.armory||(in.click&&h==16))&&save.vigil.complete()==Vigils){
            enter(Mode::NightChoice);cursor=save.vigil.light==2;return;
        }
        if(!save.vigil.times[cursor])watch.harsh=false;
        if(in.left||in.right||(in.click&&(h==10||h==11))){
            watch.weapon=unlockedWeapon(*this,in.left||(in.click&&h==10)?-1:1);cue("click");return;
        }
        if(in.journal||(in.click&&h==12)){watch.wick=(watch.wick+1)%3;cue("shrine");return;}
        if(in.heavy||(in.click&&h==13)){
            if(save.vigil.times[cursor]){watch.harsh=!watch.harsh;cue("glass");}
            else cue("warning");
            return;
        }
        if(pressed||(in.click&&h==14))prepareWatch(cursor);
        return;
    }
    if(mode==Mode::NightHelp){
        if(in.back||in.journal||in.help||in.armory||pressed){enter(Mode::Run);cue("click");}
        return;
    }
    if(mode==Mode::NightChoice){
        if(pressed)lightWatch(cursor+1);
        else if(in.back){enter(Mode::NightChart);cursor=watch.chapter;}
        return;
    }
    if(mode==Mode::NightRest){
        if(in.back||(pressed&&!cursor)){enter(Mode::Run);return;}
        if(!pressed)return;
        if(cursor==1){enter(Mode::NightHelp);return;}
        if(cursor==2){prepareWatch(watch.chapter);return;}
    }else if(mode==Mode::NightResult){
        if(modeTime<.32f)return;
        if(in.back)cursor=2;
        else if(!pressed)return;
        if(cursor==0){
            if(!watch.passed){
                if(watch.harsh)prepareWatch(watch.chapter);
                else watchRound(watch.round,true);
            }else if(watch.chapter==Vigils-1){
                enter(Mode::NightChoice);cursor=save.vigil.light==2;
            }else prepareWatch(watch.chapter+1);
            return;
        }
        if(cursor==1){prepareWatch(watch.chapter);return;}
    }else return;
    mobs.clear();shots.clear();run.dangers.clear();effects.clear();
    locked=-1;arena=false;
    enter(Mode::NightChart);cursor=watch.chapter;
    cue("click");
}
void Game::lightWatch(int choice){
    if(!watching()||save.vigil.complete()!=Vigils||choice<1||choice>2)return;
    save.vigil.light=choice;dirty=true;
    cue("win");enter(Mode::NightChart);cursor=watch.chapter;
}
void Game::watchFinish(bool success){
    if(!watching()||!playing())return;
    watch.passed=success;
    if(success){
        const int id=watch.chapter;
        int& best=watch.harsh?save.vigil.harsh[id]:save.vigil.times[id];
        int spent=std::clamp(int(watch.elapsed*10+.5f),1,360000);
        watch.newRecord=best==0||spent<best;
        if(watch.newRecord)best=spent;
        dirty=true;
        cue("win");
    }else cue("death");
    enter(Mode::NightResult);
}
}
