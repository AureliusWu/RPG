#include "Mariner.h"

namespace tide {
namespace {
using namespace ink;
void controls(Canvas& d,const Game& g){
    constexpr int actions[]={0,4,5,7,6,8,9,10,11,13};
    const wchar_t* help[]={L"移动   ·   出刀时自动朝向近敌",L"轻斩   ·   连按三次收尾",L"重击   ·   破防后处决",
        L"翻滚   ·   静止时后撤",L"弹反   ·   也能反射飞箭",L"归潮   ·   爆发并清除身边飞箭",
        L"饮药   ·   受击会中断",L"交谈  /  休整  /  登船",L"锁定   ·   移动时再按换敌，站定再按解除",L"武库   ·   向左借相，向右护符"};
    for(int i=0;i<10;i++){
        float x=i<5?175.f:820.f,y=255.f+61*(i%5);
        W label=i==0?g.directionKeys():g.bindLabel(actions[i]);
        if(!g.gamepad&&i==1)label=L"左键 / "+label;
        if(!g.gamepad&&i==2)label=L"右键 / "+label;
        d.text(x,y,label,label.size()>10?16.f:21.f,brass,-1);
        d.text(x+180,y,help[i],21,white,-1);
    }
    rule(d,177,1423,542,steel);
    d.text(800,586,L"金弧  ◇  反    在攻击命中前弹反。红圈  △  避    翻滚穿过，或绕开落点。",21,brass);
    d.text(800,634,L"按住方向靠近敌人，等他先出手。体力不足时先拉开距离。受击后立刻反击，可夺回浅色生命。",20,fog);
    d.text(800,686,g.bindLabel(14)+L"    换锋       "+g.bindLabel(12)+L"    绘卷       "+(g.gamepad?L"菜单键    暂停       A    确认       B    返回":L"Esc    暂停       F1    手册       Enter    确认"),19,green);
}
void entries(Canvas& d,int page){
    struct Row {const wchar_t* title;const wchar_t* text;};
    constexpr Row tips[][5]={
        {{L"归钟长剑",L"轻斩快、收招短。弹反或极限翻滚后，下一刀伤害提高四分之一。"},
         {L"霜墓重锤",L"重击能削掉大量架势，还能砸开盾牌。抡锤慢，先等敌人把连击打完。"},
         {L"烬羽双刀",L"每次出手耗力较少，第三段轻击命中会返还体力。贴近敌人才打得实。"},
         {L"引潮枪",L"刺得远，正面窄。弹反后轻击能牵引小型敌人，重击则借力突进。"},
         {L"折帆刃",L"极限翻滚后，轻击折返，重击留在原地。面对第二次落锤，先看脚下。"}},
        {{L"北桥出海",L"西桥夺霜印，东桥夺焰印。两印齐全后，在回廊向北走到星盘交互。"},
         {L"八海灯芯",L"每湾任选五处，必须包括红冠守门人。击败海主后在场中换乘。集齐灯芯回钟殿。"},
         {L"地图与循灯",L"选地点确认可标记路线，已亮灯台可传送。沿途已清空时按 K 或 RT 循灯直达。"},
         {L"找回遗烬",L"阵亡后靠近倒下之处拾回余烬。地窖去摆渡人旁，井下去最近的灯。再次阵亡会丢失。"},
         {L"井下与刻印",L"前湾通行后去中庭灯台西南角。绞盘飞渡时出刀能震地。守灯者的刻印会改变归潮。"}},
        {{L"第十七声钟",L"钟殿胜利后乘空船回到盐港。选择留在岸上的旅人可提前开闸，随船的人会出手相助。"},
         {L"潮汐与绞轮",L"在铜钟旁交互。退潮时走海床，涨潮时踏浮船。从背面打开的捷径不受潮位限制。"},
         {L"海战",L"船弩自动开火。冲浪能撞碎金晶礁石，贴身弹反可送回金色飞弹，敲舷钟可换潮。"},
         {L"钟城与回声",L"钟声抵达前离开白色落点，也可以把敌人引进去。换潮后，护盾能抵消一次落锤。"},
         {L"重返八海",L"战胜收锚人后，检查初航灯台东北角的邮筒。新海域的航图可翻阅手记，替换船印。"}}
    };
    for(int i=0;i<5;i++){
        const Row& row=tips[page-1][i];float y=258+94.f*i;
        gem(d,188,y,6,i==0?green:brass,1.5f);
        d.text(220,y,row.title,25,brass,-1,true);
        d.text(453,y,row.text,20,white,-1);
        if(i<4)d.line(182,y+47,1414,y+47,steel,1,.62f);
    }
    d.text(800,717,page==1?L"在武库选择副武器。弹反、极限翻滚、三连收尾或重击破势后，换锋再出刀可使出对应的接刃招式。":
        page==2?L"从第一盏灯到最后一盏，都能打开绘卷查看接下来该做什么。":L"登船后按绘卷键，可查看当前航段的操作、规则和目标。",18,green);
}
}
void drawFieldBook(Canvas& d,const Game& g){
    using namespace ink;
    d.text(800,79,L"守   灯   人   手   册",43,white,0,true);
    constexpr const wchar_t* names[]={L"招式与操作",L"五种武器",L"八海与灯火",L"归钟与远航"};
    for(int i=0;i<bookSheets;i++){
        float x=176.f+312*i;
        strip(d,x,133,310,66,g.bookPage==i,brass);
        d.text(x+155,166,names[i],23,g.bookPage==i?brass:fog,0,true);
    }
    if(g.bookPage==0)controls(d,g);
    else entries(d,g.bookPage);
    strip(d,290,753,460,59,false,white);
    d.text(520,782,g.gamepad?L"B   /   返回":L"Esc   /   返回",22,white);
    strip(d,850,753,460,59,true,brass);
    d.text(1080,782,g.gamepad?L"RT    进入试剑场":L"K    进入试剑场",23,brass,0,true);
    d.text(432,854,L"←   →    翻页",18,fog);
    d.text(833,854,g.gamepad?L"视图键    重看序幕「舱板下的人」":L"M    重看序幕「舱板下的人」",21,brass,0,true);
    d.text(1235,854,L"试剑与序幕不计时",18,fog);
}
}
