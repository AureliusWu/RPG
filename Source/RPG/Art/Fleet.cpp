#include "Sails.h"

namespace tide::sail {
namespace {
struct ShipColor {Color keel,deck,rib,fabric,edging,lantern;};
constexpr ShipColor pennon[]={
    {0x1d3743,0x8c6645,0xc9924f,0xfdf2c1,0xd35f35,0xff8dffef},
    {0x14222e,0x885533,0xe4aa5a,0x388393,0xfde092,0xff92d8ff},
    {0x281c42,0x816348,0xe2ad4f,0x8c6ab3,0xffd49f,0xffffcf81},
    {0x291726,0x8c4b30,0xc8703b,0xaf312d,0xffb445,0xffff4a22},
    {0x341e24,0x99644a,0xe39255,0x89302c,0xffcb8f,0xffff6a29},
    {0x233342,0x6a6460,0xd88739,0xd97134,0x242337,0xffffa341},
    {0x322233,0x8c6855,0x9b7364,0x36334d,0xe6924e,0xffff713a},
    {0x271b3b,0x694272,0xd1895c,0x653475,0xf7848f,0xffff608c},
    {0x1f162a,0x9e6133,0xe6a048,0xc33938,0xfdda6f,0xffffaf47}
};
Color dyed(Color c,float flash){return flash>0?mix(c,0xfff3d8,.84f*std::clamp(flash/.28f,0.f,1.f)):c;}
void hull(Mesh& m,const Frame& f,float scale,const ShipColor& colors,float flash,bool heavy){
    constexpr float section[][3]={{-1.57f,.38f,.63f},{-.95f,.69f,.48f},{.12f,.73f,.42f},
        {1.03f,.53f,.56f},{1.83f,.024f,.88f}};
    for(float side:{-1.f,1.f}){
        for(int j=0;j<4;j++){
            auto rim=[&](int k,float h,float width){
                auto& row=section[k];
                return f(row[1]*side*width*(heavy?1.1f:1.f),row[2]*h,row[0]);
            };
            auto panel=[&](float a,float aw,float b,float bw,Color paint){
                m.quad(rim(j,a,aw),rim(j+1,a,aw),rim(j+1,b,bw),rim(j,b,bw),dyed(paint,flash));
            };
            panel(-.5f,.4f,.17f,.82f,colors.keel);
            panel(.17f,.82f,.34f,.94f,colors.rib);
            panel(.34f,.94f,.82f,1.f,shade(colors.keel,1.23f));
            panel(.82f,1.f,1,1.04f,colors.rib);
            panel(1,1.04f,1,0,j%2?colors.deck:shade(colors.deck,.84f));
            m.rod(rim(j,1.18f,1.11f),rim(j,.1f,.87f),.042f*scale,.033f*scale,colors.rib,4);
        }
        m.rod(f(side*.46f,.5f,-1.33f),f(side*.6f,1.11f,-1.59f),scale*.057f,scale*.045f,coal,5);
        gem(m,f(side*.62f,1.17f,-1.62f),scale*.102f,scale*.18f,colors.lantern);
    }
    m.quad(f(-.39f,-.07f,-1.58f),f(.39f,-.07f,-1.58f),f(.39f,.63f,-1.58f),f(-.39f,.63f,-1.58f),colors.keel);
    m.rod(f(0,.54f,1.32f),f(0,1.13f,2.08f),.087f*scale,.047f*scale,colors.rib,5);
    gem(m,f(0,1.18f,2.14f),.141f*scale,.17f*scale,colors.lantern,5,f.z/scale);
}
void canvas(Mesh& m,const Frame& f,float scale,float time,float size,float height,float at,float skew,
    const ShipColor& colors,bool heavy,bool stripeCloth,bool steady){
    float h=height+1.85f*size;
    auto point=[&](int i,int j){
        float u=i*.5f-1,v=j*.25f;
        float w=(heavy?.97f:1.f-v*.42f);
        float billow=(1-std::abs(2*v-1))*.46f+(1-u*u)*.11f;
        float wave=steady?0.f:.076f*std::sin(time*4.38f+i*.78f+v*2)*v;
        return f(size*w*u,height+v*size*1.85f-.129f*(1-u*u)+skew*u,at+size*(billow+wave+u*.29f));
    };
    for(int i=0;i<4;i++)for(int j=0;j<4;j++){
        Color cloth=(j==0||(stripeCloth&&i==1))?colors.edging:colors.fabric;
        if(j==3&&!stripeCloth)cloth=mix(cloth,pearl,.39f);
        m.quad(point(i,j),point(i+1,j),point(i+1,j+1),point(i,j+1),shade(cloth,i%2?.96f:1.06f));
    }
    for(int j:{0,4})m.rod(point(0,j),point(4,j),scale*.041f,scale*.04f,colors.rib,5);
    m.rod(f(0,.46f,at),f(0,h+.44f,at),scale*.082f,scale*.056f,colors.keel,6);
    gem(m,f(0,h+.45f,at),scale*.098f,scale*.19f,colors.lantern);
    for(int i:{0,4})rope(m,point(i,4),f(i? .58f:-.58f,.56f,at-.81f),.078f*scale,coal,.018f*scale,3);
    V3 a=point(2,1)+f.z*.052f,b=point(2,3)+f.z*.052f,c=point(2,2)+f.z*.095f;
    m.quad(a,c+f.x*.26f*size,b,c-f.x*.26f*size,colors.edging);
}
void streamer(Mesh& m,const Frame& f,float t,float h,float length,float width,Color paint,bool steady){
    V3 p=f(0,h,0);
    auto edge=[&](float a){
        float fold=steady?.04f:std::sin(t*5.37f-a*8);
        return p-f.z*(a*length)+f.x*(a*.5f+.27f*fold*a)+f.y*(.1f*fold*a-.32f*a);
    };
    for(int j=0;j<6;j++){
        float a=float(j)/6,b=float(j+1)/6;
        m.quad(edge(a),edge(b),edge(b)-f.y*width*(1-b*.6f),edge(a)-f.y*width*(1-a*.6f),j==3?gilt:shade(paint,1-j*.041f));
    }
}
}
void lugger(Mesh& m,V3 p,V3 d,float scale,float time,int design,int flag,float roll,float flash,bool enemy,bool steady){
    if(length(d)<.01f)d=-Z;
    bool queen=design==8,heavy=design==1||design==5||queen;
    const auto& paint=pennon[std::clamp(design,0,8)];
    float lean=steady?0:std::sin(time*2.74f+p.z*.18f)*.046f-roll*.154f;
    float bob=steady?0:std::sin(time*3.8f+p.x)*.068f;
    Frame f(p+Y*(.12f+bob),d,scale,lean,bob*.53f);
    hull(m,f,scale,paint,flash,heavy);
    if(design==4){
        for(float k:{-1.f,1.f})for(int i=0;i<4;i++){
            float z=.43f-i*.43f;
            float sweep=steady?-.6f:std::sin(time*6.66f)*.48f-.38f;
            m.rod(f(.42f*k,.54f,z),f(1.33f*k,.09f,z+sweep),.036f,.05f,gilt,5);
            m.rod(f(1.21f*k,.16f,z+sweep*.81f),f(1.65f*k,.025f,z+sweep*1.42f),.07f,.152f,paint.rib,4);
        }
        m.rod(f(0,.36f,0),f(0,1.82f,0),.096f,.073f,coal,5);
        streamer(m,f,time,1.78f,1.37f,.67f,paint.fabric,steady);
    }else if(design==5){
        m.rod(f(0,.4f,0),f(0,.85f,0),scale*.57f,scale*.47f,paint.keel,8);
        m.rod(f(0,.85f,0),f(0,1.37f,.71f),scale*.348f,scale*.32f,paint.rib);
        m.rod(f(0,1.37f,.71f),f(0,1.4f,.76f),scale*.256f,scale*.27f,paint.lantern);
        canvas(m,f,scale,time,.57f,1.2f,-.91f,0,paint,true,false,steady);
    }else{
        float wide=queen?1.26f:heavy?.97f:design==2?.74f:.94f;
        canvas(m,f,scale,time,wide,.86f,0,design==0?.22f:.04f,paint,heavy,enemy&&!queen,steady);
        if(queen||design==2)canvas(m,f,scale,time,.54f,.68f,-1.07f,-.17f,paint,false,false,steady);
        if(!enemy||queen){
            Color flags[]={0xf39343,0xf5e192,0xdd5438,0x76c8d5,0x76d48b,0xd87227,0xdda6eb,0x6c78cf,0xfbfbeb};
            streamer(m,f,time,1.21f+wide*1.85f,queen?3.41f:1.7f,queen?.7f:.42f,
                     queen?0xe63c24:flags[std::clamp(flag,0,SeaCount)],steady);
        }
        if(heavy||design==2){
            for(float k:{-1.f,1.f}){
                if(design==2){
                    m.rod(f(.62f*k,.58f,-.15f),f(.93f*k,1.27f,-.2f),.042f,.039f,gilt);
                    yard::greatBell(m,f(.94f*k,.93f,-.2f),.245f,gilt,lean);
                }else for(float z:{-.69f,.32f})
                    m.rod(f(k*.46f,.57f,z),f(k*.94f,.72f,z+.57f),scale*.105f,scale*.136f,coal,6);
            }
        }
    }
    V3 axis=cross(d,Y);
    orbit(m,p+Y*.063f,axis*(scale*.87f),d*(scale*1.83f),.85f*scale,0x0b2433,22);
}
}
