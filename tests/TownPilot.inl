// Inside Pilot. Complete the actual pattern with directional and button
// input. Do not advance clocks, inject health, open routes or move actors.
bool dreams=false,interrupted=false;
int dreamShrines=0,memories=0;
double dreamTime=0;
Input dreamStrike(){
    auto& d=g.dream;
    auto gate=g.impressionGate();
    const auto& h=g.hero;
    int id=g.land();
    bool hasUmbrella=id==6&&g.borrow.paired&&gate.on(g.borrow.post);
    bool far=hasUmbrella||(id==3&&d.part)||(id==4&&d.part);
    V3 delta=(far?gate.target:gate.foot)-h.p;
    Input input{};
    input.move=length(delta)<.19f?V3{}:unit(delta);
    if(id==7&&d.part){input.move=-gate.axis;return input;}
    if(id==4&&d.part){
        input.move=gate.axis;
        input.roll=h.state==Act::Attack&&h.pct()>=.38f;
        return input;
    }
    if(g.freeze>0||h.state!=Act::Idle)return input;
    if(!g.borrow.on()){input.skill=true;return input;}
    if(length(delta)>.23f)return input;
    if(g.stamina<41||((id==6||id==4)&&g.stamina<59))return {};
    input.move=gate.axis;
    switch(id){
    case 1:case 2:case 3:input.heavy=d.part!=0;input.attack=!input.heavy;break;
    case 4:input.attack=true;break;
    case 5:input.heavy=g.borrow.heat>=2;input.attack=!input.heavy;break;
    case 6:input.roll=!hasUmbrella;input.heavy=hasUmbrella;break;
    case 7:input.heavy=true;break;
    case 8:
        if(g.borrow.heat>0)input.heavy=true;
        else{
            for(auto& shot:g.shots)if(shot.life>0&&!shot.friendly&&length(shot.p-h.p)<4.87f)input.attack=true;
            if(!input.attack)input.move={};
        }
    }
    return input;
}
void oldStreet(){
    auto& d=g.dream;
    bool alive=false;
    for(auto& enemy:g.mobs)alive|=enemy.health>0;
    if(d.puzzle()&&(d.wall||!alive)){key(dreamStrike());return;}
    if(alive){key(react(false));return;}
    if(d.room==8){
        V3 dir=g.dreamCentre()-g.hero.p;
        key({.move=unit(dir),.use=length(dir)<1.35f});return;
    }
    key();
}
void oldCourt(){
    const int sea=g.land();
    const auto original=g.save;
    const auto coast=g.hero.p;
    const auto before=whole;
    const int decree=(sea+int(alternate))%2?1:2;
    if(sea%2){
        key({.use=true});VERIFY(g.mode==Mode::Rest);
        key({.heavy=true});
    }else{
        approach(chart(sea).sites[Summit]+lookingGlass);
        VERIFY(g.nearby()==17);
        key({.use=true});
    }
    VERIFY(g.mode==Mode::Memory&&g.dreaming());
    pick(0);VERIFY(g.playing()&&g.borrow.active==sea);
    key({.journal=true});VERIFY(g.mode==Mode::TownPlan);
    key({.back=true});
    if(sea==1){
        key({.skill=true});for(int i=0;i<fps;i++)key();VERIFY(!g.borrow.on());
        key({.skill=true});for(int i=0;i<fps;i++)key();VERIFY(g.borrow.active==1);
    }
    const int order[]={1,2,alternate?4:3,alternate?3:4,5,alternate?7:6,alternate?6:7,8,9,10};
    int deaths=0,plots=0;
    for(int i:order){
        if(!completionist&&(i==order[3]||i==8))continue;
        if(g.past().remembers(i))continue;
        key({.journal=true});pick(i);
        VERIFY(g.playing());
        int last=-1;bool aligned=false,provoked=false;
        for(int k=0;k<fps*145;k++){
            if(g.mode==Mode::Verdict||g.past().remembers(i))break;
            if(g.mode==Mode::Repeat){
                if(g.modeTime<.43f){key();continue;}
                if(++deaths>9)stuck("dream retries");
                pick(0);continue;
            }
            if(!g.playing())stuck("unexpected dream menu");
            auto& d=g.dream;
            if(d.room>=0){
                if(interrupted&&i==2&&!provoked&&!d.failed&&g.save.cycle==1){
                    key();
                    if(g.mode==Mode::Repeat)provoked=true;
                    continue;
                }
                const int seals=d.locks-d.step;
                oldStreet();
                if(seals>0&&seals>d.locks-d.step)++dreamShrines;
            }else{
                if(d.last!=last){last=d.last;aligned=false;}
                if(length(g.hero.p-g.town().sites[last])<.28f)aligned=true;
                int to=aligned?g.town().next(last,i,g.past()):last;
                if(to<0)stuck("unreachable dream");
                auto delta=g.town().sites[to]-g.hero.p;
                key({.move=unit(delta)});
            }
        }
        if(i!=10&&!g.past().remembers(i)){
            auto gate=g.impressionGate();V3 p=g.hero.p;
            std::fprintf(stderr,"Dream %d missing %d / last=%d room=%d stage=%d/%d part=%d actor=%.2f,%.2f distances=%.2f,%.2f heat=%d health %.1f\n",
                sea,i,g.dream.last,g.dream.room,g.dream.step,g.dream.locks,g.dream.part,p.x,p.z,
                length(p-gate.foot),length(p-gate.target),g.borrow.heat,g.hero.health);
            stuck("dream section");
        }
        if(verbose)std::printf("  town=%d room=%d time=%.2fs\n",sea,i,whole-before);
        ++plots;
        if(i!=10){
            checkpoint();
            if(i==5){
                key({.back=true});VERIFY(g.mode==Mode::Abandon);
                pick(3);
                if(g.mode==Mode::Rest)key({.back=true});
                VERIFY(g.playing()&&!g.dreaming());
                key({.use=true});if(g.mode==Mode::Rest)key({.heavy=true});
                VERIFY(g.mode==Mode::Memory);
                pick(0);
                VERIFY(g.dream.last==5&&g.past().camp==5);
            }
        }
    }
    VERIFY(g.mode==Mode::Verdict&&g.past().remembers(9));
    pick(decree-1);VERIFY(!g.dreaming());
    if(g.mode==Mode::Rest)key({.back=true});
    VERIFY(g.playing()&&g.past().decree==decree&&g.past().remembers(10));
    if(completionist)VERIFY(g.past().visited==mark(OldStreets)-1);
    VERIFY(g.save.kills==original.kills&&g.save.purse==original.purse&&g.save.weapon==original.weapon&&g.save.aspect==original.aspect);
    VERIFY(g.save.deaths==original.deaths&&g.save.lost==original.lost);
    checkpoint();approach(coast);
    dreamTime+=whole-before;memories++;
    std::printf("TALE %d %.2fs %d streets, %d deaths, decree %d, seals %d\n",sea,whole-before,plots,deaths,decree,dreamShrines);
}
