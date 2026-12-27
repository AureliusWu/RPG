#include "VoyageIndex.h"

namespace tide {
namespace directory {
int progress(const Profile& p,int row){
    auto& b=p.bells;
    switch(row){
    case 0:return countBits(unsigned(p.seals));
    case 1:return p.trip.lamps();
    case 2:return p.won||p.trip.aftermath;
    case 3:case 4:{
        int total=0;
        for(int i=row==3?0:Belfry;i<=(row==3?Breakwater:Zenith-1);i++)total+=b.defeated(i);
        return total;
    }
    case 5:return b.finish!=0;
    case 6:return b.stories();
    case 7:return p.vigil.complete();
    default:return 0;
    }
}
int needed(int row){
    constexpr int required[]={2,SeaCount,1,Breakwater+1,Zenith-Belfry,1,3,Vigils};
    return required[row];
}
int suggest(const Profile& p,int sheet){
    if(sheet==0){
        for(int j=0;j<8;j++)if(progress(p,j)<needed(j))return j;
        return 5;
    }
    if(sheet==1){
        if(p.trip.sea>0&&p.trip.sea<=SeaCount)return p.trip.sea-1;
        for(int j=0;j<SeaCount;j++)if(p.trip.unlocked(j+1)&&!p.trip.islands[j].won())return j;
        for(int j=0;j<SeaCount;j++)if(p.trip.islands[j].request<2)return j;
        return 0;
    }
    if(p.tickets.pending>=0&&p.tickets.pending<RailLines)return p.tickets.pending;
    for(int j=0;j<RailLines;j++)
        if(p.bells.defeated(nightLine(j).pier)&&p.tickets.lines[j].parcels()<RailStops)return j;
    return 0;
}
}

bool Game::readDirectory(Input in){
    if((mode!=Mode::Title&&mode!=Mode::Pause)||!hasSave)return false;
    if(logSheet<0){
        if(!in.heavy&&!(in.click&&directory::toggle(mode==Mode::Title,in.x,in.y)))return false;
        logSheet=0;logRow=directory::suggest(save,logSheet);cue("click");
        return true;
    }
    if(in.back||in.use||in.accept||in.heavy||(in.click&&in.y>=782&&in.y<=857&&in.x>=1204&&in.x<=1514)){
        logSheet=-1;logRow=0;cue("click");return true;
    }
    int was=logSheet,prior=logRow;
    if(in.left||in.right)logSheet=(logSheet+(in.right?1:directory::Sheets-1))%directory::Sheets;
    if(in.click&&in.y>=76&&in.y<=147){
        for(int i=0;i<directory::Sheets;i++)if(in.x>=directory::tabX(i)&&in.x<directory::tabX(i)+277)logSheet=i;
    }
    int count=directory::rows(logSheet);
    if(was!=logSheet)logRow=directory::suggest(save,logSheet);
    else if(in.up||in.down)logRow=(logRow+(in.down?1:count-1))%count;
    else if((in.mouseMoved||in.click)&&in.x>=95&&in.x<=1010){
        for(int j=0;j<count;j++)if(std::abs(in.y-directory::centerY(j))<29)logRow=j;
    }
    if(was!=logSheet||prior!=logRow)cue("click");
    return true;
}
}
