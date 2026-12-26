#include "Shipyard.h"

namespace tide {
// Local nose points towards -Z. The tail undulates vertically, with a
// phase delay along the spine, and hinges horizontally under a tail blow.
void nightWhale(Mesh& m,const Game& g,const Fighter& f){
    using namespace arch;
    const float clock=g.worldTime;
    float scale=g.save.trip.steady?.24f:1;
    float t=clock*2.46f,phase=f.pct();
    float prime=f.state==Act::Windup?ease(phase):0;
    float cast=f.state==Act::Attack?ease(f.elapsed*9)*ease(1.32f-phase*1.36f):0;
    float slump=f.state==Act::Stun?.57f+.13f*std::sin(phase*7):0;
    const bool locked=g.watch.wards>0;
    const Color luminous=locked?0xffff604f:f.phase==3?0xffffb852:f.phase==2?0xff89aaff:foam;
    Color body=0x193859,spine=0x355878,underside=0x84b6b8,edge=0xb88754;
    if(!g.save.trip.steady&&f.flash>0)body=mix(body,pearl,f.flash*.78f);
    constexpr int rings=13,sides=12;
    struct CrossSection {float z,w,h,rise;};
    constexpr CrossSection crossSection[rings]={
        {-2.23f,.08f,.08f,.18f},{-2.07f,.84f,.54f,.11f},{-1.69f,1.36f,.92f,.04f},
        {-.98f,1.64f,1.24f,0},{-.12f,1.71f,1.39f,0},{.84f,1.58f,1.28f,-.01f},
        {1.68f,1.24f,1.08f,0},{2.4f,.97f,.91f,.07f},{3.04f,.74f,.72f,.17f},
        {3.71f,.59f,.52f,.24f},{4.28f,.47f,.37f,.35f},{4.92f,.31f,.24f,.46f},
        {5.51f,.19f,.12f,.49f}
    };
    V3 p[rings][sides],mid[rings];
    for(int i=0;i<rings;i++){
        auto r=crossSection[i];
        float u=i/12.f;
        float offset=scale*(.154f+u*u*.73f)*std::sin(t-u*3.23f);
        float roll=static_cast<float>(.18f*std::sin(1.31f*t-u*3.54f)*scale);
        float lift=1.63f+r.rise+offset-slump;
        float twist=scale*((prime*.71f-cast*1.23f)*u*u+.16f)*std::sin(t*.59f+u*2);
        lift+=prime*(.56f-u*.89f)+cast*(u*1.84f-.43f);
        mid[i]={twist,lift,r.z+cast*.31f};
        for(int j=0;j<sides;j++){
            float a=tau*j/sides+roll;
            p[i][j]=mid[i]+V3{std::sin(a)*r.w,std::cos(a)*r.h,0};
        }
        if(!i)continue;
        for(int j=0;j<sides;j++){
            int k=(j+1)%sides;
            Color shadeAt=j>=4&&j<=7?underside:j==0||j==11?spine:body;
            if(i==5||i==9)shadeAt=mix(shadeAt,edge,i==5?.36f:.5f);
            m.quad(p[i-1][j],p[i][j],p[i][k],p[i-1][k],shadeAt);
        }
    }
    for(int side:{1,-1}){
        float s=float(side);
        for(int i=2;i<=10;i++){
            int j=side>0?3:9;
            V3 v=p[i][j]+X*(s*.029f);
            m.rod(p[i-1][j]+X*(s*.035f),v,.044f,.041f,luminous,5);
            if(i>=5&&i<10){
                m.rod(v+Y*.19f,v+Y*.19f+X*(s*.015f),.14f,.129f,edge,6);
                m.ball(v+Y*.19f+X*(s*.04f),{.074f,.094f,.094f},luminous,6,3);
            }
        }
        V3 eye=p[3][side>0?3:9]+Y*.225f-X*s*.055f-Z*.28f;
        m.ball(eye,{.18f,.247f,.31f},bronze,7,4);
        m.ball(eye+X*s*.083f,{.144f,.184f,.218f},luminous,7,4);
        // Pectoral fin with a joint, trailing web and brass leading edge.
        V3 root=mid[5]+X*(1.14f*s)-Y*.21f;
        float flap=scale*.46f*std::sin(t-.84f)+prime*.63f-cast*.4f;
        V3 elbow=root+V3{1.22f*s,flap,.48f};
        V3 wing=elbow+V3{1.04f*s,flap+.25f,1.47f};
        V3 inner=root+Z*1.66f+X*(.61f*s);
        m.quad(root,elbow,wing,inner,spine);
        m.tri(root,inner,mid[7],body);
        m.rod(root,elbow,.18f,.094f,edge,7);m.rod(elbow,wing,.098f,.023f,luminous,6);
        m.rod(inner,wing,.082f,.027f,bronze,6);
        for(int j=0;j<3;j++){
            V3 base=root+(inner-root)*((j+1)*.21f);
            V3 tip=elbow+(wing-elbow)*((j+1)*.27f);
            m.rod(base+Y*.032f,tip+Y*.032f,.051f,.023f,j==0?luminous:edge,5);
        }
        V3 base=mid[11],fork=mid[12]+Z*.41f;
        V3 high=base+V3{.88f*s,.19f,.29f},tip=fork+V3{1.95f*s,.62f+.42f*std::sin(t-2.5f),.79f};
        m.quad(base,high,tip,fork,spine);
        m.rod(high,tip,.135f,.035f,edge,6);m.rod(fork,tip,.088f,.038f,luminous,6);
        // Whiskers show the current bearing even in a tight turn.
        V3 last=mid[0]+X*.51f*s-Y*.22f;
        for(int j=1;j<=7;j++){
            float u=j/7.f;
            V3 next=mid[0]+V3{(.51f+1.73f*u)*s,-.22f+.24f*std::sin(u*5+t*.68f),-.38f*std::sin(u*4)+1.4f*u*u};
            m.rod(last,next,.041f,.029f,edge,5);last=next;
        }
        gem(m,last,.086f,.23f,luminous);
    }
    for(int j=0;j<4;j++){
        V3 v=p[6+j][0];m.tri(v,v+Y*(.59f-j*.078f)+Z*.43f,v+Z*.77f,edge);
    }
    V3 saddle=p[4][0];
    m.rod(saddle-Y*.13f,saddle+Y*.15f,.86f,.71f,bronze,10);
    V3 centre=saddle+Y*.77f;
    gem(m,centre,.41f,.77f,luminous,8);
    for(int j=0;j<3;j++){
        V3 axis=ray(j*1.0472f+clock*.31f*scale);
        orbit(m,centre,axis*.75f,Y*.87f,.076f,j==2?light:edge,25);
    }
    if(locked)for(int k=0;k<2;k++)orbit(m,mid[4],X*1.96f,(Y+Z*(k?.67f:-.67f))*1.76f,.134f,luminous,32,.22f);
}
}
