// Standalone C++20 tests. No game window or physical controller required.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "../Tools/Preview/Pad.h"
#else
#include "../Source/RPG/Core/Pad.h"
#endif
#include <cstdio>
#include <cstdlib>

namespace {
using tide::Input;
using tide::PadState;
using Keys=PadState;
constexpr float frame=1.f/60;
constexpr PadState neutral{true};

void verify(bool ok,const char* expression,int line){
    if(!ok){
        std::fprintf(stderr,"PadTest.cpp:%d failed: %s\n",line,expression);
        std::exit(1);
    }
}
#define REQUIRE(condition) verify((condition),#condition,__LINE__)

struct Fixture {
    tide::Pad pad;
    bool playing=true;
    Input poll(PadState sample,float dt=frame,Input in={}){
        pad.poll(in,sample,playing,dt);
        return in;
    }
    Input button(unsigned button){
        return poll({true,button});
    }
};

void buttons(){
    struct Binding {unsigned button; bool Input::*field;};
    const Binding combat[]={
        {Keys::A,&Input::use},{Keys::B,&Input::roll},{Keys::X,&Input::heal},
        {Keys::Y,&Input::armory},{Keys::Start,&Input::back},{Keys::View,&Input::journal},
        {Keys::RB,&Input::attack},{Keys::LB,&Input::parry},{Keys::RS,&Input::lock}
    };
    const Binding menu[]={
        {Keys::A,&Input::accept},{Keys::B,&Input::back},{Keys::Y,&Input::armory},
        {Keys::View,&Input::journal},{Keys::Start,&Input::back},{Keys::Up,&Input::up},
        {Keys::Down,&Input::down},{Keys::Left,&Input::left},{Keys::Right,&Input::right}
    };
    Fixture f;
    const auto check=[&](Binding key){
        f.poll(neutral);
        auto pressed=f.button(key.button);
        REQUIRE(pressed.pad && pressed.*key.field);
        auto held=f.button(key.button);
        REQUIRE(!held.pad && !(held.*key.field));
        f.poll(neutral);
        REQUIRE(f.button(key.button).*key.field);
    };
    for(auto key:combat)check(key);
    REQUIRE(!f.button(Keys::B).back);
    const auto chord=f.button(Keys::RB|Keys::LB);
    REQUIRE(chord.attack && chord.parry);
    f.playing=false;
    for(auto key:menu)check(key);
    f.poll(neutral);
    REQUIRE(f.poll({true,0,0,0,0,.55f}).heavy);
    REQUIRE(!f.poll({true,0,0,0,0,.55f}).heavy);
    f.poll(neutral);
    REQUIRE(!f.button(Keys::B).roll);
    REQUIRE(!f.button(Keys::RB).attack);
    REQUIRE(f.button(Keys::A).accept);
    f.playing=true;
    REQUIRE(!f.button(Keys::A).use);
    f.playing=false;
    REQUIRE(f.button(Keys::B).back);
    f.playing=true;
    REQUIRE(!f.button(Keys::B).roll);
}

void analog(){
    Fixture f;
    REQUIRE(!f.poll({true,0,.15f,-.15f}).pad);
    auto move=f.poll({true,0,1,1});
    REQUIRE(move.pad && move.move.x>.7f && move.move.z<-.7f);
    REQUIRE(std::abs(tide::length(move.move)-1.f)<.0001f);
    REQUIRE(f.poll({true,0,-.23f,0}).move.x<0);
    REQUIRE(!f.poll({true,0,.19f,0}).pad);
    REQUIRE(!f.poll({true,0,.25f,0}).pad);
    REQUIRE(f.poll({true,0,0,-1}).move.z==1);
    REQUIRE(f.poll({true,0,0,-1}).pad);
    f.poll(neutral);

    REQUIRE(!f.poll({true,0,0,0,.1f,.28f}).pad);
    const auto triggers=f.poll({true,0,0,0,.4f,.9f});
    REQUIRE(triggers.pad && triggers.skill && triggers.heavy);
    REQUIRE(!f.poll({true,0,0,0,.22f,.22f}).pad);
    REQUIRE(!f.poll({true,0,0,0,.56f,.65f}).pad);
    f.poll({true,0,0,0,0,.88f});
    const auto leftOnly=f.poll({true,0,0,0,1,1});
    REQUIRE(leftOnly.skill && !leftOnly.heavy);
    f.poll(neutral);
    REQUIRE(f.poll({true,0,0,0,0,.42f}).heavy);
}

void navigation(){
    for(int fps:{30,60,120,144}){
        Fixture f;
        f.playing=false;
        int repeats=0;
        for(int i=0;i<fps;++i){
            const auto in=f.poll({true,Keys::Down},1.f/fps);
            if(in.down)++repeats;
            REQUIRE(!in.up && !in.left && !in.right);
        }
        REQUIRE(repeats==6);
    }
    Fixture f;
    REQUIRE(f.poll({true,Keys::Start,0,-1}).back);
    f.playing=false;
    for(int i=0;i<60;++i)REQUIRE(!f.poll({true,0,0,-1}).down);
    f.poll(neutral);
    REQUIRE(!f.poll({true,0,.51f,0}).right);
    REQUIRE(f.poll({true,0,.76f,.66f}).right);
    REQUIRE(!f.poll({true,0,.68f,.73f}).up);
    REQUIRE(f.poll({true,0,.21f,.99f}).up);
    REQUIRE(f.poll({true,0,0,-1}).down);
    f.poll(neutral);
    auto diagonal=f.button(Keys::Up|Keys::Left);
    REQUIRE(diagonal.up&&!diagonal.left);
    REQUIRE(!f.button(Keys::Up|Keys::Down).up);
    auto mouse=f.poll({true,Keys::Down},frame,{.mouseMoved=true});
    REQUIRE(mouse.down && mouse.pad && !mouse.mouseMoved);
}

void disconnect(){
    Fixture f;
    f.poll(neutral);
    REQUIRE(!f.poll({}).back);
    const auto keyboard=f.poll(neutral,frame,{.move={1,0,0},.attack=true});
    REQUIRE(!keyboard.pad && keyboard.attack && keyboard.move.x==1);
    f.button(Keys::RB);
    auto unplug=f.poll({});
    REQUIRE(unplug.pad && unplug.back);
    f.playing=false;
    REQUIRE(!f.poll({}).back);
    REQUIRE(!f.button(Keys::Start).back);
    REQUIRE(!f.button(Keys::A).accept);
    f.poll(neutral);
    REQUIRE(f.button(Keys::A).accept);
    REQUIRE(!f.poll({}).back);
    f.poll(neutral);
    f.playing=true;
    REQUIRE(f.button(Keys::RS).lock);
    REQUIRE(f.poll(neutral,frame,{.attack=true}).attack);
    REQUIRE(!f.poll({}).back); // Already switched to keyboard.
}
}

