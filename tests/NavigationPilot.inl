    double sailing=0,salvaging=0,duelling=0;
    int crossings=0,legs=0,seaParries=0;
    Input steer(){
        const auto& s=g.boat;
        const bool combat=s.nextMark()<0;
        const auto gap=s.guide()-s.p;
        V3 to=unit(gap),up={0,1,0};
        V3 move=to;
        const float reach=length(gap);
        const int target=s.target();
        float spin=p.alternate?-1.f:1.f;
        if(combat&&target>=0){
            const auto& f=s.enemies[target];
            float r=f.radius+(s.rig==1?5.f:3.65f);
            if(reach<r+5.1f){
                move=unit(to*std::clamp((reach-r)*.47f,-1.f,1.f)+cross(up,to)*spin);
            }
        }
        bool roll=false,parry=false;
        for(auto& wave:s.swells){
            if(wave.time<.251f&&wave.kind!=3&&wave.hits(s.p+s.v*wave.time)&&s.safe<wave.time)roll=true;
        }
        for(auto& d:s.darts){
            if(!d.type&&length(d.p-s.p)<3.41f&&dot(d.v-s.v,s.p-d.p)>0)parry=true;
        }
        if(!combat&&reach>13.2f&&s.wind>77&&s.dash<=0)roll=true;
        for(auto& a:s.rocks){
            if(a.r<=0)continue;
            V3 gapRock=a.p-s.p;
            float r=a.r+1.25f;
            float dist=length(gapRock);
            if(dist>r+3.26f)continue;
            V3 axis=unit(gapRock),tangent=cross(up,axis);
            if(dot(move,axis)<.03f)continue;
            float sign=dot(to,tangent)>=0?1.f:-1.f;
            if(std::abs(dot(move,tangent))*dist<r+.41f){
                move=unit(tangent*sign+axis*std::clamp((dist-r)*.25f,-.41f,.46f));
                if(a.breaks&&s.wind>=45)roll=true;
            }
        }
        bool bell=s.wantsBell()||(combat&&s.rig==2&&reach<10.36f);
        bool attack=target>=0&&length(s.enemies[target].p-s.p)<s.gunRange()+1;
        return {.move=move,.attack=attack&&s.shot<=0,.heavy=attack&&s.blast<=0&&!roll,.roll=roll,
            .parry=parry&&s.braceWait<=0,.skill=s.spirit>=100&&(attack||roll),.heal=s.hpMax-s.hp>=51&&s.patches>0,
            .use=bell&&s.bell<=0};
    }
    void sail(){
        VERIFY(g.mode==Mode::Charter);
        int id=g.boat.route;
        auto started=p.whole;
        int losses=g.save.charts.wrecks;
        while(g.save.charts.rig!=(id+int(p.alternate))%3)p.pick(1);
        if(id>Crossings&&p.completionist)p.pick(2);
        p.pick(0);
        int last=-1;
        double began=p.whole;
        for(int i=0;i<1200*p.fps&&g.afloat()&&g.mode!=Mode::Landfall;i++){
            const auto& s=g.boat;
            if(s.leg!=last){
                began=p.whole;last=s.leg;++legs;p.checkpoint();
            }
            if(g.mode==Mode::Wreck){
                if(g.save.charts.wrecks-losses>4)stuck("repeated shipwreck");
                p.pick(1);p.pick(0);continue;
            }
            if(g.mode==Mode::Refit){
                p.pick((id+last+int(p.alternate))%3);
                p.checkpoint();continue;
            }
            if(!g.playing()||p.whole-began>160){
                std::fprintf(stderr,"boat route=%d leg=%d hp=%.1f p=%.2f,%.2f goal=%.2f,%.2f step=%d alive=%d marks=%d\n",
                    id,s.leg,s.hp,s.p.x,s.p.z,s.guide().x,s.guide().z,s.step,s.standing(),s.nextMark());
                stuck("ship adrift");
            }
            VERIFY(length(s.p)<OpenRadius+.02f);
            bool fight=s.nextMark()<0;
            auto start=p.whole;
            p.key(steer());
            (fight?duelling:salvaging)+=p.whole-start;
            if(g.boat.leg!=last||g.mode==Mode::Landfall){
                if(p.verbose)std::printf("   ship %d leg %d t=%.2fs\n",id,last,p.whole-began);
            }
        }
        VERIFY(g.mode==Mode::Landfall&&g.save.charts.finished(id));
        seaParries+=g.boat.parries;
        std::printf("  channel %d time %.2f legs %zu ship %d hits %d parries %d wrecks %d\n",
            id,p.whole-started,g.boat.area().legs.size(),g.boat.rig,g.boat.score,g.boat.parries,g.save.charts.wrecks-losses);
        p.checkpoint();p.pick(0);p.checkpoint();
        ++crossings;sailing+=p.whole-started;
        VERIFY(g.playing()&&!g.afloat());
    }
