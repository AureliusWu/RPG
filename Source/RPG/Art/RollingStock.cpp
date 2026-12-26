#include "NightTrains.h"

namespace tide::railArt {
namespace {
void expressEngine(Mesh& m,int side,int id){
    auto& path=nightLine(id);
    V3 nose=coachPoint(Cars-1,side,0,7.33f);
    Color c=paint[id][side>0];
    V3 axis=nose-Y*.617f;
    m.box(axis+X*6.24f-Y*1.52f,{13.82f,1.31f,5.96f},iron);
    m.rod(axis+X*.98f,axis+X*12.f,2.35f,2.35f,c,12);
    for(int i=0;i<6;i++){
        V3 a=axis+X*(1.02f+2.02f*i);
        m.rod(a,a+X*.16f,2.47f,2.47f,i%2?bronze:gilt,12);
    }
    V3 cab=nose+X*1.54f;
    m.box(cab,{3.14f,3.86f,5.41f},c);
    m.box(cab+Y*1.72f,{3.68f,.33f,5.88f},bronze);
    for(int i=0;i<7;i++){
        float z=(i-3)*.784f;
        V3 p=cab+Z*z+Y*(1.82f+(3-std::abs(i-3))*.174f);
        m.box(p,{3.97f,.236f,.825f},i%2?c:shade(c,1.25f));
        m.rod(p-X*1.96f,p+X*1.96f,.056f,.056f,brass,5);
    }
    for(float s:{-1.f,1.f}){
        V3 a=cab+Z*s*2.72f;
        m.box(a,{2.51f,1.283f,.112f},hot);
        for(int j=-2;j<3;j++)m.box(a+X*float(j)*.58f,{.122f,1.504f,.187f},brass);
        m.box(a+Y*.172f,{2.6f,.126f,.213f},bronze);
        m.rod(cab-X*1.62f+Z*s*1.59f-Y*.23f,cab-X*1.62f+Z*s*1.59f+Y*1.03f,.328f,.328f,hot,8);
        for(int j=0;j<3;j++){
            V3 p=nose+X*(3.26f+j*2.59f)+Z*s*2.356f-Y*1.4f;
            m.rod(p,p+X*2.68f,.194f,.221f,bronze,6);
            m.rod(p,p+Y*1.27f,.147f,.117f,railArt::brass,6);
        }
    }
    for(int j=0;j<2;j++){
        V3 p=axis+X*(5.2f+4.341f*j)+Y*1.76f;
        m.rod(p,p+Y*.95f,.87f,.61f,bronze,10);
        m.rod(p+Y*.95f,p+Y*2.54f,.68f,1.08f,iron,10);
        m.rod(p+Y*2.43f,p+Y*2.69f,1.26f,1.39f,gilt,10);
        disk(m,p+Y*2.707f,1.01f,.464f,j?path.signal:hot,14);
    }
}
}
void rollingStock(Mesh& m,int id,int n,int side){
    V3 p=coachPoint(n,side);
    auto& story=nightLine(id);
    Color c=paint[id][side>0];
    Stream random{16114u+unsigned(239*n+991*id+side)};
    Color roof=mix(shade(c,.78f),iron,.36f);
    m.box(p-Y*2.35f,{12.97f,1.08f,5.94f},iron);
    m.box(p-Y*1.56f,{12.81f,2.1f,6.12f},c);
    m.box(p-Y*.412f,{13.36f,.55f,6.54f},bronze);
    m.box(p-Y*.181f,{13.43f,.302f,6.62f},iron);
    for(int i=-9;i<=9;i++){
        V3 q=p+X*(i*.684f);
        m.box(q-Y*.068f,{.664f,.137f,6.14f},shade(roof,random.between(.86f,1.23f)));
        for(float s:{-1.f,1.f})rivet(m,q+Z*s*2.826f+Y*.004f,.058f,i%3?bronze:gilt);
    }
    for(float s:{-1.f,1.f}){
        V3 edge=p+Z*s*3.16f;
        m.box(edge,{13.231f,.096f,.214f},side<0?0x60b6c7:0xf1ac5a);
        m.box(edge-Z*s*.61f+Y*.018f,{12.34f,.036f,.057f},bronze);
        m.box(edge-Y*.424f,{13.32f,.157f,.362f},side<0?story.signal:hot);
        m.box(edge-Y*2.32f,{13.01f,.192f,.246f},railArt::brass);
        for(int j=-4;j<=4;j++){
            V3 b=edge+X*(j*1.356f)-Y*1.46f;
            m.box(b,{.994f,1.28f,.118f},gilt);
            m.box(b+Z*s*.068f,{.856f,1.11f,.078f},j%3?lit(0xf7b862):lit(0xf77937));
            for(float x:{-.19f,.19f})m.box(b+Z*s*.12f+X*x,{.056f,1.1f,.047f},iron);
            m.box(b+Z*s*.121f+Y*.23f,{.911f,.075f,.048f},iron);
            if(j%2==0){
                V3 post=edge+X*(j*1.358f);
                m.rod(post,post+Y*.46f,.093f,.094f,bronze,5);
                m.rod(post+Y*.386f,post+Y*.58f,.116f,.106f,side<0?story.signal:hot,5);
                if(j<4)m.rod(post+Y*.273f,post+Y*.273f+X*2.71f,.052f,.052f,brass,5);
            }
        }
        for(float a:{-1.f,1.f}){
            V3 x=p+X*5.98f*a+Z*1.814f*s+Y*.029f;
            m.quad(x-X*(a*.28f),x+X*(a*.33f),x+Z*(s*.53f),x-X*(a*.42f)+Z*(s*.53f),bronze);
        }
        if(side==1)for(int k=0;k<3;k++){
            V3 a=p+X*s*(3.4f+.91f*k)+Y*.026f;
            stripe(m,a-X*.266f-Z*.54f,a+X*.271f,Z,.082f,brass);
            stripe(m,a-X*.266f+Z*.54f,a+X*.271f,Z,.082f,brass);
        }
    }
    for(int k=0;k<4;k++){
        float a=tau*k/4+.7854f;
        orbit(m,p+Y*.023f,X*1.83f,Z*1.83f,.061f,bronze,18,.035f,a+.09f,tau/4-.18f);
        V3 q=p+ray(a)*1.216f+Y*.033f;
        orbit(m,q,X*.17f,Z*.17f,.045f,gilt,4);
    }
    int sides=3+id;
    disk(m,p+Y*.026f,1.13f,.075f,side<0?0x71bbb7:0xe29548,sides);
    disk(m,p+Y*.028f,.825f,.054f,brass,sides);
    for(int k=0;k<=n;k++)disk(m,p+X*((k-n*.5f)*.265f)+Y*.035f,.084f,.086f,gilt,5);
    if(n+1<Cars){
        V3 hitch=p+X*(coachLength*.5f);
        m.box(hitch-Y*.312f,{1.04f,.52f,6.199f},iron);
        for(int j=-1;j<=1;j++)m.box(hitch+X*(.148f*j)-Y*.026f,{.109f,.079f,6.251f},bronze);
        for(float s:{1.f,-1.f})m.box(hitch+Z*s*3.198f,{.702f,.184f,.298f},gilt);
    }else expressEngine(m,side,id);
}
}
namespace tide {
void trainStatic(Mesh& m,int id){
    using namespace railArt;
    const Service& route=nightLine(id);
    Stream random{19213u+unsigned(457*id)};
    for(int i=-16;i<33;i++)for(int j=-14;j<=16;j++){
        float x=i*3.06f,z=j*2.58f;
        V3 p={x,-6.68f,z};
        Color sea=shade(mix(route.night,route.day,.37f+.25f*std::sin(i*.66f+j*.83f)),random.between(.61f,1.45f));
        m.tri(p,p+Z*2.59f,p+X*3.07f,sea);
        m.tri(p+X*3.07f+Z*2.59f,p+Z*2.59f,p+X*3.07f,shade(sea,.872f));
    }
    for(int side:{-1,1})for(float i:{-1.f,1.f}){
        V3 p=V3{26.f,-3.44f,side*trackGap+i*2.06f};
        m.box(p,{168.f,.36f,.326f},iron);
        m.box(p+Y*.167f,{168.f,.149f,.321f},bronze);
    }
    for(int n=0;n<Cars;n++)for(int side:{-1,1})rollingStock(m,id,n,side);
}
}
