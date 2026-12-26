#include "Shipyard.h"

namespace tide::yard {
namespace {
void surface(Mesh& m,V3 view,const Swatch& c,float time,float level){
    const float step=4.f;
    V3 base={step*std::floor(view.x/step),-2.36f+level*1.72f,step*std::floor(view.z/step)};
    auto wave=[&](int x,int z){
        V3 v=base+X*(step*x)+Z*(step*z);
        const float angle=v.x*.43f+v.z*.75f;
        v.y+=.13f*std::sin(time*1.48f+angle)+.083f*std::sin(.87f*v.z+time);
        return v;
    };
    for(int i=-10;i<10;i++)for(int j=-12;j<6;j++){
        V3 a=wave(i,j),b=wave(i,j+1),d=wave(i+1,j),e=wave(i+1,j+1);
        float glow=(a.y-base.y)*1.13f;
        m.tri(a,b,e,shade(c.wave,1.f+glow));m.tri(a,e,d,shade(c.wave,.91f+glow));
        if(glow>.105f){
            V3 p=a*.7f+e*.3f+Y*.068f;
            m.tri(p-X*.7f,p+Z*.083f,p+X*1.28f,mix(c.wave,c.burn,glow+.04f));
        }
    }
}
void spans(const Game& g,Mesh& m,const Swatch& c){
    const auto& r=g.reachMap();
    float tide=g.echo.crest;
    for(auto& link:r.spans){
        const auto& a=r.ports[link.a];const auto& b=r.ports[link.b];
        auto mid=(a.pos()+b.pos())*.5f;
        if(length(mid-g.hero.p)>36)continue;
        V3 axis=unit(b.pos()-a.pos()),side=cross(Y,axis);
        V3 first=a.pos()+axis*a.size(),last=b.pos()-axis*b.size();
        bool opened=spanOpen(link,g.sheet(),g.passageKey());
        const bool high=link.state==Span::High,low=link.state==Span::Low;
        const float dist=length(last-first);
        float drop=high?(tide*2.91f-2.18f):low?-1.32f:0;
        Color kind=high?0xff69eaf9:low?0xffffc46d:link.state==Span::Ratchet?0xff7be4b8:c.trim;
        if(opened||low||high){
            int n=int(dist*1.42f)+1;
            auto point=[&](int j){
                float d=(dist*j)/n;
                return first+axis*d+Y*(drop*std::min(1.f,std::min(d,dist-d)/3.8f));
            };
            for(int i=0;i<n;++i){
                V3 q=point(i),w=point(i+1);
                Color tile=shade(low?0x897959:high?c.deck:0x88654e,.85f+.075f*(i%4));
                V3 h=side*(3.24f-.06f*(i%3));
                m.quad(q-h,q+h,w+h,w-h,tile);
                band(m,q-h+Y*.02f,q+h+Y*.02f,.048f,c.base);
                for(float s:{-1.f,1.f}){
                    V3 dx=side*s*3.04f+Y*.038f;
                    band(m,q+dx,w+dx,.146f,opened&&i%5==0?kind:c.trim);
                    if(i%3==1)m.rod(q+dx-Y*1.6f,q+dx+Y*.41f,.136f,.135f,c.base,5);
                }
            }
            if(high&&tide>.22f){
                for(float s:{1.f,-1.f}){
                    V3 pos=(first+last)*.5f+side*(s*3.65f)+Y*(drop-.22f);
                    ship(m,pos,.76f,std::atan2(axis.x,axis.z),c,false);
                }
            }
        }
        for(float s:{1.f,-1.f}){
            const V3 edge=s>0?first:last;
            V3 q=edge-axis*s*1.35f+Y*.09f;
            if(!opened){
                for(float t:{-1.f,1.f})m.rod(edge+side*3.1f*t-Y,edge+side*3.1f*t+Y*1.17f,.105f,.078f,c.trim,5);
                for(float t:{-1.f,1.f}){
                    V3 base=edge+side*3.08f*t+Y*1.09f;
                    m.rod(base,edge+Y*.47f,.052f,.062f,0xffeb6337,5);
                }
                for(int j=-1;j<=1;j++)band(m,q+axis*.39f+side*(j*.49f),q-axis*.29f+side*(j*.49f),.097f,kind);
            }else{
                for(float t:{-1.f,1.f})band(m,q+side*t*.87f,q+axis*s*.61f,.107f,kind);
            }
        }
    }
}
void dial(Mesh& m,V3 q,float t,float k,Color c,bool struck){
    float height=1.66f*k;
    for(float s:{1.f,-1.f}){
        V3 d=X*.95f*k*s;
        m.rod(q+d,q+d+Y*(height+.26f),.078f*k,.062f*k,bronze,5);
    }
    m.rod(q-X*1.15f*k+Y*(height+.2f),q+X*1.15f*k+Y*(height+.2f),.113f*k,.101f*k,bronze,6);
    greatBell(m,q+Y*height,k*.91f,c,struck?.42f*std::sin(t*16):0);
    disk(m,q+Y*.084f,1.21f*k,.047f,c,24,.15f);
}
}
}
namespace tide {
void wharfLive(const Game& g,Mesh& m){
    using namespace yard;
    const auto& c=pigment(g.save.bells.place);
    const auto& r=g.reachMap();const auto& page=g.sheet();
    const float t=g.worldTime;
    surface(m,g.hero.p,c,t,g.echo.crest);spans(g,m,c);
    if(g.save.bells.place>=Belfry)skyMotion(m,g,c);
    for(int i=0;i<int(r.ports.size());i++){
        auto& b=r.ports[i];V3 p=b.pos();
        if(length(g.hero.p-p)>30.f)continue;
        bool ready=page.cleared(i);
        if(b.refuge()){
            V3 firepit=p+wardPost(1);
            shrine(m,firepit,fire,1.31f);disk(m,firepit+Y*.052f,1.17f,.062f,fire);
            V3 port=p+wardPost(0);
            disk(m,port+Y*.054f,1.4f,.12f,c.burn,24,.18f);
            gem(m,port+Y*(1.08f+.15f*std::sin(t*2.7f)),.32f,.65f,c.burn,6);
            orbit(m,port+Y*1.04f,X*.92f,Y*.85f,.067f,gilt,12);
        }
        if(g.sideDial(i))dial(m,p+sideBell,t,.93f,page.high?foam:fire,g.echo.shift>0||g.echo.pulse>.82f);
        if(b.job==Job::Ferry){
            ship(m,p+X*5.11f-Z*2.4f,.77f,.32f,c,true);
            hullMark(m,p+Y*.099f,2.78f,g.canDepart()?foam:c.trim);
        }else if(b.job==Job::Mate){
            passengerModel(m,p,t,b.score%3,g.save.bells.vows[b.score%3],false);disk(m,p+Y*.08f,1.49f,.064f,foam);
        }else if(!ready&&b.job==Job::Wheel){
            m.rod(p,p+Y*.86f,.72f,.6f,c.base,8);
            for(int j=0;j<4;j++)m.rod(p+Y*.65f,p+Y*.68f+ray(t*.24f+j*tau/4)*1.44f,.081f,.066f,gilt,6);
            gem(m,p+Y*1.46f,.31f,.48f,fire);
            rope(m,p+Y*.7f,p+Z*7.2f+Y*.22f,.21f,bronze,.14f,8);
        }else if(!ready&&b.job==Job::Cache){
            m.box(p+Y*.35f,{1.74f,.68f,.96f},c.deck);
            for(float s:{-1.f,1.f})m.box(p+X*.52f*s+Y*.35f,{.105f,.82f,1.08f},gilt);
            gem(m,p+Y*1.41f,.146f,.52f,fire);
        }else if(b.job==Job::Slipway){
            lift(m,p,c,t,g.save.bells.opened(b.score));
        }else{
            bool striking=g.echo.shift>0||g.echo.pulse>.82f;
            dial(m,p,t,g.echo.active==i?.58f:1.f,page.high?foam:fire,striking);
            if(b.boss()&&ready&&g.echo.active<0)shrine(m,p+wardPost(0),0xffb191ee);
            if(g.echo.active==i&&(!g.echo.armed||(b.job!=Job::Carillon&&b.job!=Job::Orrery))){
                for(float s:{-1.f,1.f})dial(m,p+Z*(s*7.f),t,.74f,page.high?foam:fire,striking);
            }
        }
    }
    if(g.echo.active>=0){
        if(g.save.bells.place>=Belfry)clockSignals(m,g);
        if(g.echo.armed){
            V3 q=g.bellTarget();
            disk(m,q+Y*.132f,1.82f,.106f,foam,32,.064f);
            gem(m,q+Y*(1.24f+.29f*std::sin(4*t)),.205f,.43f,light,6);
            if(g.echo.channel)ship(m,g.echo.object,.27f,.37f,c,true);
        }
        if(g.arena&&g.save.bells.place==Breakwater){
            for(int k=0;k<4;k++){
                V3 post=g.center()+catchPoint(k,page.high);
                bool available=!g.mobs.empty()&&g.mobs.front().phase>1;
                if(page.high){
                    ship(m,post+Y*.49f,.48f,1.57f,c,false);
                    for(float s:{1.f,-1.f})m.rod(post+X*s*1.27f+Y*.73f,post+X*s*.44f+Y*.94f,.103f,.07f,pearl,5);
                }else{
                    for(int j=0;j<3;j++){
                        V3 v=ray(tau*j/3);
                        m.rod(post+v*.37f,post+v*.61f+Y*(j?.89f:1.29f),.65f,.24f,j?0x75a7ae:0xa9c5b7,5);
                    }
                }
                Color ink=available?0xffc7fef9:0x8e936e;
                if(available){
                    gem(m,post+Y*1.54f,.19f,.44f,ink);
                    for(float s:{1.f,-1.f})band(m,post+X*s*.46f-Z*2.33f+Y*.128f,post-Z*1.93f+Y*.128f,.097f,ink);
                }
                disk(m,post+Y*.14f,1.82f,available?.118f:.063f,ink,26,.13f);
            }
        }
    }
    if(g.save.bells.place==Breakwater&&page.cleared(r.find(Job::Duel))){
        V3 mouth=r.ports[r.find(Job::Ferry)].pos();
        for(int k=0;k<8;++k){
            V3 q=mouth+X*(k%2?12.f:-12.f)+Z*(float(k/2)*4.3f-5.f)+Y*(.47f*std::sin(.7f*t+k));
            ship(m,q,.58f,k%2?.34f:-.34f,c,true);
            shrine(m,q+Y*.88f,c.burn,.62f);
        }
    }
    if(g.ashHere()){
        V3 p=g.save.grave;
        disk(m,p+Y*.17f,1.13f,.081f,0xffff6841);
        gem(m,p+Y*(1.1f+.14f*std::sin(t*3)),.35f,.69f,fire);
    }
    V3 target;
    if(g.bearing(target)){
        V3 d=unit(target-g.hero.p),v=cross(Y,d);
        for(int k=0;k<6;++k){
            float x=1.13f+k*1.51f+std::fmod(t*1.46f,1.51f);
            if(x>length(target-g.hero.p)-.25f)break;
            V3 a=g.hero.p+d*x;
            a.y=pierHeight(r,page,a)+.156f;
            for(float s:{1.f,-1.f})band(m,a+v*(s*.38f),a+d*.31f,.093f,light);
        }
    }
    for(int j=0;j<64;++j){
        float x=std::sin(j*5.2f)*16,z=std::cos(j*12.35f)*14;
        V3 p={std::floor(g.hero.p.x/17)*17+x,.52f+3.5f*std::sin(j*3.07f+t*.55f),std::floor(g.hero.p.z/17)*17+z};
        float h=.036f+.02f*std::sin(t+j*.11f);
        m.tri(p+X*h,p-X*h,p+Y*h*2,j%5?c.burn:gilt);
    }
}
}
