#pragma once
#include <algorithm>
#include <cmath>

namespace tide {
// Rows, hit testing, the 3D camera and target markers use one centred 1600x900
// paper rectangle. Extra screen space reveals more scenery, never less.
struct HudViewport {
    static constexpr float paperWidth=1600.f,paperHeight=900.f;
    // Distance to projection plane in design units, for a 40 degree vertical view.
    static constexpr float focal=1236.36484f;
    float width,height,scale,left,top;
    explicit HudViewport(float w=paperWidth,float h=paperHeight)
        :width(std::max(1.f,w)),height(std::max(1.f,h)),
         scale(std::min(width/paperWidth,height/paperHeight)),
         left((width-paperWidth*scale)*.5f),top((height-paperHeight*scale)*.5f){}
    float x(float u) const {return left+u*scale;}
    float y(float v) const {return top+v*scale;}
    float pageX(float u) const {return (u-left)/scale;}
    float pageY(float v) const {return (v-top)/scale;}
    float verticalFov() const {return 2*std::atan(height/(2*focal*scale));}
    float horizontalFov() const {return 2*std::atan(width/(2*focal*scale));}
    // Full-screen fades, artwork and gradient strips extend through the whole
    // viewport. Text and portraits inside panels use the common uniform scale.
    void bleed(float& u,float& v,float& w,float& h) const {
        if((u==0&&w==paperWidth)||(v==0&&h==paperHeight)){
            float kx=width/(scale*paperWidth),ky=height/(scale*paperHeight);
            u=u*kx-left/scale;v=v*ky-top/scale;w*=kx;h*=ky;
        }
    }
};
}
