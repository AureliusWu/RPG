#pragma once
#include "../../Source/RPG/Core/Pad.h"
#include <windows.h>
#include <Xinput.h>
#include <bit>

// Resolve XInput from Windows itself. A machine without the DLL or a gamepad
// keeps keyboard/mouse controls and never needs a redistributable installer.
class PreviewPad {
    using ReadState=decltype(&XInputGetState);
    HMODULE library=nullptr;
    ReadState read=nullptr;
    tide::Pad mapper;
    DWORD selected=XUSER_MAX_COUNT;
    bool present[XUSER_MAX_COUNT]{};
    float rescan=0;

    tide::PadState sample(DWORD slot) const {
        XINPUT_STATE state{};
        if(read(slot,&state)!=ERROR_SUCCESS)return {};
        const auto& p=state.Gamepad;
        const auto axis=[](SHORT v){return v<0 ? v/32768.f : v/32767.f;};
        return {true,p.wButtons,axis(p.sThumbLX),axis(p.sThumbLY),
                p.bLeftTrigger/255.f,p.bRightTrigger/255.f};
    }
public:
    PreviewPad(){
        for(const auto* dll:{L"xinput1_4.dll",L"xinput1_3.dll",L"xinput9_1_0.dll"}){
            library=LoadLibraryExW(dll,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
            if(!library)continue;
            read=std::bit_cast<ReadState>(GetProcAddress(library,"XInputGetState"));
            if(read)return;
            FreeLibrary(library);
            library=nullptr;
        }
    }
    ~PreviewPad(){if(library)FreeLibrary(library);}
    PreviewPad(const PreviewPad&)=delete;
    PreviewPad& operator=(const PreviewPad&)=delete;

    void poll(tide::Input& in,bool playing,float dt,const std::array<int,11>& buttons=tide::usualPad){
        if(!read)return;
        if(selected<XUSER_MAX_COUNT){
            const auto s=sample(selected);
            mapper.poll(in,s,playing,dt,buttons);
            if(!s.connected){
                present[selected]=false;
                selected=XUSER_MAX_COUNT;
                rescan=0;
            }
            return;
        }

        // First active device wins, including controllers outside slot zero.
        // Poll known devices every frame, probing empty slots less frequently.
        rescan-=dt;
        const bool scan=rescan<=0;
        if(scan)rescan=.65f;
        tide::PadState candidate{};
        for(DWORD slot=0;slot<XUSER_MAX_COUNT;++slot){
            if(!scan&&!present[slot])continue;
            const auto s=sample(slot);
            present[slot]=s.connected;
            if(!s.connected)continue;
            candidate=s;
            if(tide::Pad::active(s)){selected=slot;break;}
        }
        mapper.poll(in,candidate,playing,dt,buttons);
    }
};
