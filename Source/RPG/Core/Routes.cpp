#include "Soundings.h"

namespace tide {
namespace {
using R=ReachTask;
// Leg order is part of the save. Each stamp is earned on crossing, not on
// entering a stretch. A wreck never sends the crew back across a finished leg.
const Course routes[]={
    {0,L"涨潮前的窄水",L"泊位正要合拢。沛把自己的小船推给你，教你认灯。",
     L"阿七从窗里探出头。潮水还没退，海上已经多了一条能回家的水路。",L"",
     {{R::Slalom,L"认灯",0},{R::Drifters,L"空船的行李",0},{R::Customs,L"拦船客",0},
      {R::Rescue,L"落水学徒",0},{R::Beacons,L"分潮两岸",0}}},
    {1,L"灯油入海",L"一桶着火的灯油滚下船舷。支着帆的船纷纷驶向一块暗礁。",
     L"你从一件湿透的围裙里捡到印厂的地址。反面画着一排避火用的水缸。",L"",
     {{R::Current,L"穿火线",0},{R::Rescue,L"无处下锚",1},{R::Chain,L"铁索税关",0},
      {R::Towboat,L"逆流的油船",0},{R::Conch,L"燃灯的螺女",0}}},
    {3,L"鲸背上的灯市",L"一整条街浮出水面，招牌上写着『请别叫醒它』。",
     L"浮街向西漂去。海潮里剩下一条粗大的锚链，一直牵到封港堤。",L"",
     {{R::Fishery,L"磷虾照路",1},{R::Patrol,L"盗灯客",1},{R::Lantern,L"听风寻灯",1},
      {R::Gate,L"缠鳍的旧网",1},{R::Hydra,L"背城鲸",0}}},
    {6,L"倒雨的第一天",L"雨点落上云层。每一滴雨里都有人在喊『把钟还给我们』。",
     L"云上垂下细细的铜丝。那是钟楼借走的第一根指针。",L"",
     {{R::Beacons,L"两重潮",2},{R::Towboat,L"学工的钟",2},{R::Chain,L"门房的抄网",2},
      {R::Drifters,L"遗失的摇铃",2},{R::Gate,L"竖起天线",2},{R::Sounder,L"拾雨匠",0}}},
    {8,L"没买票的客人",L"剧院总是满座，水上却漂着一排没撕开的票。",
     L"那名孩子把票给了你。他不想坐在台下看，想亲自上去演。",L"",
     {{R::Patrol,L"赶场的桨声",3},{R::Rescue,L"队尾的孩子",3},{R::Fishery,L"小丑的网兜",3},
      {R::Customs,L"铜面卫队",3},{R::Lantern,L"不灭的彩灯",3},{R::Monarch,L"没有脸的台主",0}}},
    {10,L"过期的邮路",L"这条邮路三十年前就被淹了。偏偏每一天，邮筒里都有新的回信。",
     L"门牌沿着海流排成七条线。信纸上的『明天』，终于就是明天。",L"",
     {{R::Current,L"被抽走的岸",4},{R::Gate,L"收件人的手印",4},{R::Towboat,L"载信的邮车",4},
      {R::Patrol,L"拆信人",4},{R::Beacons,L"急件",4},{R::Sounder,L"退回原处",1}}},
    {-1,L"走失的十七号",L"最后一个孩子没拿船票，押着一艘空驳船追了出去。",
     L"她已经能一个人补完船帆。第二天清早，沛在门上加了块『收徒』的牌子。",L"盐结",
     {{R::Drifters,L"沿途鞋印",2},{R::Current,L"补帆的针线",1},{R::Rescue,L"无人看守的码头",1},
      {R::Customs,L"来晚的关卡",3},{R::Towboat,L"缝合断帆",4},{R::Conch,L"守灯的海螺",2}}},
    {-1,L"枫灯再会",L"名册上有一叶红枫没有晕开。循着叶脉，试着再去见她一面。",
     L"灯已经灭了。两只手在水面下握到一起，像叶子重新长回了树上。",L"枫眼",
     {{R::Lantern,L"水面叶脉",2},{R::Fishery,L"趋光的小鱼",0},{R::Patrol,L"覆水的纸牌",1},
      {R::Gate,L"灯蛾的翅膀",5},{R::Beacons,L"枫庭水门",3},{R::Monarch,L"不肯落下的叶",1}}},
    {-1,L"青藤之舟",L"藤索沿着船舷往下长，根须带上了海底春天的气息。",
     L"树木从船里长出来。每一家失去屋檐的人，都分到了一点阴凉。",L"春枝",
     {{R::Current,L"岸线之外",3},{R::Chain,L"缚根的绳",4},{R::Fishery,L"种子的归航",4},
      {R::Rescue,L"湿着翅膀的匠人",2},{R::Drifters,L"青叶浮台",5},{R::Hydra,L"驮着春天的鲸",1}}},
    {-1,L"倒悬的药房",L"最后一瓶水里有张小字条。『峡谷上游，还缺一位送药的人。』",
     L"一排空药瓶挂在了窗前，风一吹，很像报平安的小铃。",L"雪罐",
     {{R::Beacons,L"冰壶的裂缝",1},{R::Slalom,L"灯下浮冰",4},{R::Towboat,L"药箱的重量",1},
      {R::Customs,L"沉默岗哨",5},{R::Rescue,L"送药人",4},{R::Sounder,L"薄冰上的听差",2}}},
    {-1,L"熄炉人",L"村里已经有了开饭的铜钟。炉火深处还藏着一支不肯停战的船队。",
     L"船坞拆掉了一半。另一半，改成了铸锅的作坊。",L"炽铆",
     {{R::Customs,L"热风",2},{R::Gate,L"铜门之外",3},{R::Rescue,L"失火的铸台",5},
      {R::Chain,L"三座鼓风炉",5},{R::Patrol,L"双旗猎船",5},{R::Conch,L"赤铜寄居者",3}}},
    {-1,L"伞落人间",L"最后一班演员坐纸伞过河，连人带台本被风吹到了台下。",
     L"这回观众也登了台。演到最后一句，每个人都有了自己的词。",L"戏面",
     {{R::Slalom,L"错过的开场",5},{R::Lantern,L"船上的脚灯",6},{R::Drifters,L"失散的台本",3},
      {R::Towboat,L"送伞过江",6},{R::Gate,L"三层帷幕",7},{R::Monarch,L"反串船王",3}}},
    {-1,L"没有星辰的一夜",L"一盏灯想回天上，风把它的愿望吹到了远海。",
     L"你从海里捞起来的那一串灯，第二天，观星人把它们画进了夜空。",L"归星",
     {{R::Lantern,L"孤星",4},{R::Chain,L"天枢",6},{R::Beacons,L"摇光",6},
      {R::Fishery,L"星轨",6},{R::Current,L"夜航人",6},{R::Sounder,L"钟摆深处的星",4}}},
    {-1,L"海图之外",L"把八海拼在一起，最北边总有一道白边。现在轮到你去画它。",
     L"最北边没有悬崖。只有一艘初来乍到的小船，在雾里问，哪边可以靠岸？",L"远帆",
     {{R::Current,L"边界",5},{R::Towboat,L"给陌生人的航线",5},{R::Patrol,L"北海的来客",7},
      {R::Rescue,L"落水的绘图员",7},{R::Gate,L"穿过海图",6},{R::Hydra,L"天际沉城",4}}}
};
static_assert(sizeof(routes)/sizeof(Course)==CourseCount);
}
const Course& course(int id){return routes[std::clamp(id,0,CourseCount-1)];}
int crossingAt(int place){
    for(int i=0;i<Crossings;i++)if(routes[i].pier==place)return i;
    return -1;
}
const wchar_t* rigName(int id){
    constexpr const wchar_t* names[]={L"栖鸥  /  轻帆",L"铜鳐  /  重弩",L"夜鹭  /  回声"};
    return names[std::clamp(id,0,2)];
}
const wchar_t* rigHelp(int id){
    constexpr const wchar_t* tips[]={L"航速最快，冲浪耗风少。适合穿过密集的火力。",L"护甲厚，弩炮射得更远、更重。转向时需要留些余地。",L"舷钟回得快。换潮会震伤附近的敌船，弹反时间更长。"};
    return tips[std::clamp(id,0,2)];
}
const wchar_t* windfall(int id){
    constexpr const wchar_t* names[]={L"远望镜   ·   船弩射程增加，炮弹加速",L"蓄风罐   ·   完美弹反补风，修复船体",L"双舷铆钉   ·   船体上限增加 45",
        L"翼帆   ·   最高航速和转向速度提高",L"回潮铃   ·   换潮同时抵挡下一击",L"连弩   ·   每三轮船弩补射一发"};
    return names[std::clamp(id,0,5)];
}
const wchar_t* stow(int id){
    constexpr const wchar_t* hints[]={L"未升旗",L"出发时带一份额外的修补材料",L"船弩齐射多一箭",L"提高最高航速",L"修补船体多恢复 22 点",L"重弩炮额外破甲",L"延长弹反时机",L"出发时自带 50 点潮息",L"消耗风力的动作更省力"};
    return hints[std::clamp(id,0,SeaCount)];
}
}
