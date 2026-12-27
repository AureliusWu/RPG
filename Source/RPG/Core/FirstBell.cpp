#include "FirstBell.h"
#include "Tide.h"

namespace tide {
void Game::beginVoyage(bool fresh){
    reset(fresh);
    if(fresh)film={true};
    else if(below()&&save.tickets.pending>=0){
        auto& t=save.tickets;
        const int service=t.pending;
        if(t.through&&t.lines[service].arrived()){
            // Closing the application on the last stamp must not send the
            // passenger back to the first car of a completed through ticket.
            t.pending=-1;t.through=false;dirty=true;
            sailTo(nightLine(service).to);
        }else chooseTrain(service,t.through);
    }
    cue("start");
}
bool Game::filmStep(float dt,const Input& in){
    if(!film.active)return false;
    bool book=mode==Mode::Guide;
    bool answer=film.listening()&&(in.use||(book&&in.pad&&in.accept));
    const bool action=in.back||in.attack||in.heavy||in.click||in.roll||in.parry||
        in.skill||in.heal||in.lock||in.journal||in.armory||in.help||in.switchArm||
        in.use||in.accept||in.left||in.right||in.up||in.down||length(in.move)>.13f;
    if(action&&!answer){
        film={};
        if(book){modeTime=0;cue("click");return true;}
        // A player heading out right away can act on the very first tick.
        return false;
    }
    if(answer){film.reply=film.at;cue("pawl");}
    const float before=film.at;
    film.at+=dt;
    auto sound=[&](float when,const char* name){
        if(before<when&&film.at>=when)cue(name);
    };
    sound(3.23f,"wave");
    sound(6.96f,"peal");
    sound(10.19f,"break");
    sound(10.78f,"flood");
    sound(13.15f,"drag");
    for(int i=0;i<8;i++)sound(15.2f+i*.345f,"glass");
    sound(18.04f,"seal");
    sound(19.82f,"wave");
    for(float k:{0.f,.299f,.795f})sound(film.knock+k,"pawl");
    if(film.reply>=0){
        sound(film.reply+.299f,"pawl");sound(film.reply+.795f,"pawl");
        sound(film.reply+1.05f,"shrine");
    }
    if(film.at>=film.end){
        bool heard=film.reply>=0;
        film={};modeTime=0;
        if(!book){
            if(heard)message(L"舱板那头的人在等你。    北行，寻找东西两枚印记。",4.6f);
            cue("peal");
        }else cue("click");
    }
    return true;
}
}
