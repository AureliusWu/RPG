#include "Trade.h"

namespace tide {
namespace riverside {
using namespace arch;
struct Ward {
    Mesh& m;
    int id;
    const Legend& sw;
    const OldTown& map;
    Stream random;
    Color tile,night,pale,banner,metal;
    Ward(Mesh& out,int land):m(out),id(land),sw(legend(id)),map(oldTown(id)),random{unsigned(id)*81073u+691u}{
        static constexpr Color colors[]={0x456365,0x71383c,0x417565,0x637b8c,0x69413b,0x58364e,0x454b75,0x375560};
        static constexpr Color flags[]={0xcb6540,0xe35339,0xb7cc62,0x5e80b3,0xd7af6d,0xe44758,0xb88acd,0x48ccbf};
        tile=colors[id-1];night=mix(0x142332,tile,.22f);pale=mix(sw.edge,pearl,.55f);
        banner=flags[id-1];metal=mix(sw.edge,bronze,.64f);
    }
    void canal(){
        float west=0,east=0,north=0,south=0;
        for(auto p:map.sites){
            west=std::min(west,p.x);east=std::max(east,p.x);
            north=std::min(north,p.z);south=std::max(south,p.z);
        }
        west-=53;east+=53;north-=53;south+=53;
        auto bed=[](float x,float z){
            return V3{x+1.91f*std::sin(z*.64f+x),-1.91f+.17f*std::cos(x+z),z+.66f*std::sin(x*.67f)};
        };
        for(float z=north;z<south;z+=6)for(float x=west;x<east;x+=6){
            auto a=bed(x,z),b=bed(x,z+6),c=bed(x+6,z+6),d=bed(x+6,z);
            auto water=shade(mix(sw.water,0x2e4d59,.22f),random.between(.82f,1.41f));
            m.tri(a,b,d,water);m.tri(d,b,c,shade(water,random.between(.86f,1.2f)));
            if(random.unitFloat()<.45f){
                V3 p=(a+c)*.5f+Y*.17f;
                m.tri(p-X*1.4f,p+Z*.056f,p+X*1.47f,mix(sw.light,water,.56f));
            }
        }
    }
    static V3 corner(int i){
        float bend=1.f/.657f-1.f;
        V3 angles[]={{bend,0,1},{1,0,bend},{1,0,-bend},{bend,0,-1},{-bend,0,-1},{-1,0,-bend},{-1,0,bend},{-bend,0,1}};
        return angles[i%8];
    }
    void tiles(V3 p,float r,int room){
        // Shims line the eight cuts of the base. The same bevel is used
        // for movement and for the centre line of every bridge.
        const auto ground=room==9?mix(tile,0x522e34,.32f):room==5?mix(tile,metal,.23f):tile;
        for(int k=0;k<8;k++){
            V3 a=corner(k),b=corner(k+1);
            V3 u=p+a*(r/plotDistance(a)),v=p+b*(r/plotDistance(b));
            // Include the short corner pieces as well as the long quays.
            m.tri(p-Y*.026f,u-Y*.026f,v-Y*.026f,night);
            m.quad(u,v,v-Y*2.58f,u-Y*2.58f,shade(ground,.42f));
            m.quad(u-Y*.12f,v-Y*.12f,v-Y*.35f,u-Y*.35f,metal);
        }
        // Staggered masonry, horizontal strips of timber or herringbone.
        const bool wood=id==1||id==6;
        const float pitch=wood?.63f:id==4?1.26f:1.03f;
        for(int j=0;j<int(r*2/pitch)+1;j++){
            float z=-r+j*pitch,end=std::min(z+pitch,r);
            if(end-z<.06f)break;
            float start=std::min(r,r/.657f-std::abs(z));
            float stop=std::min(r,r/.657f-std::abs(end));
            float span=wood?4.51f:id==4?1.48f:2.11f;
            for(float x=-r-(j&1)*span*.5f;x<r;x+=span){
                float a=std::clamp(x,-start,start),b=std::clamp(x+span-.03f,-start,start);
                float c=std::clamp(x+span-.03f,-stop,stop),d=std::clamp(x,-stop,stop);
                if(b-a<.02f&&c-d<.02f)continue;
                float rise=.006f;
                V3 v0=p+V3{a,rise,z},v1=p+V3{d,rise,end-.031f},v2=p+V3{c,rise,end-.031f},v3=p+V3{b,rise,z};
                Color tint=shade(ground,random.between(.84f,1.12f));
                if(id==4)tint=mix(tint,night,(j+int((x+3*r)/span))%2?.21f:.08f);
                if(id==5||wood)tint=mix(tint,0x996652,random.between(.04f,.31f));
                m.quad(v0,v1,v2,v3,tint);
                if(b-a>.12f)band(m,v0+Y*.004f,v3+Y*.004f,.037f,mix(tint,pale,.18f));
            }
        }
        for(int k=0;k<8;k++){
            V3 a=corner(k),b=corner(k+1);
            V3 u=p+a*(r/plotDistance(a))+Y*.035f,v=p+b*(r/plotDistance(b))+Y*.035f;
            V3 side=unit(cross(Y,v-u));
            band(m,u,v,.34f,night);
            band(m,u+side*.24f,v+side*.24f,.095f,metal);
            band(m,u+side*.48f,v+side*.48f,.049f,pale);
        }
        // A compass mosaic with the individual coast's divisors.
        V3 c=p+Y*.032f;
        const int count=id==3?7:id==6?12:id==7?9:id==8?16:8;
        for(int j=0;j<count;j++){
            V3 dir=ray(tau*j/count+room*.42f),t=cross(Y,dir);
            V3 peak=c+dir*(j%2?r*.33f:r*.45f);
            V3 a=c+dir*(r*.19f);
            m.tri(c,peak,a+t*.36f,mix(night,tile,.33f));
            m.tri(c,a-t*.36f,peak,mix(tile,metal,.52f));
            band(m,peak,a+t*.36f,.042f,pale);
            V3 q=c+dir*r*.57f;
            m.quad(q-dir*.63f,q-t*.25f,q+dir*.63f,q+t*.25f,metal);
        }
        disk(m,c+Y*.011f,r*.49f,.06f,metal,48);
        disk(m,c+Y*.015f,r*.635f,.083f,mix(night,pale,.55f),count*4,.2f);
        if(id==7||id==2||room==9)disk(m,c+Y*.017f,r*.692f,.053f,pale,64);
    }
    bool inRoad(int room,V3 p,float margin)const{
        V3 a=map.sites[room];
        for(int n=0;n<OldStreets;n++)if(map.connected(n,room)){
            V3 d=unit(map.sites[n]-a);
            if(dot(p-a,d)>0&&length(p-a-d*dot(d,p-a))<walkWidth+margin)return true;
        }
        return false;
    }
    void tenancy(V3 p,float yaw,float h,int kind){
        V3 d=ray(yaw),s=cross(Y,d);
        auto box=[&](float x,float y,float z,float w,float lift,float l,Color ink){
            m.box(p+s*x+Y*y+d*z,{w,lift,l},ink,yaw);
        };
        Color wood=mix(night,banner,.24f);
        Color felt=kind%3?shade(tile,.83f):shade(banner,.73f);
        // In the market the houses are open-fronted. Farther back the
        // backlit shutters merge into a crown of roofs over the water.
        box(0,h*.5f-1.29f,0,4.68f,h+2.58f,3.45f,wood);
        box(0,h*.47f,1.75f,4.56f,h*.84f,.2f,night);
        for(int j=-2;j<=2;j++){
            auto heat=(kind+j+6)%4?0xffffaa49u:0xaa6d47u;
            if(id==4||id==7)heat=j%3?0xffbbdfffu:0x538c9au;
            box(j*.84f,h*.55f,1.875f,.64f,h*.47f,.083f,heat);
        }
        for(int j:{-1,1}){
            box(j*2.26f,h*.57f,1.98f,.24f,h+.42f,.23f,metal);
            box(0,h*.55f+j*h*.082f,1.975f,4.48f,.057f,.04f,wood);
        }
        box(0,h,0,5.62f,.25f,4.48f,metal);
        V3 top=p+Y*(h+.121f);
        float lift=(id==2||id==3||id==6)?1.42f:id==7?1.96f:.77f;
        for(int j:{-1,1}){
            V3 u=top+d*(2.19f*j),v=top+Y*lift;
            m.quad(u-s*(2.82f*j),u+s*(2.82f*j),v+s*(1.77f*j),v-s*(1.77f*j),felt);
            m.tri(top+s*(2.78f*j)-d*2.19f,top+s*(1.77f*j)+Y*lift,top+s*(2.78f*j)+d*2.19f,night);
        }
        box(0,h+lift+.16f,0,4.42f,.19f,.38f,metal);
        if(h>2.6f){
            for(int j=-2;j<=2;j++){
                V3 q=top+s*(j*.91f)+d*2.19f;
                m.quad(q-s*.455f,q-s*.455f+d*.57f-Y*.81f,q+s*.455f+d*.57f-Y*(j%2?.84f:.69f),q+s*.455f,
                       j%2?banner:shade(banner,1.25f));
            }
        }
    }
    void lamps(V3 p,float size){
        auto q=p+Y*size;
        m.rod(p-Y*2.4f,q,.171f,.12f,night,6);
        m.rod(q,q+Y*.65f,.24f,.18f,fire,6);
        m.rod(q+Y*.65f,q+Y*.95f,.41f,.036f,metal,6);
        m.rod(q-Y*.1f,q,.18f,.36f,metal,6);
    }
    void district(int n){
        V3 p=map.sites[n];float r=plotSize(n);
        tiles(p,r,n);
        causeway(m,id,n,p,r);
        for(int k=0;k<16;k++){
            float a=k*tau/16.f;
            V3 d=ray(a),edge=p+d*(r/plotDistance(d));
            if(inRoad(n,edge,1.4f))continue;
            if(k%2==0&&!inRoad(n,edge,2.51f)){
                float h=d.z>.1f?.11f:d.z<-.25f?random.between(3.32f,6.68f):2.29f;
                if(id==8&&k%4==0)h+=.42f;
                if(h>1.f||k==0){
                    tenancy(edge+d*3.41f,a+tau*.5f,h,k+n);
                    marketplace(m,id,edge+d*3.41f,a+tau*.5f,h,k+n);
                }
                if((n+k+id)%3==0&&h>2.f){
                    V3 q=edge+d*7.86f;
                    if(id==2||id==3||id==6)foliage(m,id,q-Y,1.71f,random);
                    else if(id==7)skyDisk(m,q+Y*5.f,2.51f,0,lit(sw.light));
                    else m.rod(q-Y*2.56f,q+Y*(h*1.65f),1.85f,.34f,night,7);
                }
            }else if(d.z<-.1f&&k%2&&!inRoad(n,edge,2.61f)){
                marketplace(m,id,edge+d*3.43f,a+tau*.5f,random.between(1.91f,3.45f),k+n);
                lamps(edge+d*.21f,1.24f);
            }else if((k+n)%3==1&&d.z<.23f){
                foliage(m,id,edge+d*1.07f-Y*.71f,.89f,random);
            }else lamps(edge+d*.38f,d.z>.48f?.48f:1.46f);
        }
        if(n==5||n==10){
            for(int side:{-1,1}){
                V3 q=p+X*(r*.92f*side)-Z*r*.38f;
                if(!inRoad(n,q,1.f))yard::shrine(m,q,lit(sw.light),.99f);
            }
        }
    }
};
}
void dreamStreets(Mesh& m,int land){
    riverside::Ward ward(m,land);
    ward.canal();
    for(int i=0;i<OldStreets;i++)ward.district(i);
}
}
