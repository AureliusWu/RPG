#include "Aspects.h"

namespace tide {
const Aspect& aspectOf(int id){
    using enum Outline;
    static const Aspect table[SeaCount]={
        {L"沉锚",L"抛锚",L"环索",L"抛锚把小敌人拽到面前。拽不动的会失去更多架势。",
         L"先把弩手拉到身边，再用环索扫清背后。",L"收锚那天，伯爵用王的锁链拴住了整条街。", "drag",0x63f2da,
         {Lane,8.36f,1.04f,30,29,.53f},{Sweep,4.86f,-1,63,86,.89f}},
        {L"灯羽",L"展翼",L"点灯",L"展翼命中越远，火势越旺。点灯能扫掉扇面内的飞弹。",
         L"展翼后自动退开一步。在六步外保持距离。",L"那晚纸灯朝风里飞。火烧掉了追兵手里的名册。", "fan",0xff9c72,
         {Sweep,8.76f,.26f,25,18,.41f},{Sweep,10.4f,.61f,54,51,.73f}},
        {L"负春",L"穿林",L"返青",L"穿林可贴近敌人。返青每打中一个活物便多回一些血。",
         L"敌人围拢时再用返青。每击最多回复 24 生命。",L"最后一场雨落下，它驮起了整座山的春天。", "heal",0xbbfd75,
         {Sweep,3.71f,-.11f,30,25,.4f},{Sweep,5.13f,-1,50,64,.81f}},
        {L"双生",L"照影",L"裂釉",L"每一刀都会在原地重现。延迟半秒，回声有七成威力。",
         L"轻击抢先出手，让赶来的追兵踏进第二道刀光。",L"两条河在窑下汇合。有人从这岸还了另一岸的杯。", "glass",0x9acfff,
         {Sweep,3.86f,-.31f,22,20,.44f},{Cross,7.49f,1.38f,42,49,.79f}},
        {L"铸脊",L"起炉",L"砸砧",L"起炉命中积热，最多两格。砸砧耗尽炉火，扩大冲击。",
         L"满火重击出手前挨打，耗一格火减伤一半。",L"夔父把自己的脊骨投进炉里，铸出九道闸门。", "heavy",0xffb154,
         {Sweep,3.59f,-.03f,29,34,.49f},{Disc,3.12f,2.91f,54,99,.91f}},
        {L"千面",L"回扇",L"方寸",L"翻滚时留下一把伞。下次出招，伞下也会多出一刀。",
         L"朝人群外翻滚，转身用方寸。伞影会留在原地。",L"军靴停在台阶外。每张面具都说自己才是逃犯。", "roll",0xff98d3,
         {Sweep,3.92f,-.36f,27,18,.36f},{Cross,6.27f,1.66f,59,69,.75f}},
        {L"天坠",L"摘星",L"天落",L"摘星能隔空打击。天落后，三颗流星分头锁定敌人。",
         L"锁定远处的弩台。流星坠下前会先标出位置。",L"砾挪开一颗星，船队就从王的眼皮底下消失了。", "peal",0xc3b3ff,
         {Disc,9.11f,2.16f,29,18,.45f},{Disc,9.96f,3.08f,37,37,.84f}},
        {L"吞灯",L"吞潮",L"龙息",L"吞潮可吞下近处的飞弹。下一口龙息会因此变宽、变强。",
         L"吞潮起手硬接正面金招，可减伤并为龙息蓄力。",L"龙奉命吞了最后一座港。它从此再也不肯合上嘴。", "roar",0x63eafa,
         {Sweep,4.3f,-.35f,33,32,.49f},{Lane,13.54f,1.48f,63,64,.85f}}
    };
    return table[std::clamp(id,1,SeaCount)-1];
}
const wchar_t* shapeName(int id){return id?aspectOf(id).title:L"守灯人";}
bool Impression::includes(V3 point,float body)const{
    V3 v=point-at;
    float l=length(v);
    if(form.kind==Outline::Disc)return l<=form.width+body;
    float across=std::abs(v.x*direction.z-v.z*direction.x),along=dot(v,direction);
    if(form.kind==Outline::Lane)return along>=-body&&along<=form.span+body&&across<=form.width+body;
    if(form.kind==Outline::Cross)return std::max(across,std::abs(along))<=form.span+body&&
                                        std::min(across,std::abs(along))<=form.width+body;
    return l<=form.span+body&&(l<=body+.71f||along>=form.width*l);
}
}
