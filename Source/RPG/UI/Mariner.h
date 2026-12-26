#pragma once
#include "Hud.h"
#include "../Core/Navigation.h"

namespace tide::ink {
using W=std::wstring;
inline W n(int value){return std::to_wstring(value);}
constexpr Color white=0xfff1d4,brass=0xedbc71,fog=0xadc4c5,green=0x71e2c9,ash=0x839294;
constexpr Color dusk=0x07141a,rose=0xff805f,heather=0xd6a0fa,steel=0x26434a;
constexpr float tau=6.2831853f;
inline void gem(Canvas& d,float x,float y,float r,Color col,float w=2,float opacity=1){
    for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})d.line(x+r*a,y,x,y+r*b,col,w,opacity);
}
inline void ring(Canvas& d,float x,float y,float r,Color col,float w=1,float opacity=1,int k=28,float phase=0){
    for(int i=0;i<k;++i){
        float a=i*tau/k+phase,b=(i+1)*tau/k+phase;
        d.line(x+r*std::sin(a),y-r*std::cos(a),x+r*std::sin(b),y-r*std::cos(b),col,w,opacity);
    }
}
inline void rule(Canvas& d,float a,float b,float y,Color color=brass,float opacity=.47f){
    d.line(a,y,b,y,color,1,opacity);gem(d,a,y,3,color,1.4f);gem(d,b,y,3,color,1.4f);
}
inline void strip(Canvas& d,float x,float y,float w,float h,bool active,Color col){
    d.rect(x,y,w,h,col,active?.18f:.037f);
    if(active){
        d.line(x,y,x+w,y,col,1.1f,.74f);d.line(x,y+h,x+w,y+h,col,1.1f,.74f);
        d.line(x+1,y,x+1,y+h,col,3,.93f);
    }
}
inline void wrap(Canvas& d,float x,float y,W text,int limit,float size,Color c,int align=-1,bool serif=false){
    // Deliberately conservative for CJK. Keep right punctuation on its line.
    int len=int(text.size()),line=0;
    while(len>0){
        int stop=std::min(limit,len);
        if(stop<len&&W(L"。，、！？”：；").find(text[stop])!=W::npos)++stop;
        d.text(x,y+line*size*1.62f,text.substr(0,stop),size,c,align,serif);
        text.erase(0,stop);len-=stop;++line;
    }
}
inline W location(int land){return land?legend(land).name:L"沉潮回廊";}
inline W region(int i){return i?L"0"+n(i):L"00";}
inline W dockName(int i){return i==0?L"初航灯台":i==1?L"中庭灯台":L"海门灯台";}
inline W prompt(const Game& g){return g.gamepad?L"A   ":L"Enter   ";}
inline void checkMark(Canvas& d,float x,float y,Color c,float s=1){
    d.line(x-7*s,y,x-2*s,y+5*s,c,2.5f);
    d.line(x-2*s,y+5*s,x+8*s,y-6*s,c,2.5f);
}
void monogram(Canvas& d,int sea,float x,float y,float scale,Color col);
void puzzlePage(Canvas& d,const Game& g);
void passengerPage(Canvas& d,const Game& g);
void islandPage(Canvas& d,const Game& g);
}
