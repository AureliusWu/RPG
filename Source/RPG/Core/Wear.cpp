#include "Tide.h"

namespace tide {
void Game::become(int id){
    borrow={};exchange={};
    weaponFlow=chain=0;combo=0;
    echo.aimTime=echo.rush=0;
    stamina=maxStamina();regen=0;
    borrow.active=id;
    borrow.left=borrowTime;
    borrow.flare=.46f;
    cue(aspectOf(id).sound);
    particles(hero.p,aspectOf(id).color|0xff000000u,26,4.2f);
    wave(hero.p,aspectOf(id).color|0xff000000u,2.92f,.41f);
}
void Game::shed(){
    if(!borrow.on())return;
    wave(hero.p,0xffa4fdff,2.92f,.41f);
    const bool relay=!dreaming()&&save.past[borrow.active-1].decree==1;
    borrow.active=0;borrow.paired=false;borrow.left=borrow.rush=0;
    borrow.heat=0;borrow.releasing=false;
    weaponFlow=chain=0;combo=0;exchange={};
    if(blessing(5))stamina=std::min(maxStamina(),stamina+18);
    if(relay)offerEdge();
    cue("glass");
}
void Game::wearTick(float dt){
    auto& b=borrow;
    b.flare=std::max(0.f,b.flare-dt);
    for(auto& shadow:b.traces){
        const bool pending=shadow.tick<0;
        shadow.tick+=dt;
        if(pending&&shadow.tick>=0){
            imprint(shadow);
            if(!playing())return;
        }
    }
    std::erase_if(b.traces,[](const Impression& hit){return hit.tick>=hit.life;});
    if(b.on()){
        b.left=dreaming()?borrowTime:std::max(0.f,b.left-dt);
        // Keep a committed stroke in its original family until contact.
        const bool casting=!hero.hit&&(hero.state==Act::Attack||hero.state==Act::Heavy||hero.state==Act::Skill);
        if(b.left<=0&&!casting)shed();
    }
}
void Game::imprint(const Impression& hit){
    const auto& form=hit.form;
    auto& b=borrow;
    const bool secondary=hit.echo;
    const int id=hit.id;
    const bool hard=hit.heavy;
    const Color tint=aspectOf(id).color|0xff000000u;
    int struck=0,swallowed=0;
    // A defensive fan and a dragon's jaws can clear only the actual slice.
    if((id==2&&hard)||(id==8&&!hard)){
        for(auto& s:shots)if(s.life>0&&!s.friendly&&hit.includes(s.p)){
            s.life=0;particles(s.p,tint,6,1.75f);++swallowed;
        }
        if(id==8&&swallowed){b.heat=std::min(2,b.heat+swallowed);cue("pickup");}
    }
    for(auto& f:mobs){
        float body=f.kind==Kind::Boss?.68f:f.kind==Kind::Brute?.27f:.13f;
        if(f.health<=0||!hit.includes(f.p,body))continue;
        const V3 delta=f.p-hero.p;
        const auto dist=length(delta);
        auto axis=dist>.05f?unit(delta):hit.direction;
        const bool tether=id==1&&!hard;
        const bool fixed=f.major()||f.structure();
        float power=form.power*(1+.145f*save.stats[1]);
        float stagger=form.breakage;
        if(hard&&charm(5))stagger*=1.25f;
        if(hard&&perk(1))power*=1.35f;
        if(id==2)power*=.92f+.69f*std::clamp((dist-2.f)/5.5f,0.f,1.f);
        if(tether&&fixed)stagger+=32;
        strike(f,power,stagger,axis,secondary);
        if(!playing())return;
        if(tether&&!fixed&&f.health>0&&dist>2.1f){
            for(int j=0;j<24;j++)move(f,-axis*((dist-2.f)/24));
            wave(f.p,tint,1.25f,.37f);
        }
        if(!f.structure()){
            ++struck;
            if(!secondary&&rally>0){
                const float regain=std::min(rally,hard?15.f:8.f);
                hero.health=std::min(hero.cap,hero.health+regain);
                rally-=regain;
            }
            if(!secondary&&charm(8)&&hero.health<hero.cap*.5f)
                hero.health=std::min(hero.cap,hero.health+(hard?11.f:5.f));
        }
    }
    if(struck&&!secondary&&perk(4))spirit=std::min(100.f,spirit+7);
    if(id==3&&hard&&struck){
        hero.health=std::min(hero.cap,hero.health+std::min(24,8*struck));
        cue("heal");particles(hero.p,tint,17,3.37f);
    }
    if(id==5&&!hard&&struck)b.heat=std::min(2,b.heat+1);
    if(dreaming())dreamTouch(hit,swallowed);
    if(secondary)cue(id==7?"hit":"glass");
}
void Game::shapeSwing(){
    auto& b=borrow;
    const int id=b.active;
    const bool hard=hero.state==Act::Heavy;
    const auto& spec=aspectOf(id);
    Impression hit;
    hit.id=id;hit.heavy=hard;
    hit.at=hero.p;
    hit.direction=length(hero.dir)>.1f?unit(hero.dir):V3{0,0,-1};
    hit.form=hard?spec.force:spec.quick;
    hit.life=hard?.34f:.25f;
    if((id==5||id==8)&&hard){
        hit.form.width+=b.heat*(id==5?1.f:.64f);
        hit.form.power+=b.heat*23;
        hit.form.breakage+=b.heat*24;
        b.heat=0;
    }
    if(hit.form.kind==Outline::Disc){
        float range=hit.form.span;
        auto p=dreaming()&&cooperate()?impressionGate().target:aimAt(range);
        hit.at=p;
    }
    const bool constellation=id==7&&hard&&dreaming()&&cooperate();
    cue(hard?spec.sound:id==5?"heavy":"swing");
    imprint(hit);
    if(!playing())return;
    b.traces.push_back(hit);
    auto repeat=[&](Impression strikeAgain,float after,float scale){
        strikeAgain.delay=after;strikeAgain.tick=-after;
        strikeAgain.form.power*=scale;strikeAgain.form.breakage*=scale;strikeAgain.echo=true;
        b.traces.push_back(strikeAgain);
    };
    if(id==4)repeat(hit,.5f,.7f);
    if(id==6&&b.paired){
        b.paired=false;
        hit.at=b.post;repeat(hit,.17f,.83f);
    }
    if(id==7&&hard){
        // Stagger the locks across multiple targets. Each point is fixed as
        // the tell appears. Killing a target cannot move an existing impact.
        std::array<int,3> ids={-1,-1,-1};
        for(int i=0;i<3;i++){
            float distance=12.f;
            for(int j=0;j<int(mobs.size());j++){
                if(mobs[j].health<=0||std::find(ids.begin(),ids.end(),j)!=ids.end())continue;
                float range=length(mobs[j].p-hero.p);
                if(range<distance){ids[i]=j;distance=range;}
            }
            if(ids[i]<0)ids[i]=ids[0];
            if(ids[i]>=0&&!constellation)hit.at=mobs[ids[i]].p;
            hit.form.width=1.78f;
            repeat(hit,constellation?.42f+i*.37f:.29f+i*.25f,.46f);
        }
    }
    b.flare=.24f;
}
V3 Game::aimAt(float range)const{
    int target=-1;
    float distance=range;
    for(int i=0;i<int(mobs.size());i++){
        if(mobs[i].health<=0)continue;
        float gap=length(mobs[i].p-hero.p);
        if(i==locked&&gap<=range+.5f)return mobs[i].p;
        if(gap<=distance){target=i;distance=gap;}
    }
    return target>=0?mobs[target].p:hero.p+hero.dir*std::min(range,3.f);
}
}
