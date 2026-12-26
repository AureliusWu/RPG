#include "Shipyard.h"

namespace tide::yard {
namespace {
constexpr Color tar=0x1a202a;
}
const Swatch& pigment(int id){
    static constexpr Swatch areas[]={
        {0x685447,0xd6a350,0x212e35,0x105364,0xb9352a,0xff86f8ed},
        {0x8f6642,0xe4b84e,0x382535,0x244155,0xd96326,0xffffc664},
        {0x4f6771,0x9fc8c5,0x282c46,0x122c42,0x3199a4,0xff87d6fa},
        {0x66535a,0xeaad77,0x312337,0x282449,0xb72f54,0xffe59aff},
        {0x4b555c,0xf2ac4e,0x2c2d39,0x143641,0xc04623,0xffffa75c},
        {0x455c69,0xe8ba72,0x192839,0x132e4c,0x638aaa,0xff85ebed},
        {0x676080,0xcdb573,0x252436,0x36235b,0x9547a7,0xffeeb4ff},
        {0x71523e,0xebb451,0x372238,0x4a213a,0xb63557,0xfff9ac77},
        {0x365054,0x97e3ca,0x1c3337,0x10353c,0x269d86,0xff9ff8e9},
        {0x885750,0xe8a958,0x412233,0x482639,0xdd4a46,0xffffe691},
        {0x756b68,0xedc58a,0x342739,0x203251,0xbd762d,0xff9fc4ff},
        {0x46547b,0xb7abf4,0x212746,0x222151,0x7767e3,0xffd3acff},
        {0x5a664e,0xe6c17d,0x1b3742,0x17474f,0x7f9162,0xff78f4d8},
        {0x585056,0xf4d88c,0x251c34,0x291c43,0xbd2944,0xffffc086},
        {0x556673,0x90e0eb,0x15263a,0x142f52,0x31499e,0xff8bc9fc},
        {0x88604a,0xf9bf70,0x42283c,0x244557,0xa43c28,0xffffe99c}
    };
    return areas[std::clamp(id,0,int(sizeof(areas)/sizeof(Swatch))-1)];
}
void greatBell(Mesh& m,V3 p,float s,Color tint,float swing){
    V3 down={std::sin(swing),-std::cos(swing),0};
    auto axis=[&](float y){return p+down*(y*s);};
    m.rod(axis(-.24f),axis(.1f),.155f*s,.145f*s,bronze,6);
    m.rod(axis(.025f),axis(.295f),.26f*s,.53f*s,bronze,12);
    m.rod(axis(.292f),axis(.89f),.52f*s,.58f*s,0x956841,12);
    m.rod(axis(.88f),axis(1.12f),.58f*s,.79f*s,bronze,12);
    for(float y:{.3f,.405f,.88f,1.11f}){
        float r=(y>1?.82f:y>.6f?.618f:.556f)*s;
        m.rod(axis(y),axis(y+.055f),r,r,y==.405f?tint:gilt,12);
    }
    m.rod(axis(1.15f),axis(1.17f),.735f*s,.726f*s,coal,12);
    m.rod(axis(1.16f),axis(1.39f),.075f*s,.075f*s,gilt,6);
    gem(m,axis(1.43f),.146f*s,.19f*s,tint,6,down);
    V3 lateral={-down.y,down.x,0};
    for(int j=0;j<8;j++){
        V3 a=ray(tau*j/8.f);
        gem(m,axis(.657f)+(lateral*a.x+Z*a.z)*(.566f*s),.065f*s,.173f*s,j%2?bronze:tint,4,down);
    }
}
void shrine(Mesh& m,V3 p,Color c,float k){
    m.rod(p,p+Y*(.17f*k),.4f*k,.37f*k,bronze,6);
    m.rod(p+Y*(.17f*k),p+Y*(.83f*k),.21f*k,.12f*k,coal,6);
    m.rod(p+Y*(.83f*k),p+Y*(.98f*k),.23f*k,.39f*k,bronze,6);
    m.rod(p+Y*(.98f*k),p+Y*(1.62f*k),.29f*k,.27f*k,c,6);
    for(int i=0;i<3;i++){
        V3 at=p+ray(tau*i/3)*.3f*k;
        m.rod(at+Y*.94f*k,at+Y*1.65f*k,.035f*k,.03f*k,bronze,4);
    }
    m.rod(p+Y*1.6f*k,p+Y*1.88f*k,.52f*k,.17f*k,deep,6);
    gem(m,p+Y*1.94f*k,.1f*k,.22f*k,gilt);
}
void anchor(Mesh& m,V3 p,float k,float angle,Color trim){
    V3 u=orient(X,angle),v=Y;
    auto point=[&](float x,float y){return p+(u*x+v*y)*k;};
    m.rod(point(0,-1.05f),point(0,1.18f),k*.15f,k*.088f,0x51747a,6);
    orbit(m,point(0,1.26f),u*k*.255f,Y*k*.255f,.081f*k,trim,10);
    m.rod(point(-.69f,.59f),point(.69f,.59f),.106f*k,.12f*k,trim,6);
    for(float s:{1.f,-1.f}){
        m.rod(point(0,-.91f),point(s*.66f,-.702f),k*.18f,k*.145f,0x648888,5);
        m.rod(point(s*.65f,-.702f),point(s*.98f,-.12f),k*.178f,k*.11f,trim,5);
        m.rod(point(s*.81f,-.36f),point(s*1.08f,.056f),.27f*k,0,trim,4);
    }
}
void ship(Mesh& m,V3 p,float scale,float a,const Swatch& c,bool mast){
    const V3 across=orient(X,a),ahead=orient(Z,a);
    auto q=[&](float x,float y,float z){return p+(across*x+Y*y+ahead*z)*scale;};
    for(float sign:{-1.f,1.f}){
        auto hull=[&](float t,float row){
            const float rise=std::abs(t*t*t);
            return q(sign*(1.37f-.94f*rise)*(.7f+.3f*row),-.96f+row+.58f*rise,t*3.95f);
        };
        for(int j=-4;j<4;++j){
            float t=j*.25f,u=t+.25f;
            m.quad(hull(t,0),hull(u,0),hull(u,1),hull(t,1),shade(c.deck,.58f+.065f*(j&1)));
            m.rod(hull(t,1),hull(u,1),.081f*scale,.081f*scale,c.trim,5);
            m.quad(hull(t,1),hull(u,1),q(0,.001f,u*3.95f),q(0,0,t*3.95f),shade(c.deck,.85f+.1f*(j&1)));
        }
        m.rod(q(0,0,sign*3),q(0,1.3f,sign*4.6f),.2f*scale,.12f*scale,c.base,6);
        gem(m,q(0,1.32f,sign*4.6f),.17f*scale,.31f*scale,c.burn);
        if(!mast)continue;
        rope(m,q(0,5.27f,0),q(0,.35f,sign*3.6f),.35f*scale,c.trim,.029f*scale);
    }
    if(!mast)return;
    m.rod(q(0,0,0),q(0,6.15f,0),.155f*scale,.085f*scale,tar,7);
    for(int j=0;j<=3;j++){
        float y=1.22f+j*1.32f,w=2.61f-j*.34f;
        m.rod(q(-w,y,0),q(w,y,0),.054f*scale,.042f*scale,c.trim,6);
    }
    for(int j=0;j<6;j++){
        auto sail=[&](float t,float v){return q(t*(2.56f-1.05f*v),1.22f+3.93f*v,.17f+.64f*std::sin(v*3.14f)-.11f*t*t);};
        float t=j/3.f-1,u=t+.3333f;
        for(int row=0;row<5;row++){
            float v=row*.2f;
            m.quad(sail(t,v),sail(u,v),sail(u,v+.2f),sail(t,v+.2f),
                shade(j==1||j==4?0xf1d58e:c.cloth,.82f+.042f*row));
        }
    }
    m.tri(q(0,6.05f,0),q(0,5.28f,0),q(2.36f,5.8f,0),c.cloth);
}
void tower(Mesh& m,V3 p,float h,const Swatch& c){
    float a=std::min(h*.22f,1.36f);
    m.rod(p-Y*2.f,p+Y*h,a*1.36f,a*.8f,c.base,8);
    for(int i=0;i<4;i++){
        V3 at=p+Y*(i*h*.31f);
        m.rod(at,at+Y*.17f,a*(1.41f-.142f*i),a*(1.43f-.142f*i),i==3?c.trim:c.deck,8);
    }
    m.rod(p+Y*h,p+Y*(h+1.34f),.81f*a,.78f*a,c.burn,8);
    for(int j=0;j<8;j++){
        V3 pos=p+Y*h+ray(j*tau/8)*(.828f*a);
        m.rod(pos,pos+Y*1.55f,.082f,.065f,c.base,4);
    }
    m.rod(p+Y*(h+1.33f),p+Y*(h+2.f),1.45f*a,.77f*a,c.cloth,8);
    m.rod(p+Y*(h+2),p+Y*(h+3.4f),.78f*a,.015f,c.trim,8);
}
void hullMark(Mesh& m,V3 p,float s,Color ink){
    disk(m,p,s,.064f,ink,48);
    disk(m,p,s*.835f,.036f,ink,24,.2f);
    for(int j=0;j<17;++j){
        V3 d=ray(j*tau/17);
        band(m,p+d*s*.9f,p+d*s*(j==0?1.36f:1.11f),j==0?.16f:.066f,ink);
    }
    for(float i:{-1.f,1.f}){
        V3 n=p+Z*(s*.51f),tail=p-Z*(s*.71f);
        m.tri(n,tail,p+X*(s*.48f*i)-Z*(s*.21f),i<0?ink:shade(ink,.56f));
    }
}
}
