#include "Shipyard.h"

namespace tide::yard {
namespace {
void cask(Mesh& m,V3 p,float k){
    auto at=[&](float level){return p+Y*(level*k);};
    m.rod(p,at(.69f),.44f*k,.55f*k,0x5c3423,9);
    m.rod(at(.69f),at(1.36f),.55f*k,.44f*k,0x885533,9);
    for(float h:{.1f,.62f,1.2f}){
        float r=(h>.2f&&h<.9f?.568f:.493f)*k;
        m.rod(at(h),at(h+.08f),r,r,bronze,9);
    }
    m.rod(at(1.36f),at(1.38f),.4f*k,.4f*k,0x75492b,9);
    gem(m,at(1.4f)+X*.22f,.09f,.053f,deep);
}
void seabed(Mesh& m,V3 p,const Swatch& c,float r){
    for(float sign:{1.f,-1.f}){
        V3 sideways=X*sign;
        auto hull=[&](float z,float y){
            return p+sideways*(r+.3f+y*.36f-1.12f*z*z/(r*r))+Z*z+Y*y;
        };
        for(int i=-5;i<5;i++){
            if(i>=-2&&i<2)continue; // Door cut into both sides of the hull.
            float z=i*2.33f;
            for(int j=0;j<=6;j++){
                float y=-2.17f+.69f*j;
                m.quad(hull(z,y),hull(z,y+.662f),hull(z+2.33f,y+.662f),hull(z+2.33f,y),
                    j==5?c.cloth:j==6?bronze:shade(c.deck,.68f+j*.073f));
            }
        }
        for(int j=-5;j<=5;j++){
            if(std::abs(j)<2)continue;
            float z=j*2.33f,h=std::abs(j)==2?5.8f:3.94f+(j+5)%3;
            V3 a=hull(z,-2),b=hull(z,2.63f)-sideways*.59f;
            V3 tip=b-sideways*2.f+Y*(h-2.63f);
            m.rod(a,b,.47f,.32f,0xbba178,6);
            m.rod(b,tip,.341f,.163f,0xead0a2,6);
            V3 end=tip-sideways*(j<0?2.43f:.96f)+Y*.43f;
            m.rod(tip,end,.18f,.041f,pearl,5);
            if(j<0){
                rope(m,end,b-sideways*1.4f,.36f,bronze,.04f);
                gem(m,b-sideways*1.4f,.246f,.43f,j==-2?foam:fire,6);
            }
        }
        V3 bulk=p+sideways*7.83f-Z*(r+.65f);
        for(int j=0;j<6;++j){
            float y=.69f*j;
            auto a=bulk+Y*y;
            m.box(a,{8.f,.65f,.63f},j==4?c.cloth:shade(c.deck,.55f+.1f*j));
            if(j==2||j==3){
                for(float x:{-2.5f,0.f,2.5f})m.box(a+X*x+Z*.34f,{1.38f,.48f,.15f},j==2?fire:light);
            }
        }
        for(int j=0;j<3;j++)cask(m,bulk+Z*1.4f+X*(j*1.2f-1.2f),j==0?.98f:.7f);
        m.box(p+sideways*3.91f-Z*r+Y*2.6f,{.52f,5.48f,.48f},bronze);
    }
    // Split lintel leaves the player and all ground cues visible.
    m.box(p-Z*r+Y*5.08f,{9.18f,.62f,.78f},c.deck);
    for(float side:{-1.f,1.f}){
        V3 q=p-Z*r+X*3.13f*side;
        rope(m,q+Y*4.88f,q+Y*3.5f,0.,bronze,.11f);
        greatBell(m,q+Y*3.5f,.67f,fire);
    }
}
void press(Mesh& m,V3 p,const Swatch& c){
    m.box(p+Y*.62f,{4.3f,1.2f,2.8f},c.base);
    m.box(p+Y*1.34f,{4.41f,.26f,2.97f},bronze);
    for(int j=0;j<2;++j){
        V3 axis=p+Y*(2.27f+1.26f*j);
        m.rod(axis-X*1.87f,axis+X*1.87f,.68f,.68f,deep,12);
        for(int i=-3;i<=3;++i)m.rod(axis+X*(i*.55f),axis+X*(i*.55f+.1f),.72f,.72f,c.trim,12);
    }
    for(float s:{1.f,-1.f})m.box(p+Y*2.84f+X*s*1.95f,{.25f,3.25f,.64f},bronze);
    m.quad(p-X*1.53f+Y*2.94f,p+X*1.53f+Y*2.94f,p+X*1.53f+Y*1.55f+Z*2.8f,p-X*1.53f+Y*1.55f+Z*2.8f,pearl);
    for(int i=-2;i<=2;i++){
        V3 top=p+X*(.57f*i)+Y*2.87f+Z*.26f;
        for(int j=0;j<6;++j){
            V3 a=top+(Z*.36f-Y*.18f)*float(j);
            m.rod(a-X*.156f,a+X*.156f,.046f,.046f,(i==0&&j==4)?c.cloth:c.base,4);
        }
    }
}
}
void quayDress(Mesh& m,const Berth& b,const Swatch& c,int area,int index){
    const float r=b.size();
    V3 p=b.pos();
    if(b.job==Job::Hull){seabed(m,p,c,r);return;}
    if(area==2&&(b.job==Job::Wheel||b.job==Job::Glass||b.job==Job::Camp)){
        for(float s:{-1.f,1.f})press(m,p-Z*(r+.85f)+X*(s*.65f*r),c);
    }
    for(float s:{-1.f,1.f}){
        V3 aft=p-Z*(r-.88f)+X*s*(r-1.13f);
        if(area==1||b.job==Job::Cache||b.job==Job::Mate){
            for(int j=0;j<3;j++)cask(m,aft+Z*(1.17f*j),.73f+.17f*((index+j)%3));
            V3 rug=aft+Z*1.12f-X*s*1.77f+Y*.071f;
            m.box(rug,{1.94f,.037f,4.f},c.cloth);
            for(float t:{-1.f,1.f})m.box(rug+Z*t*1.7f+Y*.033f,{1.89f,.035f,.12f},pearl);
        }
        if(area==3){
            for(int j=0;j<7;j++){
                V3 q=aft-X*(s*j*.65f);
                m.rod(q,q+Y*(.45f+.16f*(j%4)),.114f,.109f,0xf1ccab,6);
                gem(m,q+Y*(.58f+.16f*(j%4)),.091f,.199f,j%3?fire:c.burn);
            }
        }
        if(b.job==Job::Kiln||b.job==Job::Seal){
            V3 furnace=aft+X*1.64f*s-Z*1.6f;
            for(int j=0;j<6;++j){
                V3 q=furnace+Y*(j*.36f);
                float w=1.75f-.15f*j;
                m.rod(q,q+Y*.4f,w,w-.05f,j%2?c.base:bronze,8);
            }
            m.rod(furnace+Y*2.21f,furnace+Y*2.26f,.84f,.84f,fire,8);
            for(int j=0;j<4;j++){
                V3 q=furnace+ray(tau*j*.25f)*.47f;
                gem(m,q+Y*2.55f,.33f,.84f+.24f*(j%2),j%2?fire:alarm);
            }
        }
        if(b.boss()){
            V3 q=aft-X*s*4.27f-Z*1.75f;
            for(int k=0;k<9;k++){
                V3 link=q+X*(s*k*.65f)+Y*(.27f+k*k*.045f);
                V3 d=unit(X*s+Y*(.12f*k));
                orbit(m,link,d*.64f,(k%2?Z:Y)*.43f,.155f,bronze,9);
            }
        }
    }
}
}
