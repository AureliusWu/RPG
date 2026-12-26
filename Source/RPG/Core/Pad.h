#pragma once
#include "Tide.h"

namespace tide {

// XInput-compatible button bits, normalized axes. Positive Y points north.
struct PadState {
    enum Button : unsigned {
        Up=0x1, Down=0x2, Left=0x4, Right=0x8, Start=0x10, View=0x20,
        LS=0x40, RS=0x80, LB=0x100, RB=0x200, A=0x1000, B=0x2000, X=0x4000, Y=0x8000
    };
    bool connected=false;
    unsigned buttons=0;
    float x=0, y=0, lt=0, rt=0;
};

// Stateful edge detection, shared by the two front ends. Feed one sample per
// game frame, before Game::update subdivides the physics step.
class Pad {
    using Keys=PadState;
    static constexpr unsigned triggerL=1u<<16, triggerR=1u<<17;
    static constexpr unsigned directions=Keys::Up|Keys::Down|Keys::Left|Keys::Right;
    static constexpr unsigned supported=directions|Keys::Start|Keys::View|Keys::RS|Keys::LS|
        Keys::LB|Keys::RB|Keys::A|Keys::B|Keys::X|Keys::Y;
    unsigned held=0, heading=0;
    float repeat=0;
    bool walking=false, controlled=false, rearm=false, waitCenter=false;

    static bool otherDevice(const Input& in){
        return !in.pad && (in.attack||in.heavy||in.roll||in.parry||in.skill||in.heal||
            in.use||in.back||in.lock||in.up||in.down||in.left||in.right||in.accept||
            in.click||in.help||in.switchArm||in.armory||in.journal||length(in.move)>.02f);
    }

    unsigned menuDirection(const PadState& s) const {
        // Resolve a diagonal to exactly one direction. A small angular margin
        // keeps a thumb near 45 degrees from zigzagging between axes.
        if(s.buttons&directions){
            bool u=s.buttons&Keys::Up,d=s.buttons&Keys::Down;
            bool l=s.buttons&Keys::Left,r=s.buttons&Keys::Right;
            if(u!=d)return u?Keys::Up:Keys::Down;
            if(l!=r)return l?Keys::Left:Keys::Right;
            return 0;
        }
        const float ax=std::abs(s.x),ay=std::abs(s.y);
        if(std::max(ax,ay)<(heading?.37f:.57f))return 0;
        const float bias=(heading&(Keys::Up|Keys::Down))?.15f:heading?-.15f:0.f;
        if(ay+bias>=ax)return s.y>0?Keys::Up:Keys::Down;
        return s.x>0?Keys::Right:Keys::Left;
    }
public:
    static bool active(const PadState& s){
        return s.connected && ((s.buttons&supported)||s.lt>=.32f||s.rt>=.32f||
                               s.x*s.x+s.y*s.y>=.27f*.27f);
    }

    void poll(Input& in,const PadState& s,bool playing,float dt,const std::array<int,11>& buttons=usualPad){
        if(otherDevice(in))controlled=false;
        if(!s.connected){
            if(controlled){
                if(playing)in.back=in.pad=true;
                rearm=true;
            }
            controlled=walking=waitCenter=false;
            held=heading=0;
            repeat=0;
            return;
        }
        // A held Start or A during reconnection must not dismiss the pause.
        if(rearm){
            if(!active(s))rearm=false;
            return;
        }

        unsigned current=s.buttons&supported;
        if(s.lt>=((held&triggerL)?.17f:.32f))current|=triggerL;
        if(s.rt>=((held&triggerR)?.17f:.32f))current|=triggerR;
        const unsigned edge=current&~held;
        held=current;

        const float magnitude=std::sqrt(s.x*s.x+s.y*s.y);
        walking=magnitude>=(walking?.21f:.27f);
        const unsigned next=menuDirection(s);
        bool pulse=false;
        if(playing){
            waitCenter=next!=0;
            if(walking){
                const float speed=std::clamp((magnitude-.20f)/.80f,0.f,1.f);
                in.move=V3{s.x,0,-s.y}*(speed/magnitude);
            }
        }else if(next==0){
            waitCenter=false;
        }else if(!waitCenter){
            if(next!=heading){
                pulse=true;
                repeat=.38f;
            }else{
                repeat-=std::clamp(dt,0.f,.1f);
                if(repeat<=0){pulse=true;repeat+=.14f;}
            }
        }
        heading=next;
        if(!edge&&!pulse&&!(playing&&walking))return;
        controlled=in.pad=true;
        if(!in.click)in.mouseMoved=false;
        if(edge&Keys::Start)in.back=true;
        constexpr unsigned layout[]={Keys::RB,triggerR,Keys::LB,Keys::B,triggerL,Keys::X,Keys::A,Keys::RS,Keys::View,Keys::Y,Keys::LS};
        for(int i=0;i<11;i++)if(edge&layout[i]){in.padCode=i;break;}
        if(playing){
            constexpr bool Input::*action[]={&Input::attack,&Input::heavy,&Input::parry,&Input::roll,&Input::skill,
                                           &Input::heal,&Input::use,&Input::lock,&Input::journal,&Input::armory,&Input::switchArm};
            for(int i=0;i<11;i++)if(edge&layout[buttons[i]])in.*action[i]=true;
        }else{
            if(edge&triggerR)in.heavy=true;
            if(edge&Keys::View)in.journal=true;
            if(edge&Keys::Y)in.armory=true;
            if(edge&Keys::A)in.accept=true;
            if(edge&Keys::B)in.back=true;
            if(pulse){
                if(next==Keys::Up)in.up=true;
                if(next==Keys::Down)in.down=true;
                if(next==Keys::Left)in.left=true;
                if(next==Keys::Right)in.right=true;
            }
        }
    }
};
}
