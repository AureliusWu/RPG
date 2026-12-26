#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "Render.h"
#include "Gallery.h"
#include "Mixer.h"
#include "Pad.h"
#include <filesystem>
#include <fstream>
#include <chrono>
#include <shellapi.h>
#pragma comment(lib,"shell32")
#pragma comment(lib,"user32")

namespace {
using namespace preview;
namespace fs=std::filesystem;
Game game;
bool active=true,full=false;
RECT previous{};
Input input;

LRESULT CALLBACK procedure(HWND wnd,UINT msg,WPARAM k,LPARAM l){
    if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
    if(msg==WM_KILLFOCUS){active=false;input={};if(game.playing())game.enter(Mode::Pause);}
    if(msg==WM_SETFOCUS)active=true;
    if(msg==WM_GETMINMAXINFO){auto a=reinterpret_cast<MINMAXINFO*>(l);a->ptMinTrackSize={800,480};return 0;}
    if(msg==WM_LBUTTONDOWN){input.attack=true;input.click=true;}
    if(msg==WM_RBUTTONDOWN)input.heavy=true;
    if(msg==WM_MBUTTONDOWN)input.lock=true;
    if(msg==WM_MOUSEMOVE)input.mouseMoved=true;
    if(msg==WM_KEYDOWN&&!(l&(1<<30))){
        switch(k){
        case VK_F11:{
            full=!full;
            if(full)GetWindowRect(wnd,&previous);
            MONITORINFO mi={sizeof(mi)};GetMonitorInfo(MonitorFromWindow(wnd,MONITOR_DEFAULTTONEAREST),&mi);
            RECT r=full?mi.rcMonitor:previous;
            SetWindowLongPtr(wnd,GWL_STYLE,(full?WS_POPUP:WS_OVERLAPPEDWINDOW)|WS_VISIBLE);
            SetWindowPos(wnd,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
            break;}
        case 'W':case VK_UP:input.up=true;break;
        case 'S':case VK_DOWN:input.down=true;break;
        case 'A':case VK_LEFT:input.left=true;break;
        case 'D':case VK_RIGHT:input.right=true;break;
        case 'J':input.attack=true;break;
        case 'K':input.heavy=true;break;
        case 'L':case VK_SHIFT:input.parry=true;break;
        case VK_SPACE:input.roll=true;break;
        case VK_TAB:input.lock=true;break;
        case VK_ESCAPE:input.back=true;break;
        case 'Q':input.skill=true;break;
        case 'E':input.use=true;break;
        case 'R':input.heal=true;break;
        case VK_RETURN:input.accept=true;break;
        case VK_F1:input.help=true;break;
        case 'M':input.journal=true;break;
        case 'B':input.armory=true;break;
        }
    }
    return DefWindowProc(wnd,msg,k,l);
}
void storeSave(const fs::path& path){
    auto tmp=path;tmp+=L".tmp";
    std::ofstream stream(tmp);stream<<game.serialize();stream.close();
    if(!stream||!MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        game.message(L"存档写入失败，请检查文件夹权限。",5.f);
    }
    game.dirty=false;
}
int run(HINSTANCE inst,bool test,bool compactShots){
    SetProcessDPIAware();
    wchar_t path[MAX_PATH]={};GetModuleFileNameW(nullptr,path,MAX_PATH);
    fs::path root=fs::path(path).parent_path();
    if(!fs::exists(root/L"Content"))root=fs::current_path();
    auto content=root/L"Content";
    auto save=root/L"Save"/voyageFile;
    WNDCLASS wc={};wc.hInstance=inst;wc.lpfnWndProc=procedure;wc.lpszClassName=L"LastBellPreview";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);RegisterClass(&wc);
    int width=1600,height=900;
    if(test&&compactShots){width=960;height=540;}
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    if(!test){
        int scale=std::min({100L,(work.right-work.left-45)/16,(work.bottom-work.top-82)/9});
        width=scale*16;height=scale*9;
    }
    RECT r={0,0,width,height};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
    HWND wnd=CreateWindow(wc.lpszClassName,L"烬潮 · 归钟    /    八海长明    ·    ASHTIDE    v0.3.0",WS_OVERLAPPEDWINDOW,
        (work.right+work.left-r.right+r.left)/2,(work.bottom+work.top-r.bottom+r.top)/2,r.right-r.left,r.bottom-r.top,nullptr,nullptr,inst,nullptr);
    if(!wnd)throw std::runtime_error("Window creation failed.");
    Renderer draw;
    draw.init(wnd,width,height,(content/L"Illustrations"/L"LastBell.png").wstring());
    if(test){
        auto shot=[&](const wchar_t* name){draw.paint(game);draw.capture((fs::current_path()/name).wstring());};
        shot(L"title.png");game.reset(true);game.step(.01f,{});shot(L"first.png");
        game.hero.p={-24,0,2.7f};game.eye={-24,0,1};game.areaTime=0;game.worldTime=4.4f;
        auto& sentinel=game.mobs[2];sentinel.alert=true;sentinel.act(Act::Windup,1);sentinel.elapsed=.63f;
        game.locked=2;game.hero.state=Act::Attack;game.hero.elapsed=.47f;game.hero.variant=1;
        shot(L"west.png");game.reset(true);game.hero.p={23,0,1};game.eye={23,0,-1};game.areaTime=0;shot(L"east.png");
        game.save.seals=3;game.save.choice=5;game.reset(false);game.hero.p={1.7f,0,-27.4f};game.eye={0,0,-29};game.arena=true;
        game.worldTime=8.5f;game.areaTime=0;game.spirit=100;auto& boss=game.mobs.back();boss.phase=2;boss.alert=true;boss.health=301;boss.variant=2;
        boss.act(Act::Windup,1);boss.elapsed=.74f;shot(L"king.png");
        game.enter(Mode::Guide);shot(L"controls.png");
        game.reset(true); game.save.seals=1; game.save.choice=2; game.save.quest=1; game.save.weapon=1;
        game.hero.p=boatman+V3{1.6f,0,0};game.eye=game.hero.p;game.areaTime=0;
        shot(L"quay.png");
        game.enter(Mode::Ferry);shot(L"ferry.png");
        game.enter(Mode::Arsenal);game.cursor=1;shot(L"arsenal.png");
        game.enter(Mode::Journal);shot(L"journal.png");
        game.challenge();game.step(.01f,{});shot(L"crypt.png");
        game.hero.p={0,0,55};game.eye={0,0,53.5f};game.areaTime=0;
        game.encounter=1;game.intermission=.002f;game.step(.01f,{});shot(L"vault.png");
        game.enter(Mode::Journal);shot(L"cave-map.png");
        game.enter(Mode::Offering);shot(L"offering.png");
        for(int i=0;i<60;i++){game.enter(Mode::Run);game.update(.01667f,{});draw.paint(game);check(draw.swap->Present(0,0));}
        gallery(game,shot);
        return 0;
    }
    fs::create_directories(save.parent_path());
    {
        bool current=fs::exists(save);
        std::ifstream file(current?save:save.parent_path()/L"voyage.sav");std::string data;
        if(file.is_open()&&(!std::getline(file,data)||!game.restore(data))&&current)
            fs::copy_file(save,save.wstring()+L".bad",fs::copy_options::overwrite_existing);
    }
    PreviewMixer mixer;mixer.volume(game.volume);mixer.init((content/L"Audio"/L"samples").wstring());
    PreviewPad pad;
    ShowWindow(wnd,SW_SHOW);UpdateWindow(wnd);
    using Clock=std::chrono::steady_clock;auto last=Clock::now();
    while(!game.quit){
        MSG msg{};
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT){game.quit=true;break;}
            TranslateMessage(&msg);DispatchMessage(&msg);
        }
        if(game.quit)break;
        if(IsIconic(wnd)||!active){mixer.volume(0);Sleep(50);continue;}
        RECT client;GetClientRect(wnd,&client);
        if(client.right<1||client.bottom<1){Sleep(50);continue;}
        draw.resize(client.right,client.bottom);
        auto now=Clock::now();float dt=std::chrono::duration<float>(now-last).count();last=now;
        POINT p;GetCursorPos(&p);ScreenToClient(wnd,&p);
        input.x=p.x*1600.f/draw.w;input.y=p.y*900.f/draw.h;
        auto held=[](int v){return (GetAsyncKeyState(v)&0x8000)?1.f:0.f;};
        input.move={held('D')-held('A'),0,held('S')-held('W')};
        pad.poll(input,game.playing(),dt);
        game.update(dt,input);input={};
        if(game.dirty)storeSave(save);
        mixer.volume(game.volume,game.duelMusic(),dt);for(auto& s:game.sounds)mixer.play(s);
        draw.paint(game);check(draw.swap->Present(1,0));
    }
    if(game.hasSave&&(game.dirty||game.playing()))storeSave(save);
    return 0;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int){
    bool test=wcsstr(args,L"--capture")!=nullptr;
    int result=1;
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    try{result=run(instance,test,wcsstr(args,L"--small")!=nullptr);}
    catch(const std::exception& e){
        if(test)std::ofstream("capture-error.txt")<<e.what();
        else MessageBoxA(nullptr,e.what(),"ASHTIDE",MB_ICONERROR|MB_OK);
    }
    CoUninitialize();
    return result;
}
