namespace {
void railChecks(){
    Game origin=homecoming(),copy;
    origin.reset(false);
    auto data=origin.serialize();
    VERIFY(data.starts_with("ASH14 ")&&copy.restore(data));
    auto end=data.find(" RAIL ");
    auto old="ASH13"+data.substr(5,end-5)+" END";
    VERIFY(copy.restore(old)&&copy.serialize()==data);
    for(auto tail:{" RAIL -2 0 0 0 END"," RAIL -1 0 9 0 END"," RAIL -1 1 0 0 END"," RAIL -1 0 0 0"," END"}){
        VERIFY(!copy.restore(data.substr(0,end)+tail)&&copy.serialize()==data);
    }
    int samples=0;
    for(int i=0;i<RailLines;i++){
        const Service& line=nightLine(i);
        VERIFY(serviceTo(line.to)==i&&crossingAt(line.pier)<0);
        auto g=inCity(line.pier);
        auto& page=g.sheet();
        page.done|=g.reachMap().required;page.seen|=g.reachMap().required;
        VERIFY(g.lineKnown(i));
        VERIFY(g.save.tickets.valid(g.save.bells));
        for(int n=0;n<RailStops;n++)for(int j=0;j<Cars;j++){
            Train r;r.line=i;r.stop=n;r.car=j;
            for(int side:{1,-1})for(int x=-61;x<=61;x++)for(int z=-30;z<=30;z+=3){
                V3 p=coachPoint(j,side,z*.10f,x*.10f);
                VERIFY(r.onRoof(p)&&r.canStand(p));
                V3 q=r.landing(p);
                // An edge take-off moves the midpoint over the departure roof.
                // Test the interpolation at the gap between rails instead.
                const float u=p.z/(p.z-q.z);
                VERIFY(railSide(q)==-side&&r.canStand(q)&&!r.canStand(p+(q-p)*u));
                ++samples;
            }
            for(int k=0;k<r.needed();k++){
                r.signal=k;
                VERIFY(r.canStand(r.objective()));
            }
            VERIFY(!r.canStand(coachPoint(j,1,0,6.73f)));
            r.cleared=1;
            if(j+1<Cars)VERIFY(r.canStand(coachPoint(j,1,0,6.97f)));
            r.beam=1;
            VERIFY(r.marked(1,j*coachLength)&&!r.marked(-1,j*coachLength));
        }
        auto broken=g.save.tickets;
        broken.lines[i].progress=-1;VERIFY(!broken.valid(g.save.bells));
        broken.lines[i].progress=1;broken.lines[i].punched=1;VERIFY(!broken.valid(g.save.bells));
        broken.lines[i]={};broken.lines[i].carrying=true;VERIFY(!broken.valid(g.save.bells));
        broken.lines[i]={20,14,false};broken.benefit=i+1;VERIFY(!broken.valid(g.save.bells));
        broken.lines[i].punched=15;VERIFY(broken.valid(g.save.bells));
        auto order=g;
        order.save.tickets=broken;
        order.chooseTrain(i,false);
        order.board(3,4);
        auto& chief=order.mobs.front();
        chief.cool=0;order.driverAI(chief,.01f);
        VERIFY(chief.pattern==Pattern::Dispatch&&chief.state==Act::Windup);
        order.dispatchOrder(chief);
        VERIFY(order.train.orderTime>0&&!order.run.dangers.empty());
        for(auto& h:order.run.dangers){
            VERIFY(h.delay>=.66f&&!h.fired&&h.damage>0);
            if(h.kind==HazardKind::Echo)continue;
            int atRisk=0,safe=0;
            for(int side:{-1,1})for(int x=-6;x<=6;x++)for(int z=-3;z<=3;z++){
                if(hazardCovers(h,coachPoint(4,side,float(z),float(x))))++atRisk;
                else ++safe;
            }
            VERIFY(atRisk&&safe);
        }
        chief.health=chief.cap*.54f;
        order.driverAI(chief,.01f);
        VERIFY(order.train.sequence==1&&order.run.dangers.empty());
        for(int j=0;j<3;j++)order.strike(chief,32,0,{1,0,0});
        order.driverAI(chief,.01f);
        VERIFY(order.train.sequence==2&&chief.broken&&chief.state==Act::Stun);
        auto finished=g;
        finished.save.tickets=broken;
        finished.openPassage();tick(finished,{.heavy=true});VERIFY(finished.mode==Mode::Timetable);
        finished.cursor=i;tick(finished,{.heavy=true});VERIFY(finished.save.tickets.benefit==0);
        choose(finished,i);tick(finished,{.heavy=true});VERIFY(finished.save.tickets.benefit==i+1);
        choose(finished,0);finished.startCar(4);
        finished.hero.p=coachPoint(4,1,0,6.47f);
        finished.train.bag=coachPoint(4,1,0,5.37f);
        finished.train.dropped=true;finished.train.grace=3;
        finished.carClear();
        wait(finished,49);
        VERIFY(finished.playing()&&finished.train.dropped);
        finished.train.grace=0;finished.fare();
        tick(finished,{});
        VERIFY(finished.mode==Mode::Transfer&&finished.ticket().delivered(0));
        g.openPassage();tick(g,{.heavy=true});VERIFY(g.mode==Mode::Timetable);
        choose(g,i);VERIFY(g.mode==Mode::TrainDoor);
        auto record=g.serialize();
        choose(g,0);VERIFY(g.riding()&&g.playing()&&g.stage()==RailStage&&g.scenery()==RailScenery+i);
        tick(g,{.use=true});VERIFY(g.train.commuting());
        auto mid=g.serialize();Game read;
        VERIFY(read.restore(mid)&&read.serialize()==mid);
        choose(read,0);VERIFY(read.mode==Mode::TrainDoor&&read.train.line==i&&!read.riding());
        tick(read,{.back=true});VERIFY(read.mode==Mode::Timetable);
        wait(g,26);VERIFY(!g.train.commuting()&&g.train.onRoof(g.hero.p));
        g.hero.p=g.train.bag;g.fare();VERIFY(g.train.parcel);
        g.inv=0;g.hurt(nullptr,1,g.hero.p,true);VERIFY(g.train.dropped&&!g.train.parcel);
        g.train.grace=0;g.hero.p=g.train.bag;g.fare();VERIFY(g.train.parcel);
        g.carClear();
        int purse=g.save.purse;
        VERIFY(g.ticket().progress==1&&g.ticket().carrying);
        g.carClear();VERIFY(g.save.purse==purse);
        mid=g.serialize();VERIFY(read.restore(mid)&&read.serialize()==mid);
        g.hero.health=1;g.inv=0;
        g.hurt(nullptr,400,g.hero.p,false);VERIFY(g.mode==Mode::Derail);
        choose(g,0);VERIFY(g.riding()&&g.playing());
        tick(g,{.back=true});choose(g,3);
        VERIFY(g.mode==Mode::Timetable&&!g.riding()&&g.save.tickets.pending==-1);
        VERIFY(g.save.tickets.mishaps==1&&g.save.purse==purse);
        Game saved;VERIFY(saved.restore(record)&&saved.save.stats==g.save.stats&&saved.save.lost==g.save.lost);
        choose(g,i);choose(g,0);VERIFY(g.train.car==1&&g.train.parcel);
        tick(g,{.back=true});choose(g,1);VERIFY(g.mode==Mode::RailGuide);
        tick(g,{.back=true});choose(g,0);VERIFY(g.playing());
    }
    std::printf("Rail: %d deck and opposite hook samples, 140 sections, one fare, damaged load, return, baggage and retries passed.\n",samples);
}
}
