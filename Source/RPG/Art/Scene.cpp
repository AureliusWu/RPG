#include "Scene.h"
namespace tide {
void Mesh::box(V3 center,V3 fullSize,Color col,float yaw){
    V3 s=fullSize*.5f;
    float c=std::cos(yaw),h=std::sin(yaw);
    V3 a={s.x*c,0,-s.x*h},b={0,s.y,0},d={s.z*h,0,s.z*c};
    auto side=[&](V3 n,V3 u,V3 v){
        V3 p=center+n;
        quad(p-u-v,p+u-v,p+u+v,p-u+v,col);
    };
    side(a,b,d);side(-a,d,b);side(b,d,a);side(-b,a,d);side(d,a,b);side(-d,b,a);
}
void Mesh::rod(V3 start,V3 end,float r,float s,Color col,int sides){
    V3 w=unit(end-start);
    V3 u=unit(cross(w,std::abs(w.y)>.95f?V3{0,0,1}:V3{0,1,0})),v=cross(w,u),p=u;
    for(int i=1;i<=sides;i++){
        float t=i*6.2831853f/sides;
        V3 q=u*std::cos(t)+v*std::sin(t);
        if(r>0){tri(start,start+q*r,start+p*r,col); tri(start+p*r,start+q*r,end+p*s,col);}
        if(s>0){tri(end,end+p*s,end+q*s,col);tri(end+p*s,start+q*r,end+q*s,col);}
        p=q;
    }
}
void Mesh::ball(V3 center,V3 radii,Color col,int sides,int rings){
    auto pt=[&](int i,int j){
        float a=i*6.2831853f/sides,b=j*3.14159265f/rings;
        return center+V3{radii.x*std::sin(b)*std::cos(a),radii.y*std::cos(b),radii.z*std::sin(b)*std::sin(a)};
    };
    for(int j=0;j<rings;j++){
        V3 a=pt(0,j),b=pt(0,j+1);
        for(int i=1;i<=sides;i++){
            V3 c=pt(i,j),d=pt(i,j+1);
            if(j>0)tri(a,c,b,col);
            if(j<rings-1)tri(b,c,d,col);
            a=c;b=d;
        }
    }
}
}
