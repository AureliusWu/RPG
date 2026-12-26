#include "Tide.h"
namespace tide {

MemoryGate Game::impressionGate()const{
    const float angle=dream.room==1?3.141593f:1.86f*dream.step+dream.room*.635f+land()*1.16f;
    const V3 axis={std::sin(angle),0,std::cos(angle)},side={axis.z,0,-axis.x};
    const float reach=land()==5?2.75f:land()==4?3.13f:land()==6?4.06f:land()==3?3.21f:7.02f;
    V3 middle=dreamCentre()+side*(dream.room==1?0.f:dream.step%2?-2.86f:2.78f);
    return {middle-axis*(reach*.52f),middle+axis*(reach*.48f),axis};
}
bool Game::cooperate()const{
    if(!dream.puzzle())return false;
    auto g=impressionGate();
    if(land()==6)return g.across(hero.p)&&borrow.paired&&g.on(borrow.post);
    return g.on(hero.p)||(land()==3&&dream.part&&g.across(hero.p));
}
std::wstring Game::dreamHow(int step)const{
    const auto tap=bindLabel(4),force=bindLabel(5),roll=bindLabel(7);
    switch(land()){
    case 1:return step?L"留在白环  ·  "+force+L"  环索系牢浮桥":L"站进白环  ·  "+tap+L"  拉回对面的浮桥";
    case 2:return step?L"仍在白环  ·  "+force+L"  扇灭追来的火":L"站进白环  ·  "+tap+L"  烧掉名册";
    case 3:return step?L"站进金环  ·  "+force+L"  让泥里的根返青":L"白环内 "+tap+L"  穿过树根，扑向金环";
    case 4:return step?L"朝金环 "+roll+L"  翻滚，接住半秒后的回声":L"白环内 "+tap+L"  轻击，立即朝金环 "+roll+L"  翻滚";
    case 5:return step>=2?L"两格炉火  ·  在白环 "+force+L"  砸砧":L"白环内 "+tap+L"  敲矿两次，再 "+force+L"  砸砧";
    case 6:return step?L"让伞留在白环  ·  走进金环 "+force+L"  合演":L"白环 "+roll+L"  留伞，走进金环 "+force+L"  合演";
    case 7:return step?L"快离开白环！第三颗星将要落地":L"白环内 "+force+L"  摘下三星，立刻走出白环";
    default:return step?L"白环内 "+force+L"  用蓄力龙息把光送回去":L"金弹靠近时在白环 "+tap+L"  吞下，再 "+force+L"  吐出";
    }
}
std::wstring Game::dreamHint()const{
    if(dream.room<0){
        if(dreamGoal()==10&&town().locate(hero.p)==10)return bindLabel(10)+L"   收下海主的嘱托";
        if(past().remembers(2)&&!past().remembers(3)&&!past().remembers(4))return L"岔路任选其一   ·   刃路添药，巧路助破阵";
        if(past().remembers(5)&&!past().remembers(9)&&!past().remembers(6)&&!past().remembers(7))return L"守住两条街，才能进王庭";
        if(past().remembers(7)&&past().remembers(6)&&!past().remembers(8)&&!past().remembers(9))
            return bindLabel(12)+L"  可绕去"+tale().street[8]+L"寻找遗物";
        return std::wstring(L"循灯前往   ·   ")+tale().street[dreamGoal()];
    }
    if(dream.puzzle()){
        if(!borrow.on())return bindLabel(8)+L"  化身"+shapeName(land())+L"    ·    用海主招式解阵";
        int step=land()==6?(borrow.paired&&impressionGate().on(borrow.post)):land()==5||land()==8?borrow.heat:dream.part;
        return dreamHow(step);
    }
    if(dream.room==8)return bindLabel(10)+L"   在中央拾起"+tale().token;
    if(dream.room==9)return dream.step?L"王印已碎    ·    击倒征收官":L"先削去四成生命，逼出王印";
    return L"打退来兵    ·    金招可弹反，红招请翻滚";
}
void Game::nextLock(){
    auto spot=impressionGate();
    ++dream.step;dream.part=0;dream.flash=.72f;
    wave(spot.target,0xffffe09c,3.77f,.61f);wave(spot.foot,0xff72f4ef,3.16f,.5f);
    particles(spot.target,0xffffbd74,27,3.5f);cue("level");
    stamina=maxStamina();hero.health=std::min(hero.cap,hero.health+hero.cap*.114f);
    if(dream.room==9){
        for(auto& f:mobs)if(f.major()&&f.health>0){
            f.broken=true;f.stagger=0;
            f.act(Act::Stun,past().remembers(4)?3.42f:1.84f);
            wave(f.p,0xfffe8562,4.84f,.5f);
        }
        dream.wall=false;cue("break");shots.clear();run.dangers.clear();
        message(L"王印破裂    ·    靠近重击",1.8f);
    }
}
void Game::dreamTouch(const Impression& hit,int swallowed){
    if(!dream.puzzle()||!borrow.on()||hit.id!=land())return;
    auto gate=impressionGate();
    const bool white=gate.on(hit.at),gold=gate.across(hit.at),touched=hit.includes(gate.target,.31f);
    auto& stage=dream.part;
    const int was=stage;
    bool done=false;
    switch(land()){
    case 1:
        if(!stage&&white&&touched&&!hit.heavy)stage=1;
        else if(stage&&white&&hit.heavy&&hit.includes(gate.foot))done=true;
        break;
    case 2:
        if(!stage&&!hit.heavy&&white&&touched&&length(hit.at-gate.target)>=5.35f){
            stage=1;dream.breath=0;
        }else if(stage&&white&&hit.heavy&&swallowed)done=true;
        break;
    case 3:
        if(!stage&&!hit.heavy&&gold&&gate.on(dream.crossing))stage=1;
        else if(stage&&hit.heavy&&gold&&hit.includes(gate.foot))done=true;
        break;
    case 4:
        if(!hit.echo&&white&&!hit.heavy)stage=1;
        else if(hit.echo&&white&&stage&&!hit.heavy){
            done=gate.across(hero.p);
            if(!done){stage=0;message(L"晚了半拍    ·    轻击后立刻按翻滚",1.52f);}
        }
        break;
    case 5:
        if(!hit.heavy&&white&&touched){
            borrow.heat=std::min(2,borrow.heat+1);cue("pawl");
            wave(gate.target,0xfffcab64,1.6f,.3f);
        }else if(hit.heavy&&gold&&hit.form.width>4.8f&&gate.on(hero.p))done=true;
        break;
    case 6:
        if(!hit.echo&&hit.heavy&&gold&&borrow.paired&&gate.on(borrow.post))stage=1;
        else if(hit.echo&&hit.heavy&&white&&stage)done=true;
        break;
    case 7:
        if(hit.heavy&&gold){
            if(!hit.echo&&gate.on(hero.p))stage=1;
            else if(hit.echo&&stage&&++stage==4){
                done=!gate.on(hero.p);
                if(!done){stage=0;message(L"星落得太快    ·    重击一出手便往外走",1.7f);}
            }
        }
        break;
    case 8:
        if(hit.heavy&&white&&hit.form.width>1.98f&&touched)done=true;
        break;
    }
    if(done)nextLock();
    else if(stage>was){cue("pickup");wave(gate.foot,0xff70efdd,1.76f,.41f);}
}
}
