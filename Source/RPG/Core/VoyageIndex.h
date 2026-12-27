#pragma once
#include "Tide.h"

namespace tide {
// A read-only index of the selected slot. This must also work before reset(),
// when there is no hero, live encounter or active camera to interrogate.
namespace directory {
constexpr int Sheets=3;
constexpr int rows(int sheet){return sheet==2?RailLines:SeaCount;}
constexpr float tabX(int sheet){return 645.f+sheet*287;}
constexpr float centerY(int row){return 245.f+row*61;}
constexpr bool toggle(bool title,float x,float y){
    if(title)return x>=127&&x<520&&y>=764&&y<=809;
    return x>=1072&&x<=1448&&y>=402&&y<=568;
}
int progress(const Profile& p,int row);
int needed(int row);
int suggest(const Profile& p,int sheet);
}
}
