#include "Tide.h"

namespace tide {
void Game::descend(){
    if(!frontier()||inVault()||!log().allows(Oasis)||!(log().seen&mark(Oasis))||afloat())return;
    log().camp=Oasis;
    save.scraps.inside=land();reset(false);
    message(cave().hint,6.f);cue("flood");
}
void Game::leaveCave(){
    if(!inVault()||delve.room>=0||delve.flying())return;
    save.scraps.inside=0;log().camp=Oasis;reset(false);
    hero.p=eye=chart(land()).sites[Oasis]+ropeWell+V3{0,0,1.27f};
    message(L"已返回灯台   ·   井下进度会保留",3.42f);cue("shrine");
}
int Game::vaultRows()const{
    if(mode==Mode::Runes)return 9;
    if(mode==Mode::Survey)return 4;
    if(mode==Mode::Reward)return delve.read==cave().last()?3:1;
    return 3;
}
int Game::vaultHit(float x,float y)const{
    if(mode==Mode::Runes){
        if(x<415||x>=1185||y<236||y>=236+9*56)return -1;
        return int((y-236)/56);
    }
    if(mode==Mode::Survey){
        if(x<1030||x>=1460||y<436||y>=436+4*73)return -1;
        return int((y-436)/73);
    }
    if(x<411||x>=1189||y<490||y>=490+86*vaultRows())return -1;
    return int((y-490)/86);
}
void Game::vaultMenu(Input in){
    if(in.back||(mode==Mode::Survey&&in.journal)){
        if(mode==Mode::Runes){
            enter(previous);cursor=1;
        }else enter(Mode::Run);
        cue("click");return;
    }
    int old=cursor;
    auto hit=vaultHit(in.x,in.y);
    if((in.click||in.mouseMoved)&&hit>=0)cursor=hit;
    if(in.down)cursor=(cursor+1)%rows();
    if(in.up)cursor=(cursor+rows()-1)%rows();
    if(old!=cursor)cue("click");
    if(mode==Mode::Survey&&cursor==0&&(in.left||in.right)&&!delve.flying()&&delve.room<0){
        int id=delve.pinned;
        for(int i=0;i<=cave().last()+1;i++){
            id=(id+(in.right?1:-1)+cave().last()+3)%(cave().last()+2)-1;
            if(id<0||cave().towards(zone,id,carved().done)>=0)break;
        }
        delve.pinned=id;cue("click");return;
    }
    if(!(in.accept||in.use||(in.click&&hit>=0)))return;
    if(mode==Mode::Runes){
        if(!save.scraps.unlocked(cursor)){cue("warning");return;}
        save.scraps.rune=cursor;resonance={};dirty=true;enter(previous);cursor=1;cue("seal");return;
    }
    if(cursor==1&&(mode==Mode::VaultDoor||rows()>1)){
        if(delve.room>=0||delve.flying()){cue("warning");return;}
        previous=mode;enter(Mode::Runes);cursor=save.scraps.rune;cue("glass");return;
    }
    if(mode==Mode::VaultDoor){
        if(!cursor)descend();
        else {enter(Mode::Run);cue("click");}
        return;
    }
    if(!cursor){enter(Mode::Run);cue("click");return;}
    if(delve.room>=0||delve.flying()){cue("warning");return;}
    if(mode==Mode::Survey&&cursor==2){reset(false);cue("shrine");return;}
    leaveCave();
}
void Game::carve(int i){
    if(i<0||i>cave().last())return;
    auto& b=cave().rooms[i];auto& book=carved();
    arena=false;delve.room=-1;delve.progress=0;delve.round=0;
    delve.carrying=false;delve.torch=0;delve.age=delve.sprint=0;
    if(delve.pinned==i)delve.pinned=-1;
    mobs.clear();shots.clear();run.dangers.clear();locked=-1;
    inv=std::max(inv,1.15f);
    if(!book.cleared(i)){
        book.done|=mark(i);dirty=true;
        if(b.boss()){
            grant((280+120*land())*save.cycle);
            if(!save.scraps.rune)save.scraps.rune=land();
            cue("win");
        }else if(b.puzzle()||b.violent()){
            grant((55+12*land())*save.cycle);
            message(std::wstring(b.name)+L"   ·   刻痕已记录",2.13f);
            cue("level");
        }else if(b.kind==Stone::Hoard||b.kind==Stone::Tablet){
            if(b.kind==Stone::Hoard){
                grant((175+21*land())*save.cycle);flasks=maxFlasks();
            }else spirit=100;
            cue("seal");
        }
        wave(b.spot(),0xff8aeaff,b.r*.74f,.62f);
    }
    if(b.camp()){
        book.camp=i;dirty=true;
        hero.health=hero.cap;flasks=maxFlasks();stamina=maxStamina();
        message(L"灯火已点亮    ·    可从地形图返回此处",2.7f);cue("shrine");
    }else if(b.kind==Stone::Hoard||b.kind==Stone::Tablet||b.boss()){
        delve.read=i;enter(Mode::Reward);
    }
}
void Game::enterShelf(int i){
    if(i<0||i>cave().last())return;
    auto& b=cave().rooms[i];
    if(zone!=i){zone=i;areaTime=2.1f;}
    if(delve.pinned==i&&carved().cleared(i))delve.pinned=-1;
    if(carved().cleared(i))return;
    if(b.camp()||b.kind==Stone::Cable){carve(i);return;}
    if(b.kind==Stone::Hoard||b.kind==Stone::Tablet)return;
    delve.room=i;delve.progress=0;delve.round=1;delve.timer=1.22f;
    delve.age=delve.sprint=delve.torch=0;delve.carrying=false;delve.flipped=true;
    if(b.boss()){
        if((carved().done&cave().keyMask())!=cave().keyMask()){delve.room=-1;return;}
        arena=true;
    }
    inv=std::max(inv,.76f);
    if(b.violent()){
        V3 d=unit(b.spot()-hero.p);
        if(length(d)<.1f)d={0,0,-1};
        V3 side=cross(V3{0,1,0},d);
        if(b.boss()){
            addMarine(Role::Warden,b.spot()+d*2.28f,0);
            auto& f=mobs.back();f.aspect=land();f.turn=land()%4;locked=0;
            cue("roar");
        }else{
            using R=Role;
            if(b.kind==Stone::Quarry){
                addMarine(R::Bulwark,b.spot(),0);
                addMarine(land()%2?R::Lancer:R::Fencer,b.spot()+d*2.38f+side*3.38f,1);
            }else if(b.kind==Stone::Kennel){
                addMarine(R::Fencer,b.spot()-side*3.84f,0);
                addMarine(R::Lancer,b.spot()+side*3.84f,1);
                addMarine(R::Seer,b.spot()+d*5.86f,2);
            }else{
                addMarine(R::Cannoneer,b.spot()+d*3.83f-side*3.36f,0);
                addMarine(R::Bulwark,b.spot()+side*2.51f,1);
                if(land()>=4)addMarine(R::Bellkeeper,b.spot()+d*4.82f+side*3.04f,2);
            }
            cue("warning");
        }
    }else cue("glass");
    msgTime=0;
}
void Game::underfoot(float dt,Input& in){
    auto& s=delve;auto& map=cave();
    s.sprint=std::max(0.f,s.sprint-dt);s.halo=std::max(0.f,s.halo-dt);
    if(s.flying()){
        if(in.attack||in.heavy)s.drop=true;
        s.travel+=dt;
        float k=std::clamp(s.travel/s.full,0.f,1.f);
        float blend=k*k*(3-2*k);
        hero.p=s.from+(s.to-s.from)*blend;
        s.lift=4*k*(1-k)*std::min(4.93f,length(s.to-s.from)*.229f);
        hero.moving=1;
        if(k<1)return;
        int at=s.target;s.target=-1;s.lift=0;s.travel=0;
        s.halo=.61f;inv=.61f;hero.p=s.to;
        enterShelf(at);
        if(s.drop){
            wave(hero.p,0xfffea863,8.86f,.39f);cue("blast");
            for(auto& f:mobs)if(f.health>0&&length(f.p-hero.p)<8.9f)strike(f,79,107,unit(f.p-hero.p));
        }else cue("click");
        s.drop=false;hero.moving=0;in={};buffer=0;
        return;
    }
    if(s.room>=0){cliffFight(dt,in);return;}
    int here=map.nearRoom(hero.p,.68f);
    if(here<0)return;
    enterShelf(here);
    if(s.room>=0||!playing()||!in.use||hero.state!=Act::Idle)return;
    int other=tetherEnd();
    if(other>=0){tether(here,other);return;}
    auto& b=map.rooms[here];
    if(length(hero.p-b.spot())>2.73f)return;
    if(b.camp()){
        carve(here);enter(Mode::Survey);return;
    }
    if(b.kind==Stone::Tablet||b.kind==Stone::Hoard||(b.boss()&&carved().cleared(here)))carve(here);
}
}
