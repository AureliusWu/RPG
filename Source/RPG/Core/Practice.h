#pragma once
#include <array>
#include <memory>
#include <string>

namespace tide {
struct Game;
enum class Drill { Guard, Counter, Archer, Surge, Lock, Gauntlet, Relay, Count };
constexpr int drillCount=int(Drill::Count);
struct Practice {
    // A session temporarily borrows the renderer and controls. The original
    // actors, pending attacks, grave and progression are immutable throughout.
    std::shared_ptr<const Game> bookmark;
    Drill lesson=Drill::Guard;
    int aspect=0,weapon=0,round=0,parries=0,rebounds=0,sidesteps=0,finishes=0,retargets=0,relays=0,hits=0,defeats=0;
    float elapsed=0,delay=0,flash=0;
    bool passed=false;
    std::wstring feedback;
    std::array<float,drillCount> best{};
    int result()const;
    int goal()const;
    void report(const std::wstring& note);
};
constexpr const wchar_t* drillNames[]={L"听刃",L"破势",L"还箭",L"踏浪",L"移锋",L"守灯三阵",L"换锋"};
static_assert(sizeof(drillNames)/sizeof(*drillNames)==drillCount);
constexpr int bookSheets=4;
}
