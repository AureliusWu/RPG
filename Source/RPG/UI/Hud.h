#pragma once
#include "../Core/Tide.h"
#include "HudViewport.h"

namespace tide {
enum class Plate { Title, Apprentice, Gatekeeper, Bellkeeper, EmptyHull, Homecoming, Watchlights, Lightkeeper, Count };
constexpr const wchar_t* folio[]={L"LastBell.png",L"Apprentice.png",L"Gatekeeper.png",L"Bellkeeper.png",
                                   L"EmptyHull.png",L"Homecoming.png",L"Watchlights.png",L"Lightkeeper.png"};
static_assert(sizeof(folio)/sizeof(folio[0])==int(Plate::Count));
struct ImageBox {float x,y,w,h;};
inline ImageBox fitPlate(Plate subject,float x,float y,float w,float h,float sourceW,float sourceH){
    bool spread=subject==Plate::Title||subject>=Plate::EmptyHull;
    float scale=spread?std::max(w/sourceW,h/sourceH):std::min(w/sourceW,h/sourceH);
    float u=scale*sourceW,v=scale*sourceH;
    // The roof of the lighthouse starts 5% down the painting. On an
    // ultrawide display sacrifice the foreground planks before the lantern.
    float offset=subject==Plate::Lightkeeper?std::max((h-v)*.5f,-v*.026f):(h-v)*.5f;
    return {x+(w-u)*(spread?.76f:.5f),y+offset,u,v};
}
struct Canvas {
    virtual ~Canvas()=default;
    virtual HudViewport viewport()const{return HudViewport();}
    virtual void rect(float x,float y,float w,float h,Color c,float alpha=1)=0;
    virtual void line(float x,float y,float xx,float yy,Color c,float width=1,float alpha=1)=0;
    // x is the anchor point, y is the vertical center. -1 left, 0 center, +1 right.
    virtual void text(float x,float y,const std::wstring& value,float size,Color c,int align=0,bool serif=false,float alpha=1)=0;
    virtual void picture(Plate id,float x,float y,float w,float h)=0;
    void art(){picture(Plate::Title,0,0,1600,900);}
};
void drawTrains(Canvas& d,const Game& g);
void drawHelm(Canvas& d,const Game& g);
void drawVaultMenu(Canvas& d,const Game& g);
void drawRuin(Canvas& d,const Game& g);
void drawControls(Canvas& d,const Game& g);
void drawHud(Canvas& draw,const Game& g);
void drawVoyageIndex(Canvas& d,const Game& g);
void drawIndexKey(Canvas& d,const Game& g);
void drawFieldBook(Canvas& draw,const Game& g);
void drawSchool(Canvas& draw,const Game& g);
void drawWatch(Canvas& draw,const Game& g);
void drawHouse(Canvas& draw,const Game& g);
void drawFaces(Canvas& draw,const Game& g);
void drawDream(Canvas& d,const Game& g);
void inviteDream(Canvas& d,const Game& g);
void aspectKeys(Canvas& draw,const Game& g);
void drawInvitation(Canvas& draw,const Game& g);
void drawPet(Canvas& draw,const Game& g);
void drawBellCards(Canvas& d,const Game& g);
void drawBellMenu(Canvas& d,const Game& g);
void drawBellHud(Canvas& d,const Game& g);
void drawNavigation(Canvas& d,const Game& g);
void drawTells(Canvas& d,const Game& g,V3 player,bool overlap);
void drawSecondChance(Canvas& d,const Game& g);
void drawRewindKey(Canvas& d,const Game& g);
void drawBearings(Canvas& d,const Game& g);
void drawJournal(Canvas& d,const Game& g);
void drawArmory(Canvas& d,const Game& g);
void drawQuest(Canvas& d,const Game& g);
}
