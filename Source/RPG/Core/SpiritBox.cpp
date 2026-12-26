#include "Tide.h"

namespace tide {
void Game::tryShape(int id){
    if(practicing()||mode!=Mode::Faces||id<1||id>SeaCount)return;
    auto preserved=std::make_shared<const Game>(*this);
    Game lessonGame;
    lessonGame.keys=keys;lessonGame.pads=pads;lessonGame.gamepad=gamepad;
    lessonGame.volume=volume;lessonGame.effectsVolume=effectsVolume;lessonGame.musicVolume=musicVolume;
    lessonGame.save.trip.music=save.trip.music;lessonGame.save.trip.steady=save.trip.steady;
    lessonGame.school.bookmark=std::move(preserved);
    lessonGame.school.aspect=id;lessonGame.slot=slot;lessonGame.clock=clock;
    *this=std::move(lessonGame);
    beginDrill(int(Drill::Gauntlet));
}
int Game::shapeHit(float x,float y)const{
    if(x>=104&&x<=610&&y>=168&&y<168+9*66&&int(y-168)%66<59)return int((y-168)/66);
    if(x>=697&&x<=1115&&y>=688&&y<=758)return 9;
    if(x>=1136&&x<=1498&&y>=688&&y<=758)return 10;
    if(x>=95&&x<=442&&y>=772&&y<=865)return 11;
    return -1;
}
void Game::shapeMenu(Input in){
    const auto h=shapeHit(in.x,in.y);
    if(in.left||in.right||in.back||in.armory||(in.click&&h==11)){
        enter(Mode::Arsenal);cursor=save.weapon;cue("click");return;
    }
    const int before=cursor;
    if((in.mouseMoved||in.click)&&h>=0&&h<9)cursor=h;
    if(in.up||in.down)cursor=(cursor+9+int(in.down)-int(in.up))%9;
    if(before!=cursor)cue("click");
    if(in.heavy||(in.click&&h==10)){
        if(cursor>0)tryShape(cursor);
        else cue("warning");
        return;
    }
    if(in.accept||in.use||(in.click&&h>=0&&h<=9)){
        if(!save.ownsAspect(cursor)||borrow.on()){cue("warning");return;}
        save.aspect=cursor;
        dirty=true;cue(cursor?"peal":"glass");
        enter(Mode::Run);
        if(cursor)message(bindLabel(8)+L"  借相    /    "+shapeName(cursor)+L"    ·    "+bindLabel(8)+L"  提前收势",3.1f);
        else message(bindLabel(8)+L"  "+runeName(save.scraps.rune)+L"    ·    已换回归潮",2.f);
    }
}
}
