#include "ArchArt.h"

namespace tide::arch {
namespace {
void port(Mesh& m,V3 p,float u,float side){
    // Splintered fishing smack. Each strake curls up to meet the prow.
    const V3 x=X*(u*side),y=Y*u,z=Z*u;
    auto plank=[&](float t,float h,float b){
        return p+x*(4.9f*t)+z*(b*(1.04f+.42f*h)*(1.f-t*t))+y*(.3f+1.58f*t*t+h);
    };
    for(float b:{-1.f,1.f})for(int j=0;j<4;j++){
        Color c=j==3?bronze:j%2?0x784130:0x532e28;
        for(int i=-5;i<5;i++){
            float f=i*.2f,h=j*.43f;
            m.quad(plank(f,h,b),plank(f+.2f,h,b),plank(f+.2f,h+.4f,b),plank(f,h+.4f,b),c);
            if(j==3)m.quad(plank(f,1.65f,-1),plank(f+.2f,1.65f,-1),plank(f+.2f,1.65f,1),plank(f,1.65f,1),0x5f3c2a);
        }
    }
    m.rod(p+y,p+y*9.3f,.21f*u,.1f*u,0x46322e,7);
    m.rod(p+y*8-x*3,p+y*8+x*3,.11f*u,.1f*u,0x906340,6);
    rope(m,p+y*8,p+x*4.7f+y*3.4f,.25f*u,0x332428,.04f*u);
    rope(m,p+y*8,p-x*4.7f+y*3.4f,.25f*u,0x332428,.04f*u);
    for(int i=0;i<8;i++){
        float a=-2.66f+i*.67f,b=a+.66f;
        Color c=i%3?0xdab779:0x8c3425;
        auto sail=[&](float s,float k){return p+x*(s*(1-.22f*k)+k*.42f)+y*(7.93f-k*4.95f)+z*(std::sin(3.14f*k)*1.24f+.2f);};
        for(int j=0;j<4;++j){
            if(j==3&&(i==1||i==7))continue;
            float k=j*.25f;
            m.quad(sail(a,k),sail(b,k),sail(b,k+.25f),sail(a,k+.25f),shade(c,.88f+.04f*j));
        }
    }
    for(int i=0;i<5;i++){
        V3 from=p-x*(3.55f-i*1.53f)+z*1.21f;
        V3 tip=from+y*(3-.17f*i);
        m.rod(from,tip,.21f*u,.125f*u,0xbbb094,6);
        m.rod(tip,tip+y*.8f-z*.4f,.133f*u,0,pearl,6);
    }
    m.tri(p+y*9.3f,p+y*8.45f,p+x*2.6f+y*9.12f,0xd43329);
    gem(m,p+y*3.28f+x*4.1f,.22f*u,.55f*u,fire);
}
void tree(Mesh& m,V3 p,float u,Stream& rnd,bool red){
    V3 trunk=p+Y*(3.6f*u);
    m.rod(p-Y*u,trunk,.68f*u,.24f*u,0x38292b,7);
    for(int i=0;i<9;i++){
        float a=i*2.4f;
        V3 out=ray(a);
        V3 elbow=p+(out*(.7f+.16f*i)+Y*rnd.between(1.8f,3.7f))*u;
        V3 branch=elbow+(out*1.33f+Y*rnd.between(.4f,1.6f))*u;
        if(i==8)branch=trunk+Y*2.36f*u;
        m.rod(p+Y*(u*1.33f),elbow,.26f*u,.145f*u,0x432532,5);
        m.rod(elbow,branch,.16f*u,.047f*u,0x673631,5);
        Color c=red?(i%3==0?0xed5030:i%3==1?0xc11f25:0xff9526):(i%3?0x47b670:0x9acc48);
        m.ball(branch,V3{1.91f,.94f,1.71f}*u,shade(c,rnd.between(.72f,1.13f)),6,3);
        m.ball(branch+(Y*.56f+out*.36f)*u,V3{1.46f,.77f,1.55f}*u,mix(c,0xffcf68,.22f),5,2);
        if(i%3==0){
            V3 end=branch-Y*2.12f*u;
            m.rod(branch,end,.018f*u,.018f*u,bronze,4);
            gem(m,end,.16f*u,.41f*u,red?fire:foam);
        }
        m.rod(p+Y*u,p+out*1.74f*u-Y*.22f*u,.39f*u,.07f*u,0x513332,5);
    }
}
void pagoda(Mesh& m,V3 p,float u,bool theatre){
    for(int n=0;n<3;n++){
        V3 base=p+Y*(n*2.46f*u);float r=(2.65f-.53f*n)*u;
        Color roof=theatre?0x41344f:0x273742,paint=theatre?0x763053:0x932525;
        m.box(base+Y*u,{r*1.46f,2.15f*u,r*1.46f},paint);
        for(int face=0;face<4;face++){
            V3 normal=ray(face*tau*.25f),d=cross(Y,normal);
            V3 a=base+normal*r*.74f+Y*(1.17f*u);
            m.quad(a-d*r*.6f-Y*.63f*u,a+d*r*.6f-Y*.63f*u,a+d*r*.6f+Y*.66f*u,a-d*r*.6f+Y*.66f*u,theatre?0xffff9c73:0xfffbbe56);
            for(int i=-3;i<=3;i++)
                m.rod(a+d*(r*i*.207f)-Y*u,a+d*(r*i*.207f)+Y*u,.048f*u,.047f*u,0x4b2926,4);
            V3 peak=base+Y*3.1f*u;
            for(int i=-4;i<4;++i){
                auto rim=[&](float s){return base+Y*((2.08f+.48f*s*s)*u)+normal*r+d*(s*r);};
                V3 b=rim(i*.25f),c=rim((i+1)*.25f);
                m.tri(b,c,peak,shade(roof,i%2?1.31f:1));
                m.rod(b,c,.052f*u,.052f*u,gilt,4);
            }
            gem(m,base+Y*(2.35f*u)+normal*r+d*r,.16f*u,.42f*u,bronze);
        }
    }
    m.rod(p+Y*(7.85f*u),p+Y*(10.74f*u),.46f*u,0,gilt,7);
}
void glasshouse(Mesh& m,V3 p,float u){
    V3 base=p+Y*(2.37f*u),top=p+Y*(6.5f*u);
    m.rod(p-Y,base,3.52f*u,3.5f*u,0x344643,10);
    m.rod(base-Y*.34f*u,base,3.64f*u,3.64f*u,bronze,10);
    for(int i=0;i<10;i++){
        V3 a=ray(i*tau/10),b=ray((i+1)*tau/10);
        auto edge=[&](V3 v,float k){return base+v*(3.5f*std::cos(k*1.5708f)*u)+Y*(4.14f*std::sin(k*1.5708f)*u);};
        for(int j=0;j<4;j++){
            float t=j*.25f;
            Color c=i%3?0x418672:0x92d8a4;
            m.quad(edge(a,t),edge(b,t),edge(b,t+.25f),edge(a,t+.25f),mix(c,0xffdfa2,.14f*j));
            m.rod(edge(a,t),edge(a,t+.25f),.069f*u,.069f*u,gilt,4);
            if(j==1)m.rod(edge(a,t),edge(b,t),.043f*u,.043f*u,bronze,4);
        }
        m.rod(p+a*(3.53f*u),edge(a,0),.19f*u,.115f*u,0x84613b,5);
    }
    m.rod(top,top+Y*u,.38f*u,.15f*u,bronze,6);
    gem(m,top+Y*(1.44f*u),.47f*u,.94f*u,0xff8dff70);
}
void shard(Mesh& m,V3 p,float u,Color c,Stream& rng){
    for(int i=0;i<9;i++){
        V3 out=ray(i*2.43f);
        V3 root=p+out*rng.between(.28f,2.34f)*u;
        V3 peak=root+(Y*(i==0?9:rng.between(2,6))+out*rng.between(.13f,2.f))*u;
        V3 mid=root+(peak-root)*.71f;
        float r=u*rng.between(.42f,1.25f);
        Color ice=mix(c,pearl,i*.036f);
        for(int j=0;j<5;j++){
            V3 a=ray(j*tau/5)*r,b=ray((j+1)*tau/5)*r;
            m.quad(root+a,root+b,mid+b*.72f,mid+a*.72f,shade(ice,.66f+j*.12f));
            m.tri(mid+a*.72f,mid+b*.72f,peak,mix(ice,0xfafafa,.12f*j));
        }
        if(i%2==0)m.rod(root,peak,.065f*u,0,foam,4);
    }
}
void foundry(Mesh& m,V3 p,float u){
    for(int n=-1;n<=1;n++){
        float h=u*(n==0?9.8f:n==1?6.92f:4.63f);
        V3 root=p+X*(n*2.9f*u),top=root+Y*h;
        float r=u*(n==0?1.57f:.94f);
        m.rod(root-Y*u,top,r*1.44f,r*.69f,0x433538,10);
        for(int k=0;k<5;k++){
            V3 a=root+Y*(h*k/4);
            m.rod(a,a+Y*.29f*u,r*(1.58f-.18f*k),r*(1.49f-.18f*k),k%2?0x775045:bronze,10);
        }
        for(int j=0;j<6;j++){
            V3 d=ray(j*tau/6);
            m.rod(root+Y*h*.3f+d*r*1.26f,root+Y*h*.7f+d*r*.96f,.081f*u,.086f*u,0xffff6022,4);
        }
        m.rod(top+Y*.28f*u,top+Y*.36f*u,r*.69f,r*.64f,fire,10);
        for(int k=0;k<5;k++)m.rod(top+ray(k*2.4f)*r*.26f,top+Y*r*(.82f+.28f*k)+X*r*.62f,r*.36f,0,k%2?fire:0xffdb3a10,5);
    }
    V3 center=p+Z*2.f*u+Y*3.f*u;
    orbit(m,center,X*2.13f*u,Y*2.13f*u,.43f*u,bronze,32);
    for(int k=0;k<16;k++){
        V3 d=(X*std::cos(k*tau/16)+Y*std::sin(k*tau/16))*u;
        m.rod(center+d*2.f,center+d*2.4f,.23f*u,.19f*u,0x9b5632,4);
        if(k%2)m.rod(center,center+d*1.9f,.18f*u,.18f*u,0x703d2d,5);
    }
    gem(m,center,.56f*u,.72f*u,fire,8,Z);
}
}

void skyDisk(Mesh& m,V3 p,float r,float time,Color c){
    const V3 a=ray(time),b=cross(Y,a);
    orbit(m,p,b*r,Y*r,r*.052f,gilt,42);
    orbit(m,p,Y*r*.83f,a*r*.83f,r*.046f,bronze,36);
    orbit(m,p,unit(a+Y)*r*1.1f,b*r*1.1f,r*.036f,c,48);
    orbit(m,p,unit(a-Y)*r*.71f,b*r*.71f,r*.062f,gilt,24,.38f);
    for(int i=0;i<12;i++){
        V3 k=b*std::cos(i*tau/12)+Y*std::sin(i*tau/12);
        m.rod(p+k*r*.97f,p+k*r*(i%3?1.12f:1.31f),r*.045f,0,i%3?bronze:c,5);
    }
    gem(m,p,r*.26f,r*.49f,c,6);
    for(float f:{-1.f,1.f})m.ball(p+b*r*.84f*f+Y*r*.49f*f,{.115f*r,.115f*r,.115f*r},gilt,6,3);
}

void landmark(Mesh& m,int land,V3 p,float scale,float side,Stream& rnd){
    switch(land){
    case 1:port(m,p-Y*2.5f,scale,side);break;
    case 2:tree(m,p,scale,rnd,true);break;
    case 3:glasshouse(m,p,scale);break;
    case 4:shard(m,p,scale,0x63c5e5,rnd);break;
    case 5:foundry(m,p,scale);break;
    case 6:pagoda(m,p-Y,scale,true);break;
    case 7:{
        V3 mid=p+Y*5.f*scale;
        m.rod(p-Y*5.f,mid,1.9f*scale,.43f*scale,0x363453,7);
        skyDisk(m,mid,3.1f*scale,side*.38f,0xffc18cff);
        break;}
    case 8:{
        shard(m,p,.68f*scale,0x25404b,rnd);
        for(int k=0;k<5;++k){
            V3 root=p+Z*(k-2.f)*scale*1.53f;
            V3 a=root+V3{.66f*side,5.f,0}*scale;
            V3 b=a+V3{-1.17f*side,2.3f,.36f}*scale;
            V3 end=b+V3{-3.26f*side,1.46f,.55f}*scale;
            m.rod(root-Y*2,a,.95f*scale,.58f*scale,0x5d7072,6);
            m.rod(a,b,.57f*scale,.37f*scale,0x9a9a86,6);
            m.rod(b,end,.38f*scale,0,0xc4ba94,6);
            m.rod(a,a+(b-a)*.17f,.65f*scale,.56f*scale,foam,6);
        }
        break;}
    default:break;
    }
}

void foliage(Mesh& m,int land,V3 p,float s,Stream& rng){
    if(land==1||land==5){
        float a=rng.between(-.4f,.4f);
        m.box(p+Y*s*.49f,{s,s,s},land==1?0x745037:0x4a4041,a);
        for(float z:{-1.f,1.f}){
            V3 dir=ray(a),lateral=cross(Y,dir);
            m.box(p+Y*s*.51f+dir*z*.42f,{s*1.04f,s*1.04f,.09f*s},land==1?0x4c3928:bronze,a);
            m.rod(p+Y*s*.95f+dir*s*.54f+lateral*z*s*.46f,p+Y*s*.08f+dir*s*.54f-lateral*z*s*.46f,s*.059f,s*.059f,bronze,4);
        }
    }else if(land==2||land==6){
        m.rod(p,p+Y*s*1.13f,.14f*s,.074f*s,0x60222e,5);
        m.rod(p+Y*s*.49f,p+Y*.93f*s,.26f*s,.23f*s,land==2?fire:0xffff8899,7);
        m.rod(p+Y*s*.93f,p+Y*1.21f*s,.39f*s,.11f*s,0x3c3144,7);
    }else if(land==3){
        for(int i=0;i<8;i++){
            V3 d=ray(i*2.4f),b=cross(Y,d);
            V3 a=p+(Y*.28f+d*.59f)*s;
            V3 top=p+(Y*rng.between(.4f,1.25f)+d*1.1f)*s;
            for(float side:{-1.f,1.f})m.tri(p,a+b*.31f*side*s,top,i%2?0x8dbe42:0x378452);
        }
        gem(m,p+Y*s*.74f,s*.22f,s*.58f,0xffc8ff6e);
    }else if(land==7){
        m.rod(p,p+Y*s*1.3f,.47f*s,.19f*s,0x394466,5);
        gem(m,p+Y*s*1.44f,.25f*s,.65f*s,0xffb18fff);
    }else{
        for(int j=0;j<4;j++){
            V3 q=p+ray(j*2.4f)*s*.29f;
            m.rod(q,q+Y*s*rng.between(.45f,2.15f)+ray(j*2.4f)*s*.26f,.29f*s,0,
                  land==4?(j?0xbee2f1:foam):(j?0x406064:0xff36f6bf),5);
        }
    }
}

// Different silhouettes at the back of courts, away from the camera ray.
void dockOrnament(Mesh& m,int sea,int site,V3 p,float s){
    Stream rnd{unsigned(sea*117+site*837)};
    float u=s;
    if(sea==2||sea==6){
        for(float x:{-1.f,1.f}){
            V3 a=p+X*x*3.5f*u;
            m.rod(a-Y*u,a+Y*5.3f*u,.32f*u,.22f*u,sea==2?0x9c2821:0x84426d,8);
            m.rod(a+Y*.5f*u,a+Y*.7f*u,.4f*u,.38f*u,bronze,8);
            m.rod(a+Y*3.8f*u,a+Y*4.2f*u,.36f*u,.39f*u,bronze,8);
        }
        m.box(p+Y*4.03f*u,{10*u,.31f*u,.6f*u},0xb64031);
        for(int i=-5;i<5;i++){
            auto top=[&](float k){return p+(X*k*1.2f+Y*(5.06f+k*k*.036f))*u;};
            m.rod(top(float(i)),top(float(i+1)),.47f*u,.49f*u,0x352334,6);
            m.rod(top(float(i))+Y*.41f*u,top(float(i+1))+Y*.41f*u,.073f*u,.077f*u,gilt,5);
        }
        if(sea==6)for(int i=-5;i<=5;i++){
            float h=(i*i*.055f+1.04f)*u;
            m.box(p+X*(.89f*i*u)+Y*(4.46f*u-h*.5f)+Z*.34f*u,{.91f*u,h,.3f*u},i%2?0xb33855:0x811f48);
            m.box(p+X*(.89f*i*u)+Y*(4.46f*u-h)+Z*.34f*u,{.91f*u,.06f,.32f*u},gilt);
        }
        gem(m,p+Y*4.19f*u+Z*.66f*u,.59f*u,.93f*u,fire,4);
    }else if(sea==3)tree(m,p,u,rnd,false);
    else if(sea==4)pagoda(m,p,.8f*u,false);
    else if(sea==1){
        for(float side:{-1.f,1.f}){
            V3 a=p+X*4*side*u;
            for(int i=0;i<6;i++){
                V3 b=a+Y*(1.6f*u)-X*(i*.34f*side*u);
                m.rod(a,b,(.72f-.093f*i)*u,(.63f-.094f*i)*u,0xd4c3a8,7);
                a=b;
            }
        }
        rope(m,p+X*4*u+Y*5*u,p-X*4*u+Y*5*u,1.68f*u,bronze,.08f*u,12);
        gem(m,p+Y*2.75f*u,.42f*u,.99f*u,foam,6);
    }else landmark(m,sea,p,u,1,rnd);
}
}