int main(){
    buttons();
    analog();
    navigation();
    disconnect();
#ifdef _WIN32
    static_assert(XINPUT_GAMEPAD_A==Keys::A && XINPUT_GAMEPAD_B==Keys::B &&
        XINPUT_GAMEPAD_X==Keys::X && XINPUT_GAMEPAD_Y==Keys::Y &&
        XINPUT_GAMEPAD_START==Keys::Start && XINPUT_GAMEPAD_BACK==Keys::View &&
        XINPUT_GAMEPAD_LEFT_SHOULDER==Keys::LB && XINPUT_GAMEPAD_RIGHT_SHOULDER==Keys::RB &&
        XINPUT_GAMEPAD_LEFT_THUMB==Keys::LS && XINPUT_GAMEPAD_RIGHT_THUMB==Keys::RS && XINPUT_GAMEPAD_DPAD_UP==Keys::Up &&
        XINPUT_GAMEPAD_DPAD_DOWN==Keys::Down && XINPUT_GAMEPAD_DPAD_LEFT==Keys::Left &&
        XINPUT_GAMEPAD_DPAD_RIGHT==Keys::Right);
    tide::Pad remapped;
    auto order=tide::usualPad;
    std::swap(order[0],order[3]);std::swap(order[4],order[6]);
    Input pressed;
    remapped.poll(pressed,{true,Keys::B|Keys::A},true,frame,order);
    REQUIRE(pressed.attack&&pressed.skill&&!pressed.roll&&!pressed.use);
    pressed={};remapped.poll(pressed,neutral,false,frame,order);
    remapped.poll(pressed,{true,Keys::B},false,frame,order);
    REQUIRE(pressed.padCode==3&&pressed.back&&!pressed.attack);
    pressed={};remapped.poll(pressed,neutral,true,frame,order);
    remapped.poll(pressed,{true,Keys::LS},true,frame,order);
    REQUIRE(pressed.padCode==10&&pressed.switchArm);
    pressed={};remapped.poll(pressed,{true,Keys::LS},true,frame,order);
    REQUIRE(!pressed.switchArm);
    std::swap(order[8],order[10]);
    pressed={};remapped.poll(pressed,neutral,true,frame,order);
    remapped.poll(pressed,{true,Keys::View},true,frame,order);
    REQUIRE(pressed.switchArm&&!pressed.journal);
    pressed={};remapped.poll(pressed,neutral,false,frame,order);
    remapped.poll(pressed,{true,Keys::View},false,frame,order);
    REQUIRE(pressed.journal&&!pressed.switchArm);
    PreviewPad preview;
    Input sample;
    preview.poll(sample,false,frame);
#endif
    std::puts("Gamepad mapping, dead zones, navigation and disconnect checks passed.");
}
