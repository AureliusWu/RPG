#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace tide {
struct V3 {
    float x=0,y=0,z=0;
    V3 operator+(V3 b) const { return {x+b.x,y+b.y,z+b.z}; }
    V3 operator-(V3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    V3 operator-() const { return {-x,-y,-z}; }
    V3 operator*(float s) const { return {x*s,y*s,z*s}; }
    V3 operator/(float s) const { return *this*(1.f/s); }
    V3& operator+=(V3 b) { return *this=*this+b; }
    V3& operator-=(V3 b) { return *this=*this-b; }
};
inline V3 operator*(float s,V3 v){ return v*s; }
inline float dot(V3 a,V3 b){ return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V3 cross(V3 a,V3 b){ return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline float length(V3 v){ return std::sqrt(dot(v,v)); }
inline V3 unit(V3 v){ return v/std::max(1e-7f,length(v)); }
using Color=uint32_t;
inline Color shade(Color c,float s){
    auto f=[s](Color k){return static_cast<Color>(std::clamp(float(k&255)*s,0.f,255.f));};
    return (c&0xff000000)|(f(c>>16)<<16)|(f(c>>8)<<8)|f(c);
}
inline Color mix(Color a,Color b,float t){
    auto f=[t](Color u,Color v){return static_cast<Color>(std::clamp(float(u&255)*(1-t)+float(v&255)*t,0.f,255.f));};
    return (a&0xff000000)|(f(a>>16,b>>16)<<16)|(f(a>>8,b>>8)<<8)|f(a,b);
}
struct Face { V3 a,b,c; Color color; };
struct Mesh {
    std::vector<Face> faces;
    void tri(V3 a,V3 b,V3 c,Color col){faces.push_back({a,b,c,col});}
    void quad(V3 a,V3 b,V3 c,V3 d,Color col){tri(a,b,c,col);tri(c,d,a,col);}
    void box(V3 center,V3 fullSize,Color col,float yaw=0);
    void rod(V3 start,V3 end,float radiusStart,float radiusEnd,Color col,int sides=8);
    void ball(V3 center,V3 radii,Color col,int sides=8,int rings=5);
};
enum class Kind { Hero, Guard, Archer, Brute, Boss };
enum class Act { Idle, Windup, Attack, Heavy, Dodge, Parry, Heal, Stun, Dead, Skill };
struct Pose {
    Kind kind; Act state; float progress,moving,time; int variant,phase; float flash; int weapon=0;
    float sounding=0; // Tap the deck with the sword point in the prologue.
    float grappling=0; // Normalized between the two roof hooks.
    int driver=0; // Uniform and weapon, 1..7 on the night train.
};
void knight(Mesh& m,const Pose& pose);
void cathedral(Mesh& m);
void crypt(Mesh& m);
void ferryman(Mesh& m,V3 p,float time,bool settled);
void tideEffects(Mesh& m,V3 hero,float time,int seals,int phase);
}
