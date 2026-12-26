#include "Shipyard.h"

namespace tide {
namespace lantern {
using namespace arch;

void pave(Mesh& m,const WatchIsland& a,int chapter,Stream& rng){
    const Color metal=a.trim;
    m.rod(-Y*2.23f,-Y*.081f,11.35f,12.34f,a.dark,72);
    m.rod(-Y*.45f,-Y*.33f,12.36f,12.44f,metal,72);
    // Each block of the turning stage has its own grout, bevel and grain.
    for(int ring=0;ring<8;ring++){
        float r=1.5f*ring+.016f;
        int n=(ring+1)*9;
        float arc=tau/n;
        for(int j=0;j<n;j++){
            float start=(j+(ring%2)*.42f)*arc;
            V3 u=ray(start+.012f/(r+.9f)),v=ray(start+arc-.012f/(r+.9f));
            Color tint=mix(a.dark,a.stone,rng.between(.39f,.65f)+(j%5==0?.04f:0));
            V3 A=u*r,B=v*r,C=v*(r+1.46f),D=u*(r+1.46f);
            m.quad(A,B,C,D,tint);
            m.quad(D,C,C-Y*.061f,D-Y*.061f,a.dark);
            m.quad(A,D,D-Y*.061f,A-Y*.061f,shade(a.stone,.8f));
            if(j%3==0)band(m,A+Y*.015f,D+Y*.015f,.023f,shade(metal,.54f));
        }
    }
    for(float r:{1.54f,3.03f,8.98f,11.76f,11.95f})
        disk(m,Y*.034f,r,r>11?.115f:.047f,r==11.76f?lit(metal):metal,84);
    disk(m,Y*.024f,10.52f,.018f,shade(metal,.78f),96);
    for(int j=0;j<72;j++){
        float rad=tau*j/72;
        V3 P=ray(rad),S=cross(Y,P);
        V3 start=P*11.59f+Y*.046f;
        band(m,start,start-P*(j%3?.31f:.59f),j%3?.044f:.094f,j%6?metal:lit(metal));
        if(j%6)continue;
        for(float sign:{1.f,-1.f}){
            band(m,start-P*.88f,start-P*.49f+S*(.41f*sign),.07f,metal);
            band(m,start-P*1.59f,start-P*1.14f+S*(.27f*sign),.033f,metal);
        }
        m.rod(P*12.32f-Y*2,P*12.32f-Y*.048f,.66f,.48f,a.dark,6);
        m.rod(P*12.32f-Y*.1f,P*12.32f+Y*.02f,.52f,.44f,metal,6);
    }
    // Latitude, north star, shuttle, gull, flame and eye.
    const int blades[]={4,8,3,5,6,2};
    const int count=blades[chapter];
    for(int k=0;k<count;k++){
        V3 u=ray(tau*k/count+(chapter==5?tau*.25f:0)),v=cross(Y,u);
        float radius=chapter==5?8.33f:k%2?5.9f:8.01f;
        for(float s:{1.f,-1.f}){
            V3 p=u*1.63f+Y*.039f,q=u*(radius*.46f)+v*(s*(chapter==5?2.27f:1.07f))+Y*.044f;
            V3 end=u*radius+Y*.041f;
            band(m,p,q,.058f,metal);band(m,q,end,.053f,metal);
            m.tri(p+u*.19f,q-u*.16f,end-u*.79f,s>0?mix(a.dark,metal,.24f):mix(a.stone,a.dark,.36f));
            band(m,end+v*s*.27f-u*.35f,end,.052f,metal);
        }
    }
    for(int i=0;i<16;i++){
        V3 u=ray(tau*i/16),v=cross(Y,u);
        V3 p=Y*.067f+u*.42f;
        m.tri(p-v*.102f,p+u*(i%2?.41f:.87f),p+v*.102f,i%2?metal:shade(metal,.73f));
    }
}
void lamphouse(Mesh& m,V3 p,const WatchIsland& ink,float scale){
    V3 a=p-Y*.3f;
    auto tower=[&](float low,float high,float r,float k,Color c,int sides=8){
        m.rod(a+Y*low*scale,a+Y*high*scale,r*scale,k*scale,c,sides);
    };
    tower(-6,0,1.69f,1.14f,ink.dark);
    tower(0,.45f,1.14f,.85f,ink.trim);
    tower(.45f,2.85f,.84f,.48f,ink.stone);
    tower(2.85f,3.03f,.56f,.55f,ink.trim);
    tower(3.03f,3.37f,.54f,1.07f,ink.dark);
    tower(3.37f,3.52f,1.12f,1.12f,ink.trim);
    tower(3.52f,3.7f,.86f,.61f,ink.stone);
    for(int i=0;i<6;i++){
        V3 q=ray(tau*i/6)*.78f*scale;
        m.rod(a+Y*3.56f*scale+q,a+Y*5.17f*scale+q,.048f*scale,.048f*scale,bronze,4);
    }
    gem(m,a+Y*(4.37f*scale),.42f*scale,.74f*scale,lit(ink.shine));
    tower(5.06f,5.17f,1.12f,1.09f,ink.trim);
    tower(5.17f,6.44f,1.09f,.088f,ink.dark);
    tower(6.44f,6.92f,.12f,.017f,ink.trim);
}
void armillary(Mesh& m,V3 p,Color c,Color brass,float r){
    for(int n=0;n<3;n++){
        float a=1.15f*n;
        V3 u=ray(a);
        orbit(m,p,u*r,(Y*.87f+cross(Y,u)*.49f)*r,.09f,brass,52);
        V3 q=p+u*r;
        m.ball(q,{.25f,.25f,.25f},c);
    }
    gem(m,p,.52f,1.33f,c,7);
    for(int i=0;i<5;i++)orbit(m,p+Y*(i*.39f-.76f),X*.87f,Z*.87f,.065f,c,24,.11f);
}
void horizon(Mesh& m,const WatchIsland& a,int chapter,Stream& rng){
    auto lamp=lit(a.shine);
    m.box({0,-8.03f,0},{148,.36f,123},shade(a.dark,.73f));
    // Uneven water planes are deliberately well below the floor stencil.
    for(int i=0;i<175;i++){
        float at=tau*i*.618034f;
        V3 center=ray(at)*rng.between(11.2f,46.f)-Y*rng.between(4.36f,7.76f);
        m.rod(center-Y*2,center,rng.between(2.75f,6),rng.between(1.9f,6.5f),
              mix(a.dark,a.stone,rng.between(.04f,.44f)),7);
        m.box(center+Y*.02f,{rng.between(.41f,2.68f),.029f,.065f},a.stone,.12f);
    }
    for(int i=0;i<72;i++){
        float angle=tau*i/72;
        V3 p=ray(angle)*rng.between(19.f,41.f)-Y*7;
        float height=rng.between(2.66f,12.23f);
        if(p.z>3)height*=.52f;
        m.rod(p,p+Y*height,rng.between(1.4f,3.3f),rng.between(.51f,1.5f),
              shade(a.stone,rng.between(.41f,.79f)),6);
        if(i%4==0&&p.z<0)lamphouse(m,p+Y*height,a,.74f);
    }
    for(int i=0;i<16;i++){
        auto d=ray(tau*i/16);
        V3 p=d*13.61f;
        bool aft=p.z<4;
        m.rod(p-Y*5,p+Y*.15f,1.35f,.64f,a.dark,6);
        m.rod(p+Y*.15f,p+Y*.32f,.71f,.74f,a.trim,6);
        if(!aft){
            m.rod(p+Y*.32f,p+Y*.46f,.52f,.33f,lit(a.shine),6);
            continue;
        }
        if(chapter==0){
            lamphouse(m,p,a,i%2?.64f:.93f);
            if(i!=4){
                auto q=ray(tau*(i-1)/16)*13.61f;
                rope(m,p+Y*2.42f,q+Y*2.42f,.92f,bronze,.041f);
                rope(m,p+Y*1.06f,q+Y*1.06f,.57f,bronze,.033f);
            }
        }else if(chapter==1){
            if(i%2)armillary(m,p+Y*2.5f,lamp,a.trim,1.91f);
            else{
                m.rod(p,p+Y*4.71f,.7f,.14f,a.stone,6);
                gem(m,p+Y*5.15f,.29f,.71f,lamp);
            }
        }else if(chapter==2){
            m.rod(p,p+Y*4.52f,.27f,.21f,a.trim,6);
            for(int k=0;k<4;k++)m.rod(p+Y*(.62f+k),p+Y*(1.49f+k),.62f,.62f,k%2?a.stone:0x8c4247,12);
            if(i!=4){
                V3 b=ray(tau*(i-1)/16)*13.61f;
                for(int n=0;n<8;n++){
                    rope(m,p+Y*(.79f+.47f*n),b+Y*(4.21f-.43f*n),.8f,n==4?lamp:a.trim,.025f);
                }
            }
        }else if(chapter==3){
            m.rod(p,p+Y*5.74f,.134f,.08f,bronze,6);
            for(int n=0;n<3;n++){
                V3 top=p+Y*(5.69f-.74f*n);
                m.tri(top,top-Y*.63f,top+X*(2.15f-.36f*n)-Y*.22f,n==1?a.trim:pearl);
            }
            gem(m,p+Y*1.05f,.41f,.77f,lamp);
        }else if(chapter==4){
            for(int j=-1;j<=1;j++){
                V3 u=p+cross(Y,d)*(.71f*j);
                float h=3.04f+std::cos(i*4.39f+j)*1.42f;
                m.rod(u,u+Y*h,.39f,.36f,a.stone,10);
                m.rod(u+Y*h,u+Y*(h+.21f),.42f,.42f,a.trim,10);
                m.rod(u+Y*(h+.21f),u+Y*(h+.23f),.28f,.28f,lit(a.shine),8);
                m.rod(u+Y*1.3f,u+Y*1.5f,.425f,.425f,a.trim,10);
            }
        }else{
            V3 rib=p;
            for(int j=1;j<=7;j++){
                float t=j/7.f;
                V3 curve=p+Y*(5.55f*t)+d*(1.64f*std::sin(t*3.1f)-1.47f*t*t);
                m.rod(rib,curve,.48f*(1.17f-t),.48f*(1.03f-t),j==3?a.trim:0xa5b7b5,7);rib=curve;
            }
            gem(m,rib+Y*.22f,.19f,.48f,lamp);
        }
    }
}
}
void watchStatic(Mesh& m,int chapter){
    auto& site=watchIsland(chapter);
    arch::Stream rng{3672027u+unsigned(chapter)*34859u};
    lantern::horizon(m,site,chapter,rng);lantern::pave(m,site,chapter,rng);
}
}
