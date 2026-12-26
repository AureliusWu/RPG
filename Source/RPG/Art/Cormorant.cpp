#include "Houseboat.h"

namespace tide {
namespace {
using namespace arch;
constexpr Color frame=0x37232a,trim=0xb57843,roan=0x743735,plank=0x9e6948,darkGreen=0x18373b;
float rail(float z){
    return 8.63f-std::max(0.f,std::abs(z)-10)*.38f-std::max(0.f,-z-14)*.42f;
}
void lamp(Mesh& m,V3 p,float r,Color skin){
    m.rod(p-Y*r*.7f,p+Y*r*.7f,r,r,skin,8);
    for(float s:{-1.f,1.f}){
        m.rod(p+Y*(s*r*.7f),p+Y*(s*r*1.19f),r,.53f*r,shade(skin,.64f),8);
        m.rod(p+Y*(s*r*1.19f),p+Y*(s*r*1.34f),.68f*r,.62f*r,gilt,8);
    }
    for(int j=0;j<6;j++){
        auto a=p+ray(tau*j/6)*(r*1.005f);
        m.rod(a-Y*r*.73f,a+Y*r*.73f,r*.038f,r*.038f,frame,4);
    }
    m.rod(p-Y*(1.27f*r),p-Y*(2.31f*r),.04f*r,.19f*r,0xb3361c,5);
}
void horizon(Mesh& m,Stream& random){
    for(int x=-33;x<33;x++)for(int j=-40;j<30;j++){
        float a=x*2.4f,z=j*2.4f;
        Color water=mix(0x062137,0x137073,.22f+.15f*std::sin(j*.66f+x*.42f)+random.between(0,.16f));
        if(std::abs(a)<15.f)water=mix(water,0x179c90,.33f);
        auto point=[](float xx,float zz){return V3{xx,-1.66f+.09f*std::sin(zz*2.f+xx),zz};};
        m.quad(point(a,z),point(a,z+2.4f),point(a+2.4f,z+2.4f),point(a+2.4f,z),water);
        if(random.unitFloat()<.21f){
            const auto p=V3{a+random.unitFloat()*1.6f,-1.54f,z+random.unitFloat()*2};
            m.tri(p-X*.69f,p+Z*.047f,p+X*random.between(.4f,1.8f),shade(water,1.75f));
        }
    }
    for(float s:{-1.f,1.f}){
        for(int k=0;k<40;k++){
            V3 p={s*random.between(11,28),-1.58f,random.between(-36,20)};
            float size=random.between(.36f,1.21f);
            m.rod(p-Y*.2f,p+Y*.33f*size,size,1.13f*size,0x552c24,8);
            m.rod(p+Y*.32f*size,p+Y*.36f*size,size,size,0xe59545,8);
            lamp(m,p+Y*(.86f*size),.37f*size,k%3?fire:foam);
            disk(m,p+Y*.048f,1.51f*size,.04f,0x7fc5ad,18,.22f);
        }
    }
    for(int j=-9;j<=9;j++){
        V3 p={j*4.f,-1.58f,-29-random.between(1,8)};
        float h=random.between(1.1f,6.4f);
        m.rod(p-Y*.5f,p+Y*h,3.2f,.88f,0x182f3b,6);
        m.rod(p+Y*(h-.3f),p+Y*(h+.22f),1.71f,1.8f,0x2f7260,8);
        if(j%3==0){
            for(int i=0;i<3;i++){
                m.rod(p+Y*(h+i),p+Y*(h+i+.84f),1-.14f*i,1-.14f*i,0xbb6446,8);
                m.rod(p+Y*(h+i+.84f),p+Y*(h+i+1),1.8f-.23f*i,1-.23f*i,darkGreen,8);
                m.box(p+V3{0,h+i+.4f,1-.12f*i},{.58f,.57f,.04f},fire);
            }
        }
    }
}
void shipFrame(Mesh& m,Stream& random){
    for(int k=0;k<46;k++){
        float z=-17.3f+k*.71f,edge=rail(z);
        m.box({0,-.52f,z},{edge*2,1,.715f},frame);
        float start=-edge;
        while(edge-start>.05f){
            float x=std::min(edge,start+random.between(2.9f,5.1f));
            m.box({(start+x)*.5f,-.072f,z},{x-start-.018f,.139f,.69f},shade(plank,random.between(.67f,1.04f)));
            if(x-start>1){
                for(float dx:{start+.14f,x-.14f})m.rod({dx,-.02f,z},{dx,.008f,z},.031f,.031f,frame,5);
                for(int r=0;r<3;r++){
                    V3 p={random.between(start+.41f,x-.45f),.001f,z+random.between(-.28f,.28f)};
                    m.tri(p-X*.33f,p+Z*.013f,p+X*.34f,shade(plank,.46f));
                }
            }
            start=x;
        }
        for(float s:{-1.f,1.f}){
            V3 p={s*edge,0,z};
            m.box(p-Y*.57f,{.47f,1.83f,.79f},roan);
            m.box(p+Y*.34f,{.51f,.073f,.812f},trim);
            if(k%3==0){
                V3 q={s*rail(z+2.13f),0,z+2.13f};
                m.rod(p-Y*.6f,p+Y*1.23f,.21f,.145f,frame,6);
                m.rod(p+Y*1.21f,p+Y*1.42f,.205f,.092f,bronze,6);
                if(k<45){
                    rope(m,p+Y,q+Y,.26f,gilt,.041f,6);
                    m.rod(p+Y*.59f,q+Y*.59f,.058f,.058f,roan,5);
                }
                if(k%6==0)lamp(m,p+Y*1.76f,.27f,fire);
            }
        }
    }
    for(float s:{-1.f,1.f}){
        auto bow=V3{s*4.7f,.46f,-17.12f};
        m.rod(bow,bow+V3{-.36f*s,3.69f,-1.9f},.35f,.055f,bronze,7);
        for(int j=0;j<7;j++){
            V3 a=bow+V3{-.055f*s,.44f,-.229f}*float(j);
            m.rod(a,a+V3{s*(.81f-.06f*j),1.1f,-.58f},.27f,.064f,j%2?roan:gilt,5);
        }
        m.rod(bow,bow-X*(s*4.68f),.22f,.22f,frame,6);
        for(float x:{1.5f,1.61f,2.21f})
            band(m,{s*x,.018f,-16.7f},{s*x,.018f,14.42f},x<1.6f?.05f:.027f,gilt);
        for(int k=0;k<29;k++){
            auto p=V3{s*1.89f,.026f,-16.32f+k*1.06f};
            band(m,p-Z*.18f,p+X*.15f,.046f,bronze);band(m,p+X*.15f,p+Z*.18f,.046f,bronze);
        }
    }
    m.box({0,.008f,-.72f},{2.93f,.016f,31.93f},0x702337);
    for(int j=0;j<5;j++){
        V3 p={0,.033f,12.38f-j*7.05f};
        disk(m,p,1.31f,.042f,gilt,48);
        disk(m,p,1.18f,.068f,bronze,36,.13f);
        disk(m,p,.42f,.053f,gilt,24);
        for(int l=0;l<8;l++){
            V3 d=ray(l*tau/8);
            auto q=p+d*.31f;
            m.tri(q+cross(d,Y)*.105f,q-cross(d,Y)*.105f,p+d*(l%2?.76f:1.11f),l%2?bronze:gilt);
        }
        if(j<4){
            for(float s:{-1.f,1.f})band(m,p+Z*(s*1.3f),p+Z*(s*2.54f),.057f,gilt);
            disk(m,p-Z*3.53f,.71f,.046f,bronze,4);
        }
    }
}
}
void openCanopy(Mesh& m,int id){
    auto p=workbench(id);
    const auto paint=legend(id);
    const Color cloth=shade(mix(paint.edge,paint.light,.25f),.68f)&0xffffff;
    V3 post=p-Z*2.08f;
    for(float s:{-1.f,1.f}){
        V3 q=post+X*(s*1.86f);
        m.rod(q,q+Y*3.52f,.126f,.102f,frame,8);
        for(float h:{.19f,2.63f,3.39f})m.rod(q+Y*h,q+Y*(h+.126f),.141f,.141f,gilt,8);
        auto head=q+Y*3.09f+Z*.83f;
        m.rod(q+Y*2.14f,head,.062f,.062f,trim,6);
        m.rod(q+Y*3.1f,head,.072f,.072f,gilt,5);
        lamp(m,head-Y*.44f,.19f,0xffb57431);
    }
    m.rod(post-X*2.18f+Y*2.92f,post+X*2.18f+Y*2.92f,.145f,.145f,frame);
    auto fabric=[&](float x,float z){
        return post+V3{x,3.71f-.68f*z+.33f*std::pow(std::abs(x)/2,3.f),-.68f+z*1.47f};
    };
    for(int j=0;j<10;j++){
        float l=-2.11f+j*.422f,r=l+.422f;
        Color c=j%2?cloth:mix(cloth,pearl,.195f);
        m.quad(fabric(l,0),fabric(l,1),fabric(r,1),fabric(r,0),c);
        auto a=fabric(l,1),b=fabric(r,1);
        m.tri(a,b,(a+b)*.5f-Y*(j%2?.26f:.17f),c);
        m.rod(a,b,.027f,.027f,gilt,4);
    }
    V3 q=workbench(id)+Y*.02f;
    disk(m,q,1.65f,.06f,bronze,32);
    disk(m,q,1.88f,.03f,pearl,32,.16f);
}
void deckHull(Mesh& m){
    arch::Stream rnd{79658};
    horizon(m,rnd);
    shipFrame(m,rnd);
    // The tools rest on the permanent sideboard even when the canvas folds.
    for(int i=1;i<=SeaCount;i++){
        V3 post=workbench(i)-Z*2.08f;
        m.box(post+Y*.54f,{3.88f,1.04f,.17f},frame);
        for(int j=0;j<9;j++)m.box(post+V3{(j-4)*.4f,.56f,.12f},{.361f,.88f,.092f},j%2?plank:trim);
        m.box(post+Y*1.078f,{4.f,.12f,.51f},bronze);
    }
}
}
