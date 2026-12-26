#include "Hud.h"

namespace tide {
void drawQuest(Canvas& d,const Game& g){
    constexpr Color pearl=0xfff2d6,tan=0xe6b66d,mist=0xa2ccc6,sea=0x071418;
    bool arsenal=g.mode==Mode::Arsenal;
    bool choice=g.mode==Mode::Offering;
    bool met=g.save.quest>=3;
    d.rect(0,0,1600,900,sea,.86f);
    auto caption=[&](const wchar_t* tag,const wchar_t* title){
        d.text(800,104,tag,18,tan,0,true);
        d.text(800,173,title,51,pearl,0,true);
        for(int side:{-1,1}){
            d.line(800+side*370.f,237,800+side*15.f,237,tan,1,.73f);
            for(int sign:{-1,1})d.line(800,237+8.f*sign,800+side*8.f,237,tan,1.4f);
        }
    };
    auto row=[&](int i,const wchar_t* main,const wchar_t* sub,bool ready=true){
        bool selected=g.cursor==i;
        float y=arsenal?260.f+91*i:492.f+94*i;
        float h=arsenal?83.f:81.f;
        Color ink=ready?pearl:0x84979a;
        if(selected){
            d.rect(405,y,790,h,tan,.13f);
            d.line(405,y,1195,y,tan,1,.64f);
            d.line(405,y+h,1195,y+h,tan,1,.64f);
            for(int a:{-1,1})for(int b:{-1,1})
                d.line(435+a*7.f,y+h*.5f,435,y+h*.5f+b*7,tan,2);
        }
        d.text(471,y+h*.30f,main,26,ink,-1,true);
        d.text(471,y+h*.73f,sub,19,ready?mist:ink,-1);
        if(arsenal)d.text(1149,y+h*.30f,!ready?L"封印":g.save.weapon==i?L"已装备":L"可装备",18,tan,1);
    };
    if(arsenal){
        caption(L"A R M A M E N T S",L"守 灯 人 的 武 库");
        row(0,weapons[0],L"轻斩 16 体力   /   弹反后的 1.65 秒内，下一次近战攻击伤害提高 25%。");
        row(1,weapons[1],g.armed(1)?L"轻击 24 体力   /   挥动慢，范围广。重击能一击打破守霜人的架势。":L"夺取白霜墓园的霜印后解锁。",g.armed(1));
        row(2,weapons[2],g.armed(2)?L"轻斩 12 体力   /   贴身快攻。三连斩的末击每命中一名敌人恢复 9 体力。":L"夺取红叶祭坛的焰印后解锁。",g.armed(2));
        row(3,weapons[3],g.armed(3)?L"轻击 18 体力   /   弹反后轻击拉近小敌人，重击借力突进。":L"在十七号船腹找到这柄渔枪。",g.armed(3));
        row(4,weapons[4],g.armed(4)?L"轻击 15 体力   /   极限闪避后，轻击折返突袭，或撤出战圈。":L"击败收锚人，拆下他的船帆。",g.armed(4));
        d.text(800,754,L"←   护符   →     ·     "+std::wstring(g.save.trip.charm?legend(g.save.trip.charm).charm:L"未佩戴"),21,tan);
        d.text(800,812,g.gamepad?L"方向键  选择       A  装备       B  返回":L"↑ ↓  选择       Enter  装备       B / Esc  返回",19,mist);return;
    }
    caption(L"T H E    P A S S E N G E R",L"无 名 的 渡 客");
    if(choice){
        d.text(800,318,L"灯芯里蜷着一枚小小的鱼钩。孩子的名字，刻在钩背上。",26,pearl,0,true);
        d.text(800,378,L"“我能送他去海的另一头。也能把钩子熔进你的剑里。”",25,mist,0,true);
        row(0,L"归海    ·    松开手",L"让孩子随船远去。本轮药剂上限增加一瓶，并立即补充一瓶。");
        row(1,L"铸锋    ·    留下鱼钩",L"让他的锋芒留下。本轮每次轻斩三连击都会发出三道潮刃。");
        d.text(800,743,L"本轮只能选择一次。两种选择都能获得 90 余烬。",19,tan);
    }else if(met){
        d.text(800,325,g.save.quest==3?L"“你听，船走远了。真静啊。”":L"“有时候，他还会喊你一声。挥剑时，仔细听。”",26,pearl,0,true);
        d.text(800,385,L"摆渡人将桨横放在膝上，向你点头。",22,mist,0,true);
        row(0,L"告别",L"返回沉潮回廊。");
    }else{
        d.text(800,309,L"“涨潮那晚，最后一条船上少了个孩子。”",29,pearl,0,true);
        d.text(800,370,L"“他那盏灯还在潮骨地窖里。带一枚潮印来，我就渡你过去。”",24,mist,0,true);
        if(g.save.seals){
            row(0,L"点亮船灯    ·    进入潮骨地窖",L"迎战三波亡魂。阵亡后可回渡口寻回余烬，途中离开需重新挑战。");
            row(1,L"稍后再来",L"先去灯火旁整备。");
        }else row(0,L"记住这个约定",L"前往东岸或西岸夺一枚潮印，再回到渡口。按 M 查看绘卷。");
    }
    d.text(800,807,g.gamepad?L"方向键  选择        A   确认":L"↑ ↓   选择        Enter   确认",18,mist);
}
}
