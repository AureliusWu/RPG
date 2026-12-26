#include "Bells.h"

namespace tide {
namespace {
using J=Job;
using S=Span;
constexpr unsigned need(int x){return mark(x);}
// Positions in the ledger are stable. Every ratchet can also be opened
// without either of the two optional salt-port favours.
const Reach shores[]={
    {L"沉舟坞  ·  十七号泊位",L"第十七声铃响时，船底有人敲了三下。",L"在铜钟旁退潮，走北面的海床。钻过船腹，割断西北的主缆。",
    {
        {0,0,J::Dock,L"解缆台"},
        {0,-1,J::Hull,L"十七号船腹",0},
        {-1,-1,J::Guard,L"浸水货舱",1},
        {-1,-2,J::Wheel,L"主缆绞轮"},
        {0,-2,J::Camp,L"双桅灯台"},
        {1,-2,J::Mate,L"修船铺",0},
        {1,-1,J::Hunt,L"税关门楼",2},
        {0,-3,J::Guard,L"护送队",3},
        {-1,-3,J::Ferry,L"破冰船"},
        {-1,0,J::Cache,L"刻名领航船",0},
        {1,0,J::Cache,L"旧欠收据",1},
        {-2,-2,J::Slipway,L"船尾升降梯",5}
    },{
        {0,1,S::Low},{1,2,S::High},{2,3,S::Open,2},{3,4},{1,4,S::Ratchet,3},
        {4,5},{5,6,S::High},{6,1,S::Low},{4,7,S::High,3},{7,8,S::Open,7},
        {0,9,S::Names,3},{9,2,S::Names,3},{0,10,S::Pay,3},{10,6,S::Pay,3},{3,11,S::Open,3}
    },need(1)|need(3)|need(7),1},
    {L"沉舟坞  ·  鲸油市集",L"货摊空了，卖灯油的人还在报数。",L"依次点亮盐仓的三口炉子，截下运往北闸的火种。",
    {
        {0,0,J::Dock,L"船匠灯棚"},
        {1,0,J::Hunt,L"空鱼篓",4},
        {2,0,J::Relay,L"鲸脂盐仓",0},
        {2,-1,J::Guard,L"断指巷",5},
        {1,-1,J::Wheel,L"吊桥扳手"},
        {0,-1,J::Camp,L"碎帆灯楼"},
        {-1,-1,J::Flare,L"小贩的灯油",1},
        {-1,0,J::Cache,L"商会地契",2},
        {1,-2,J::Kiln,L"烧船厂",1},
        {2,-2,J::Ferry,L"北闸运船"},
        {0,-2,J::Seal,L"黄铜记账室",2},
        {-2,-1,J::Slipway,L"剧院道具梯",9}
    },{
        {0,1,S::High},{1,2,S::Low,1},{2,3,S::Open,2},{3,4,S::Low,3},{4,5},{4,1,S::Ratchet,4},
        {0,5,S::Ratchet,4},{5,6,S::Low},{6,7,S::High,6},{4,8,S::High,4},{8,9,S::Open,8},
        {5,10},{10,8,S::Low,10},{6,11,S::Low,6}
    },need(2)|need(4)|need(8),2},
    {L"沉舟坞  ·  潮下印厂",L"十六格铅字排得很齐。旁边还堆着半块没有姓的字模。",L"利用落潮与涨潮拆除两个闸锁，在沉箱中找到学徒的铅字。",
    {
        {0,0,J::Dock,L"浮标集散处"},
        {-1,0,J::Hunt,L"水线以下",6},
        {-1,-1,J::Wake,L"旧潮闸",0},
        {1,0,J::Seal,L"铅封甲板",3},
        {1,-1,J::Kiln,L"水上闸",2},
        {0,-1,J::Wheel,L"放空阀"},
        {0,-2,J::Camp,L"排字间"},
        {-1,-2,J::Guard,L"沉箱井",7},
        {1,-2,J::Glass,L"印刷辊",1},
        {1,-3,J::Mate,L"看守人的铺位",1},
        {-1,-3,J::Hunt,L"墨水池",8},
        {0,-3,J::Ferry,L"沉箱升降机"},
        {2,-2,J::Slipway,L"学坊运书梯",6}
    },{
        {0,1,S::Low},{1,2,S::High,1},{0,3,S::High},{3,4,S::Low,3},{2,5,S::Open,2},
        {4,5,S::Open,4},{0,5,S::Ratchet,5},{5,6,S::High,5,need(2)|need(4)},{6,7,S::Low},{7,10,S::High,7},
        {6,8,S::High},{8,9,S::Low,8},{10,11,S::Open,10},{9,11,S::Ratchet,10},{8,12,S::High,8}
    },need(2)|need(4)|need(5)|need(10),3},
    {L"沉舟坞  ·  引魂航道",L"有人把活人的名字，写上了祭海的船。",L"让灯船靠岸，截断守丧队的锁链。浮标后的支流通往船工的遗物。",
    {
        {0,0,J::Dock,L"裹帆客栈"},
        {0,-1,J::Relay,L"卵石河滩",2},
        {1,-1,J::Tow,L"引魂灯船",0},
        {1,-2,J::Guard,L"戴面守丧人",9},
        {0,-2,J::Wheel,L"放下木梯"},
        {-1,-2,J::Camp,L"纸舟灯台"},
        {-1,-1,J::Ransom,L"船工遗物",0},
        {-2,-2,J::Hunt,L"吊唁长廊",10},
        {-2,-3,J::Wake,L"切链池",1},
        {-1,-3,J::Ferry,L"黑帆前哨"},
        {0,-3,J::Flare,L"白烛院",3},
        {1,-3,J::Cache,L"往生酒",3},
        {-1,0,J::Slipway,L"避雨木舫",8}
    },{
        {0,1,S::High},{1,2,S::Low,1},{2,3,S::High,2},{3,4,S::Open,3},{4,1,S::Ratchet,4},
        {4,5,S::High},{5,6,S::Low},{1,6,S::Ratchet,6},{5,7,S::High},{7,8,S::Low,7},{8,9,S::High,8},
        {4,10,S::Low},{10,11,S::High,10},{11,3,S::Ratchet,10},{6,12,S::High,6}
    },need(2)|need(4)|need(8),4},
    {L"沉舟坞  ·  封港堤",L"收锚人把整座城系在一截断链上。",L"扯掉桩上的锁链。低潮引锚撞礁，高潮则躲到浮船背后。",
    {
        {0,0,J::Dock,L"熄灯码头"},
        {-1,0,J::Hunt,L"鱼骨暗滩",11},
        {-1,-1,J::Kiln,L"铆钉熔炉",3},
        {0,-1,J::Wheel,L"港口锁链"},
        {1,0,J::Ransom,L"龟甲账簿",1},
        {1,-1,J::Seal,L"红绳水牢",4},
        {0,-2,J::Camp,L"北堤长明灯"},
        {0,-3,J::Duel,L"收锚人 · 缄",0},
        {0,-4,J::Ferry,L"锚链尽头"},
        {1,-2,J::Slipway,L"总站驳船",12}
    },{
        {0,1,S::Low},{1,2,S::High,1},{2,3,S::Open,2},{3,0,S::Ratchet,3},
        {0,4,S::High},{4,5,S::Low,4},{5,3,S::Open,5},{3,6,S::High,3},{6,7},{7,8,S::Open,7},{6,9,S::Low}
    },need(3)|need(7),5}
};
static_assert(sizeof(shores)/sizeof(Reach)==Belfry);
}
const Reach& reach(int index){
    if(index>=Belfry)return cityReach(index);
    return shores[std::clamp(index,0,Belfry-1)];
}
}
