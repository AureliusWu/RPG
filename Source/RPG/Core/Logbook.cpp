#include "Tide.h"
#include <sstream>
#include <iomanip>

namespace tide {
std::string Game::serialize()const{
    if(practicing())return school.bookmark->serialize();
    if(riding()){
        Game base=*train.ground;
        base.save.tickets=save.tickets;base.save.seconds=save.seconds;base.save.purse=save.purse;
        return base.serialize();
    }
    if(dreaming()){
        Game morning=*dream.coast;
        morning.save.past=save.past;morning.save.seconds=save.seconds;
        return morning.serialize();
    }
    if(watching()){
        Game ashore=*watch.home;
        ashore.save.vigil=save.vigil;ashore.save.seconds=save.seconds;
        return ashore.serialize();
    }
    std::ostringstream s;
    s<<std::setprecision(12)<<"ASH14 "<<save.cycle<<' '<<save.seals<<' '<<save.choice<<' '<<save.checkpoint<<' '<<save.purse<<' '<<save.lost
      <<' '<<save.deaths<<' '<<save.loot<<' '<<save.kills<<' '<<save.stats[0]<<' '<<save.stats[1]<<' '<<save.stats[2]
      <<' '<<save.grave.x<<' '<<save.grave.z<<' '<<save.seconds<<' '<<save.won<<' '<<volume
      <<' '<<save.vow<<' '<<save.unlocked<<' '<<save.ivory<<' '<<save.quest<<' '<<save.weapon;
    const auto& trip=save.trip;
    s<<' '<<trip.sea<<' '<<trip.graveSea<<' '<<trip.charm<<' '<<trip.gentle<<' '<<trip.tracker<<' '<<trip.music<<' '<<trip.aftermath;
    for(const auto& book:trip.islands)s<<' '<<book.cleared<<' '<<book.seen<<' '<<book.camp<<' '<<book.request;
    if(trip.steady)s<<" STEADY";
    const auto& b=save.bells;
    s<<" BELLS "<<b.place<<' '<<b.last<<' '<<b.ashes<<' '<<b.discovered<<' '<<b.gifts<<' '<<b.post<<' '<<b.finish<<' '<<b.craft;
    for(int v:b.vows)s<<' '<<v;
    for(const auto& page:b.maps)s<<' '<<page.done<<' '<<page.seen<<' '<<page.rest<<' '<<page.high;
    s<<" AUDIO "<<musicVolume<<' '<<effectsVolume<<" KEYS";
    // The base KEYS block keeps its ASH6 shape. New input IDs are appended.
    for(int i=0;i<14;++i)s<<' '<<keys[i];
    for(int i=0;i<10;++i)s<<' '<<pads[i];
    s<<" KEEL "<<save.charts.rig<<' '<<save.charts.pennant<<' '<<save.charts.wrecks;
    for(int i=0;i<CourseCount;i++)s<<' '<<save.charts.log[i]<<' '<<save.charts.upgrades[i];
    s<<" VAULT "<<save.scraps.inside<<' '<<save.scraps.ashes<<' '<<save.scraps.rune;
    for(auto& x:save.scraps.vaults)s<<' '<<x.done<<' '<<x.camp;
    s<<" WATCH "<<save.vigil.light;
    for(int t:save.vigil.times)s<<' '<<t;
    for(int t:save.vigil.harsh)s<<' '<<t;
    s<<" EDGE "<<save.reserve<<' '<<keys.back()<<' '<<pads.back();
    s<<" HOME "<<save.house.berths<<' '<<save.house.brass<<' '<<save.house.friendId;
    s<<" FORM "<<save.aspect<<" TALES";
    for(auto& page:save.past)s<<' '<<page.visited<<' '<<page.camp<<' '<<page.decree;
    const auto& tickets=save.tickets;
    s<<" RAIL "<<tickets.pending<<' '<<tickets.through<<' '<<tickets.benefit<<' '<<tickets.mishaps;
    for(auto& stub:tickets.lines)s<<' '<<stub.progress<<' '<<stub.punched<<' '<<stub.carrying;
    s<<" END";
    return s.str();
}
bool Game::restore(const std::string& data){
    float music=.75f,sfx=1.f;
    Game defaults;
    auto buttons=defaults.keys;
    auto controller=defaults.pads;
    std::istringstream s(data.starts_with("\xEF\xBB\xBF")?data.substr(3):data);std::string tag;Profile p;float vol=0;
    if(!(s>>tag>>p.cycle>>p.seals>>p.choice>>p.checkpoint>>p.purse>>p.lost>>p.deaths>>p.loot>>p.kills
        >>p.stats[0]>>p.stats[1]>>p.stats[2]>>p.grave.x>>p.grave.z>>p.seconds>>p.won>>vol))return false;
    // Match the whole token. Do not accept unknown versions or trailing letters.
    const int rev=tag=="ASH14"?14:tag=="ASH13"?13:tag=="ASH12"?12:tag=="ASH11"?11:tag=="ASH10"?10:tag.size()==4&&tag.starts_with("ASH")&&tag[3]>='3'&&tag[3]<='9'?tag[3]-'0':0;
    if(!rev)return false;
    if(!(s>>p.vow>>p.unlocked>>p.ivory))return false;
    if(rev>=4&&!(s>>p.quest>>p.weapon))return false;
    auto& trip=p.trip;
    if(rev>=5){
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
        if(rev>=6){
            auto& b=p.bells;
            if(end!="BELLS"||!(s>>b.place>>b.last>>b.ashes>>b.discovered>>b.gifts>>b.post>>b.finish>>b.craft))return false;
            if(b.place< -1||b.place>maxDistrict||b.last<0||b.last>maxDistrict||b.ashes< -1||b.ashes>maxDistrict||
               b.discovered>=mark(maxDistrict+1)||b.gifts>=mark(20)||b.post>=mark(8)||b.finish<0||b.finish>2||
               b.craft<0||b.craft>8||(b.craft>0&&!(b.post&mark(b.craft-1))))return false;
            if(b.place>=0&&(!b.opened(b.place)||trip.sea||p.won))return false;
            if(b.ashes>=0&&(!b.opened(b.ashes)||trip.graveSea))return false;
            if(b.discovered&&(!b.opened(0)||!b.opened(b.last)||!trip.aftermath))return false;
            for(int& v:b.vows)if(!(s>>v)||v<0||v>3)return false;
            for(int i=0;i<ReachCount;++i){
                auto& page=b.maps[i];
                if(!(s>>page.done>>page.seen>>page.rest>>page.high))return false;
                if(!b.opened(i)){
                    if(page.done||page.seen!=1||page.rest!=0)return false;
                    continue;
                }
                const auto& ports=reach(i).ports;
                if(page.seen>=mark(int(ports.size()))||page.done&~page.seen||!(page.seen&1)||
                   page.rest<0||page.rest>=int(ports.size())||!ports[page.rest].refuge()||!(page.seen&mark(page.rest)))return false;
            }
            if(!(s>>end>>music>>sfx)||end!="AUDIO"||!std::isfinite(music)||!std::isfinite(sfx)||music<0||music>1||sfx<0||sfx>1)return false;
            if(!(s>>end)||end!="KEYS")return false;
            auto bindings=[&](auto& list,int limit){
                unsigned assigned=0;
                for(size_t i=0;i<list.size()-1;i++){
                    auto& k=list[i];
                    if(!(s>>k)||k<0||k>=limit||(assigned&mark(k)))return false;
                    assigned|=mark(k);
                }
                return true;
            };
            if(!bindings(buttons,29)||!bindings(controller,rev>=10?11:10)||!(s>>end))return false;
            if(rev<10){
                // F may already be in use. Preserve every mapping from the old slot.
                for(int k=0;k<29;++k){
                    const int next=(5+k)%29;
                    if(std::find(buttons.begin(),buttons.end()-1,next)==buttons.end()-1){
                        buttons.back()=next;break;
                    }
                }
            }
            if(rev>=7){
                auto& routes=p.charts;
                if(end!="KEEL"||!(s>>routes.rig>>routes.pennant>>routes.wrecks)||
                   routes.rig<0||routes.rig>2||routes.pennant<0||routes.pennant>SeaCount||
                   routes.wrecks<0||routes.wrecks>100000000)return false;
                for(int i=0;i<CourseCount;i++){
                    int& next=routes.log[i];auto& goods=routes.upgrades[i];
                    if(!(s>>next>>goods)||next<0||next>int(course(i).legs.size())||goods>=mark(6))return false;
                    if(next&&!(i<Crossings?b.defeated(course(i).pier):bool(b.post&mark(i-Crossings))))return false;
                    unsigned first=goods&7u,last=goods&56u;
                    if((first&(first-1))||(last&(last-1)))return false;
                    if((next<2&&first)||(next<4&&last)||(next>2&&!first)||(next>4&&!last))return false;
                }
                if(routes.pennant&&!routes.finished(Crossings+routes.pennant-1))return false;
                if(!(s>>end))return false;
                if(rev>=8){
                    auto& ruins=p.scraps;
                    if(end!="VAULT"||!(s>>ruins.inside>>ruins.ashes>>ruins.rune))return false;
                    if(ruins.inside<0||ruins.inside>SeaCount||ruins.ashes<0||ruins.ashes>SeaCount)return false;
                    if(ruins.inside&&(ruins.inside!=trip.sea||trip.islands[ruins.inside-1].camp!=Oasis))return false;
                    if(ruins.ashes&&(ruins.ashes!=trip.graveSea||b.ashes!=-1))return false;
                    for(int i=1;i<=SeaCount;i++){
                        auto& page=ruins.vaults[i-1];
                        const auto& map=grotto(i);
                        if(!(s>>page.done>>page.camp)||!(page.done&1)||page.done>=mark(map.last()+1)||
                           page.camp<0||page.camp>map.last()||!map.rooms[page.camp].camp()||!page.cleared(page.camp))return false;
                        if((page.done!=1||i==ruins.inside||i==ruins.ashes)&&!(trip.islands[i-1].seen&mark(Oasis)))return false;
                        for(int j=1;j<=map.last();++j)
                            if(page.cleared(j)&&map.towards(0,j,page.done)<0)return false;
                        if(map.won(page.done)&&(page.done&map.keyMask())!=map.keyMask())return false;
                    }
                    if(!ruins.unlocked(ruins.rune)||!(s>>end))return false;
                    if(rev>=9){
                        auto& ledger=p.vigil;
                        if(end!="WATCH"||!(s>>ledger.light))return false;
                        for(int& t:ledger.times)if(!(s>>t))return false;
                        for(int& t:ledger.harsh)if(!(s>>t))return false;
                        if(!ledger.valid()||(ledger.complete()&&!b.finish)||!(s>>end))return false;
                    }
                }
            }
        }
        if(rev>=6){
            auto& journey=p.bells;
            if((journey.post&&!journey.defeated(Breakwater))||(journey.finish&&!journey.defeated(Zenith)))return false;
            for(int i=0;i<3;i++)if(journey.answered(i)&&journey.vows[i]<2)return false;
        }
        if(rev>=10){
            if(end!="EDGE"||!(s>>p.reserve>>buttons.back()>>controller.back()>>end))return false;
            if(p.reserve< -1||p.reserve>4||p.reserve==p.weapon||(p.reserve>=0&&!p.ownsArm(p.reserve)))return false;
            if(buttons.back()<0||buttons.back()>=29||controller.back()<0||controller.back()>=11)return false;
            if(std::count(buttons.begin(),buttons.end(),buttons.back())!=1||
               std::count(controller.begin(),controller.end(),controller.back())!=1)return false;
        }
        if(rev>=11){
            auto& a=p.house;
            if(end!="HOME"||!(s>>a.berths>>a.brass>>a.friendId>>end)||!a.valid(trip,p.seals))return false;
        }
        if(rev>=12&&(end!="FORM"||!(s>>p.aspect>>end)||!p.ownsAspect(p.aspect)))return false;
        if(rev>=13){
            if(end!="TALES")return false;
            for(int i=0;i<SeaCount;i++){
                auto& page=p.past[i];
                if(!(s>>page.visited>>page.camp>>page.decree)||!page.valid(trip.islands[i]))return false;
            }
            if(!(s>>end))return false;
        }
        if(rev>=14){
            auto& tickets=p.tickets;
            if(end!="RAIL"||!(s>>tickets.pending>>tickets.through>>tickets.benefit>>tickets.mishaps))return false;
            for(auto& stub:tickets.lines)if(!(s>>stub.progress>>stub.punched>>stub.carrying))return false;
            if(!tickets.valid(p.bells)||!(s>>end))return false;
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
    if(p.scraps.ashes){
        if(grotto(p.scraps.ashes).nearRoom(p.grave)<0)return false;
    }else if(p.bells.ashes>=0){
        if(reach(p.bells.ashes).locate(p.grave)<0)return false;
    }else if(trip.graveSea){
        if(!chart(trip.graveSea).walkable(p.grave,trip.islands[trip.graveSea-1]))return false;
    }else if(std::abs(p.grave.x)>32||std::abs(p.grave.z)>40)return false;
    if(!p.ownsArm(p.weapon)||
        p.quest<0||p.quest>4||(p.quest>1&&p.seals==0))return false;
    if(p.cycle<1||p.cycle>10000||p.seals<0||p.seals>3||p.checkpoint<0||p.checkpoint>1||
        (p.checkpoint&&p.seals!=3)||p.purse<0||p.lost<0||p.seconds<0||vol<0||vol>1)return false;
    if(p.choice<0||p.choice>15||(p.choice&3)==3||(p.choice&12)==12||
        ((p.choice&3)&&!(p.seals&1))||((p.choice&12)&&!(p.seals&2))||p.loot<0||p.loot>7||
        p.deaths<0||p.kills<0||p.deaths>100000000||p.kills>100000000||p.seconds>1.e9||(p.won&&p.seals!=3)||(p.ivory&&!p.unlocked)||
        p.purse>100000000||p.lost>100000000)return false;
    for(int v:p.stats)if(v<0||v>8)return false;
    save=p;volume=vol;musicVolume=music;effectsVolume=sfx;keys=buttons;pads=controller;
    hasSave=true;return true;
}
}
