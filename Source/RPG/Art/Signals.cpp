#include "Carvings.h"
#include "Trade.h"
#include "../Core/Impact.h"
namespace tide {
namespace arch {
namespace {
void runway(Mesh& m,V3 start,V3 dir,float w,float span,Color c,float t,bool early=false){
    V3 side=cross(Y,dir);
    for(float sign:{-1.f,1.f}){
        V3 p=start+side*(sign*w);
        band(m,p,p+dir*span,early?.045f:.07f,c);
        if(early)continue;
        V3 closing=start+side*(sign*w*(1-t))+Y*.016f;
        band(m,closing,closing+dir*span,.11f,c);
    }
    if(early)return;
    int n=std::max(1,int(span/1.8f));
    for(int i=0;i<n;i++){
        V3 center=start+dir*(span*(i+.5f)/n);
        for(float sign:{-1.f,1.f}){
            V3 p=center+side*(sign*w*.75f);
            band(m,p,center+dir*.34f,.052f,c);
        }
    }
}
void fieldRing(Mesh& m,V3 center,float radius,float inner,float t,Color c,bool early=false){
    disk(m,center,radius,early?.052f:.087f,c);
    if(inner>.12f)disk(m,center,inner,early?.052f:.087f,c);
    if(early)return;
    float extent=inner+t*(radius-inner);
    if(extent>.14f)disk(m,center+Y*.018f,extent,.14f,c,48,.12f);
    for(int i=0;i<18;i++){
        V3 dir=ray(i*tau/18);
        band(m,center+dir*(radius-.15f),center+dir*(radius-.52f),.071f,c);
    }
}
}
void patternFloor(Mesh& m,const Fighter& f,const Game& g){
    V3 p=f.p,dir=f.dir;
    p.y=.135f;
    const Pattern a=f.pattern;
    bool frenzy=f.phase>1;
    float t=f.pct();
    float angle=std::atan2(dir.x,dir.z);
    Color warn=t>.8f?light:0xffffae36;
    const auto area=reachOf(f);
    if(area.form==Footprint::Burst){
        fieldRing(m,p,area.radius,0,t,alarm);
    }else if(area.form==Footprint::Line){
        const bool high=f.role==Role::Mariner&&contactTide(g,f);
        int post=blockedAnchor(g,f,high);
        if(post>=0){
            V3 at=g.center()+catchPoint(post,high);
            at.y=p.y+.041f;
            band(m,p,at,.142f,foam);
            disk(m,at,1.82f,.184f,foam,36);
            for(int j=0;j<4;j++){
                V3 axis=ray(tau*j*.25f),side=cross(Y,axis);
                for(float s:{1.f,-1.f})band(m,at+axis*2.12f,at+axis*2.72f+side*(s*.33f),.128f,foam);
            }
        }else runway(m,p-dir*area.rear,dir,area.width,area.rear+area.radius,warn,t);
    }else if(area.form==Footprint::Arc){
        float r=area.radius;
        float half=std::acos(area.cosine);
        orbit(m,p,Z*r,X*r,.065f,warn,42,0,angle-half,2*half);
        orbit(m,p+Y*.02f,Z*r*t,X*r*t,.13f,light,42,0,angle-half,2*half);
        for(int s:{-1,1})band(m,p,p+ray(angle+half*s)*r,.05f,warn);
    }else if(a==Pattern::Volley||a==Pattern::Cones||a==Pattern::Barrage||a==Pattern::Tide){
        int n=a==Pattern::Volley?1:a==Pattern::Tide?(frenzy?4:3):2;
        for(int i=-n;i<=n;i++)band(m,p,p+ray(angle+i*(a==Pattern::Cones?.38f:a==Pattern::Volley?.32f:a==Pattern::Barrage?.28f:.27f))*(4+6*t),.054f,warn);
    }else{
        disk(m,p,1.5f,.11f,alarm,12,.17f);
        orbit(m,p+Y*.009f,Z*1.72f,X*1.72f,.12f,alarm,42,0,angle,t*tau);
    }
}
void spellIndicators(const Game& g,Mesh& m){
    for(auto& h:g.run.dangers){
        float t=std::clamp(1.f-h.life/std::max(.001f,h.delay),0.f,1.f);
        V3 p=h.p+Y*.112f;
        if(h.fired&&h.life<-h.linger)continue;
        bool early=h.life>.83f;
        Color c=h.fired?0xffff9b33:early?0xff862235:h.life<.23f?0xffff6543:alarm;
        switch(h.kind){
        case HazardKind::Spokes:
            for(V3 d:{h.dir,cross(Y,h.dir)})
                runway(m,p-d*h.span,d,h.radius,h.span*2,c,t,early);
            break;
        case HazardKind::Beam:runway(m,p,h.dir,h.radius,h.span,c,t,early);break;
        case HazardKind::Halo:case HazardKind::Pool:
            fieldRing(m,p,h.radius,h.kind==HazardKind::Halo?h.span:0,t,c,early);break;
        case HazardKind::Echo:
            gem(m,p+Y*(1.08f+.18f*std::sin(g.clock*7)),.46f,.84f,0xffb281ff);
            for(int j=-1;j<=1;j++)band(m,p,p+orient(h.dir,j*.27f)*(4.f+6*t),.061f,light);
            break;
        }
        if(h.fired&&h.life>=-h.linger&&h.linger>0){
            for(int i=0;i<13;i++){
                V3 hot=h.kind==HazardKind::Pool?p+ray(i*2.4f)*h.radius*(i/13.f):p+h.dir*h.span*((i+.5f)/13);
                m.rod(hot,hot+Y*(.33f+.21f*std::sin(g.clock*9+i)),.134f,0,fire,4);
            }
        }
    }
}
}
void attackSign(Mesh& m,const Fighter& f,const Game& g){
    using namespace arch;
    if(f.role==Role::Gun)band(m,f.p+Y*.12f,f.p+Y*.12f+f.dir*(6+14*f.pct()),.083f,light);
    else patternFloor(m,f,g);
    if(f.pattern==Pattern::Dive||f.pattern==Pattern::Rupture){
        V3 p=f.aim+Y*.123f;
        disk(m,p,f.pattern==Pattern::Dive?3.28f:2.65f,.072f,alarm,32,.35f);
    }
    if(f.pct()>.72f){
        V3 p=f.p+Y*(f.major()?3.78f:2.37f);
        gem(m,p,.36f,.15f,light,5,X);
        m.ball(p,{.79f,.054f,.041f},light,5,2);
    }
}
void marineModel(Mesh& m,const Fighter& f,const Game& g){
    using namespace arch;
    const auto& pal=legend(f.aspect);
    Color c=lit(pal.light);
    auto first=m.faces.size();
    float t=g.worldTime;
    if(g.riding()&&f.role==Role::Warden){
        knight(m,{f.kind,f.state,f.pct(),f.moving,t,f.variant,f.phase,0,0,0,0,g.train.line+1});
    }else if(f.role==Role::Beast)portrait(m,f,t);
    else if(f.structure()){
        m.rod({},Y*.44f,.95f,.76f,deep,8);
        m.rod(Y*.38f,Y*.59f,.86f,.86f,pal.edge,8);
        if(f.role==Role::Gun){
            m.rod(Y*.59f,Y*1.36f,.58f,.42f,pal.floor,8);
            V3 at=Y*1.18f;
            m.rod(at+Z*.53f,at-Z*1.29f,.52f,.3f,bronze,8);
            m.rod(at-Z*1.11f,at-Z*1.31f,.39f,.39f,gilt,8);
            m.rod(at-Z*1.313f,at-Z*1.34f,.26f,.26f,f.state==Act::Windup?fire:coal,8);
            for(float s:{-1.f,1.f}){
                m.rod(at,at+X*s*1.22f+Z*.4f,.12f,.046f,gilt,5);
                m.rod(at+X*s*1.22f+Z*.4f,at+Z*.73f,.032f,.032f,c,4);
            }
        }else{
            V3 at=Y*(1.57f+.12f*std::sin(3*t));
            gem(m,at,.61f,.94f,0xffff7145,6);
            orbit(m,at,ray(t)*.98f,Y*1.05f,.079f,gilt,16);
            orbit(m,at,ray(t+1.57f)*.82f,Y*1.21f,.073f,bronze,16);
        }
    }else{
        knight(m,{f.kind,f.state,f.pct(),f.moving,t,f.variant,f.phase,0});
        if(f.role==Role::Regent){
            if(f.state!=Act::Dead){
                V3 at=Y*2.67f+Z*.51f;
                for(int k=0;k<8;k++){
                    float a=t*.6f+k*tau/8;
                    V3 d=X*std::sin(a)+Y*std::cos(a);
                    gem(m,at+d*1.73f,.125f,.39f,lit(legend(k+1).light),5,d);
                }
            }
        }else{
            const bool keeper=g.inVault()&&f.role==Role::Warden;
            Color dye=keeper?basalt::colours(g.land()).accent:f.role==Role::Warden?pal.edge:f.role==Role::Bulwark?0x8a4b47:pal.floor;
            for(size_t j=first;j<m.faces.size();j++){
                auto& face=m.faces[j];
                if(face.color>>24)face.color=c;
                else face.color=mix(face.color,dye,keeper?.51f:.29f);
            }
            V3 at=Y*(f.major()?2.82f:f.kind==Kind::Brute?2.16f:1.77f)+Z*.23f+Y*(.06f*std::sin(t*4));
            if(f.role==Role::Lancer){
                m.rod(at+X*.44f-Y*1.43f,at+X*.44f+Y*.63f,.061f,.044f,bronze,6);
                gem(m,at+X*.44f+Y*.73f,.126f,.42f,c);
            }else if(f.role==Role::Bellkeeper){
                orbit(m,at,X*.72f,Y*.72f,.057f,gilt,18,.11f);
                for(int n=0;n<5;n++)gem(m,at+ray(t+n*tau/5)*1.11f,.074f,.27f,c);
            }else if(f.role==Role::Seer){
                m.rod(at,at+Y*.73f,.48f,.02f,deep,7);
                m.rod(at-Y*.04f,at+Y*.089f,.81f,.54f,pal.edge,7);
            }else if(g.dreaming()&&f.role==Role::Warden){
                riverside::taxman(m,g,at,t);
            }else if(keeper){
                basalt::insignia(m,g,f,at);
            }else if(f.role==Role::Warden){
                Color hue=g.run.site==Secret?0xffd186ff:g.run.site==FirstWarden?c:fire;
                for(float s:{-1.f,1.f}){
                    V3 tip=at+X*(s*1.19f)+Y*.82f+Z*.44f;
                    m.rod(at-X*s*.35f,tip,.14f,0,hue,5);
                    for(int i=0;i<4;i++)m.rod(at+X*s*.56f-Y*.48f,tip+Y*(.38f-i*.29f)+X*s*(.3f*i),.153f,0,i%2?bronze:pal.edge,5);
                }
            }else if(f.role==Role::Bulwark&&f.shield>0)
                orbit(m,Y*1.12f-Z*.77f,X*.96f,Y*1.08f,.09f,c,8);
        }
    }
    float collapse=f.state==Act::Dead?1-ease(f.pct()):1.f;
    for(size_t i=first;i<m.faces.size();i++){
        auto& face=m.faces[i];
        if(collapse<1){face.a=face.a*collapse;face.b=face.b*collapse;face.c=face.c*collapse;}
        // Preserve coloured armour and directional lighting on hit. Only the
        // parts the model marked as luminous should glow during a combo.
        if(f.flash>.02f&&!g.save.trip.steady)
            face.color=mix(face.color,pearl,f.flash*(f.major()?.40f:.5f));
    }
}
}
