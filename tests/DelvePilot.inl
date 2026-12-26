    // Ordinary mapped controls only. There are no teleports or flags in
    // this test driver; the map, checkpoint and hook are the player's.
    bool exploreVaults=false;
    int ropes=0;
    double underground=0;
    void belowLamp(){
        double start=whole;
        int island=g.land();
        int count=ropes;
        approach(chart(island).sites[Oasis]+ropeWell);
        key({.use=true});
        VERIFY(g.mode==Mode::VaultDoor);pick(0);VERIFY(g.inVault()&&g.playing());
        const auto& map=g.cave();
        int from=-1,next=-1;
        bool centred=false;
        unsigned known=g.carved().done;
        for(int i=0;i<fps*990;i++){
            int here=g.zone;
            if(g.mode==Mode::Fallen){revive();from=-1;continue;}
            if(g.mode==Mode::Reward){
                if(g.delve.read==map.last()){
                    pick(1);pick(island);VERIFY(g.save.scraps.rune==island);
                }
                pick(0);continue;
            }
            if(!g.playing())stuck("cavern menu");
            auto& s=g.delve;
            if(s.flying()){key({.attack=!s.drop});continue;}
            if(known!=g.carved().done){
                known=g.carved().done;checkpoint();from=-1;
                if(verbose)std::printf("   carved %d/%d elapsed %.1f hp %.1f\n",island,here,whole-start,g.hero.health);
                if(resume&&map.rooms[here].puzzle()&&!s.flying()&&s.room<0){resumeRun();continue;}
            }
            if(known==mark(map.last()+1)-1)break;
            if(!g.inBounds(g.hero,g.hero.p)){stuck("cave wall");}
            if(s.room>=0){
                Input in=react(true);
                const auto& b=map.rooms[s.room];
                if(b.puzzle()&&!in.roll&&!in.parry&&!in.heal){
                    V3 gap=g.glyph(s.progress)-g.hero.p;
                    in.move=unit(gap);
                    if(b.kind==Stone::Twin)in.use=s.flipped!=bool(s.progress%2)&&g.hero.state==Act::Idle;
                    else in.use=length(gap)<.25f&&g.hero.state==Act::Idle;
                }
                key(in);continue;
            }
            if(here!=from){
                from=here;centred=false;next=-1;
                // Collect the reachable room with the fewest transitions.
                int best=ChamberLimit+4;
                for(int j=1;j<=map.last();++j){
                    int dest=alternate?map.last()-j+1:j;
                    if(known&mark(dest))continue;
                    int n=here,cost=0;
                    while(n>=0&&n!=dest&&cost<ChamberLimit){
                        n=map.towards(n,dest,known);++cost;
                    }
                    if(n!=dest)continue;
                    if(map.rooms[dest].boss())cost+=ChamberLimit;
                    if(cost<best){best=cost;next=map.towards(here,dest,known);}
                }
                if(next<0&&map.towards(here,map.last(),known)>=0)next=map.towards(here,map.last(),known);
                if(next<0)stuck("missing vault exit");
            }
            V3 centre=map.rooms[here].spot();
            if(length(centre-g.hero.p)<.31f)centred=true;
            Input in;
            if(!centred)in.move=unit(centre-g.hero.p);
            else if(next==here)in.use=true;
            else{
                bool cable=false;
                for(auto& path:map.paths)if(path.other(here)==next)cable=path.cable();
                if(cable){
                    V3 v=cleat(map,here,next)-g.hero.p;
                    if(g.tetherEnd()==next&&g.hero.state==Act::Idle){in.use=true;++ropes;}
                    else in.move=unit(v);
                }else in.move=unit(map.rooms[next].spot()-g.hero.p);
            }
            key(in);
        }
        if(g.carved().done!=mark(map.last()+1)-1){
            auto& s=g.delve;
            std::fprintf(stderr,"sea=%d here=%d to=%d from=%d p=(%.2f,%.2f) active=%d steps=%d room=%d alive=%zu done=%x\n",
                island,g.zone,next,from,g.hero.p.x,g.hero.p.z,int(g.hero.state),s.progress,s.room,g.mobs.size(),g.carved().done);
            stuck("unread stone");
        }
        VERIFY(g.save.scraps.unlocked(island)&&g.playing());checkpoint();
        key({.journal=true});VERIFY(g.mode==Mode::Survey);pick(3);
        VERIFY(!g.inVault()&&g.seaSite()==Oasis&&g.save.scraps.rune==island);
        checkpoint();
        std::printf("  Vault %d: %.2fs rooms %d ropes %d rune %d\n",island,whole-start,map.last()+1,ropes-count,g.save.scraps.rune);
        underground+=whole-start;
    }
