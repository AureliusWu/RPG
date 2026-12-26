#include "Trade.h"
namespace tide::riverside {
using namespace arch;
void taxman(Mesh& m,const Game& g,V3 p,float t){
    int i=g.land();
    Color c=lit(aspectOf(i).color);
    V3 center=p+Y*.35f+Z*.15f;
    auto k=g.dream.wall?1.43f:1.f;
    if(g.dream.room==7){
        m.rod(p,p+Y*.38f,.37f,.13f,deep,5);
        gem(m,p+Y*.83f,.27f,.56f,fire,4);return;
    }
    // Each iron writ breaks to reveal a second silhouette.
    switch(i){
    case 1:
        for(float s:{-1.f,1.f}){
            auto v=unit(Y*.71f+X*s);
            V3 end=center+v*(k*1.81f);
            m.rod(center,end,.167f,.083f,gilt,6);
            for(int j=1;j<=7;j++){
                auto q=center+v*(k*1.81f*j/8);
                m.rod(q,q+Y*(j%3?.17f:.31f),.051f,.033f,c,4);
            }
            gem(m,end,.16f,.42f,bronze,5,v);
        }break;
    case 2:
        for(int j=-4;j<=4;j++){
            V3 v=X*std::sin(j*.48f)+Y*std::cos(j*.48f);
            auto edge=center+v*(k*(j%2?1.73f:1.44f));
            m.rod(center,edge,.16f,.047f,gilt,4);
            gem(m,edge,.28f,.55f,j%2?c:0x92293c,5,v);
        }break;
    case 3:
        for(float s:{-1.f,1.f}){
            V3 a=center+X*s*.31f;
            for(int j=0;j<4;j++){
                V3 end=a+V3{(.53f-.11f*j)*s,.69f,.07f};
                m.rod(a,end,.155f,.118f,0x789443,5);
                gem(m,end+X*.28f*s,.19f,.52f,c,4,unit(X*s+Y*.38f));
                a=end;
            }
        }break;
    case 4:
        for(float s:{-1.f,1.f}){
            V3 a=center+X*(1.21f*k*s);
            orbit(m,a,Y*.98f,X*.72f,.23f,pearl,14);
            orbit(m,a,Y*.76f,X*.53f,.065f,c,14);
            gem(m,a,.38f,.74f,s>0?0x364973:0xe7f9ff,6);
            m.rod(center,a,.081f,.08f,bronze,6);
        }break;
    case 5:
        for(float s:{-1.f,1.f}){
            V3 a=center+X*(1.22f*k*s);
            m.rod(center,a,.19f,.14f,bronze,5);
            for(int j=0;j<4;j++){
                m.rod(a+Y*(j*.34f-.61f),a+Y*(j*.34f-.29f),.24f,.33f,j%2?c:coal,7);
            }
            gem(m,a+Y*.97f,.26f,.54f,fire);
        }break;
    case 6:
        for(int j=-1;j<=1;j++){
            V3 q=center+X*(j*1.16f)+Y*(j?.12f:1.15f);
            m.rod(center,q,.089f,.094f,bronze,5);
            m.ball(q,{.53f,.63f,.22f},j?pearl:0xb62f4a,7,4);
            for(float s:{-1.f,1.f}){
                m.rod(q+X*s*.042f-Z*.23f,q+X*s*.39f+Y*.18f-Z*.2f,.064f,.092f,coal,4);
                gem(m,q+X*s*.38f+Y*.52f,.11f,.37f,c);
            }
        }break;
    case 7:
        for(int j=0;j<3;j++){
            V3 u=orient(X,t*.47f+j*1.05f);
            orbit(m,center,Y*(1.77f*k),u*(1.77f*k),.081f,j?gilt:c,24);
            auto a=t*1.46f+j*2.1f;
            gem(m,center+(Y*std::sin(a)+u*std::cos(a))*(1.77f*k),.23f,.45f,c);
        }break;
    case 8:
        for(int j=-5;j<=5;j++){
            V3 v=X*std::sin(j*.41f)+Y*std::cos(j*.41f),start=center+v*.96f;
            m.rod(center,start,.29f,.18f,0x416168,5);
            m.rod(start,start+v*(k*(j%2?1.23f:.87f)),.235f,0,j%2?c:pearl,6);
        }break;
    }
}
void token(Mesh& m,V3 p,int id,float k,float turn){
    auto x=orient(X,turn),z=orient(Z,turn);
    auto at=[&](float u,float v,float w){return p+(x*u+Y*v+z*w)*k;};
    auto box=[&](float u,float v,float w,V3 dims,Color tint){m.box(at(u,v,w),dims*k,tint,turn);};
    switch(id){
    case 1:
        m.rod(at(-.51f,.53f,0),at(.18f,-.17f,0),k*.071f,k*.056f,bronze,6);
        m.ball(at(.31f,-.31f,0),V3{.29f,.265f,.12f}*k,gilt,8,4);
        m.ball(at(.32f,-.31f,.064f),V3{.228f,.197f,.081f}*k,0x743914,8,4);
        for(int j=0;j<5;j++)m.rod(at(-.43f+.07f*j,.45f-.07f*j,-.061f),at(-.43f+.07f*j,.45f-.07f*j,.061f),k*.041f,k*.041f,pearl,4);
        break;
    case 2:
        for(int j=0;j<3;j++)for(int a=0;a<9;a++){
            float t0=a*1.29f+j*tau/3,t1=t0+1.29f;
            auto b=at(.13f*std::cos(t0),a*.1f-.46f,.13f*std::sin(t0));
            auto c=at(.13f*std::cos(t1),(a+1)*.1f-.46f,.13f*std::sin(t1));
            m.rod(b,c,.081f*k,.081f*k,j==0?0xbd4529:j==1?pearl:gilt,5);
        }
        gem(m,at(0,.62f,0),.147f*k,.22f*k,fire);break;
    case 3:
        m.ball(p,V3{.49f,.39f,.47f}*k,0x836238,7,4);
        m.rod(at(0,.31f,0),at(0,.56f,0),.13f*k,.31f*k,bronze,7);
        orbit(m,at(0,.28f,0),x*(.39f*k),z*(.39f*k),.087f*k,gilt,13);
        box(.24f,.31f,.31f,{.38f,.51f,.035f},pearl);break;
    case 4:
        m.rod(at(0,-.29f,0),at(0,.32f,0),.26f*k,.47f*k,pearl,12);
        m.rod(at(0,.32f,0),at(0,.33f,0),.38f*k,.39f*k,0x3878a4,12);
        for(float s:{-1.f,1.f})orbit(m,at(.431f*s,.05f,0),x*(.23f*k),Y*(.23f*k),.077f*k,gilt,16);
        break;
    case 5:
        box(0,0,0,{1.47f,.34f,.085f},0x704832);
        for(int j=-6;j<=6;j++)box(j*.104f,.08f,.049f,{.019f,j%3?.19f:.28f,.016f},light);
        break;
    case 6:
        box(0,0,0,{1.18f,.67f,.095f},0xbf182d);
        for(float s:{-1.f,1.f}){
            box(0,s*.28f,.062f,{1.09f,.029f,.017f},gilt);
            gem(m,at(.42f,s*.13f,.059f),.067f*k,.089f*k,coal,5);
        }
        box(-.18f,0,.059f,{.37f,.42f,.024f},pearl);break;
    case 7:
        m.ball(at(0,.24f,0),V3{.29f,.31f,.29f}*k,bronze,7,4);
        m.rod(at(0,-.42f,0),at(0,.24f,0),.39f*k,.285f*k,bronze,8);
        for(float y:{-.33f,.12f})orbit(m,at(0,y,0),x*(.398f*k),z*(.398f*k),.072f*k,light,16);
        gem(m,at(0,.04f,.34f),.14f*k,.17f*k,0xff976cff,4);break;
    case 8:
        for(int i=-1;i<=1;i++){
            box(i*.46f,0,0,{.072f,1.08f,.089f},gilt);box(0,i*.48f,0,{1.04f,.078f,.087f},gilt);
        }
        box(0,0,-.08f,{.91f,.91f,.064f},0xff38688a);gem(m,at(.21f,.21f,.04f),.124f*k,.19f*k,foam,5);break;
    }
}
void refugees(Mesh& m,const Game& g){
    const float t=g.save.trip.steady?0:g.worldTime;
    auto& plan=g.town();
    int i=plan.locate(g.hero.p,-4);
    if(i<0||g.dream.room>=0||!g.past().remembers(i))return;
    const auto center=plan.sites[i];
    int people=i==5?5:i==9?4:2;
    for(int j=0;j<people;j++){
        float a=.172f*t+j*1.14f+3.14f;
        float r=plotSize(i)*.72f;
        V3 p=center+ray(a)*r;
        if(length(p-g.hero.p)<1.83f)continue;
        const size_t start=m.faces.size();
        yard::passengerModel(m,p,t+j*1.34f,(j+i+g.land())%4,2+j%2,true);
        V3 axis=unit(cross(Y,ray(a)));
        auto transform=[&](V3 v){
            v-=p;return p+V3{v.x*axis.z+v.z*axis.x,v.y,v.z*axis.z-v.x*axis.x};
        };
        for(size_t n=start;n<m.faces.size();n++){
            Face& f=m.faces[n];f.a=transform(f.a);f.b=transform(f.b);f.c=transform(f.c);
            f.color=mix(f.color,aspectOf(g.land()).color,.29f);
        }
    }
    if(i==8){
        auto p=center+Y*(1.92f+.08f*std::sin(t));
        token(m,p,g.land(),1.11f,t*.57f);
    }
}
}
