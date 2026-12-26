#include "Shipyard.h"

namespace tide::yard {
namespace {
void shellFloor(Mesh& m,const Berth& berth,const Swatch& c,int id,Stream& rng){
    V3 p=berth.pos();
    const float r=berth.size(),wide=2*r;
    const bool masonry=berth.boss()||id>=2;
    const int rows=masonry?13:25,cols=masonry?10:5;
    m.box(p-Y*1.69f,{wide+.32f,3.18f,wide+.32f},c.base);
    m.box(p-Y*.24f,{wide+.49f,.17f,wide+.49f},c.trim);
    m.box(p-Y*.127f,{wide,.15f,wide},shade(c.base,.54f));
    for(int z=0;z<rows;++z){
        const float shift=(z%2?.46f:0.f);
        for(int x=-1;x<cols;++x){
            const float lo=std::max(0.f,x+shift),hi=std::min(float(cols),x+1.f+shift);
            if(hi-lo<.08f)continue;
            V3 a=p+X*((lo*wide/cols)-r+.022f)+Z*(z*wide/rows-r+.021f);
            V3 dx=X*((hi-lo)*wide/cols-.044f),dz=Z*(wide/rows-.042f);
            const Color tile=shade(mix(c.deck,c.base,masonry?.26f:.09f),rng.between(.82f,1.17f));
            m.quad(a,a+dz,a+dz+dx,a+dx,tile);
            if(rng.unitFloat()<.36f)band(m,a+Y*.014f,a+dx*rng.between(.3f,.99f)+Y*.014f,.033f,shade(tile,1.5f));
        }
    }
    for(int j=0;j<4;j++){
        V3 d=ray(j*tau/4),v=cross(Y,d),edge=p+d*r;
        band(m,edge-v*r+Y*.025f,edge+v*r+Y*.025f,.24f,c.trim);
        for(float side:{1.f,-1.f}){
            V3 q=p+v*side*(r-.41f);
            band(m,q+Y*.03f+d*(r-.38f),q+Y*.03f+d*3.44f,.061f,c.trim);
            for(float n:{.47f,.74f,.96f}){
                V3 post=edge+v*(n*side*r)+d*.21f;
                m.rod(post-Y*2.45f,post+Y*.57f,.28f,.214f,c.base,6);
                m.rod(post+Y*.35f,post+Y*.49f,.225f,.225f,c.trim,6);
            }
            rope(m,edge+Y*.39f+v*side*r*.47f,edge+Y*.39f+v*side*r*.96f,.283f,c.trim,.041f,6);
        }
    }
    V3 deck=p+Y*.035f;
    hullMark(m,deck,berth.refuge()?2.08f:1.66f,c.trim);
    if(berth.fight()){
        disk(m,deck,r*.735f,.064f,c.trim,68,.13f);
        disk(m,deck,r*.763f,.132f,shade(c.base,.79f));
        for(int j=0;j<12;++j){
            V3 v=ray(j*tau/12),d=cross(Y,v);
            V3 q=deck+v*(.74f*r);
            m.tri(q-d*.19f,q+d*.19f,q-v*(j%3?.85f:1.94f),c.trim);
        }
    }
    if(berth.refuge()){
        for(float sign:{1.f,-1.f}){
            for(int k=0;k<2;k++){
                V3 q=p+X*sign*(r-.88f)+Z*(k?1.f:-1.f)*(r-1.23f);
                shrine(m,q,c.burn,1.08f);
            }
        }
    }
}
void slips(Mesh& m,V3 p,const Swatch& c,float r,int id,int n){
    const float k=(n%2?1.f:-1.f);
    V3 left=p-X*(r+2.7f)-Z*(r-1.38f),right=p+X*(r+2.7f)-Z*(r-1.38f);
    if(id==0){
        ship(m,right-Y*.38f,.95f,-.47f,c,true);
        if(n%3==0)ship(m,left-Y*.6f,1.13f,.46f,c,true);
        else anchor(m,left+Y*1.68f,2.3f,.64f,c.trim);
    }else if(id==1){
        for(float side:{-1.f,1.f}){
            V3 b=p+X*(r+1.2f)*side-Z*(r+1.15f);
            for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){
                V3 pos=b+X*x*2+Z*z*1.56f;
                m.rod(pos-Y*2,pos+Y*3.61f,.113f,.095f,bronze,6);
            }
            m.box(b+Y*.06f,{4.86f,.23f,3.71f},c.deck);
            for(int j=-3;j<4;++j){
                V3 a=b+X*(.69f*j);
                for(float z:{-1.f,1.f}){
                    V3 base=a+Z*z*1.97f+Y*3.07f;
                    m.quad(a-X*.35f+Y*4.2f,a+X*.35f+Y*4.2f,base+X*.35f,base-X*.35f,j%2?c.cloth:pearl);
                    m.tri(base-X*.35f,base+X*.35f,base-Y*.53f,j%2?c.cloth:pearl);
                }
            }
            shrine(m,b+X*side*1.2f,fire);
        }
    }else if(id==2){
        for(V3 q:{left,right}){
            tower(m,q,3.57f,c);
            for(int i=0;i<3;i++){
                V3 a=q+Z*(2.91f+i*1.22f);
                m.box(a,{2.45f,4.18f-i*.36f,1.12f},shade(c.deck,1.1f-.1f*i));
                m.box(a+Y*1.37f,{2.49f,.18f,1.18f},c.trim);
            }
        }
    }else if(id==3){
        for(V3 q:{left,right}){
            ship(m,q-Y*.42f,.79f,k*.57f,c,false);
            greatBell(m,q+Y*3.41f,1.14f,c.burn);
            for(int i=0;i<4;i++)shrine(m,q+Z*(i*1.29f-1.19f)+X*k*1.34f,c.burn,.78f);
        }
    }else if(id==4){
        for(V3 q:{left,right}){
            tower(m,q,5,c);
            anchor(m,q+Z*2.42f+Y*2.44f,2.39f,.45f*k,c.trim);
            rope(m,q+Y*5.54f,q+Y*.41f+Z*r*.61f,1.03f,c.trim,.146f);
        }
    }
}
void bay(Mesh& m,const Reach& r,const Swatch& c,Stream& rng){
    float x0=-34,x1=34,z0=-40,z1=44;
    for(auto& b:r.ports){
        V3 p=b.pos();x0=std::min(p.x-47,x0);x1=std::max(p.x+47,x1);
        z0=std::min(p.z-56,z0);z1=std::max(p.z+41,z1);
    }
    for(float x=x0;x<x1;x+=5)for(float z=z0;z<z1;z+=5){
        V3 q={x,-2.72f,z};
        m.quad(q,q+Z*5,q+Z*5+X*5,q+X*5,shade(c.wave,rng.between(.7f,1.12f)));
    }
    for(int j=0;j<127;j++){
        V3 q={rng.between(x0,x1),-2.9f,rng.between(z0,z1)};
        const auto& b=r.ports[r.nearest(q)];
        V3 d=q-b.pos();
        if(std::min(std::abs(d.x),std::abs(d.z))<5.74f||length(d)<b.size()*1.59f)continue;
        float h=rng.between(1.78f,4.85f);
        m.rod(q,q+Y*h,h*.54f,.28f,c.base,5);
        if(j%3==0)shrine(m,q+Y*h,c.burn,.63f);
    }
}
}
}
namespace tide {
void buildWharf(int area,Mesh& m){
    using namespace yard;
    auto& r=reach(area);auto& c=pigment(area);
    Stream rand{1139+unsigned(area)*159};
    bay(m,r,c,rand);
    for(int k=0;k<int(r.ports.size());++k){
        auto& b=r.ports[k];float r0=b.size();
        shellFloor(m,b,c,area,rand);
        if(area<Belfry)quayDress(m,b,c,area,k);
        if(area<Belfry)slips(m,b.pos(),c,r0,area,k);
        else clockCity(m,b,c,area,k);
    }
}
}
