#include "Tide.h"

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
    echo.dialog=passengerId;
    if(!save.bells.vows[passengerId]){save.bells.vows[passengerId]=1;dirty=true;}
    enter(Mode::Letter);cue("shrine");
}
void Game::chooseLetter(int choice){
    int id=echo.dialog;
    if(id<0||id>2)return;
    auto& book=save.bells;
    if(book.vows[id]==1&&choice<2){
        book.vows[id]=2+choice;
        grant(180*save.cycle);
        if(below()&&pier()>=0&&reachMap().ports[pier()].job==Job::Mate)pierClear(pier());
        cue("pickup");
        message(choice?L"紫焰随船   ·   旅人记住了你的承诺":L"青灯留岸   ·   旅人记住了你的承诺",3.5f);
    }
    enter(Mode::Run);
}
int Game::bellRows()const{
    if(mode==Mode::Waybill)return int(reachMap().ports.size());
    if(mode==Mode::Passage)return maxDistrict+2;
    if(mode==Mode::Letter)return save.bells.vows[echo.dialog]>=2?1:3;
    if(mode==Mode::Dusk)return 3;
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
    if(mode==Mode::Passage){
        if(x<170||x>=1430||y<204||y>=744)return -1;
        int item=int((y-204)/60)+(x>=800?9:0);
        return item<rows()?item:-1;
    }
    if(x<410||x>1190||y<490||y>=490+86*rows())return -1;
    return int((y-490)/86);
}
void Game::bellMenu(Input in){
    bool back=in.back||(mode==Mode::Waybill&&in.journal);
    if(back&&mode!=Mode::Dusk&&mode!=Mode::Coda){enter(Mode::Run);cue("click");return;}
    int before=cursor,h=bellHit(in.x,in.y);
    if((in.mouseMoved||in.click)&&h>=0)cursor=h;
    if(mode==Mode::Waybill){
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
        else if(save.bells.opened(cursor-1))sailTo(cursor-1);
        else cue("warning");
    }else if(mode==Mode::Waybill){
        if(echo.active<0&&reachMap().ports[cursor].refuge()&&(sheet().seen&mark(cursor))){
            sheet().rest=cursor;reset(false);cue("shrine");return;
        }
        echo.pin=echo.pin==cursor?-1:cursor;
        enter(Mode::Run);
    }else if(mode==Mode::Letter)chooseLetter(cursor);
}
}
