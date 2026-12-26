#include "Carvings.h"

namespace tide::basalt {
const Stonework& colours(int island){
    static constexpr Stonework colors[]={
        {0x756557,0x493c3f,0xa77842,0x387177,0xff96e4ec,0x102837},
        {0x694345,0x3a2332,0xe1a04d,0xbb4e35,0xffffbb57,0x381c2b},
        {0x536646,0x293736,0x93ab69,0x317252,0xffacff82,0x122c28},
        {0x768c98,0x393956,0xe4ba74,0x31567d,0xffb1eaf8,0x1e294a},
        {0x765145,0x382b34,0xd18d50,0x7b3731,0xffff8841,0x391923},
        {0x714457,0x37243c,0xd59761,0xb64565,0xffff93c8,0x2a172f},
        {0x404164,0x1e1d37,0xb99665,0x5c66ab,0xffc2a9ff,0x17172f},
        {0x384c64,0x192335,0x807557,0x3357a5,0xff89ccff,0x131831}
    };
    return colors[std::clamp(island,1,SeaCount)-1];
}
void pulley(Mesh& m,V3 p,V3 d,Color glow,float s){
    auto u=cross(Y,d);
    for(float k:{-1.f,1.f}){
        V3 a=p+u*(k*.67f*s);
        m.rod(a,a+Y*(1.47f*s),s*.16f,s*.12f,0x633e2c,5);
        m.rod(a+Y*(1.28f*s),a+Y*(1.47f*s),s*.18f,s*.15f,gilt,6);
    }
    m.rod(p+Y*s-u*s,p+Y*s+u*s,.181f*s,.181f*s,bronze,7);
    orbit(m,p+Y*s,Y*(s*.56f),u*(s*.56f),s*.12f,glow,12);
    gem(m,p+Y*s,.142f*s,.32f*s,glow,6);
}
void spire(Mesh& m,V3 p,float k,int sea,int shape){
    const auto& c=colours(sea);
    Stream rng{unsigned(shape*4967+14829)};
    if(sea==1){
        // Salt faces and chains for the old weighing hoists.
        for(int j=0;j<4;j++){
            V3 base=p+ray(tau*j/4)*(k*.55f);
            V3 head=base+Y*(rng.between(.7f,2.46f)*k)+X*((j-1.5f)*.43f*k);
            m.rod(base-Y*k,head,k*.48f,k*.19f,j%2?0x8eafac:0x5a7074,5);
            gem(m,head,k*.26f,k*.5f,0xc1d1c5,4,unit(head-base));
        }
    }else if(sea==2||sea==6){
        float height=(sea==2?4.26f:3.36f)*k;
        V3 top=p+Y*height;
        m.rod(p,top,k*.21f,k*.13f,c.stone,7);
        if(sea==2){
            m.rod(top-X*k*1.41f,top+X*k*1.41f,.114f*k,.126f*k,bronze,6);
            for(float side:{-1.f,1.f}){
                V3 a=top+X*(1.13f*k*side);
                m.rod(a,a-Y*k,k*.03f,k*.031f,coal,4);
                m.rod(a-Y*k,a-Y*(k*1.79f),k*.32f,k*.24f,c.lamp,6);
                m.rod(a-Y*(k*1.88f),a-Y*(k*1.72f),k*.267f,k*.35f,c.stone,6);
                gem(m,a-Y*(k*2.17f),k*.1f,k*.29f,c.accent);
            }
        }else{
            for(int i=0;i<10;i++){
                V3 a=top+ray(tau*i/10)*k*1.88f-Y*.69f*k;
                V3 b=top+ray(tau*(i+1)/10)*k*1.88f-Y*.69f*k;
                m.tri(a,b,top,i%2?c.accent:0xe1a166);
                m.rod(a,top,.033f*k,.039f*k,gilt,4);
                gem(m,a-Y*.27f*k,k*.079f,k*.32f,c.lamp,5);
            }
        }
    }else if(sea==3){
        m.rod(p-Y*k,p+Y*(k*2.66f),.61f*k,.28f*k,0x47332f,6);
        for(int i=0;i<7;i++){
            V3 d=ray(i*2.39996f)*k;
            V3 end=p+Y*(k*(2.1f+i*.27f))+d*1.47f;
            m.rod(p+Y*k*(1.36f+i*.18f),end,.18f*k,.056f*k,0x5c402d,6);
            m.ball(end,{1.1f*k,.77f*k,1.04f*k},i%2?0x4b925d:0x367357,5,3);
            gem(m,end-Y*.76f*k,k*.087f,k*.19f,c.lamp,4);
        }
    }else if(sea==4){
        m.rod(p-Y*k,p+Y*k,1.18f*k,.84f*k,c.accent);
        m.rod(p+Y*k,p+Y*2.34f*k,.84f*k,1.34f*k,0xd3e5ee,10);
        m.rod(p+Y*2.34f*k,p+Y*2.95f*k,1.34f*k,.58f*k,c.tile,10);
        m.rod(p+Y*2.95f*k,p+Y*3.36f*k,.58f*k,.86f*k,0xcad6e3);
        orbit(m,p+Y*3.39f*k,X*(.93f*k),Z*(.93f*k),.18f*k,gilt,12);
        for(int i=0;i<8;i++)gem(m,p+ray(tau*i/8)*1.21f*k+Y*2.19f*k,k*.124f,k*.41f,c.accent,4);
    }else if(sea==5){
        m.rod(p,p+Y*2.53f*k,.99f*k,.63f*k,c.stone,9);
        for(int i=0;i<4;i++){
            V3 at=p+Y*((i*.6f+.35f)*k);
            m.rod(at,at+Y*.18f*k,(1.04f-i*.081f)*k,(1.04f-i*.081f)*k,c.edge,9);
        }
        for(int i=0;i<6;i++){
            V3 a=p+Y*2.49f*k+ray(tau*i/6)*.37f*k;
            m.rod(a,a+Y*rng.between(.76f,2.56f)*k+X*.34f*k,.191f*k,.017f*k,c.lamp,5);
        }
    }else if(sea==7){
        V3 q=p+Y*2.6f*k;
        m.rod(p-Y*k,q,k*.83f,k*.13f,c.stone,6);
        gem(m,q,k*.45f,k*1.06f,c.lamp,5);
        for(int j=0;j<3;j++)orbit(m,q,ray(j*tau/3)*k*1.48f,Y*(k*1.48f),k*.106f,j?bronze:c.accent,23);
    }else{
        V3 v=ray(tau*.233f*shape);
        for(float j:{-1.f,1.f}){
            V3 a=p-Y*k+v*(j*.94f*k);
            for(int i=0;i<6;i++){
                V3 b=a+Y*k*.87f+v*(k*j*(.6f-.21f*i));
                m.rod(a,b,k*(.51f-i*.074f),k*(.45f-i*.074f),0xb5b2a1,6);
                a=b;
            }
            gem(m,a,k*.127f,k*.34f,c.lamp);
        }
    }
}
namespace {
void hillside(Mesh& m,const Grotto& map,int sea,int index,Stream& rng){
    const auto& b=map.rooms[index];
    auto& c=colours(sea);
    V3 p=b.spot();float r=b.r;
    auto way=[&](V3 dir){
        for(auto& path:map.paths){
            auto k=path.other(index);if(k<0)continue;
            if(dot(dir,unit(map.rooms[k].spot()-p))>.89f)return true;
        }
        return false;
    };
    const int n=b.boss()?33:23;
    for(int i=0;i<n;i++){
        V3 d=ray(tau*i/n),e=ray(tau*(i+1)/n);
        V3 a=p+d*r,edge=p+e*r;
        float x=rng.between(.91f,1.1f);
        V3 toe=p+d*r*x-Y*rng.between(1.61f,2.71f);
        V3 base=p+d*r*.63f-Y*12;
        m.quad(a,edge,toe+(e-d)*r,toe,shade(c.stone,x*1.23f));
        m.quad(toe,toe+(e-d)*r,base+(e-d)*r*.63f,base,shade(c.stone,x*.79f));
        if(i%3==0&&!way(d)){
            V3 cap=a+d*.61f;
            m.rod(cap-Y*9,cap+Y*.39f,1.11f,.95f,c.stone,6);
            if(d.z<.44f)spire(m,cap+Y*.25f,rng.between(.73f,1.39f),sea,index*100+i);
            else gem(m,cap+Y*.61f,.081f,.172f,c.lamp);
        }
        for(int j=0;j<4;j++){
            V3 a0=p+d*r*(j*.25f),b0=p+e*r*(j*.25f);
            V3 a1=a0+d*r*.25f,b1=b0+e*r*.25f;
            Color top=shade(c.tile,rng.between(.83f,1.11f));
            if(!j)m.tri(p,a1,b1,top);else m.quad(a0,a1,b1,b0,top);
            if(j!=0)band(m,a0+Y*.014f,b0+Y*.014f,.044f,shade(c.stone,1.36f));
            band(m,a0+Y*.015f,a1+Y*.015f,.034f,shade(c.stone,1.21f));
        }
    }
    disk(m,p+Y*.041f,r-.17f,.19f,c.edge,n,.067f);
    disk(m,p+Y*.049f,r-.44f,.093f,c.accent,n);
    for(int i=0;i<6;i++){
        V3 v=ray(tau*i/6);
        V3 a=p+v*(r*.52f)+Y*.033f;
        orbit(m,a,v*.61f,cross(Y,v)*.29f,.082f,c.edge,4);
    }
    if(b.boss()||b.camp()){
        for(int i=0;i<2;i++)disk(m,p+Y*.051f,r*(.31f+i*.041f),.077f,c.edge,n);
        for(int i=0;i<8;i++){
            V3 d=ray(i*tau/8);
            band(m,p+Y*.053f,p+Y*.053f+d*2.8f,.116f,c.accent);
        }
    }
}
void gallery(Mesh& m,const Grotto& map,const Trail& edge,int sea){
    const auto& c=colours(sea);
    auto& a=map.rooms[edge.a];auto& b=map.rooms[edge.b];
    V3 d=unit(b.spot()-a.spot()),side=cross(Y,d);
    V3 from=a.spot()+d*(a.r-.6f),to=b.spot()-d*(b.r-.6f);
    if(edge.cable()){
        for(int index:{edge.a,edge.b}){
            int dest=edge.other(index);
            V3 line=unit(map.rooms[dest].spot()-map.rooms[index].spot());
            V3 at=cleat(map,index,dest)+line*1.16f;
            pulley(m,at,line,gilt,1.06f);
        }
        // The haul line rises above the chasm. The character carries the
        // moving shackle; the beam is only as long as the actual crossing.
        V3 high=(from+to)*.5f+Y*7.89f;
        for(auto p:{from,to})rope(m,p+Y*.98f,high,.47f,bronze,.058f,9);
        gem(m,high,.26f,.61f,c.lamp,6);
        return;
    }
    float w=edge.width;
    int n=std::max(2,int(length(to-from)/.81f));
    float yaw=std::atan2(d.x,d.z);
    for(int j=0;j<n;j++){
        V3 at=from+(to-from)*((j+.5f)/n);
        m.box(at-Y*.144f,{2*w,.372f,length(to-from)/n-.028f},shade(c.tile,j%3==0?.84f:1.07f),yaw);
    }
    for(float k:{-1.f,1.f}){
        V3 a0=from+side*k*w,b0=to+side*k*w;
        m.rod(a0,b0,.122f,.116f,c.edge,6);
        for(float v:{0.f,.5f,1.f}){
            V3 at=a0+(b0-a0)*v;
            m.rod(at-Y*1.1f,at+Y*.72f,.14f,.11f,c.stone,6);
            m.rod(at+Y*.69f,at+Y*.75f,.178f,.188f,c.edge,6);
            gem(m,at+Y*.86f,.087f,.137f,c.lamp,4);
        }
    }
}
}
void scenery(Mesh& m,int sea){
    const auto& map=grotto(sea);const auto& c=colours(sea);
    Stream rng{unsigned(sea*31417)};
    m.box({0,-12.1f,0},{385,1,385},c.abyss);
    for(int j=-7;j<=7;j++)for(int k=-8;k<=7;k++){
        V3 p={j*13.f+rng.between(-5,5),-11.7f,k*13.f+rng.between(-4,4)};
        float r=rng.between(1.7f,6.1f);
        if(map.nearRoom(p+Y*11.7f,-4.f)>=0)continue;
        V3 top=p+Y*rng.between(1.f,7.7f);
        m.rod(p,top,r,r*.39f,shade(c.stone,.64f),6);
        if(rng.unitFloat()<.4f)spire(m,top,rng.between(.36f,.77f),sea,(j+8)*23+k);
    }
    for(int i=0;i<=map.last();++i)hillside(m,map,sea,i,rng);
    for(auto& edge:map.paths)gallery(m,map,edge,sea);
}
}
namespace tide {
void cavern(Mesh& m,int sea){basalt::scenery(m,sea);}
}
