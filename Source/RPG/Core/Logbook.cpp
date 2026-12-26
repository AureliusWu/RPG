#include "Tide.h"
#include <sstream>
#include <iomanip>

namespace tide {
std::string Game::serialize()const{
    std::ostringstream s;
    s<<std::setprecision(12)<<"ASH5 "<<save.cycle<<' '<<save.seals<<' '<<save.choice<<' '<<save.checkpoint<<' '<<save.purse<<' '<<save.lost
      <<' '<<save.deaths<<' '<<save.loot<<' '<<save.kills<<' '<<save.stats[0]<<' '<<save.stats[1]<<' '<<save.stats[2]
      <<' '<<save.grave.x<<' '<<save.grave.z<<' '<<save.seconds<<' '<<save.won<<' '<<volume
      <<' '<<save.vow<<' '<<save.unlocked<<' '<<save.ivory<<' '<<save.quest<<' '<<save.weapon;
    const auto& trip=save.trip;
    s<<' '<<trip.sea<<' '<<trip.graveSea<<' '<<trip.charm<<' '<<trip.gentle<<' '<<trip.tracker<<' '<<trip.music<<' '<<trip.aftermath;
    for(const auto& book:trip.islands)s<<' '<<book.cleared<<' '<<book.seen<<' '<<book.camp<<' '<<book.request;
    if(trip.steady)s<<" STEADY";
    s<<" END";
    return s.str();
}
bool Game::restore(const std::string& data){
    std::istringstream s(data);std::string tag;Profile p;float vol=0;
    if(!(s>>tag>>p.cycle>>p.seals>>p.choice>>p.checkpoint>>p.purse>>p.lost>>p.deaths>>p.loot>>p.kills
        >>p.stats[0]>>p.stats[1]>>p.stats[2]>>p.grave.x>>p.grave.z>>p.seconds>>p.won>>vol)||(tag!="ASH3"&&tag!="ASH4"&&tag!="ASH5"))return false;
    if(!(s>>p.vow>>p.unlocked>>p.ivory))return false;
    if(tag!="ASH3"&&!(s>>p.quest>>p.weapon))return false;
    auto& trip=p.trip;
    if(tag=="ASH5"){
        if(!(s>>trip.sea>>trip.graveSea>>trip.charm>>trip.gentle>>trip.tracker>>trip.music>>trip.aftermath))return false;
        for(auto& book:trip.islands){
            if(!(s>>book.cleared>>book.seen>>book.camp>>book.request))return false;
            if((book.cleared|book.seen)>=mark(SiteCount)||!sanctuary(book.camp)||!book.allows(book.camp)
              ||book.request<0||book.request>3||(book.request>=2&&book.errands()!=3))return false;
            if((book.cleared&(mark(Harbour)|mark(Oasis)|mark(Summit)))||(book.cleared&~book.seen))return false;
            if(!(book.seen&mark(Harbour))||!(book.seen&mark(book.camp))||(book.won()&&!(book.seen&mark(Summit))))return false;
            if(p.seals!=3&&(book.seen!=mark(Harbour)||book.request))return false;
            for(int i=0;i<SiteCount;i++)if((book.seen&mark(i))&&!book.allows(i))return false;
        }
        std::string end;
        if(!(s>>end))return false;
        if(end=="STEADY"){
            trip.steady=true;
            if(!(s>>end))return false;
        }
        if(end!="END"||(s>>end))return false;
        if(!trip.unlocked(trip.sea)||!trip.unlocked(trip.graveSea)||!trip.owns(trip.charm))return false;
        if((trip.sea||trip.graveSea||trip.lamps())&&p.seals!=3)return false;
        if((p.won&&(trip.sea||trip.lamps()!=SeaCount))||(trip.aftermath&&trip.lamps()!=SeaCount))return false;
        if(trip.sea&&(p.quest==2||!(p.choice&3)||!(p.choice&12)))return false;
        for(int i=1;i<=SeaCount;i++){
            const auto& book=trip.islands[i-1];
            if(!trip.unlocked(i)&&(book.seen!=mark(Harbour)||book.request))return false;
        }
    }else if(p.won){
        // An old clear resumes at the north lamp. Never alter the legacy file.
        p.won=false;p.checkpoint=1;
    }
    if(!std::isfinite(p.seconds)||!std::isfinite(p.grave.x)||!std::isfinite(p.grave.z)||!std::isfinite(vol))return false;
    if(trip.graveSea){
        if(!chart(trip.graveSea).walkable(p.grave,trip.islands[trip.graveSea-1]))return false;
    }else if(std::abs(p.grave.x)>32||std::abs(p.grave.z)>40)return false;
    if(p.weapon<0||p.weapon>2||(p.weapon&&!(p.weapon&p.seals))||
        p.quest<0||p.quest>4||(p.quest>1&&p.seals==0))return false;
    if(p.cycle<1||p.cycle>10000||p.seals<0||p.seals>3||p.checkpoint<0||p.checkpoint>1||
        (p.checkpoint&&p.seals!=3)||p.purse<0||p.lost<0||p.seconds<0||vol<0||vol>1)return false;
    if(p.choice<0||p.choice>15||(p.choice&3)==3||(p.choice&12)==12||
        ((p.choice&3)&&!(p.seals&1))||((p.choice&12)&&!(p.seals&2))||p.loot<0||p.loot>7||
        p.deaths<0||p.kills<0||p.deaths>100000000||p.kills>100000000||p.seconds>1.e9||(p.won&&p.seals!=3)||(p.ivory&&!p.unlocked)||
        p.purse>100000000||p.lost>100000000)return false;
    for(int v:p.stats)if(v<0||v>8)return false;
    save=p;volume=vol;hasSave=true;return true;
}
}
