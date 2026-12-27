#include "Tide.h"

namespace tide {
namespace {
bool floorAt(V3 p){
    float x=std::abs(p.x),z=p.z;
    return (x<=10.45f&&std::abs(z-56.f)<=10.45f)||(x<=8.6f&&z>=-9.6f&&z<=9.6f)||
        (x<=31.6f&&std::abs(z)<=2.62f)||
        (x>=16.4f&&x<=31.6f&&std::abs(z)<=7.6f)||
        (x<=2.6f&&z<=0&&z>=-26)||
        (x<=11.5f&&z<-18.45f&&z>=-39.5f);
}
void decay(float& value,float dt){value=std::max(0.f,value-dt);}

}
void Game::move(Fighter& f,V3 delta){
    auto free=[&](V3 p){
        if(riding())return train.canStand(p)&&railSide(f.p)==railSide(p);
        if(dreaming())return dreamFloor(p);
        if(watching())return length(p)<=platformRadius;
        if(below())return wharfOpen(f,p);
        if(frontier())return inBounds(f,p);
        return floorAt(p)&&!(save.seals!=3&&p.z<-10.6f)&&!(p.z<-18.4f&&!seaComplete())
               &&!(arena&&p.z>-18.6f&&(&f==&hero||f.kind==Kind::Boss));
    };
    V3 a=f.p+V3{delta.x,0,0};if(free(a))f.p=a;
    a=f.p+V3{0,0,delta.z};if(free(a))f.p=a;
}
void Game::step(float dt,Input in){
    if(in.switchArm&&!borrow.on()&&!watching()&&!delve.flying()&&(!practicing()||school.lesson==Drill::Relay))exchange.request=.38f;
    if(in.roll||in.parry||in.heavy||in.attack||in.heal||in.skill){
        queued=in.roll?Act::Dodge:in.parry?Act::Parry:in.heal?Act::Heal:in.skill?Act::Skill:in.heavy?Act::Heavy:Act::Attack;
        buffer=.22f;
    }
    if(freeze>0){decay(freeze,dt);return;}
    save.seconds+=dt;worldTime+=dt;
    saveClock+=dt;if(saveClock>=40.f){saveClock=0;dirty=true;}
    decay(charmTime,dt);decay(dodgeGlow,dt);
    decay(rallyLeft,dt);if(rallyLeft<=0)rally=0;
    if(!practicing()&&!watching()&&!dreaming()&&!riding())cryptStep(dt);
    if(!playing())return;
    decay(weaponFlow,dt);
    runeStep(dt);if(!playing())return;
    if(borrow.on()||!borrow.traces.empty()){wearTick(dt);if(!playing())return;}
    decay(areaTime,dt);decay(shake,dt*2);decay(bleed,dt*1.8f);decay(parryGlow,dt);
    if(riding()){
        switchRail(dt,in);if(!playing()||!riding())return;
    }else if(dreaming()){
        dreamStep(dt,in);if(!playing()||!dreaming())return;
    }else if(watching()){
        watchStep(dt,in);if(!playing())return;
    }else if(inVault()){
        underfoot(dt,in);if(!playing()||!inVault())return;
        if(delve.flying()){
            buffer=0;
            eye+=(hero.p+V3{0,0,-1.36f}-eye)*(1-std::exp(-12.f*dt));return;
        }
    }else if(below()){
        const int area=save.bells.place;
        belowStep(dt,in);if(!playing()||area!=save.bells.place)return;
    }else if(frontier()){
        atSea(dt,in);if(!playing())return;
    }else if(in.use&&hero.state==Act::Idle){
        int close=nearby();
        if(close==13){
            save.won=true;dirty=true;cue("win");enter(Mode::Victory);return;
        }
        if(close==7||close==12){
            enter(Mode::Atlas);cursor=0;
            for(int s=1;s<=SeaCount;s++)if(save.trip.unlocked(s)&&!save.trip.islands[s-1].won()){cursor=s;break;}
            dockChoice=chartSelection(cursor);cue("click");return;
        }else if(close==0||close==1){
            bool unsafe=false;
            for(auto& e:mobs)if(e.health>0&&e.alert&&length(e.p-hero.p)<7)unsafe=true;
            if(unsafe)message(L"敌人逼近，无法休整");
            else{
                save.checkpoint=close;reset(false);enter(Mode::Rest);msgTime=0;areaTime=0;cue("shrine");return;
            }
        }else if(close>=2&&close<5){
            int item=close-2;
            save.loot|=1<<item;dirty=true;cue("pickup");
            if(item==0){flasks++;message(L"琉璃瓶   ·   药剂上限 +1");}
            if(item==1)message(L"溺者指骨   ·   击杀恢复 12 点生命");
            if(item==2){save.purse=std::min(100000000,save.purse+55);message(L"灯匠遗物   ·   余烬 +55");}
        }else if(close==5)message(L"雾门紧闭   ·   击败东西两岸的守印者");
        else if(close==6){
            for(auto& e:mobs)if(e.health>0&&e.alert&&length(e.p-hero.p)<7){
                message(L"先击退附近的敌人");return;
            }
            ferry();return;
        }
    }
    if(!watching()&&ashHere()&&length(hero.p-save.grave)<1.55f){
        message(L"寻回余烬    +"+std::to_wstring(save.lost));save.purse=std::min(100000000,save.purse+save.lost);save.lost=0;dirty=true;cue("pickup");
    }
    if(!watching()&&!frontier()&&!save.trip.aftermath&&seaComplete()&&hero.p.z<-19.4f&&!arena){
        arena=true;cue("roar");shake=.4f;locked=int(mobs.size())-1;
        for(auto& e:mobs)if(e.kind!=Kind::Boss){e.alert=false;e.p=e.home;}
        shots.clear();
        if(save.trip.returned())message(L"旅人应约而来    ·    靠近青灯恢复生命，紫灯恢复潮息",4.2f);
    }
    if(arena&&!frontier()&&!below()&&!watching()&&!riding())collectWishes();
    int next=cryptActive?5:arena?4:hero.p.z<-10?3:hero.p.x<-15?1:hero.p.x>15?2:0;
    if(!riding()&&!watching()&&!below()&&!frontier()&&next!=zone){areaTime=2.4f;zone=next;}
    if(!run.dangers.empty()){hazards(dt);if(!playing())return;}
    if(!riding()||!train.commuting())control(dt,in);
    if(!playing())return;
    if(save.house.friendId){petStep(dt);if(!playing())return;}
    for(auto& e:mobs){
        if(riding())driverAI(e,dt);
        else if(watching()&&e.role==Role::Whale)whaleAI(e,dt);
        else if(below())bellAI(e,dt);
        else if(e.role==Role::Normal)think(e,dt);
        else marineAI(e,dt);
        if(!playing())return;
    }
    for(auto& s:shots){
        if(s.life<=0)continue;
        s.p+=s.velocity*dt;s.life-=dt;
        if(s.friendly){
            for(auto& e:mobs)if(e.health>0&&length(e.p-s.p)<1.1f){
                strike(e,float(s.damage),s.damage>=72?90.f:8.f,unit(s.velocity));s.life=0;break;
            }
        }else if(length(hero.p-s.p)<.7f){
            bool reflect=inv<=0&&hero.state==Act::Parry&&hero.elapsed<.255f;
            hurt(nullptr,s.damage,s.p,true);
            if(reflect){s.velocity=-s.velocity*1.55f;s.friendly=true;s.life=2;s.damage=below()||watching()?235:frontier()?180:72;}
            else s.life=0;
        }
        if(!playing())break;
    }
    std::erase_if(shots,[](const Shot& s){return s.life<=0;});
    for(auto& v:effects){
        v.age+=dt;v.p+=v.velocity*dt;
        if(v.type==0)v.velocity.y-=10*dt;
    }
    std::erase_if(effects,[](const Effect& e){return e.age>=e.life;});
    V3 focus=hero.p+V3{0,0,-1.1f};
    if(locked>=0)focus+=(mobs[locked].p-hero.p)*.24f;
    eye+=(focus-eye)*(1-std::exp(-9.f*dt));
}
void Game::control(float dt,Input in){
    Fighter& h=hero;
    decay(inv,dt);decay(regen,dt);decay(chain,dt);decay(h.flash,dt*6);
    if(locked>=0&&(mobs[locked].health<=0||length(mobs[locked].p-h.p)>14))locked=-1;
    auto nearest=[&](float r){
        int best=-1;
        for(int j=0;j<int(mobs.size());j++){
            auto& e=mobs[j];float d=length(e.p-h.p);
            if(e.health>0&&d<r){best=j;r=d;}
        }return best;
    };
    if(in.lock){
        int next=-1;
        if(locked<0)next=nearest(12);
        else if(length(in.move)>.3f){
            float score=.28f;
            for(int j=0;j<int(mobs.size());++j){
                V3 toward=mobs[j].p-h.p;
                if(j==locked||mobs[j].health<=0||length(toward)>13.f)continue;
                float angle=dot(unit(toward),unit(in.move))-.015f*length(toward);
                if(angle>score){next=j;score=angle;}
            }
        }
        if(practicing()&&locked>=0&&next>=0){
            ++school.retargets;
            school.report(L"移锋成功    ·    已换到另一名敌人");
        }
        locked=next;cue("click");
    }
    if(regen<=0)stamina=std::min(maxStamina(),stamina+dt*((perk(8)?55.f:38.f)+(save.bells.craft==3?10.f:0.f)));
    V3 dir=unit(in.move);float pace=std::min(length(in.move),1.f);bool walk=pace>.01f;
    h.elapsed+=dt;
    if(!h.hit){
        if((h.state==Act::Attack&&h.pct()>=.36f)||(h.state==Act::Heavy&&h.pct()>=.50f)||(h.state==Act::Skill&&h.pct()>=.45f)){
            h.hit=true;swing();if(!playing())return;
        }else if(h.state==Act::Heal&&h.pct()>=.68f){
            h.hit=true;flasks--;h.health=std::min(h.cap,h.health+65+save.stats[0]*6+(charm(3)?30:0)+(blessing(6)?16:0));
            particles(h.p,0xff8ef5be,32,2.8f);cue("heal");helpPet(Pet::Doe);
        }
    }
    if(h.pct()>=1){
        if(h.state==Act::Dodge&&charm(2)&&charmTime<=0){
            V3 aim=locked>=0?unit(mobs[locked].p-h.p):h.dir;
            int close=nearest(10);if(close>=0)aim=unit(mobs[close].p-h.p);
            blastFins(aim);charmTime=4.f;
        }
        h.act(Act::Idle,1);
    }
    changeArm(dt);
    bool cancel=h.state==Act::Attack&&h.pct()>.6f&&(queued==Act::Dodge||queued==Act::Parry);
    if(buffer>0&&(h.state==Act::Idle||cancel)){
        Act action=queued;
        bool hammer=save.weapon==1,twins=save.weapon==2;
        const bool spear=save.weapon==3,sail=save.weapon==4;
        float tempo=hammer?1.35f:twins?.78f:spear?1.08f:sail?.93f:1.f;
        float spend=action==Act::Dodge?22.f:action==Act::Attack?16.f:action==Act::Heavy?31.f:action==Act::Parry?10.f:0.f;
        if(action==Act::Attack)spend=hammer?24.f:twins?12.f:spear?18.f:sail?15.f:16.f;
        if(action==Act::Heavy)spend=hammer?40.f:twins?23.f:spear?34.f:sail?28.f:31.f;
        if(borrow.on()){
            if(action==Act::Attack)spend=13;
            if(action==Act::Heavy)spend=28;
        }
        if(action==Act::Dodge&&charm(6))spend-=7;
        if(action==Act::Heavy&&charm(5))spend-=8;
        if(action==Act::Skill&&!borrow.on()&&!dreaming()&&spirit<skillCost()){message(L"潮息未满   ·   命中或弹反可积蓄",1.3f);buffer=0;}
        else if(action==Act::Heal&&(flasks<=0||h.health>=h.cap)){message(flasks?L"生命已满":L"药剂已耗尽",1.f);buffer=0;}
        else if(spend<=stamina){
            buffer=0;stamina-=spend;if(spend>0)regen=.56f;
            exchange.special=(action==Act::Attack||action==Act::Heavy)&&exchange.primed>0;
            if(exchange.special)exchange.primed=0;
            bool counter=!borrow.on()&&weaponFlow>0&&((spear&&(action==Act::Attack||action==Act::Heavy))||(sail&&action==Act::Attack));
            int target=locked>=0?locked:nearest(counter?10.f:spear?6.f:4.7f);
            if(borrow.on()&&locked<0&&(action==Act::Attack||action==Act::Heavy)){
                const auto& face=aspectOf(borrow.active);
                target=nearest((action==Act::Heavy?face.force:face.quick).span+2.f);
            }
            if(counter&&target>=0){
                auto& foe=mobs[target];
                const V3 gap=foe.p-h.p;
                float span=std::clamp(length(gap)-1.84f,0.f,spear?6.6f:5.2f);
                if(spear&&action==Act::Attack&&!foe.major()&&!foe.structure()){
                    for(int n=0;n<16;++n)move(foe,-unit(gap)*(span/16));
                    if(save.bells.gifts&mark(8))stamina=std::min(maxStamina(),stamina+13);
                    wave(foe.p,0xff57e9ff,1.91f,.46f);
                }else{
                    echo.rush=span;echo.rushDir=unit(gap);
                    inv=std::max(inv,sail?.26f:.18f);
                }
                weaponFlow=0;echo.aimTime=.65f;cue(spear?"lance":"fan");
            }
            if(target>=0)h.dir=unit(mobs[target].p-h.p);else if(walk)h.dir=dir;
            const bool attendGate=dreaming()&&borrow.on()&&(action==Act::Attack||action==Act::Heavy)&&cooperate();
            if(attendGate){h.dir=impressionGate().axis;target=-1;}
            if(action==Act::Dodge){rollDir=walk?dir:-h.dir;h.dir=rollDir;inv=charm(6)?.39f:.32f;h.act(action,.46f);cue("roll");}
            if(action==Act::Dodge&&borrow.active==6){borrow.post=h.p;borrow.paired=true;}
            if(action==Act::Parry){h.act(action,.52f);cue("swing");}
            if(action==Act::Heal)h.act(action,charm(3)?.78f:1.08f);
            if(borrow.on()&&(action==Act::Attack||action==Act::Heavy)){
                const auto& face=aspectOf(borrow.active);
                const bool strong=action==Act::Heavy;
                h.variant=strong?2:0;
                h.act(action,(strong?face.force:face.quick).duration);
                if(borrow.active==3&&!strong){
                    if(dreaming())dream.crossing=h.p;
                    borrow.rush=target>=0?std::clamp(length(mobs[target].p-h.p)-1.76f,0.f,3.18f):2.69f;
                    borrow.dash=h.dir;
                }
                chain=0;combo=0;
            }else if(action==Act::Attack){
                combo=exchange.special&&twins?2:chain>0?(combo+1)%3:0;chain=tempo*.9f;h.variant=combo;
                h.act(action,(combo==2?.5f:.39f)*tempo);cue(hammer?"heavy":"swing");
            }
            else if(action==Act::Heavy){h.variant=2;h.act(action,.83f*tempo);cue("heavy");}
            if(action==Act::Skill){
                borrow.releasing=borrow.on();
                if(!borrow.releasing&&!dreaming())spirit=std::max(0.f,spirit-skillCost());
                if(dreaming()){h.act(action,.42f);cue("cast");}
                else{
                    h.act(action,borrow.releasing?.67f:.92f);
                    cue("cast");inv=borrow.releasing?.36f:.85f;
                }
            }
        }
    }
    decay(buffer,dt);
    h.moving=0;
    if(borrow.rush>0){
        if(h.state==Act::Attack&&!h.hit){
            float dist=std::min(borrow.rush,dt*26.f);
            borrow.rush-=dist;move(h,borrow.dash*dist);
        }else borrow.rush=0;
    }
    if(echo.rush>0&&!h.hit&&(h.state==Act::Attack||h.state==Act::Heavy)){
        float speed=save.weapon==4?49.f:38.f;
        float dist=std::min(echo.rush,dt*speed);
        echo.rush-=dist;move(h,echo.rushDir*dist);
    }else echo.rush=0;
    decay(echo.aimTime,dt);
    if(h.state==Act::Idle){
        if(walk){
            // Run freely on charted ground. Never accelerate during a duel.
            bool sailing=frontier()&&run.site<0&&(!dreaming()||dream.room<0);
            float speed=riding()?(train.cleared?8.61f:6.41f):dreaming()?(sailing?9.53f:5.81f):inVault()?(delve.room<0?8.84f:delve.sprint>0?9.82f:6.16f):below()&&echo.active<0?(pier()<0?10.55f:7.95f):sailing?(seaSite()<0?10.55f:8.15f):5.65f;
            h.moving=pace;move(h,dir*(dt*speed*pace));h.dir=dir;
            steps-=dt*pace*(sailing?1.46f:1.f);if(steps<=0){cue("step");steps=.31f;}
        }
        if(locked>=0)h.dir=unit(mobs[locked].p-h.p);
    }else if(h.state==Act::Dodge)move(h,rollDir*(dt*11.8f*(1-h.pct()*.84f)));
    else if(borrow.active==2&&h.state==Act::Attack&&h.hit&&h.pct()<.82f)move(h,-h.dir*(dt*4.6f));
    else if((h.state==Act::Attack||h.state==Act::Heavy)&&!h.hit){
        const bool ranged=borrow.active==2||borrow.active==7||(borrow.active==8&&h.state==Act::Heavy);
        if(!ranged&&!(dreaming()&&borrow.on()&&borrow.active!=3&&cooperate()))move(h,h.dir*dt*(h.state==Act::Heavy?2.05f:3.7f));
    }
    else if(h.state==Act::Heal)move(h,dir*dt*1.2f);
}
void Game::swing(){
    if(riding()&&train.job()==Freight::Luggage&&hero.state!=Act::Skill){
        hitBrake(hero.state==Act::Heavy);if(!playing())return;
    }
    echoSwing();
    if(borrow.on()&&hero.state!=Act::Skill){shapeSwing();return;}
    if(hero.state==Act::Skill&&dreaming()){
        float remaining=stamina,recovery=regen;
        if(borrow.on())shed();else become(land());
        stamina=remaining;regen=recovery;return;
    }
    if(hero.state==Act::Skill&&borrow.releasing){
        // Releasing early trades the remaining form time for a small
        // interruption. It cannot recast the equipped rune a second time.
        shed();cue("wave");wave(hero.p,0xff8bf7dc,4.16f,.38f);
        for(auto& f:mobs)if(f.health>0&&length(f.p-hero.p)<4.16f){
            strike(f,23.f*(1+.145f*save.stats[1]),46.f,unit(f.p-hero.p));
            if(!playing())break;
        }
        return;
    }
    if(hero.state==Act::Skill&&save.aspect&&!watching()){
        if(save.ownsAspect(save.aspect)||(practicing()&&school.aspect==save.aspect)){
            become(save.aspect);
            // The bell clears incoming arrows and pools once, but trades
            // the full damage of a rune for the moves that follow.
            float radius=charm(7)?6.7f:5.5f;
            wave(hero.p,aspectOf(save.aspect).color|0xff000000u,radius,.53f);
            for(auto& s:shots)if(!s.friendly&&length(s.p-hero.p)<radius)s.life=0;
            std::erase_if(run.dangers,[&](const Hazard& h){
                return h.kind==HazardKind::Pool&&length(h.p-hero.p)<radius;
            });
            for(auto& f:mobs)if(f.health>0&&length(f.p-hero.p)<radius){
                strike(f,31.f*(1+.145f*save.stats[1]),60.f,unit(f.p-hero.p));
                if(!playing())break;
            }
            if(playing())helpPet(Pet::Ray);
            return;
        }
    }
    bool heavy=hero.state==Act::Heavy,skill=hero.state==Act::Skill;
    float damage=(heavy?47.f:skill?78.f:combo==2?33.f:21.f)*(1+.145f*save.stats[1]);
    bool hammer=save.weapon==1,twins=save.weapon==2;
    if(!skill){
        if(hammer)damage*=1.47f;
        if(save.weapon==3)damage*=echo.aimTime>0?1.39f:.97f;
        if(save.weapon==4)damage*=echo.aimTime>0?1.84f:.91f;
        echo.aimTime=0;
        if(twins)damage*=(combo==2&&!heavy)?1.14f:.77f;
        if(save.weapon==0&&(weaponFlow>0||exchange.special)){damage*=1.25f;weaponFlow=0;}
    }
    if(heavy&&perk(1))damage*=1.35f;
    if(heavy&&resonance.tempo>0){
        shots.push_back({hero.p+hero.dir*.57f,hero.dir*15.f,1.f,83,true});
        wave(hero.p+hero.dir*1.4f,0xff6089fa,1.95f,.38f);cue("wave");
    }
    if(!heavy&&!skill&&combo==2&&save.quest==4)blastFins(hero.dir);
    const bool relay=exchange.special&&!skill;
    const bool sweep=relay&&hammer;
    bool hitRelay=false,linked=false,landed=false;
    if(sweep)wave(hero.p,0xff8eddf6,heavy?4.35f:3.84f,.44f);
    if(hammer&&heavy)wave(hero.p+hero.dir*1.65f,0xff9feaff,1.94f,.32f);
    float reach=charm(7)?7.5f:6.3f;
    if(skill){
        releaseRune(damage,reach);
        wave(hero.p,0xffffc771,reach,.49f);cue("blast");shake=.45f;
        for(auto& s:shots)if((!s.friendly||save.scraps.rune!=2)&&length(hero.p-s.p)<reach)s.life=0;
        std::erase_if(run.dangers,[&](const Hazard& h){
            return h.kind==HazardKind::Pool&&length(h.p-hero.p)<reach;
        });
    }
    for(auto& e:mobs){
        V3 d=e.p-hero.p;
        float extra=e.kind==Kind::Boss?.8f:e.kind==Kind::Brute?.35f:0;
        float range=(heavy?3.05f:2.55f)+(hammer?.43f:twins?-.31f:save.weapon==3?1.55f:save.weapon==4?.3f:0);
        if(sweep)range+=.86f;
        if(e.health<=0||length(d)>(skill?reach:range)+extra)continue;
        if(!skill&&!sweep&&length(d)>1.1f&&dot(unit(d),hero.dir)<(hammer?-.44f:save.weapon==3?.54f:save.weapon==4?-.36f:heavy?-.18f:.1f))continue;
        float poise=(heavy?54.f:combo==2?32.f:16.f)*(hammer?1.92f:twins?.69f:1.f);
        if(twins&&!heavy&&!skill&&combo==2)stamina=std::min(maxStamina(),stamina+9.f);
        if(charm(5)&&heavy)poise*=1.25f;
        if(!skill&&rally>0&&!e.structure()){
            float recover=std::min(rally,heavy?15.f:8.f);
            hero.health=std::min(hero.cap,hero.health+recover);rally-=recover;
        }
        if(charm(8)&&!skill&&hero.health<hero.cap*.5f)hero.health=std::min(hero.cap,hero.health+(heavy?11.f:5.f));
        const bool wasBroken=e.broken;
        const auto prior=e.health;
        strike(e,damage,skill?(save.scraps.rune==5?256.f:96.f):poise,unit(d));
        if(!skill&&e.health<prior){
            landed=true;
            if(relay)hitRelay=true;
            else if((!heavy&&combo==2)||(heavy&&!wasBroken&&e.broken))linked=true;
        }
        if(!playing())break;
    }
    if(skill)helpPet(Pet::Ray);
    if(landed&&heavy)helpPet(Pet::Carp);
    if(landed&&!heavy&&combo==2)helpPet(Pet::Crab);
    if(hitRelay){
        if(blessing(3))spirit=std::min(100.f,spirit+8);
        helpPet(Pet::Heron);
        if(save.weapon==0)stamina=std::min(maxStamina(),stamina+15);
        if(practicing()){
            ++school.relays;school.report(L"接刃命中   ·   再试一次换锋");
        }
        exchange.flash=.36f;cue("peal");
    }
    if(linked&&playing())offerEdge();
    exchange.special=false;
    if(watching())watchSwing();
}
void Game::strike(Fighter& f,float damage,float poise,V3 dir,bool companion){
    if(tangled(f)||sealed(f)){
        if(f.flash<=0){wave(f.p,0xffbe4662,2,.24f);cue("warning");}
        f.flash=1;return;
    }
    if(watching()&&f.role==Role::Whale){
        // Never skip a seal window with a critical hit or a reflected salvo.
        float floor=f.phase==1?f.cap*.666f:f.phase==2?f.cap*.3f:0.f;
        if(f.health<=floor&&floor>0)return;
    }
    const bool waiting=f.broken&&f.state==Act::Stun;
    bool critical=waiting&&!companion;
    if(practicing()&&critical&&hero.state==Act::Heavy){
        ++school.finishes;
        school.report(L"破势重击    ·    伤害提高 85%");
    }
    if(below()&&!f.structure()&&!critical){
        for(const auto& ally:mobs)if(ally.role==Role::Anchor&&ally.health>0){damage*=.43f;break;}
    }
    if(f.role==Role::Bulwark&&f.shield>0&&dot(f.dir,-dir)>.2f&&!critical){
        if(!companion&&(hero.state==Act::Heavy||hero.state==Act::Skill)){f.shield=0;poise*=1.48f;}
        else{damage*=.37f;cue("warning");}
    }
    if(!companion&&f.structure()&&hero.state==Act::Heavy)damage*=1.62f;
    if(f.structure()&&damage>=180&&hero.state!=Act::Heavy)damage*=1.6f;
    if(!companion&&hero.state==Act::Heavy&&save.bells.craft==2)poise*=1.25f;
    int points=int(std::round(damage*(critical?1.85f:1.f)));
    if(riding()&&train.driver()&&f.major()){
        if(f.phase==1)points=std::min(points,std::max(0,int(std::ceil(f.health-f.cap*.56f))));
        else if(train.sequence==1){
            if(!companion)++train.catchCount;
            points=std::min(points/5,std::max(0,int(f.health)-1));
        }
    }
    if(watching()&&f.role==Role::Whale&&f.phase<3){
        const float threshold=f.phase==1?f.cap*.666f:f.cap*.3f;
        points=std::min(points,int(std::ceil(f.health-threshold)));
    }
    if(dreaming()&&dream.room==9&&f.major()&&dream.step==0){
        points=std::min(points,std::max(0,int(std::ceil(f.health-f.cap*.56f))));
    }
    f.health=std::max(0.f,f.health-points);f.flash=1;f.stagger+=poise;f.alert=true;
    if(!companion&&!borrow.on()&&hero.state!=Act::Skill)spirit=std::min(100.f,spirit+(perk(4)?19.f:12.f));
    freeze=critical?.09f:.043f;shake=critical?.36f:.16f;
    particles(f.p+V3{0,1,0},0xffffbe60,16,4);
    effects.push_back({f.p+V3{0,2,0},{0,1.8f,0},0,.75f,1,critical?0xffcf68u:0xfff9dcu,2,points});
    if(!companion&&f.kind!=Kind::Boss&&!f.structure())move(f,dir*(critical?.42f:.15f));
    if(f.health<=0){
        f.act(Act::Dead,1);particles(f.p,0xffff8844,38,4.5f);cue("kill");
        if(locked>=0 && &mobs[locked]==&f)locked=-1;
        if(blessing(7)&&!f.structure())hero.health=std::min(hero.cap,hero.health+6);
        if(practicing()){++school.defeats;return;}
        if(riding()||watching()||dreaming()){if(save.loot&2)hero.health=std::min(hero.cap,hero.health+12);return;}
        if(frontier()||below()){
            if(!f.structure()){
                save.kills=std::min(100000000,save.kills+1);
                if(save.loot&2)hero.health=std::min(hero.cap,hero.health+12);
            }
            return;
        }
        int reward=(f.seal?100:f.kind==Kind::Boss?250:32)*save.cycle;
        if(save.vow)reward+=reward/2;
        save.kills=std::min(100000000,save.kills+1);save.purse=std::min(100000000,save.purse+reward);dirty=true;
        if(save.loot&2)hero.health=std::min(hero.cap,hero.health+12);
        message(L"余烬    +"+std::to_wstring(reward),1.5f);
        if(f.seal){save.seals|=f.seal;cue("seal");enter(Mode::Choose);dirty=true;}
        if(f.kind==Kind::Boss){run.dangers.clear();save.won=true;save.unlocked|=save.vow;dirty=true;cue("win");enter(Mode::Victory);cursor=3;}
    }else if(waiting&&companion){
        f.stagger=0;cue("hit");
    }else if(critical){
        f.broken=false;f.stagger=0;f.act(Act::Stun,.34f);cue("break");
    }else if(!f.structure()&&f.stagger>=f.resist){
        if(blessing(4)&&!companion)spirit=std::min(100.f,spirit+8);
        f.stagger=0;f.broken=true;f.act(Act::Stun,1.65f);cue("break");
    }else{
        if(!f.structure()&&f.kind==Kind::Archer&&f.state==Act::Idle)f.act(Act::Stun,.13f);
        cue("hit");
    }
}
void Game::hurt(Fighter* source,int damage,V3 from,bool blockable){
    if(inv>0){
        if(hero.state==Act::Dodge&&!hero.hit&&hero.elapsed<.24f){
            if(save.bells.craft==5)hero.health=std::min(hero.cap,hero.health+10);
            if(practicing()){
                ++school.sidesteps;
                school.report(L"踏浪    ·    在命中前 "+std::to_wstring(int(hero.elapsed*1000+.5f))+L" 毫秒翻滚");
            }
            if(blessing(2))hero.health=std::min(hero.cap,hero.health+9);
            hero.hit=true;dodgeGlow=.61f;offerEdge();helpPet(Pet::Moth);if(save.weapon==4||save.weapon==0)weaponFlow=1.32f;
            stamina=std::min(maxStamina(),stamina+18);spirit=std::min(100.f,spirit+((save.bells.gifts&mark(9))?24.f:14.f));
            wave(hero.p,0xff87edfe,1.77f,.34f);cue("pickup");
        }
        return;
    }
    if(echo.ward&&echo.ending){
        echo.ward=false;inv=.56f;
        wave(hero.p,0xffaeffde,3.46f,.45f);cue("shrine");
        message(L"无名港的船替你挡下了这一击。",2.f);return;
    }
    if(blockable&&hero.state==Act::Parry&&hero.elapsed<.255f){
        if(practicing()){
            ++school.parries;
            if(!source)++school.rebounds;
            school.report(std::wstring(source?L"弹反":L"还箭")+L"    ·    在命中前 "+
                          std::to_wstring(int(hero.elapsed*1000+.5f))+L" 毫秒出手");
        }
        if(watching())watchDeflect();
        if(riding())++train.parries;
        if(blessing(1))stamina=std::min(maxStamina(),stamina+12);
        if(!dreaming()&&borrow.on()&&!borrow.restored&&save.past[borrow.active-1].decree==2){
            borrow.restored=true;
            hero.health=std::min(hero.cap,hero.health+20);
            wave(hero.p,0xffc3ff7e,2.81f,.44f);cue("heal");
        }
        if(source){source->act(Act::Stun,1.72f);source->broken=true;source->stagger=0;}
        hero.act(Act::Idle,1);inv=.4f;parryGlow=.52f;offerEdge();helpPet(Pet::Gull);
        if(save.weapon==0||save.weapon==3)weaponFlow=1.65f;
        if(save.bells.craft==1)hero.health=std::min(hero.cap,hero.health+8);
        stamina=maxStamina();spirit=std::min(100.f,spirit+46);
        if(charm(1)){
            if(hero.health>=hero.cap)spirit=std::min(100.f,spirit+10);
            hero.health=std::min(hero.cap,hero.health+12);
        }
        if(perk(2))hero.health=std::min(hero.cap,hero.health+22);
        freeze=.105f;shake=.32f;cue("parry");particles(hero.p+V3{0,1,0},0xff9bfff2,32,6);
        wave(hero.p,0xff92ffee,2.5f,.42f);return;
    }
    if(resonance.ward>0){
        resonance.ward=0;resonance.origin=hero.p;resonance.delay=.21f;resonance.repeat=1;
        inv=.67f;cue("glass");wave(hero.p,0xff969aff,2.95f,.51f);return;
    }
    float scale=save.trip.gentle?.58f:1.f;
    if(hero.state==Act::Heavy&&!hero.hit&&borrow.active==5&&borrow.heat==2){
        scale*=.5f;--borrow.heat;
        wave(hero.p,0xffe99d52,2.48f,.36f);cue("heavy");
    }
    if(borrow.active==8&&hero.state==Act::Attack&&!hero.hit&&blockable&&
        dot(unit(from-hero.p),hero.dir)>.15f){
        scale*=.53f;borrow.heat=std::min(2,borrow.heat+1);
        wave(hero.p,0xff65e3ee,2.06f,.29f);cue("pickup");
    }
    if(save.bells.craft==8&&hero.health<hero.cap*.5f)scale*=.85f;
    if(charm(4)&&veil){
        scale*=.3f;veil=false;spirit=std::min(100.f,spirit+15);wave(hero.p,0xff8af9ff,2.6f,.35f);
    }
    if(run.carrying){
        run.carrying=false;run.parcel=hero.p;message(L"灯火掉落   ·   靠近重新拾取",2.1f);
    }
    if(practicing()){
        ++school.hits;
        if(!blockable)school.report(L"浪头无法弹反。等红圈快合拢时再翻滚");
        else if(hero.state==Act::Parry&&hero.elapsed>=.255f)
            school.report(L"弹反早了约 "+std::to_wstring(int((hero.elapsed-.255f)*1000+.5f))+L" 毫秒，下一次再等一点");
        else if(hero.state==Act::Heavy||hero.state==Act::Heal)
            school.report(L"重击和喝药时不能弹反。等敌人收招再行动");
        else school.report(source?L"剑锋就要落下时，脚边会出现菱形的「反」":L"看中间那支箭。它快要碰到你时再弹反");
    }
    if(riding())looseCargo();
    if(watching())++watch.hits;
    exchange={};
    float prior=hero.health;
    const float loss=damage*scale*(1+.14f*(save.cycle-1))*(save.vow?1.5f:1.f);
    hero.health=std::max(0.f,hero.health-loss);
    if(hero.health<=0)review.impact(*this,source,blockable,loss);
    rally=(prior-hero.health)*.32f;rallyLeft=2.55f;
    inv=arena?.84f:.67f;hero.flash=1;hero.act(Act::Stun,.27f);
    if(hero.health>0&&hero.health<hero.cap*.30f)helpPet(Pet::Calf);
    cue("hurt");shake=.46f;bleed=.85f;chain=0;freeze=.052f;
    particles(hero.p+V3{0,1,0},0xffff432b,14,3);move(hero,unit(hero.p-from)*.45f);
    if(hero.health<=0){
        if(practicing()){endDrill(false);return;}
        if(riding()){crash();return;}
        if(watching()){watchFinish(false);return;}
        if(dreaming()){++dream.failed;enter(Mode::Repeat);cue("death");return;}
        lesson=!source&&blockable?L"飞矢快触身时弹反，可将它原路送回。":
            !blockable?L"红色预警无法弹反。躲出范围，或在亮起时翻滚。":
            source&&source->pattern==Pattern::Charge?L"冲刺方向在蓄力中途锁定。横向翻滚可以避开矛头。":
            L"金色扇面即将闭合时弹反，再靠近重击破防的敌人。";
        hero.act(Act::Dead,1);save.deaths=std::min(100000000,save.deaths+1);save.lost=save.purse;
        save.trip.graveSea=land();save.bells.ashes=save.bells.place;save.scraps.ashes=save.scraps.inside;
        save.grave=cryptActive?boatman+V3{1.f,0,-1.f}:hero.p;save.purse=0;
        if(inVault()){
            save.grave=homePoint()+V3{1.49f,0,1.56f};
            lesson=L"遗烬落在最近点亮的灯旁。用钩索飞渡时，按轻击或重击可以在落地时震开敌人。";
        }else if(below()){
            if(reachMap().locate(save.grave)<0)save.grave=reachMap().ports[reachMap().nearest(save.grave)].pos();
            if(arena)lesson=save.bells.place==Breakwater?L"白桩能截下锚链。利用收链的空当，靠近重击。":
                save.bells.place==LookingGlass?L"第一刀会引来回声。在白镜附近出手再撤走，让倒影替你受击。":
                L"换潮后的护盾能挡住一次钟锤。把唱钟人引到你脚下的圆圈内。";
        }
        enter(Mode::Fallen);cue("death");dirty=true;
    }
}
}
