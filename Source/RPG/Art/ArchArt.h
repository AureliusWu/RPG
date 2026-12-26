#pragma once
#include "../Core/Tide.h"

namespace tide::arch {
constexpr float tau=6.283185307f;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr Color bronze=0xbf8c49,gilt=0xefcb75,pearl=0xffebbf,deep=0x172031,coal=0x271d21;
constexpr Color fire=0xffffa638,foam=0xff72fdea,alarm=0xffff392c,light=0xffffda8d;

struct Stream {
    unsigned n;
    float unitFloat(){n=1664525u*n+1013904223u;return (n>>8)/16777216.f;}
    float between(float a,float b){return a+(b-a)*unitFloat();}
};
inline V3 ray(float a){return {std::sin(a),0,std::cos(a)};}
inline V3 orient(V3 d,float a){return d*std::cos(a)+cross(Y,d)*std::sin(a);}
inline Color lit(Color c){return c|0xff000000u;}
inline float ease(float f){f=std::clamp(f,0.f,1.f);return f*f*(3-2*f);}
inline void band(Mesh& m,V3 a,V3 b,float width,Color c){
    V3 side=unit(cross(Y,b-a))*width*.5f;m.quad(a+side,a-side,b-side,b+side,c);
}
inline void gem(Mesh& m,V3 p,float w,float h,Color c,int n=5,V3 axis=Y){
    m.rod(p-axis*h,p,0,w,shade(c,.74f),n);
    m.rod(p,p+axis*h,w,0,c,n);
}
inline void orbit(Mesh& m,V3 p,V3 u,V3 v,float width,Color c,int n=36,float gap=0,float start=0,float span=tau){
    float w=width/std::max(.01f,length(u));
    for(int i=0;i<n;i++){
        float a=start+span*i/n,b=a+span*(1-gap)/n;
        V3 q=u*std::cos(a)+v*std::sin(a),r=u*std::cos(b)+v*std::sin(b);
        m.quad(p+q,p+r,p+r*(1-w),p+q*(1-w),c);
    }
}
inline void disk(Mesh& m,V3 p,float r,float w,Color c,int n=48,float gap=0){
    orbit(m,p,Z*r,X*r,w,c,n,gap);
}
inline void stripe(Mesh& m,V3 a,V3 b,V3 d,float w,Color c){
    V3 s=d*(w*.5f);m.quad(a-s,a+s,b+s,b-s,c);
}
inline void rope(Mesh& m,V3 a,V3 b,float sag,Color c,float width,int n=7){
    V3 at=a;
    for(int j=1;j<=n;j++){
        float t=float(j)/n;
        V3 next=a+(b-a)*t-Y*(sag*4*t*(1-t));
        m.rod(at,next,width,width,c,4);at=next;
    }
}
void inlay(Mesh& m,int sea,int site,V3 p,float radius);
void landmark(Mesh& m,int land,V3 p,float scale,float side,Stream& rnd);
void dockOrnament(Mesh& m,int sea,int site,V3 p,float s);
void foliage(Mesh& m,int land,V3 p,float s,Stream& rnd);
void portrait(Mesh& m,const Fighter& f,float time);
void spellIndicators(const Game& g,Mesh& m);
void patternFloor(Mesh& m,V3 p,V3 dir,Pattern a,float t,bool major,bool king,bool brute,bool frenzy);
void skyDisk(Mesh& m,V3 p,float r,float time,Color c);
}
