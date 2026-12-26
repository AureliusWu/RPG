#include "ArchArt.h"

namespace tide::arch {
namespace {
struct Seal {
    Mesh& m;
    const Legend& pal;
    Color stone,ink,metal,sheen;
    V3 p;
    float r,angle;
    Stream rng;
    Seal(Mesh& mesh,int sea,int site,V3 base,float reach):
        m(mesh),pal(legend(sea)),stone(pal.floor),ink(mix(stone,0x0c1421,.54f)),
        metal(mix(pal.edge,stone,.19f)),sheen(mix(pal.light,pal.edge,.26f)),
        p(base+Y*.044f),r(reach),angle(site==Throne?0:site*1.572f),rng{149u*unsigned(site)+71u*unsigned(sea)}{}
    V3 at(float a,float rad,float h=0)const{
        return p+ray(a+angle)*(rad*r)+Y*h;
    }
    void blade(float a,float start,float middle,float tip,float width,Color c,Color shadow,float bend=0){
        V3 a1=at(a,start,.008f),a2=at(a+bend,middle,.01f),a3=at(a+bend*1.4f,tip,.009f);
        V3 v=ray(a+bend+tau/4)*(r*width);
        m.tri(a1,a2+v,a3,c);m.tri(a3,a2-v,a1,shadow);
    }
    void border(int n){
        disk(m,p,r,.107f,ink,n);
        disk(m,p,.979f*r,.051f,metal,n);
        disk(m,p,.912f*r,.077f,metal,n*2,.39f);
        disk(m,p,.19f*r,.074f,metal,n);
    }
    void silk(){
        // Long lacquered fan guards with silk ribbons between the tines.
        for(int i=0;i<2;i++){
            float theta=i*tau/2;
            for(int s=-5;s<=5;++s){
                V3 foot=at(theta+tau/2,.09f);
                V3 a=at(theta+(s-.49f)*.189f,.89f-.013f*std::abs(s));
                V3 b=at(theta+(s+.49f)*.189f,.89f-.013f*std::abs(s));
                Color dye=s%2?ink:mix(ink,0xb22d18,.42f);
                V3 inner=foot+(a-foot)*.54f,right=foot+(b-foot)*.54f;
                m.quad(inner,a,b,right,dye);
                band(m,foot+Y*.008f,a+Y*.008f,.052f,metal);
                band(m,a+Y*.01f,b+Y*.01f,.114f,metal);
                band(m,inner+Y*.01f,right+Y*.01f,.073f,metal);
                V3 v=(inner+a+b+right)*.25f+Y*.015f;
                if((s+5)%2==0)disk(m,v,.05f*r,.051f,sheen,4);
            }
            for(int k=0;k<3;k++)blade(theta+tau/4+(k-1)*.24f,.1f,.42f,.73f,.052f,metal,ink,.12f);
        }
        disk(m,p+Y*.022f,.157f*r,.11f,metal,8);
    }
    void roots(){
        // The branch splits near the tip and unfurls a vein on either side.
        for(int i=0;i<7;i++){
            float a=i*tau/7;
            V3 start=at(a,.17f,.001f);
            for(int j=1;j<=12;++j){
                float progress=j/12.f;
                float bend=a+.72f*progress;
                V3 next=at(bend,.17f+.8f*progress,.001f);
                band(m,start,next,.12f*(1-.72f*progress),ink);
                if(j>2&&j%2==0){
                    V3 dir=ray(bend+(j%4?.24f:1.72f));
                    V3 side=cross(Y,dir)*(.045f*r);
                    V3 v=start+dir*.23f*r;
                    V3 c=(start+v)*.5f+Y*.011f;
                    m.tri(start+Y*.008f,v+Y*.008f,c+side,j==10?metal:0x588738);
                    m.tri(v+Y*.008f,start+Y*.008f,c-side,0x275343);
                }
                start=next;
            }
            blade(a,.11f,.37f,.5f,.095f,metal,ink,.24f);
        }
        disk(m,p,r*.16f,.093f,metal,7);
    }
    void winter(){
        border(6);
        for(int i=0;i<6;i++){
            float a=i*tau/6;
            blade(a,.08f,.42f,.97f,.043f,0xb1d4db,ink);
            V3 u=ray(a+angle),v=cross(Y,u);
            for(float s:{-1.f,1.f})for(int k=0;k<3;++k){
                V3 b=p+u*(.31f+.17f*k)*r+Y*.013f;
                V3 e=b+(u+v*s)*(.142f-k*.023f)*r;
                band(m,b,e,.11f,metal);
            }
            V3 last=at(a+.42f,.34f);
            for(int k=0;k<5;k++){
                V3 next=at(a+.5f+rng.between(-.14f,.14f),.44f+k*.159f);
                band(m,last,next,.044f,ink);last=next;
            }
        }
    }
    void cog(){
        for(float k:{.24f,.62f,.7f,.8f}){
            disk(m,p,r*k,r*.034f,k==.7f?metal:ink,48);
        }
        for(int i=0;i<16;i++){
            float a=tau/16*i;
            for(int h=0;h<2;h++){
                float start=h?.26f:.77f,end=h?.612f:.912f;
                V3 q=at(a,start,.008f),v=at(a,end,.008f),s=ray(a+angle+tau/4)*(r*(h?.04f:.077f));
                if(h&&i%2)continue;
                m.quad(q-s,q+s,v+s*.87f,v-s*.87f,h?metal:ink);
                band(m,q+Y*.01f,v+Y*.01f,h?.065f:.11f,h?ink:metal);
                disk(m,(q+v)*.5f+Y*.014f,r*.021f,r*.018f,0x8b4a26,6);
            }
        }
        disk(m,p+Y*.012f,.139f*r,.16f,metal,8);
    }
    void theatre(){
        for(int side:{-1,1}){
            V3 q=p+X*(side*r*.26f);
            float rad=r*.464f;
            orbit(m,q,Z*rad,X*rad,.136f,ink,32,0,side*.54f,tau*.77f);
            for(int i=-7;i<8;i++){
                float a=i*.28f+side*tau/4;
                V3 v=q+ray(a)*rad;
                V3 b=q+ray(a+.284f)*rad;
                m.tri(q,v,b,i%2?mix(stone,0xb82c41,.67f):ink);
                band(m,q+Y*.014f,v+Y*.014f,.046f,metal);
                band(m,v+Y*.014f,b+Y*.014f,.102f,metal);
            }
            for(int i=0;i<4;++i){
                int k=i-2;
                blade((side>0?0:tau/2)+k*.23f,.5f,.71f,.95f,.046f,metal,ink);
            }
        }
        disk(m,p+Y*.024f,.12f*r,.07f,metal,8);
    }
    void stars(){
        disk(m,p,r,.084f,metal,60);disk(m,p,.864f*r,.085f,ink);
        for(int i=0;i<3;i++){
            V3 u=ray(i*tau/6+angle);
            V3 v=cross(Y,u);
            orbit(m,p+Y*.009f,u*(r*.96f),v*(r*.32f),.082f,metal,48);
            for(int s:{-1,1}){
                V3 atCenter=p+Y*.014f+u*(r*.68f*s)+v*(r*.225f);
                disk(m,atCenter,r*.098f,.056f,metal,14);
                disk(m,atCenter,r*.051f,.049f,sheen,4);
            }
        }
        for(int i=0;i<12;i++)blade(i*tau/12,.035f,.17f,i%2?.33f:.61f,.049f,ink,metal);
        for(int j=0;j<68;j++){
            V3 f=at(rng.between(0,tau),rng.between(.26f,.94f),.019f);
            disk(m,f,rng.between(.062f,.16f),.047f,sheen,4);
        }
    }
    void vertebrae(){
        // Two engraved serpents follow an S curve under the battlefield.
        for(int s:{-1,1}){
            V3 last=p;
            for(int j=1;j<=24;j++){
                float f=j/24.f;
                float a=(s<0?tau/2:0)+f*3.79f;
                V3 q=at(a,.92f*f);
                V3 d=unit(q-last),t=cross(Y,d);
                band(m,last,q,(1.06f-f*.54f),ink);
                V3 spine=(last+q)*.5f+Y*.016f;
                for(float side:{-1.f,1.f}){
                    V3 fin=spine+(.69f*f+.31f)*t*side-d*.641f;
                    m.tri(spine,spine-d*.51f,fin,j%4?metal:sheen);
                }
                disk(m,spine+Y*.013f,.14f,.064f,metal,6);
                last=q;
            }
            blade(s<0?tau/2:0,.5f,.7f,.98f,.086f,metal,ink,.3f);
        }
        disk(m,p+Y*.03f,r*.19f,.11f,metal,6);
    }
};
}
void inlay(Mesh& m,int sea,int site,V3 p,float radius){
    Seal motif(m,sea,site,p,radius);
    switch(sea){
    case 2:motif.silk();break;
    case 3:motif.roots();break;
    case 4:motif.winter();break;
    case 5:motif.cog();break;
    case 6:motif.theatre();break;
    case 7:motif.stars();break;
    case 8:motif.vertebrae();break;
    }
}
}
