#include "Tide.h"

namespace tide {
const wchar_t* evidence(int sea,int piece){
    static const wchar_t* const words[SeaCount][3]={
        {L"名册最后一行被人用盐水洗过。",L"舱底那双小鞋塞着半张学徒契。",L"剩下半张契上，盖着修船铺的印。"},
        {L"鸟翼背面画着一扇蓝门。",L"折痕里夹着一把门钥匙。",L"最后一只鸟的尾巴上写着，带他们走。"},
        {L"水里映着一小块蓝天。",L"七条互相缠绕的根，最里面那条还绿着。",L"玻璃把七年的阳光还给了你。"},
        {L"杯壁上画着两只鹭。",L"冰下的碎瓷还留有温度。",L"杯底刻着两个歪歪斜斜的名字。"},
        {L"铁板下绘着一张粥摊的图纸。",L"冷铁敲在一起，声音传到了堤外。",L"取出铁坯，墙上的刀模碎了一地。"},
        {L"第一张票上画了一场大雨。",L"雨水晕开了字迹，露出第二年的日期。",L"第三张票背后印着刚刚干透的手印。"},
        {L"星盘转了一圈，那点光留在原地。",L"镜片里出现了一段石阶。",L"石阶上有人举着灯，每次只举三息。"},
        {L"绿玻璃里凝着一排屋脊。",L"铜框上还有旧港口的潮位刻度。",L"最后一片玻璃里，雨正落在故乡的窗上。"}
    };
    return words[std::clamp(sea,1,SeaCount)-1][std::clamp(piece,0,2)];
}

V3 wishPoint(int i){
    float a=i*.785398163f+.39269908f;
    return {std::sin(a)*7.32f,0,-29.f+std::cos(a)*7.32f};
}
int Game::wishLight(int i)const{
    if(!arena||frontier()||i<0||i>=SeaCount||mobs.empty()||!save.trip.owns(i+1))return 0;
    if((run.collected&mark(i))||mobs.back().phase<1+i%3)return 0;
    return save.trip.islands[i].request-1;
}
void Game::collectWishes(){
    for(int i=0;i<SeaCount;i++){
        int kind=wishLight(i);
        if(!kind||length(wishPoint(i)-hero.p)>1.42f)continue;
        if(kind==1){
            if(hero.health>=hero.cap)continue;
            hero.health=std::min(hero.cap,hero.health+45);
            stamina=std::min(maxStamina(),stamina+24);
        }else{
            if(spirit>=skillCost())continue;
            spirit=std::min(100.f,spirit+55);
        }
        run.collected|=mark(i);
        Color c=kind==1?0xff69ffba:0xffd9a3ff;
        wave(wishPoint(i),c,3.1f,.43f);particles(hero.p+V3{0,.54f,0},c,16,3);
        cue("pickup");
        message(std::wstring(legend(i+1).npc)+(kind==1?L" 的青灯   ·   恢复生命与体力":L" 的紫灯   ·   恢复潮息"),1.74f);
    }
}
}
