#include "Shipyard.h"

namespace tide::yard {
namespace {
// All positions are local to a fighter looking along -Z. A cast follows
// the same line and the same 84 ms release instant as the collision test.
void diver(Mesh& m,const Fighter& f,float time,bool lord){
    float t=f.pct(),phase=std::sin(time*9.4f)*f.moving;
    bool casting=f.pattern==Pattern::Charge;
    float wind=f.state==Act::Windup?ease(t):f.state==Act::Attack?1-ease(t*4):0;
    float blow=f.state==Act::Attack?ease(t*9)*ease(1.27f-t*1.5f):0;
    float sink=f.state==Act::Stun?.49f+.12f*std::sin(7*t):0;
    Color metal=lord?0x224b59:0x47545b,edge=lord?0xe5a563:0xc09c72;
    Color glow=f.phase>=2?0xffff6539:0xff85fff1;
    const V3 hip=Y*(1.19f+.097f*std::abs(phase)-sink);
    V3 back=hip+Y*(1.07f-.2f*blow)-Z*(.18f+.39f*blow)+Z*.18f*wind;
    m.rod(hip-Y*.26f,back,.67f,1.04f,metal,8);
    m.rod(hip-Y*.18f,hip+Y*.024f,.79f,.73f,bronze,10);
    for(int k=0;k<3;k++){
        V3 q=hip+(back-hip)*(.21f+k*.23f);
        m.rod(q,q+Y*.13f,.78f+k*.079f,.75f+k*.082f,k==2?edge:0x1d3037,8);
    }
    for(float s:{1.f,-1.f}){
        V3 paw=X*(s*.61f)+Z*(phase*s*.51f-.12f)+Y*(.19f+.25f*std::max(0.f,s*std::cos(time*9.4f))*f.moving);
        V3 knee=(paw+hip+X*.43f*s)*.5f-Z*(.27f+sink*.7f);
        m.rod(hip+X*(.39f*s),knee,.33f,.27f,coal,7);
        m.rod(knee,paw,.28f,.34f,metal,7);
        m.ball(knee,{.32f,.34f,.37f},edge,6,3);
        m.box(paw-Z*.12f,{.67f,.38f,.91f},0x1d2530,.15f*s);
        V3 shoulder=back+X*s*1.02f;
        V3 elbow=shoulder+X*(s*.36f)-Y*(.52f-.58f*wind)+Z*(.31f*wind-.21f);
        V3 wrist=elbow-X*(s*.26f)-Y*(.25f+.29f*wind)-Z*(.74f+.45f*blow);
        m.rod(shoulder,elbow,.31f,.32f,metal,7);
        m.rod(elbow,wrist,.28f,.43f,bronze,8);
        m.rod(wrist,wrist+Y*.18f,.38f,.42f,glow,8);
        m.ball(shoulder,{.58f,.59f,.66f},metal,8,4);
        m.rod(shoulder-Y*.21f,shoulder-Y*.035f,.68f,.62f,edge,10);
        for(int i=0;i<3&&lord;i++){
            V3 q=shoulder+Z*(i*.31f-.31f)+Y*.41f;
            m.rod(q,q+Y*(i*.17f+.46f)+X*s*.29f,.156f,0,i%2?gilt:pearl,5);
        }
        if(s<0){
            orbit(m,wrist,X*.51f,Y*.51f,.16f,metal,12);
            for(int i=0;i<4;i++)orbit(m,wrist-Y*(.33f*i),X*.154f,Y*.245f,.041f,edge,8);
        }else{
            float ext=casting&&f.state==Act::Attack?std::min(1.f,f.elapsed/.084f)*ease((.74f-f.elapsed)*2.1f):0.f;
            V3 head=casting?V3{wrist.x*(1-ext),wrist.y*(1-ext)+ext*.81f,wrist.z-(9.f+wrist.z)*ext}:
                wrist+V3{(.75f-1.59f*blow),1.39f*wind-.21f,-.17f-1.42f*blow};
            if(ext>.08f){
                for(int j=0;j<12;j++){
                    V3 q=wrist+(head-wrist)*(j/12.f);
                    orbit(m,q,(j%2?X:Y)*.117f,Z*.34f,.044f,edge,7);
                }
                m.rod(wrist,head,.058f,.07f,glow,5);
            }
            anchor(m,head,lord?1.24f:.85f,wind*.82f-blow*.91f,edge);
        }
        if(lord){
            V3 p=hip+X*(s*.48f)+Z*.7f;
            m.tri(p,p-X*(s*.64f),p+Z*(1.71f+.65f*wind)-Y*.78f+X*(s*.51f),0xb73128);
        }
    }
    V3 dome=back+Y*.56f-Z*.41f;
    m.ball(dome,{.66f,.71f,.69f},edge,10,5);
    m.rod(dome-Z*.49f,dome-Z*.73f,.481f,.426f,deep,12);
    m.rod(dome-Z*.731f,dome-Z*.754f,.328f,.322f,glow,10);
    for(float k:{-.15f,0.f,.15f})m.rod(dome-Z*.775f+X*k-Y*.34f,dome-Z*.775f+X*k+Y*.34f,.039f,.039f,bronze,5);
    if(lord){
        orbit(m,dome+Z*.69f,X*1.14f,Y*1.14f,.104f,gilt,24,.082f);
        greatBell(m,back+Y*1.15f+Z*.98f,.92f,glow,.18f*phase);
    }
}
}
void belledKnight(Mesh& m,const Game& g,const Fighter& f){
    const float t=g.worldTime;
    const size_t base=m.faces.size();
    const bool tall=f.lord()||f.role==Role::WardenBell;
    float scale=1;
    if(f.role==Role::Chainhand||f.role==Role::Mariner){
        diver(m,f,t,f.lord());
        scale=f.lord()?1.f:.68f;
    }else if(f.role==Role::Cantor){
        chorister(m,g,f);
    }else if(f.structure()){
        marineModel(m,f,g);return;
    }else{
        const bool mirror=f.role==Role::Double;
        knight(m,{mirror?Kind::Hero:f.kind,f.state,f.pct(),f.moving,t,f.variant,f.phase,0.f,mirror?g.save.weapon:0});
        Color cloth=f.role==Role::Sapper?0xb43f23:f.role==Role::Scribe?0x6052ac:
            f.role==Role::Widow?0x8e365b:f.role==Role::Harrier?0x15675b:0x394561;
        for(auto i=base;i<m.faces.size();++i){
            auto& ink=m.faces[i].color;
            ink=mirror?mix(0x7ecefd,ink,.46f):mix(ink,cloth,.36f);
        }
        V3 at=Y*(tall?2.85f:f.kind==Kind::Brute?2.11f:1.83f)+Z*.19f;
        if(f.role==Role::Sapper){
            for(float side:{1.f,-1.f}){
                V3 q=at+X*.43f*side+Z*.24f;
                m.rod(q-Y*.99f,q+Y*.19f,.21f,.17f,0xa14b2a,6);
                for(float y:{-.81f,-.31f,.08f})m.rod(q+Y*y,q+Y*(y+.092f),.22f,.211f,bronze,6);
                gem(m,q+Y*.26f,.103f,.225f,fire);
            }
        }else if(f.role==Role::Harrier){
            for(float s:{-1.f,1.f})m.tri(at-X*s*.24f,at-X*s*.96f+Y*.63f,at-X*s*.38f-Y*.19f,foam);
        }else if(f.role==Role::Drummer){
            greatBell(m,at+Y*.635f+Z*.46f,.82f,fire,.21f*std::sin(t*4));
        }else if(f.role==Role::Scribe||f.role==Role::Widow){
            for(int i=0;i<5;i++)gem(m,at+ray(t+i*tau/5)*.94f,.083f,.36f,i%2?0xfff598ad:pearl);
            m.rod(at,at+Y*.48f,.83f,.12f,cloth,9);
        }else if(mirror){
            scale=1.26f;
            brokenMirror(m,g,f);
        }else{
            orbit(m,at,X*1.38f,Y*1.38f,.072f,gilt,18,.13f);
            int n=f.lord()?7:3;
            for(int i=0;i<n;++i){
                float a=(i-(n-1)*.5f)*.48f+.16f*std::sin(g.worldTime);
                V3 pos=at+(X*std::sin(a)+Y*std::cos(a))*1.66f;
                greatBell(m,pos,.37f,fire);
            }
        }
    }
    if(f.state==Act::Dead)scale*=1-ease(f.pct());
    for(size_t i=base;i<m.faces.size();++i){
        auto& q=m.faces[i];
        if(scale!=1){q.a=q.a*scale;q.b=q.b*scale;q.c=q.c*scale;}
        if(!g.save.trip.steady&&f.flash>.02f)q.color=mix(q.color,pearl,f.flash*.45f);
    }
}
}
