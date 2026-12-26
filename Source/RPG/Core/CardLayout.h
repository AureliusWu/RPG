#pragma once
#include "Tide.h"

namespace tide {
// Virtual screen coordinates are shared between Slate, D2D and hit tests.
inline constexpr float cardLeft(Mode page){
    return page==Mode::Letter?655.f:page==Mode::Wake||page==Mode::Dusk?93.f:410.f;
}
inline constexpr float cardTop=490.f,cardHeight=86.f,cardWidth=780.f;
inline constexpr float rowSpacing(Mode page){return page==Mode::Dusk?77.f:cardHeight;}
inline constexpr float cardCentre(Mode page){return cardLeft(page)+cardWidth*.5f;}
}
