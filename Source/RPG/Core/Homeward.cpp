#include "Tide.h"

namespace tide {
namespace {
using W=std::wstring;
bool onPlanks(V3 p){
    if(p.z>13.6f||p.z< -15.9f||std::abs(p.x)>7.7f-.48f*std::max(0.f,std::abs(p.z)-10.f))return false;
    for(int i=1;i<=SeaCount;i++){
        V3 q=p-workbench(i);
        if(std::abs(q.x)<1.38f&&q.z<.86f&&q.z>-1.77f)return false;
        if(std::abs(q.x)<1.96f&&q.z<=-1.77f&&q.z>-2.49f)return false;
    }
    return true;
}
}
int Game::homeRows()const{
    return mode==Mode::Manifest?SeaCount:mode==Mode::Order?2:mode==Mode::Cabinet?4:1;
}
int Game::homeHit(float x,float y)const{
    if(mode==Mode::Manifest){
        if(x<221||x>1379||y<206||y>=206+4*127)return -1;
        int col=x>=814?1:0;
        if(x>786&&x<814)return -1;
        int line=int(y-206)/127;
        return y-206-line*127<114?2*line+col:-1;
    }
    if(mode==Mode::Cabinet&&x>=864&&x<=1470&&y>=527&&y<527+4*62)
        return int(y-527)/62;
    if(mode==Mode::Order&&x>=489&&x<=1111&&y>=505&&y<505+2*74)
        return int(y-505)/74;
    if(mode==Mode::Deck){
        if(x>=1150&&x<=1544&&y>=45&&y<=280)return 1;
        if(x>=52&&x<=348&&y>=792&&y<=864)return 2;
        if(houseboat.nearby()&&x>=520&&x<=1080&&y>=730&&y<=818)return 0;
    }
    return -1;
}
void Game::boardHome(){
    if(save.seals!=3||mode!=Mode::Rest)return;
    houseboat={};houseboat.lastRow=cursor;
    msgTime=0;enter(Mode::Deck);cue("reeve");
}
bool Game::canOrder()const{
    const int i=houseboat.station;
    return save.seals==3&&canFrame(i,save.trip)&&!save.house.tuned(i)&&
        (!save.house.built(i)||save.trip.owns(i));
}
int Game::orderCost()const{
    const int id=houseboat.station;
    return save.house.built(id)?cabin(id).refit:cabin(id).price;
}
void Game::invite(int id){
    if(id&&!save.house.built(id))return;
    pet={};save.house.friendId=id;dirty=true;
    cue(id?"seal":"click");
    message(id?W(L"随行    ·    ")+cabin(id).pet:L"留在船上休息");
}
void Game::homeUpdate(float dt,Input in){
    auto& a=houseboat;
    auto& rooms=save.house;
    int h=homeHit(in.x,in.y);
    auto deck=[&](){enter(Mode::Deck);cue("click");};
    auto chartRoom=[&](int index){enter(Mode::Manifest);cursor=std::max(index-1,0);cue("click");msgTime=0;};
    auto cabinet=[&](int i){
        a.station=i;enter(Mode::Cabinet);
        cursor=rooms.built(i)&&!canOrder()?1:0;
        cue("pawl");msgTime=0;
    };
    if(mode==Mode::Deck){
        if(in.back||in.roll||(in.click&&h==2)){
            enter(Mode::Rest);cursor=std::clamp(a.lastRow,0,rows()-1);
            msgTime=0;cue("click");dirty=true;return;
        }
        if(in.journal||in.help||(in.click&&h==1)){
            chartRoom(a.nearby()?a.nearby():a.station);return;
        }
        if(in.accept||in.use||(in.click&&h==0)){
            if(a.nearby())cabinet(a.nearby());
            else message(L"靠近亮着门牌的工作台，或打开舱图");
            return;
        }
        if(in.heavy){
            if(!save.trip.music){message(L"配乐已关闭。离船后可在暂停页开启。");return;}
            // A shipboard gramophone. It never overrides a muted mixer and
            // the automatic score takes over when leaving the ship.
            constexpr int reel[]={score::Shore,score::Harbor,score::Spire,score::Swell,score::Duel,score::Watch};
            constexpr const wchar_t* labels[]={L"雾岸",L"退水的钟",L"悬城",L"穿浪",L"守门人",L"驮灯夜话"};
            static_assert(std::size(labels)==std::size(reel)&&std::size(reel)==score::Count-1);
            size_t index=0;
            while(index<std::size(reel)&&reel[index]!=(a.radio?a.radio:score::Shore))++index;
            index=(index+1)%std::size(reel);
            a.radio=reel[index];message(W(L"留声匣   /   ")+labels[index]);cue("click");
        }
        const float stride=length(in.move);
        a.speed=std::min(1.f,stride);
        if(stride>.02f){
            a.dir=in.move/stride;
            // Split long diagonals to prevent walking through the tables.
            int n=std::max(1,int(std::ceil(40*dt)));
            V3 step=a.dir*(a.speed*7.6f*dt/n);
            V3 before=a.p;
            while(n--){
                V3 to=a.p+V3{step.x,0,0};
                if(onPlanks(to))a.p=to;
                to=a.p+V3{0,0,step.z};
                if(onPlanks(to))a.p=to;
            }
            a.stride+=length(a.p-before);
            if(a.stride>1.72f){a.stride-=1.72f;cue("step");}
            if(length(a.p-before)<.001f)a.speed=0;
        }
        a.eye+=(a.p+V3{0,0,-.95f}-a.eye)*(1-std::exp(-11.f*dt));
        save.seconds+=dt;worldTime+=dt;
        return;
    }
    bool okay=in.accept||in.use||(in.click&&h>=0);
    const int prior=cursor,n=homeRows();
    if((in.click||in.mouseMoved)&&h>=0)cursor=h;
    if(mode==Mode::Manifest){
        if(in.up||in.down)cursor=(cursor+(in.down?2:n-2))%n;
        if(in.left||in.right)cursor^=1;
        if(in.back||in.journal){deck();return;}
        if(okay){
            a.station=cursor+1;a.p=visiting(a.station);a.dir=unit(workbench(a.station)-a.p);
            a.eye=a.p+V3{0,0,-.95f};a.speed=0;deck();return;
        }
    }else{
        if(in.up)cursor=(cursor+n-1)%n;
        if(in.down)cursor=(cursor+1)%n;
    }
    if(cursor!=prior)cue("click");
    const int i=a.station;
    if(mode==Mode::Cabinet){
        if(in.back||(okay&&cursor==3)){msgTime=0;deck();return;}
        if(in.journal||(okay&&cursor==2)){chartRoom(i);return;}
        if(!okay)return;
        if(cursor==1){
            if(!rooms.built(i)){message(L"先修好这间船舱");return;}
            invite(rooms.friendId==i?0:i);return;
        }
        if(rooms.tuned(i))message(L"已用旅人的回礼完成精制");
        else if(!canFrame(i,save.trip))message(W(L"八海航图开放「")+legend(i).name+L"」后可修建");
        else if(!canOrder())message(W(L"先在岸上答复《")+legend(i).tale+L"》");
        else if(save.purse<orderCost())message(L"还差 "+std::to_wstring(orderCost()-save.purse)+L" 余烬");
        else{enter(Mode::Order);msgTime=0;cue("click");}
        return;
    }
    if(in.back||(okay&&cursor==0)){cabinet(i);cursor=0;return;}
    if(!okay||cursor!=1)return;
    const int price=orderCost();
    if(!canOrder()||price>save.purse){cabinet(i);message(L"材料尚未备齐");return;}
    bool tune=rooms.built(i);
    save.purse-=price;
    if(tune)rooms.brass|=mark(i-1);else rooms.berths|=mark(i-1);
    dirty=true;cabinet(i);cursor=1;cue("level");
    if(!tune&&!rooms.friendId)invite(i);
    else message(tune?W(cabin(i).pet)+L"   ·   已精制":W(cabin(i).room)+L"   ·   已建成");
}
}
