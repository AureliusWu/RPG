#include "SecondChance.h"
#include "Tide.h"
#include <deque>

namespace tide {
namespace {
constexpr float span=5.4f;
struct Sample {
    double when=0;
    float dt=0;
    Input input;
    std::shared_ptr<Game> anchor;
    bool hurt=false;
};
float guard(const Game& g){return g.afloat()?g.boat.hp:g.hero.health;}
bool sameStage(const Game& a,const Game& b){
    if(a.scenery()!=b.scenery()||a.cryptActive!=b.cryptActive)return false;
    if(a.afloat())return a.boat.leg==b.boat.leg;
    if(a.riding())return a.train.number()==b.train.number();
    if(a.watching())return a.watch.round==b.watch.round;
    if(a.dreaming())return a.dream.room==b.dream.room;
    if(a.inVault())return a.delve.room==b.delve.room;
    return true;
}
bool lost(const Game& g){
    return g.mode==Mode::Fallen||g.mode==Mode::Derail||g.mode==Mode::Repeat||
           g.mode==Mode::Wreck||(g.mode==Mode::NightResult&&!g.watch.passed);
}
}
// Each key is a complete world with no pointer to this history. The short
// intervening control stream reconstructs the exact simulation frame when
// scrubbing. The final input is never run until the player takes over.
struct Spool {
    std::deque<Sample> frames;
    Game study,branch;
    double time=0,previousKey=-1;
    int current=-1;
    float beforeHealth=0;
    bool ready=false;
};
bool SecondChance::available(const Game& game)const{
    return lost(game)&&reel&&reel->ready;
}
const Game& SecondChance::scene(const Game& base)const{
    if(!active()||!reel)return base;
    return state==Viewing::Study?reel->study:reel->branch;
}
int SecondChance::sampleCount()const{return reel?int(reel->frames.size()):0;}
void SecondChance::before(const Game& game,float dt,const Input& input){
    if(dt<=0||game.mode!=Mode::Run||game.practicing()||game.film.active)return;
    if(!reel)reel=std::make_shared<Spool>();
    auto& s=*reel;
    auto& frames=s.frames;
    if(s.ready||(!frames.empty()&&!sameStage(*frames.front().anchor,game))){
        frames.clear();s.ready=false;s.previousKey=-1;s.time=0;s.current=-1;
    }
    // Retain at most one extra anchor beyond the playable span. A hard
    // cap also protects a variable-rate desktop during a zero-time burst.
    if(frames.size()>2048||(!frames.empty()&&s.time-frames.front().when>span+.251)){
        do frames.pop_front();while(!frames.empty()&&!frames.front().anchor);
    }
    const bool key=frames.empty()||s.time-s.previousKey>=.235;
    auto& frame=frames.emplace_back();
    frame.when=s.time;frame.dt=dt;frame.input=input;
    if(key){frame.anchor=std::make_shared<Game>(game);s.previousKey=s.time;}
    s.beforeHealth=guard(game);
}
void SecondChance::after(const Game& game,float dt){
    if(!reel||reel->frames.empty()||reel->ready)return;
    auto& s=*reel;
    if((!game.playing()&&!lost(game))||!sameStage(*s.frames.front().anchor,game)){
        s.frames.clear();s.previousKey=-1;s.time=0;return;
    }
    s.frames.back().hurt=guard(game)+.001f<s.beforeHealth;
    s.time+=dt;
    if(!lost(game))return;
    duration=float(s.frames.back().when-s.frames.front().when);
    if(duration<.29f)return;
    s.ready=true;s.frames.back().hurt=true;
    s.current=-1;retries=0;head=duration;rate=.5f;paused=false;
}
void SecondChance::impact(const Game& game,const Fighter* from,bool blockable,float damage){
    last={};
    last.damage=std::max(1,int(std::ceil(damage)));
    if(game.afloat()){last.kind=Threat::Wreck;return;}
    last.kind=blockable?(from?Threat::Cut:Threat::Arrow):
        game.riding()&&game.train.flare>.25f?Threat::Beam:Threat::Floor;
    last.drinking=game.hero.state==Act::Heal;
    last.attacking=game.hero.state==Act::Heavy||game.hero.state==Act::Attack;
    last.winded=game.stamina<(blockable?10.f:22.f);
    if(blockable&&game.hero.state==Act::Parry)last.early=std::max(0.f,game.hero.elapsed-.255f);
}
float SecondChance::mark(int previous)const{
    if(!reel||previous<0)return -1.f;
    auto& frames=reel->frames;
    for(auto it=frames.rbegin();it!=frames.rend();++it)
        if(it->hurt&&previous--==0)return float(it->when-frames.front().when);
    return -1.f;
}
// Expose the last attempted action along with its age. An attempt can be
// buffered, refused or interrupted, so keep it separate from the pose.
int SecondChance::pressed(float& age)const{
    age=0;
    if(!reel||state!=Viewing::Study)return -1;
    auto& frames=reel->frames;
    for(int k=reel->current;k>=0;--k){
        const auto& f=frames[k];
        age=std::max(0.f,head-float(f.when-frames.front().when));
        if(age>.74f)return -1;
        const Input& i=f.input;
        if(i.roll)return 7;
        if(i.parry)return 6;
        if(i.heal)return 9;
        if(i.skill)return 8;
        if(i.heavy)return 5;
        if(i.attack)return 4;
        if(i.use)return 10;
        if(i.switchArm)return 14;
    }
    return -1;
}
void SecondChance::seek(float seconds){
    if(!reel||!reel->ready)return;
    auto& s=*reel;auto& frames=s.frames;
    head=std::clamp(seconds,0.f,duration);
    double t=frames.front().when+head+.00001;
    auto stop=std::upper_bound(frames.begin(),frames.end(),t,[](double x,const Sample& f){return x<f.when;});
    int index=std::max(0,int(stop-frames.begin())-1);
    if(index==s.current)return;
    int key=index;while(key>0&&!frames[key].anchor)--key;
    if(s.current<key||s.current>index){
        s.study=*frames[key].anchor;s.current=key;
    }
    while(s.current<index){
        const auto& f=frames[s.current++];
        s.study.advance(f.dt,f.input);
    }
    s.study.sounds.clear();
}
void SecondChance::rehearsal(){
    if(!reel||!reel->ready)return;
    // Launching on the last half second would trap a new player in the
    // dying animation. Offer a beat before the first impact instead.
    if(state==Viewing::Result)seek(start);
    else if(remaining()<.62f)seek(duration-1.64f);
    start=head;
    reel->branch=reel->study;
    auto& branch=reel->branch;
    branch.dirty=false;branch.sounds.clear();
    state=Viewing::Rehearse;++retries;
    elapsed=0;deadline=duration-start+1.32f;
    deflected=rolled=injuries=0;
    survived=false;
}
float SecondChance::promptY(const Game& game)const{
    if(game.mode==Mode::Repeat)return 734.f;
    if(game.mode==Mode::Wreck)return 864.f;
    return 819.f;
}
void SecondChance::focusLost(){
    if(trial())state=Viewing::Study;
    paused=true;
}
bool SecondChance::update(Game& game,float dt,const Input& in){
    if(!available(game))return false;
    if(!active()){
        const float y=promptY(game);
        bool click=in.click&&in.x>=551&&in.x<=1049&&in.y>=y-26&&in.y<y+26;
        if(!in.journal&&!click)return false;
        game.sounds.clear();game.gamepad=in.pad;
        state=Viewing::Study;paused=false;
        seek(std::max(0.f,duration-2.06f));
        game.cue("glass");return true;
    }
    game.sounds.clear();
    if(in.pad)game.gamepad=true;
    else if(in.keyCode>=0||in.mouseMoved||in.click||in.back||in.accept)game.gamepad=false;
    if(trial()){
        if(in.back||in.journal||in.help||in.armory){
            focusLost();game.cue("click");return true;
        }
        auto& a=reel->branch;
        Input attempt=in;
        attempt.click=attempt.accept=false;
        // The action button still operates the boat, train, trial and bells.
        // Any change of scene ends this exercise and cannot reach the coast.
        float health=guard(a),parried=a.parryGlow,dodged=a.dodgeGlow;
        a.advance(dt,attempt);elapsed+=dt;
        if(a.parryGlow>parried+.06f)++deflected;
        if(a.dodgeGlow>dodged+.06f)++rolled;
        if(guard(a)<health-.01f)++injuries;
        game.sounds=a.sounds;game.gamepad=a.gamepad;
        const bool moved=!sameStage(a,reel->study);
        if(!a.playing()||moved||elapsed>=deadline){
            const bool won=moved||a.mode==Mode::Transfer||(a.mode==Mode::NightResult&&a.watch.passed);
            survived=!lost(a)&&guard(a)>0&&(won||elapsed>=duration-start);
            if(moved||!a.playing())a=reel->study;
            state=Viewing::Result;game.cue(survived?"seal":"click");
        }
        return true;
    }
    if(in.back||in.journal||in.help){
        if(state==Viewing::Result){state=Viewing::Study;paused=true;}
        else{state=Viewing::Off;game.modeTime=std::max(game.modeTime,1.04f);}
        game.cue("click");return true;
    }
    const bool bar=in.click&&in.x>=197&&in.x<1404&&in.y>=745&&in.y<802;
    if(bar){
        state=Viewing::Study;paused=true;
        seek((in.x-212)/1176.f*duration);return true;
    }
    if(in.heavy||(in.click&&in.x>=869&&in.x<=1309&&in.y>=810)){
        rehearsal();game.cue("start");return true;
    }
    if(state==Viewing::Result){
        if(in.accept||in.use||in.click){state=Viewing::Study;paused=true;game.cue("click");}
        return true;
    }
    if(in.left||in.right){
        paused=true;seek(head+(in.right?.15f:-.15f));return true;
    }
    if(in.up||in.down){
        rate=in.up?(rate>=1.f?.25f:rate*2.f):(rate<=.25f?1.f:rate*.5f);
        game.cue("click");return true;
    }
    if(in.accept||in.use||in.click){
        if(head>=duration-.0001f){seek(0);paused=false;}else paused=!paused;
        game.cue("click");return true;
    }
    if(!paused){
        seek(head+dt*rate);
        if(head>=duration-.0001f)paused=true;
    }
    return true;
}
void Game::update(float dt,Input in){
    dt=std::clamp(dt,0.f,.1f);
    if(review.update(*this,dt,in))return;
    if(dt>0&&!playing()&&!lost(*this)&&review.reel)review={};
    const bool live=dt>0&&mode==Mode::Run&&!practicing()&&!film.active;
    if(live)review.before(*this,dt,in);
    advance(dt,in);
    if(live)review.after(*this,dt);
    // Exiting the defeat screen discards the entire uncommitted branch.
    if(review.reel&&review.reel->ready&&!lost(*this))review={};
}
}
