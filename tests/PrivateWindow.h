#pragma once
// Windows integration check. Only sends events to the process created here,
// on a new private desktop. Never switches the interactive desktop.
#define UNICODE
#define _UNICODE
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <stdexcept>
#include <iterator>
#include <string>
#include <vector>
#pragma comment(lib,"user32.lib")
namespace fs=std::filesystem;
namespace {
struct Session {
    const wchar_t* windowClass=L"UnrealWindow";
    DWORD pid=0;
    HWND window=nullptr;
    HANDLE process=nullptr;
};
void check(bool ok,const char* error){if(!ok)throw std::runtime_error(error);}
BOOL CALLBACK locate(HWND h,LPARAM data){
    Session& own=*reinterpret_cast<Session*>(data);
    DWORD id=0;GetWindowThreadProcessId(h,&id);
    if(id!=own.pid)return TRUE;
    wchar_t name[80]={};RECT r={};
    GetClassNameW(h,name,80);GetClientRect(h,&r);
    if(r.right>=640&&r.bottom>=360&&wcscmp(name,own.windowClass)==0){own.window=h;return FALSE;}
    return TRUE;
}
void send(const Session& own,UINT msg,WPARAM key=0,LPARAM event=0){
    DWORD id=0;GetWindowThreadProcessId(own.window,&id);
    check(own.window&&id==own.pid,"Unexpected handle");
    check(PostMessageW(own.window,msg,key,event)!=FALSE,"Window message failed");
}
void press(const Session& own,int key,DWORD duration=96){
    LPARAM scan=1|(MapVirtualKeyW(key,MAPVK_VK_TO_VSC)<<16);
    if(key>=VK_LEFT&&key<=VK_DOWN)scan|=1U<<24;
    send(own,WM_KEYDOWN,key,scan);Sleep(duration);
    send(own,WM_KEYUP,key,scan|(3U<<30));Sleep(206);
}
void focus(const Session& own){
    // Our thread is attached to a private desktop throughout this check.
    send(own,WM_ACTIVATEAPP,TRUE);send(own,WM_ACTIVATE,WA_ACTIVE);send(own,WM_SETFOCUS);
    Sleep(740);
    std::printf("Process window foreground=%d\n", GetForegroundWindow()==own.window);
}
std::string read(const fs::path& p){
    std::ifstream f(p,std::ios::binary);
    return {std::istreambuf_iterator<char>(f),{}};
}
}
