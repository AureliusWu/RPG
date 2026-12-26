#include "CardLayout.h"

namespace tide {
V3 billPoint(const Reach& area,int i){
    int x0=0,x1=0,z0=0,z1=0;
    for(auto& p:area.ports){
        x0=std::min(x0,p.x);x1=std::max(x1,p.x);z0=std::min(z0,p.z);z1=std::max(z1,p.z);
    }
    const float delta=std::min({208.f,736.f/std::max(1,x1-x0),480.f/std::max(1,z1-z0)});
    const auto& b=area.ports[i];
    return {534+(b.x-(x0+x1)*.5f)*delta,0,462+(b.z-(z0+z1)*.5f)*delta};
}
void Game::openPassage(){enter(Mode::Passage);cursor=save.bells.place+1;cue("click");}
void Game::ledgerOffer(int passengerId){
    if(passengerId<0||passengerId>=6)return;
    echo.dialog=passengerId;
    int who=passengerId%3;
    if(!save.bells.vows[who]){save.bells.vows[who]=1;dirty=true;}
    enter(Mode::Letter);cue("shrine");
}
void Game::finishLetter(int who){
    auto& book=save.bells;
    if(book.answered(who)||book.vows[who]<2)return;
    int found=0;
    for(int d=0;d<=maxDistrict;d++)if(book.opened(d)){
        auto& map=reach(d);
        for(int j=0;j<int(map.ports.size());++j)
            if(map.ports[j].job==Job::Mate&&map.ports[j].score%3==who&&book.maps[d].cleared(j))++found;
    }
    if(found!=2)return;
    book.gifts|=mark(10+who);grant((360+60*book.stories())*save.cycle);
    message(book.vows[who]==2?L"一封回信   ·   终战时，岸上的灯会为你恢复生命":L"一封回信   ·   终战时，随船的旅人会替你还击",4.2f);
    cue("level");
}
void Game::chooseLetter(int choice){
    int id=echo.dialog%3;
    if(id<0||id>2||!below()||pier()<0)return;
    auto& book=save.bells;
    if(book.vows[id]==1&&choice<2){
        book.vows[id]=2+choice;dirty=true;
        message(choice?L"旅人登船   ·   前往另一处约定地点取回信":L"旅人留岸   ·   一条闸桥提前开放。去另一处地点取回信",4.15f);
    }
    if(book.vows[id]>=2&&reachMap().ports[pier()].job==Job::Mate&&!sheet().cleared(pier())){
        auto notice=msg;
        pierClear(pier());
        message(notice,4.f);cue("pickup");
        finishLetter(id);
    }
    enter(Mode::Run);
}
void Game::openLedger(){
    if(!below())return;
    enter(Mode::Ledger);cursor=save.bells.craft?2+save.bells.craft:0;
}
int Game::bellRows()const{
    if(mode==Mode::Waybill)return int(reachMap().ports.size());
    if(mode==Mode::Passage)return maxDistrict+2+(save.bells.finish?1:0);
    if(mode==Mode::Letter)return save.bells.vows[echo.dialog%3]>=2?1:3;
    if(mode==Mode::Station)return 3;
    if(mode==Mode::Ledger)return 11;
    if(mode==Mode::Dusk)return 4;
    return 2;
}
int Game::bellHit(float x,float y)const{
    if(mode==Mode::Waybill){
        for(int i=0;i<rows();i++){
            V3 q=billPoint(reachMap(),i);
            if(std::abs(x-q.x)<=60&&std::abs(y-q.z)<45)return i;
        }
        return -1;
    }
    if(mode==Mode::Ledger){
        if(x<140||x>722||y<185||y>=185+11*53)return -1;
        return int((y-185)/53);
    }
    if(mode==Mode::Passage){
        if(x<170||x>=1430||y<204||y>=744)return -1;
        int item=int((y-204)/60)+(x>=800?9:0);
        return item<rows()?item:-1;
    }
    float left=cardLeft(mode);
    if(x<left||x>left+cardWidth||y<cardTop||y>=cardTop+rowSpacing(mode)*rows())return -1;
    return int((y-cardTop)/rowSpacing(mode));
}
void Game::bellMenu(Input in){
    if(mode==Mode::Passage&&(in.heavy||(in.click&&in.x>=518&&in.x<1082&&in.y>=743&&in.y<797))){
        enter(Mode::Timetable);cue("click");return;
    }
    if(mode==Mode::Waybill&&in.armory){openLedger();cue("click");return;}
    if(mode==Mode::Ledger&&(in.back||in.armory||in.journal)){
        enter(Mode::Waybill);cursor=bellGoal();return;
    }
    bool back=in.back||(mode==Mode::Waybill&&in.journal);
    if(back&&mode!=Mode::Dusk){enter(Mode::Run);cue("click");return;}
    int before=cursor,h=bellHit(in.x,in.y);
    if((in.mouseMoved||in.click||(mode==Mode::Waybill&&in.rightClick))&&h>=0)cursor=h;
    if(mode==Mode::Waybill){
        if(in.heavy){
            if(!in.rightClick||h>=0)followLights(cursor);
            return;
        }
        const auto& r=reachMap();
        int x=int(in.right)-int(in.left),z=int(in.down)-int(in.up);
        if(x||z){
            float best=1.e7f;int pick=cursor;
            for(int i=0;i<rows();i++){
                int dx=r.ports[i].x-r.ports[cursor].x,dz=r.ports[i].z-r.ports[cursor].z;
                int forward=dx*x+dz*z;
                if(forward<=0)continue;
                float rank=float(forward+std::abs(x*dz-z*dx)*5);
                if(rank<best){best=rank;pick=i;}
            }
            cursor=pick;
        }
    }else{
        if(in.up)cursor=(cursor+rows()-1)%rows();
        if(in.down)cursor=(cursor+1)%rows();
        if(mode==Mode::Passage&&(in.left||in.right)){
            if(cursor>=9)cursor-=9;
            else if(cursor+9<rows())cursor+=9;
        }
    }
    if(before!=cursor)cue("click");
    if(!(in.accept||in.use||(in.click&&h>=0)))return;
    cue("click");
    if(mode==Mode::Wake){
        if(cursor==0)sailTo(save.bells.last);
        else enter(Mode::Run);
    }else if(mode==Mode::Passage){
        if(!cursor)embark(1,Harbour);
        else if(cursor==maxDistrict+2&&save.bells.finish)openWatch();
        else if(save.bells.opened(cursor-1))sailTo(cursor-1);
        else cue("warning");
    }else if(mode==Mode::Waybill){
        if(echo.active<0&&reachMap().ports[cursor].refuge()&&(sheet().seen&mark(cursor))){
            sheet().rest=cursor;reset(false);cue("shrine");return;
        }
        echo.pin=echo.pin==cursor?-1:cursor;
        enter(Mode::Run);
    }else if(mode==Mode::Letter)chooseLetter(cursor);
    else if(mode==Mode::Station){
        int target=cursor==0?Zenith:cursor==1?LookingGlass:HiddenPort;
        if(target==save.bells.place||!save.bells.defeated(12))sailTo(12);
        else if(!checkLine(target))sailTo(target);
    }else if(mode==Mode::Coda)beginFarewell(cursor+1);
    else if(mode==Mode::Dusk){
        if(cursor==0)reset(false);
        else if(cursor==1)embark(1,Harbour);
        else if(cursor==3)openWatch();
        else enter(Mode::Cycle);
    }else if(mode==Mode::Ledger){
        if(cursor<3){
            auto& ports=reachMap().ports;
            for(int i=0;i<int(ports.size());i++)if(ports[i].job==Job::Mate&&ports[i].score%3==cursor){
                echo.pin=i;enter(Mode::Run);cue("seal");return;
            }
            cue("warning");
        }else if(save.bells.post&mark(cursor-3)){
            save.bells.craft=save.bells.craft==cursor-2?0:cursor-2;
            flasks=std::min(flasks,maxFlasks());
            dirty=true;cue("seal");
        }else cue("warning");
    }else if(mode==Mode::Postcard){
        if(cursor==1&&mailOpen()&&(save.bells.post&mark(land()-1)))offerCrossing(Crossings+land()-1);
        else if(cursor==0&&frontier())readPostcard(land()-1);
        else enter(Mode::Run);
    }
}
}
