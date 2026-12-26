#include "Tide.h"

namespace tide {
std::wstring Game::freightHint()const{
    auto& r=train;
    if(!r.cleared&&r.driver()&&r.orderTime>0)return r.announcement();
    if(r.cleared)return r.car==Cars-1?L"拾回行李，或走到最右端下车":L"向右走过连桥    ›    下一节";
    switch(r.job()){
    case Freight::Light:return L"踩亮两枚信号圈   ·   "+bindLabel(10)+L"  跃轨";
    case Freight::Relay:return L"依次踩亮三盏灯   ·   在余光散尽前接上下一盏";
    case Freight::Luggage:return !r.signal?L"靠近箱锁按 "+bindLabel(4)+L" 轻击":L"跳到对面，靠近箱锁按 "+bindLabel(5)+L" 重击";
    case Freight::Courier:return L"沿着车邮的顺序，踏过四处封条";
    case Freight::Rescue:return !r.signal?L"靠近等车人，带他离开故障车门":L"带着乘客跃轨，抵达亮起的站牌";
    case Freight::Pair:return L"击退两列车上的守卫   ·   可弹回对岸的箭";
    case Freight::Twins:return L"两位术士同时施法   ·   优先击倒一人";
    case Freight::Anvil:return L"重击击碎盾牌   ·   或引横梁撞向盾手";
    case Freight::Pursuit:return L"小心追兵   ·   他们也能跃轨";
    case Freight::Thunder:return L"横梁提速   ·   临近撞击时跃轨能重创追兵";
    case Freight::Nightman:return r.sequence==1?L"跃到车掌身边，或直击三次打破车令":L"击败车掌   ·   可借横梁破防";
    case Freight::Sniper:return L"绕到另一班车，先解决远程的投手";
    default:return L"击退登车的劫匪";
    }
}
std::wstring Game::railHint()const{
    using W=std::wstring;
    const auto& r=train;
    if(r.beam){
        bool danger=r.marked(railSide(hero.p),hero.p.x)&&!r.commuting();
        W side=r.beam<0?L"北车":L"南车";
        return danger?side+L"横梁    "+bindLabel(10)+L" 跃轨  /  "+bindLabel(7)+L" 翻滚":side+L"有横梁   ·   留在本车";
    }
    if(r.recent>0)return L"擦梁而过    ·    潮息与体力恢复";
    if(msgTime>0)return msg;
    if(r.dropped)return L"受击掉落了行李   ·   捡回车顶的金箱";
    if(!r.car&&!r.picked&&!r.wasClear&&!r.cleared)return W(L"选送   ·   北车左端金箱    ")+r.path().gift;
    return L"";
}
}
