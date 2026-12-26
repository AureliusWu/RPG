#include "Sails.h"

namespace tide::sail {
using Task=ReachTask;
void warning(Mesh& m,const Chop& h,float t,bool steady){
    float q=1-std::clamp(h.time/std::max(.01f,h.full),0.f,1.f);
    bool help=h.kind==3;
    const bool distant=h.kind==1&&h.time>1.28f;
    Color c=help?foam:h.time<.24f?0xffff7b37:distant?0xd4716f:0xfff33d26;
    Color trim=help?0x5ebdcb:distant?0x944c62:0xbd4936;
    V3 centre=h.p+Y*.127f;
    float height=.127f;
    if(h.kind==1){
        V3 v=h.dir,u=cross(v,Y);
        V3 a=centre-v*h.span,b=centre+v*h.span;
        for(float k:{-1.f,1.f}){
            V3 point=h.p+u*(k*h.radius)+Y*height;
            if(distant){
                for(float j=-h.span;j<h.span;j+=1.36f)
                    band(m,point+v*j,point+v*std::min(h.span,j+.8f),.099f,c);
            }else band(m,point-v*h.span,point+v*h.span,h.time<.42f?.21f:.15f,c);
            V3 closing=centre+u*(k*h.radius*(1-q));
            if(!distant)band(m,closing-v*h.span,closing+v*h.span,.069f,0xffed7137);
        }
        for(auto edge:{a,b})band(m,edge-u*h.radius,edge+u*h.radius,.17f,c);
        if(distant)return;
        for(float s=-h.span;s+.8f<h.span;s+=h.time<.46f?1.17f:2.31f){
            V3 edge=a+v*(s+h.span);
            band(m,edge-u*h.radius,edge+v*.8f+u*h.radius,.12f,trim);
        }
    }else{
        float start=h.kind==2?h.span:0;
        if(start>0)disk(m,centre,start+.146f,.146f,c,64);
        float size=(h.radius-start)*q+start;
        disk(m,centre,h.radius,.173f,c,64);
        disk(m,centre+Y*.012f,std::max(size,.1f),.088f,help?foam:0xffff9e54,64,.17f);
        int ticks=h.radius>6?63:29;
        for(int j=0;j<ticks;j++){
            auto v=ray(tau*j/ticks);
            band(m,centre+v*(start+(h.radius-start)*.57f),centre+v*h.radius,.088f,trim);
        }
        if(!start){
            for(float i:{-.78f,.78f}){
                V3 dir=ray(i)*std::min(.85f,h.radius);
                band(m,centre+dir,centre-dir,.146f,c);
            }
        }
        if(!steady&&q>.81f)disk(m,centre+Y*(.2f+.09f*std::sin(t*9)),h.radius,.09f,c,42,.36f);
    }
}
void beacon(Mesh& m,const Tender& s,int index,int objective,float time,bool steady,Color color){
    auto& u=s.marks[index];
    bool active=index==objective;
    float t=steady?0:time;
    V3 p=u.p+Y*.096f;
    Task task=s.now().type;
    bool tide=task==Task::Beacons||task==Task::Gate||task==Task::Lantern;
    Color glow=tide?(u.code?foam:light):color;
    if(!active)glow=mix(0x417080,glow,.47f);
    if(u.done){
        disk(m,p,.56f,.082f,0x659595,9,.12f);
        return;
    }
    float w=active?1:.63f;
    auto pole=[&](V3 at,float h){
        m.rod(at-Y*.17f,at+Y*.21f,.36f,.29f,coal,6);
        m.rod(at,at+Y*h,.096f,.051f,bronze,6);
        m.rod(at+Y*(h-.36f),at+Y*(h-.28f),.37f,.36f,gilt,6);
        gem(m,at+Y*h,.176f,.36f,glow,6);
    };
    if(active){
        disk(m,p,u.reach,.127f,glow,44,.072f);
        disk(m,p,u.reach+.25f,.058f,glow,44,.27f);
        for(int j=0;j<4;j++){
            V3 d=ray(j*tau*.25f+t*.56f),v=cross(Y,d);
            m.tri(p+d*(u.reach-.6f),p+d*(u.reach-.25f)+v*.31f,p+d*(u.reach-.25f)-v*.31f,glow);
        }
    }else disk(m,p,u.reach-.21f,.084f,glow,20,.46f);
    if(task==Task::Drifters){
        m.box(p+Y*.29f,{1.06f,.72f,.78f},0xad6a40,t*.27f+index);
        for(float j:{-.37f,.37f})m.box(p+Y*.31f+ray(t*.27f+index)*j,{1.09f,.76f,.079f},glow,t*.27f+index);
    }else if(task==Task::Fishery){
        for(int j=0;j<6;j++){
            V3 d=ray(j*2.46f+t),a=p+d*(.46f+j*.2f)+Y*(.15f+.19f*std::sin(j+3*t));
            V3 h=unit(cross(d,Y));
            gem(m,a,.133f,.315f,j%2?glow:gilt,5,h);
            V3 c=a-h*.29f;
            m.tri(c,c-h*.21f+Y*.21f,c-h*.21f-Y*.21f,glow);
        }
    }else if(task==Task::Chain){
        V3 end=s.enemies[index].p;
        for(float k=0;k<=1;k+=.092f){
            V3 p1=p+(end-u.p)*k+Y*(std::sin(k*3.142f)*.38f);
            orbit(m,p1,X*.17f,Z*.16f+Y*.09f,.085f,gilt,7);
        }
        yard::anchor(m,p+Y*.97f,.72f,.47f,glow);
    }else if(task==Task::Rescue&&!u.code){
        disk(m,p+Y*.13f,.92f,.28f,0xe17645,12,.068f);
        m.rod(p,p+Y*.59f,.33f,.35f,0x426178,7);
        m.ball(p+Y*.91f,{.26f,.31f,.27f},0xd5a47b,7,4);
        for(float j:{-1.f,1.f})
            m.rod(p+Y*.54f,p+Y*(1.08f+.31f*std::sin(t*6.53f+j))+X*(j*.52f),.105f,.071f,gilt,6);
    }else if(task==Task::Towboat&&!u.code){
        lugger(m,p,-Z,.65f,t,4,0,0,0,false,steady);
    }else{
        V3 along=cross(Y,unit(u.p));
        if(index>0)along=unit(cross(Y,u.p-s.marks[index-1].p));
        for(float j:{-1.f,1.f})pole(p+along*(j*(u.reach-.14f)),1.46f*w);
        if(tide){
            for(float k:{-1.f,1.f}){
                V3 pt=p+Y*1.39f+along*(k*1.64f);
                float h=u.code?.52f:-.52f;
                m.tri(pt-Y*h-X*.35f,pt-Y*h+X*.35f,pt+Y*h,glow);
            }
        }
    }
    if(active){
        V3 top=p+Y*(2.61f+.13f*std::sin(3.23f*t));
        gem(m,top,.28f,.485f,glow,5);
        orbit(m,top,X*.58f,Y*.68f,.068f,glow,4);
    }
}
}
