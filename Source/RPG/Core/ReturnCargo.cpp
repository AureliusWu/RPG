#include "Tide.h"

namespace tide {
namespace {
constexpr float circle=6.283185307f;
V3 spoke(float f){return {std::sin(f),0,std::cos(f)};}
}
const Returning& cargo(int sea){
    static const Returning letters[]={
        {L"柜台下的船票",L"沛把最后一张船票藏在柜台下。把它拿给港口排队的孩子。",L"第十七张票没写日期。它每天都能接一个人回家。",L"留灯",L"弹反成功恢复 8 点生命"},
        {L"红叶停在水上",L"岸边浮着几页名册，落水之前尽量拾起，留意急流。",L"纸上的墨早就化了。有人用指甲把名字一笔笔又刻了回来。",L"碎叶",L"重击积累的破防值提高 25%"},
        {L"风里的一根线",L"修屋匠需要能承受倒雨的绳子。绕过风口去系住它。",L"每家屋檐都多出半尺，足够给陌生人留个避雨的位置。",L"轻帆",L"每秒多恢复 10 点体力"},
        {L"一只空药瓶",L"船医在礁石上摆了几个瓶子。趁下一次潮涌前取点雨水。",L"船医把最后一瓶药推回你手里。他说船上没有人该是最后一个。",L"潮盏",L"在灯台补给时多携带一瓶药"},
        {L"风暴的眼睑",L"点亮港内的灯塔碎镜，在交错的光里为渔船标出航线。",L"灯塔熄灭后，渔人从孩子手心里的小镜子看见了路。",L"惊鸿",L"极限闪避恢复 10 点生命"},
        {L"磨损的铸模",L"替铁匠捡回没铸成刀的几块废铜。炉渣还烫。",L"那一天没有人领到武器。村口却多出一口传饭的小钟。",L"余震",L"钟城的友方回声额外削减 60 点架势"},
        {L"沉入海底的灯",L"把散落的渔火收进空灯。看准潮浪之间的空隙。",L"黑暗里渐渐多了许多双眼睛。它们记得你的船。",L"沸海",L"归潮消耗减少 10 点"},
        {L"海图上最后一笔",L"把最后几枚星签送给没见过天空的船工。避开落星。",L"北方空白处刻着你来时的脚印。海图外面还有海。",L"归途",L"生命低于一半时受到的伤害减少 15%"}
    };
    return letters[std::clamp(sea,1,SeaCount)-1];
}
void Game::readPostcard(int index){
    enter(Mode::Run);
    if(index<0||index>=SeaCount||index!=land()-1||!mailOpen()||save.bells.post&mark(index))return;
    echo.mail=true;echo.step=0;echo.shutter=2.f;echo.age=0;echo.pin=-1;
    cue("glass");message(L"靠近亮起的信标交互，完成后可在手记中更换船印。",3.9f);
}
V3 Game::mailPoint()const{
    auto base=chart(land()).sites[Harbour];
    if(!echo.mail)return base+quaySign;
    int index=land()-1;
    float angle=.66f*index+echo.step*circle*(index%2?.41f:.33f);
    float rad=(index+echo.step)%2?6.56f:8.31f;
    return base+spoke(angle)*rad;
}
void Game::lettersAtSea(float dt,Input in){
    if(!echo.mail)return;
    if(seaSite()!=Harbour){
        run.dangers.clear();echo.mail=false;message(L"离开了港口   ·   可在邮筒重新领取",2.1f);return;
    }
    auto& book=save.bells;
    int index=land()-1;
    echo.age+=dt;echo.shutter-=dt;
    V3 p=chart(land()).sites[Harbour];
    if(in.use&&hero.state==Act::Idle&&length(hero.p-mailPoint())<2.42f){
        wave(mailPoint(),0xffb0f8ff,3.61f,.6f);cue("pickup");stamina=maxStamina();
        if(++echo.step>=mailCount()){
            run.dangers.clear();echo.mail=false;
            if(!(book.post&mark(index))){
                book.post|=mark(index);grant(280*save.cycle);
                if(!book.craft)book.craft=index+1;
            }
            enter(Mode::Postcard);cue("seal");return;
        }
    }
    if(echo.shutter>0)return;
    echo.shutter=3.85f;
    V3 d=spoke(echo.age*.55f+index);
    auto sweep=[&]{warned(HazardKind::Beam,p-d*11,d,1.4f,22,1.65f,27);};
    auto burst=[&]{warned(HazardKind::Pool,hero.p,{},3.3f,0,1.6f,24);};
    switch(index){
    case 0:sweep();break;
    case 1:warned(HazardKind::Spokes,p,d,1.18f,12.f,1.36f,27);break;
    case 2:sweep();d={-d.z,0,d.x};sweep();break;
    case 3:warned(HazardKind::Halo,p,{},9.2f,5.42f,1.68f,28);break;
    case 4:burst();sweep();break;
    case 5:for(int j=0;j<3;j++)warned(HazardKind::Pool,p+spoke(echo.age+j*circle/3)*5.5f,{},3.56f,0,1.21f,27,.53f);break;
    case 6:burst();warned(HazardKind::Halo,p,{},6.28f,3.34f,1.54f,27);break;
    default:burst();warned(HazardKind::Spokes,p,d,1.f,14,1.52f,27);break;
    }
}
}
