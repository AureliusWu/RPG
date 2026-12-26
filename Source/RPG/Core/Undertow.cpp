#include "Tide.h"

namespace tide {
void Game::ferry(){
    if(!save.quest){save.quest=1;dirty=true;}
    enter(save.quest==2?Mode::Offering:Mode::Ferry);cue("shrine");
}
void Game::challenge(){
    // The crypt is an optional sortie. Only the reward is permanent, never a
    // half-cleared wave. A failed attempt leaves the currency at the quay.
    cryptActive=true;encounter=0;zone=5;areaTime=2.4f;
    hero.p=landing;hero.dir={0,0,-1};hero.act(Act::Idle,1);eye=hero.p;
    mobs.clear();shots.clear();effects.clear();locked=-1;
    inv=1.25f;intermission=2.5f;chain=0;msgTime=0;
    cue("start");enter(Mode::Run);
}
void Game::leaveCrypt(){
    cryptActive=false;encounter=0;intermission=0;
    spawn();
    hero.p=boatman+V3{1.7f,0,0};eye=hero.p;hero.act(Act::Idle,1);
    inv=1.6f;chain=weaponFlow=0;zone=0;areaTime=2.f;enter(Mode::Run);
    dirty=true;cue("shrine");
}
void Game::cryptStep(float dt){
    if(!cryptActive)return;
    bool alive=false;
    for(const auto& e:mobs)if(e.health>0)alive=true;
    if(alive)return;
    if(intermission<=0){
        shots.clear();locked=-1;intermission=encounter>=3?1.7f:3.5f;
        cue("seal");
        if(encounter<3){
            hero.health=std::min(hero.cap,hero.health+24);
            message(L"潮水暂退    ·    恢复 24 点生命",1.95f);
        }else message(L"灯芯里，传来孩子的哭声。",1.6f);
        return;
    }
    intermission-=dt;
    if(intermission>0)return;
    if(encounter==3){
        save.quest=2;dirty=true;enter(Mode::Offering);return;
    }
    encounter++;
    mobs.clear();locked=-1;
    auto add=[&](Kind k,float x,float z,float hp){
        Fighter e;e.kind=k;e.p=e.home={x,0,z};
        if(length(e.p-hero.p)<4)e.p=e.home={-x,0,112-z};
        e.dir=unit(hero.p-e.p);e.alert=true;e.cool=1.28f;
        e.resist=k==Kind::Brute?108.f:k==Kind::Archer?62.f:55.f;
        e.health=e.cap=hp*(1+.28f*(save.cycle-1));
        mobs.push_back(e);wave(e.p,0xffd19aff,1.8f,.7f);particles(e.p,0xffd3abfc,29,3.7f);
    };
    if(encounter==1){add(Kind::Guard,-4,51,90);add(Kind::Guard,4,51,90);}
    if(encounter==2){add(Kind::Archer,-5,50,110);add(Kind::Brute,5,54,186);}
    if(encounter==3){add(Kind::Guard,6,53,93);add(Kind::Guard,-6,53,93);add(Kind::Brute,0,49,248);}
    cue("roar");shake=.24f;
}
void Game::equip(int index){
    if(!armed(index))return;
    save.weapon=index;dirty=true;chain=0;combo=0;weaponFlow=0;
    enter(Mode::Run);message(std::wstring(L"已装备   ·   ")+weapons[index],1.7f);cue("pickup");
}
void Game::blastFins(V3 dir){
    for(int i=-1;i<=1;++i){
        V3 ray=unit(dir+V3{dir.z,0,-dir.x}*(i*.34f));
        shots.push_back({hero.p+ray*.95f,ray*12.f,.72f,13,true});
    }
    cue("arrow");
}
void Game::specialMenu(Input in){
    bool journal=mode==Mode::Journal,arsenal=mode==Mode::Arsenal;
    bool exit=in.back||(journal&&in.journal)||(arsenal&&in.armory);
    if(exit&&mode!=Mode::Offering){enter(Mode::Run);cue("click");return;}
    int n=rows(),hit=hover(in.x,in.y),before=cursor;
    if((in.mouseMoved||in.click)&&hit>=0)cursor=hit;
    if(in.up||in.left)cursor=(cursor+n-1)%n;
    if(in.down||in.right)cursor=(cursor+1)%n;
    if(before!=cursor)cue("click");
    if(!(in.use||in.accept||(in.click&&hit>=0)))return;
    if(journal){enter(Mode::Run);cue("click");return;}
    if(arsenal){
        if(armed(cursor))equip(cursor);else cue("warning");
        return;
    }
    if(mode==Mode::Ferry){
        if(cursor==0&&save.quest==1&&save.seals)challenge();
        else{cue("click");enter(Mode::Run);}
    }else if(mode==Mode::Offering){
        save.quest=3+cursor;save.purse=std::min(100000000,save.purse+90);dirty=true;
        if(cryptActive)leaveCrypt();else enter(Mode::Run);
        if(save.quest==3)flasks=std::min(maxFlasks(),flasks+1);
        cue("level");message(save.quest==3?L"归海    ·    药剂上限 +1    /    余烬 +90":L"铸锋    ·    三连击释放潮刃    /    余烬 +90",3.8f);
    }
}
}
