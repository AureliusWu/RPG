#pragma once
#include "../Core/Tide.h"

namespace tide {
struct Canvas {
    virtual ~Canvas()=default;
    virtual void rect(float x,float y,float w,float h,Color c,float alpha=1)=0;
    virtual void line(float x,float y,float xx,float yy,Color c,float width=1,float alpha=1)=0;
    // x is the anchor point, y is the vertical center. -1 left, 0 center, +1 right.
    virtual void text(float x,float y,const std::wstring& value,float size,Color c,int align=0,bool serif=false,float alpha=1)=0;
    virtual void art()=0;
};
void drawHelm(Canvas& d,const Game& g);
void drawVaultMenu(Canvas& d,const Game& g);
void drawRuin(Canvas& d,const Game& g);
void drawControls(Canvas& d,const Game& g);
void drawHud(Canvas& draw,const Game& g);
void drawBellCards(Canvas& d,const Game& g);
void drawBellMenu(Canvas& d,const Game& g);
void drawBellHud(Canvas& d,const Game& g);
void drawNavigation(Canvas& d,const Game& g);
void drawTells(Canvas& d,const Game& g,V3 player,bool overlap);
void drawBearings(Canvas& d,const Game& g);
void drawJournal(Canvas& d,const Game& g);
void drawQuest(Canvas& d,const Game& g);
}
