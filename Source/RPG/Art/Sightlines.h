#pragma once
#include "../Core/Tide.h"

namespace tide {
// Render-only hints. They do not open the route, change a timer or affect
// the save. A different choice always wins over this look-ahead.
struct Destinations {
    int first=-1,second=-1;
    void offer(int active,int scenery){
        if(scenery<0||scenery>=SceneryCount||scenery==active||scenery==first)return;
        if(first<0)first=scenery;
        else if(second<0)second=scenery;
    }
};
inline Destinations sightlines(const Game& g){
    Destinations d;
    const int active=g.scenery();
    if(g.dreaming()){d.offer(active,g.land());return d;}
    if(g.mirrorHere())d.offer(active,DreamScenery+g.land()-1);
    if(g.aboard()){d.offer(active,g.shoreScene());return d;}
    if(g.mode==Mode::Rest&&g.save.seals==3)d.offer(active,HomeScenery);
    const auto& b=g.save.bells;
    auto district=[&](int id){if(id>=0&&id<ReachCount)d.offer(active,1+SeaCount+id);};
    auto sea=[&](int n){if(n>=0&&n<=SeaCount)d.offer(active,n);};
    auto sail=[&](int c){if(c>=0&&c<CourseCount)d.offer(active,WaterStage+c);};
    // A night train replaces the direct street entrance on its first trip.
    // This only chooses meshes. Ticket and boss checks stay in checkLine().
    auto approach=[&](int dest){
        int line=serviceTo(dest);
        if(line>=0&&!g.save.tickets.lines[line].arrived()){
            const auto& visit=b.maps[dest];
            if(!b.opened(dest)||(dest>=LookingGlass&&!visit.done&&visit.seen==1)){
                d.offer(active,RailScenery+line);return;
            }
        }
        district(dest);
    };
    if(g.riding()){
        district(g.train.route);district(b.place);return d;
    }
    if(g.mode==Mode::TrainDoor||g.mode==Mode::RailGuide){
        d.offer(active,RailScenery+g.train.line);
        district(g.train.route);return d;
    }
    if(g.mode==Mode::Timetable&&g.lineKnown(g.cursor))d.offer(active,RailScenery+g.cursor);
    if(g.watching()){
        if(g.mode==Mode::NightChart&&g.save.vigil.open(g.cursor))d.offer(active,WatchScenery+g.cursor);
        if(g.watch.chapter+1<Vigils)d.offer(active,WatchScenery+g.watch.chapter+1);
        district(b.place);
        return d;
    }
    if(g.mode==Mode::Dusk||(g.mode==Mode::Passage&&g.cursor==maxDistrict+2))
        d.offer(active,WatchScenery+std::min(g.save.vigil.complete(),Vigils-1));
    if(g.afloat()){
        if(g.below()){
            district(g.reachMap().next);
            district(b.place); // May still abandon the crossing.
        }else{
            sea(g.land());
            if(g.mailOpen())sea(g.land()%SeaCount+1);
        }
        return d;
    }
    if(g.mode==Mode::Charter)sail(g.boat.route);
    if(g.mode==Mode::Passage){
        if(g.cursor==0)sea(1);
        else if(b.opened(g.cursor-1))district(g.cursor-1);
    }
    if(g.mode==Mode::Atlas&&g.save.trip.unlocked(g.cursor))sea(g.cursor);
    if(g.below()){
        if(g.mode==Mode::Station){
            int wanted=g.cursor==0?Zenith:g.cursor==1?LookingGlass:HiddenPort;
            approach(wanted==b.place||!b.defeated(12)?12:wanted);
        }
        const bool central=b.place==12||b.place>=LookingGlass;
        if(central){
            if(b.place!=LookingGlass&&!g.save.tickets.lines[4].arrived())approach(LookingGlass);
            if(b.place!=HiddenPort&&g.save.tickets.lines[4].arrived()&&!g.save.tickets.lines[5].arrived())approach(HiddenPort);
            approach(Zenith);
        }else if(b.place!=Zenith&&serviceTo(g.reachMap().next)>=0)approach(g.reachMap().next);
        for(const Berth& berth:g.reachMap().ports){
            if(berth.job==Job::Slipway&&b.opened(berth.score)&&length(berth.pos()-g.hero.p)<19.f)
                district(berth.score);
        }
        if(b.place==Zenith){sea(1);sea(0);}
        else if(b.place==12){
            district(Zenith);
            district(!b.opened(LookingGlass)?LookingGlass:HiddenPort);
        }else if(b.place>=LookingGlass){district(Zenith);district(b.place==LookingGlass?HiddenPort:LookingGlass);}
        else{
            int c=crossingAt(b.place);
            if(c>=0&&!g.save.charts.finished(c))sail(c);
            approach(g.reachMap().next);
        }
        if(b.place==Breakwater||b.place==Belfry)sea(1);
        return d;
    }
    if(g.inVault()){
        sea(g.land());
        return d;
    }
    if(!g.frontier()){
        if(g.seaComplete()){sea(1);district(b.last);}
        else if(g.save.seals!=0){
            for(int i=1;i<=SeaCount;++i)if(!g.save.trip.islands[i-1].won())sea(i);
        }
        return d;
    }
    const int island=g.land();
    const int crypt=WaterStage+CourseCount+island-1;
    if(g.mode==Mode::VaultDoor||g.zone==Oasis)d.offer(active,crypt);
    if(g.save.trip.aftermath&&island==1)district(b.last);
    if(g.mailOpen()){
        if(g.zone==Harbour&&!g.save.charts.finished(Crossings+island-1))sail(Crossings+island-1);
        sea(island%SeaCount+1);
    }else{
        if(!g.save.scraps.unlocked(island)&&!g.log().won())d.offer(active,crypt);
        for(int i=1;i<=SeaCount;++i)if(!g.save.trip.islands[i-1].won())sea(i);
        sea(0);
    }
    return d;
}
}
