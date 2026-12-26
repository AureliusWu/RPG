#include "Hud.h"

namespace tide {
namespace cityChart {
using Text = std::wstring;
constexpr Color ink=0x071719, paper=0xf8e7c7, brass=0xe0b472, dim=0xa3b9b4,
                mint=0x8dece2, flame=0xff805a, frost=0xa4d9ef, faint=0x698888;
constexpr float tau=6.2831853f;

void ring(Canvas& d,float x,float y,float radius,Color c,float weight=1,float alpha=1,int count=32){
    float px=x+radius,py=y;
    for(int i=1;i<=count;++i){
        float a=tau*i/count;
        float xx=x+radius*std::cos(a),yy=y+radius*std::sin(a);
        d.line(px,py,xx,yy,c,weight,alpha);
        px=xx;py=yy;
    }
}
void gem(Canvas& d,float x,float y,float r,Color c,float w=1.5f,float a=1){
    for(float i:{-1.f,1.f}) for(float j:{-1.f,1.f}) d.line(x+i*r,y,x,y+j*r,c,w,a);
}
void box(Canvas& d,float x,float y,float w,float h,Color c,float alpha,float weight=1){
    for(float xx:{x,x+w}) d.line(xx,y,xx,y+h,c,weight,alpha);
    for(float yy:{y,y+h}) d.line(x,yy,x+w,yy,c,weight,alpha);
}
void glint(Canvas& d,float x,float y,Color c,float size=1){
    d.line(x-7*size,y,x+7*size,y,c,1.5f);
    d.line(x,y-10*size,x,y+10*size,c,1.5f);
    gem(d,x,y,size*3.7f,c,2.1f);
}
void tickMark(Canvas& d,float x,float y,Color c){
    d.line(x-6,y-1,x-1,y+4,c,2.1f);d.line(x-1,y+4,x+7,y-5,c,2.1f);
}
void rose(Canvas& d,float x,float y,float r,float a){
    ring(d,x,y,r*.74f,brass,1,a*.65f,40);
    ring(d,x,y,r*.63f,brass,1,a*.38f,40);
    for(int i=0;i<8;++i){
        float t=tau*i/8,co=std::cos(t),si=std::sin(t);
        float k=(i%2?.49f:i==6?1.f:.81f)*r;
        for(float s:{-1.f,1.f}){
            float xx=x+r*(.11f*co-s*.091f*si);
            float yy=y+r*(.11f*si+s*.091f*co);
            d.line(xx,yy,x+co*k,y+si*k,brass,s==1?2.f:1.f,a);
        }
        d.line(x+co*r*.67f,y+si*r*.67f,x+co*r*.76f,y+si*r*.76f,brass,1,a);
    }
    gem(d,x,y,4,brass,2,a);
}
void seal(Canvas& d,float x,float y,bool west,bool taken){
    Color c=taken?brass:west?frost:flame;
    gem(d,x,y,16,c,1.5f,.56f);
    if(taken){tickMark(d,x,y,c);return;}
    if(west){
        for(int i=0;i<6;++i){
            float a=tau*i/6+.523599f,dx=std::cos(a),dy=std::sin(a);
            d.line(x,y,x+dx*10,y+dy*10,c,1.7f);
            for(float side:{-1.f,1.f})
                d.line(x+dx*5,y+dy*5,x+dx*7-dy*side*2.8f,y+dy*7+dx*side*2.8f,c,1.35f);
        }
    }else{
        d.line(x,y-10,x-6,y+2,c,2);d.line(x-6,y+2,x,y+9,c,2);
        d.line(x,y+9,x+6,y+2,c,2);d.line(x+6,y+2,x,y-10,c,2);
        d.line(x,y+5,x+1,y-1,c,2);
    }
}
void boat(Canvas& d,float x,float y,Color c){
    d.line(x-12,y+1,x+12,y+1,c,1.8f);
    d.line(x-6,y+6,x+6,y+6,c,2);
    for(float s:{-1.f,1.f}) d.line(x+s*12,y,x+s*6,y+6,c,2);
    d.line(x,y-11,x,y+1,c,1.5f);d.line(x,y-11,x+7,y-4,c,1.8f);
    d.line(x+7,y-4,x,y-4,c,1.6f);
    d.line(x-12,y+10,x-4,y+10,c,1,.6f);d.line(x,y+10,x+12,y+10,c,1,.6f);
}
void lantern(Canvas& d,float x,float y,bool active){
    Color c=active?brass:dim;
    d.line(x-7,y-5,x+7,y-5,c,2);d.line(x-6,y+6,x+6,y+6,c,2);
    for(float s:{-1.f,1.f}){
        d.line(x+s*6,y-5,x,y-10,c,1.5f);
        d.line(x+s*6,y-5,x+s*4,y+6,c,1.6f);
    }
    if(active){d.line(x,y-2,x,y+3,paper,3);ring(d,x,y,13,brass,1,.68f,20);}
}
void ashes(Canvas& d,float x,float y){
    gem(d,x,y,12,flame,1.8f);
    for(float s:{-1.f,1.f})d.line(x-4,y+4*s,x+4,y-4*s,flame,2.2f);
}
void crown(Canvas& d,float x,float y,float r){
    for(float s:{-1.f,1.f}){
        d.line(x,y-r,x+s*r*.43f,y+r*.02f,brass,2);
        d.line(x+s*r*.43f,y+r*.02f,x+s*r,y-r*.56f,brass,2);
        d.line(x+s*r,y-r*.56f,x+s*r*.68f,y+r*.55f,brass,2);
        gem(d,x+s*r,y-r*.56f,2,brass,2);
    }
    d.line(x-.68f*r,y+.55f*r,x+.68f*r,y+.55f*r,brass,2);
    d.line(x-.62f*r,y+.76f*r,x+.62f*r,y+.76f*r,brass,2);
    gem(d,x,y+r*.21f,r*.16f,brass,1.6f);
}
void marker(Canvas& d,float x,float y,V3 facing,float clock){
    float t=.5f+.5f*std::sin(clock*3.4f);
    ring(d,x,y,13+5*t,mint,1.7f,.8f-.57f*t,20);
    V3 f=length(facing)>.01f?unit(facing):V3{0,0,-1};
    for(float s:{-1.f,1.f}){
        float xx=x-8*f.x-7*s*f.z,yy=y-8*f.z+7*s*f.x;
        d.line(x+11*f.x,y+11*f.z,xx,yy,ink,6);
        d.line(xx,yy,x-f.x,y-f.z,ink,6);
    }
    for(float s:{-1.f,1.f}){
        float xx=x-8*f.x-7*s*f.z,yy=y-8*f.z+7*s*f.x;
        d.line(x+11*f.x,y+11*f.z,xx,yy,mint,2.7f);
        d.line(xx,yy,x-f.x,y-f.z,mint,2.7f);
    }
    d.line(x+8*f.x,y+8*f.z,x-f.x,y-f.z,paper,3.5f);
}
void tideChart(Canvas& d){
    // Fine soundings, compass and a broken wind rose behind the playable masonry.
    for(int i=0;i<30;++i)d.rect(78,143+18.f*i,884,18,mix(0x102c31,0x081c21,i/29.f));
    for(int i=-8;i<=8;++i)d.line(520+50.f*i,144,520+50.f*i,682,faint,1,.13f);
    for(int j=-8;j<=2;++j)d.line(78,570+50.f*j,962,570+50.f*j,faint,1,.13f);
    for(int i=0;i<185;++i){
        float x=93.f+(i*193%842),y=158.f+((i*157+i*i*29)%508);
        float width=6.f+(i*7%19);
        d.line(x,y,x+width,y-1,faint,1,.22f);
        if(i%5==0)d.line(x+6,y+3,x+width+5,y+2,faint,1,.2f);
    }
    for(float s:{-1.f,1.f}){
        d.line(520,565,520+s*420,158,brass,1,.21f);
        d.line(520,565,520+s*420,325,brass,1,.19f);
        d.line(520,565,520+s*235,151,brass,1,.17f);
    }
    for(float r:{190.f,304.f,374.f}){
        float px=0,py=0;
        for(int i=0;i<=60;++i){
            float t=tau*(.25f+.5f*i/60);
            float x=520+r*std::sin(t),y=570+r*std::cos(t);
            if(i)d.line(px,py,x,y,brass,1,.16f);
            px=x;py=y;
        }
    }
    rose(d,213,275,62,.88f);
    d.text(213,193,L"北",18,brass,0,true);
    box(d,78,143,884,540,brass,.43f);
    for(float x:{78.f,962.f})for(float y:{143.f,683.f}){
        float i=x==78?1.f:-1.f,j=y==143?1.f:-1.f;
        d.line(x,y,x+31*i,y,brass,2);d.line(x,y,x,y+31*j,brass,2);
        d.line(x+18*i,y,x,y+18*j,brass,1,.71f);
    }
}
void platform(Canvas& d,float x,float y,float w,float h,Color fill){
    d.rect(x-3,y-3,w+6,h+10,0x020a0c,.77f);
    d.rect(x,y,w,h,fill);
    box(d,x,y,w,h,brass,.88f,1.5f);box(d,x+6,y+6,w-12,h-12,brass,.55f);
    for(float xx:{x+12,x+w-12})for(float yy:{y+12,y+h-12}){
        d.rect(xx-4,yy-4,8,8,ink);
        box(d,xx-4,yy-4,8,8,brass,.66f);
    }
}
void bridge(Canvas& d,float x,float y,float w,float h){
    d.rect(x,y,w,h,0x384037);
    if(w>h){
        for(float i=x+7;i<x+w;i+=10)d.line(i,y+3,i,y+h-3,ink,1,.67f);
        for(float j:{y,y+h})d.line(x,j,x+w,j,brass,2,.87f);
    }else{
        for(float i=y+7;i<y+h;i+=10)d.line(x+3,i,x+w-3,i,ink,1,.67f);
        for(float j:{x,x+w})d.line(j,y,j,y+h,brass,2,.87f);
    }
}
void field(Canvas& d,const Game& g){
    const auto& p=g.save;
    // Ten design pixels per metre. North is negative world Z.
    platform(d,400,170,240,220,0x392a29);
    platform(d,430,470,180,200,0x274244);
    platform(d,200,490,160,160,0x284553);
    platform(d,680,490,160,160,0x4a302b);
    bridge(d,490,383,60,94);bridge(d,353,540,84,60);bridge(d,603,540,84,60);
    for(float x:{270.f,770.f}){
        Color c=x==270?frost:flame;
        ring(d,x,570,34,c,1,.4f);ring(d,x,570,40,c,1,.4f);
        gem(d,x,570,58,c,1,.35f);
        for(float i:{-1.f,1.f})for(float j:{-1.f,1.f})
            gem(d,x+37*i,570+37*j,4,c,1.3f,.48f);
    }
    for(float x:{416.f,624.f})for(int i=0;i<5;++i)
        d.rect(x-3,210+34.f*i,7,14,brass,.42f);
    for(float r:{36.f,53.f,60.f})ring(d,520,260,r,brass,1,.55f,40);
    gem(d,520,260,73,brass,1,.55f);crown(d,520,260,18);
    d.text(520,354,L"王 的 钟 殿",22,paper,0,true);
    d.text(599,423,p.seals==3?L"北桥星盘  ·  远航":L"悬 钟 长 桥",19,paper,-1,true);
    d.text(270,456,L"白 霜 墓 园",23,paper,0,true);
    d.text(770,456,L"红 叶 祭 坛",23,paper,0,true);
    if(std::abs(g.hero.p.z+5.f)>2.7f || std::abs(g.hero.p.x)>7.f)
        d.text(520,520,L"沉 潮 回 廊",18,paper,0,true);
    rose(d,520,575,53,.43f);
    if(p.seals!=3){
        d.line(490,461,550,461,flame,3);
        for(int i=0;i<6;++i)d.line(491+i*10.f,454,499+i*10.f,468,flame,1.6f);
        d.text(474,445,L"雾门未开",16,flame,1);
    }
    if(p.seals==3){
        gem(d,520,443,9,mint,2);
        d.text(475,407,g.seaComplete()?L"钟殿已开":L"归灯  "+std::to_wstring(p.trip.lamps())+L" / 8",17,mint,1);
    }
    seal(d,270,570,true,(p.seals&1)!=0);seal(d,770,570,false,(p.seals&2)!=0);
    for(int i=0;i<3;++i){
        float x=520+10*relics[i].x,y=570+10*relics[i].z;
        if(p.loot&(1<<i)){tickMark(d,x,y,dim);continue;}
        gem(d,x,y,14,brass,1,.5f);
        glint(d,x,y,paper);
    }
    boat(d,520+10*boatman.x,570+10*boatman.z,p.quest>=3?dim:mint);
    // Move the lamp label away from the avatar at the spawn points.
    for(int i=0;i<2;++i){
        float x=520+10*beacons[i].x,y=570+10*beacons[i].z;
        if(length(g.hero.p-beacons[i])<2.9f){
            float dx=g.hero.p.x>0?-41.f:41.f;
            d.line(x,y,x+dx*.68f,y,brass,1.25f);
            x+=dx;
        }
        lantern(d,x,y,p.checkpoint==i);
    }
    if(p.lost>0 && !p.trip.graveSea && p.grave.z<20)ashes(d,520+10*p.grave.x,570+10*p.grave.z);
    marker(d,520+10*g.hero.p.x,570+10*g.hero.p.z,g.hero.dir,g.clock);

    // Inset for the optional crossing, outside the connected landmass.
    boat(d,808,243,p.quest>=3?dim:mint);
    d.text(808,283,L"潮 骨 地 窖",22,paper,0,true);
    d.text(808,317,p.quest>=3?L"渡客心愿已了":p.seals?L"找摆渡人乘船":L"须先取得一枚潮印",17,dim);
    for(float side:{-1.f,1.f})
        d.line(808+side*26,245,808+side*68,245,mint,1,.46f);
}
void crypt(Canvas& d,const Game& g){
    // The cellar has its own world origin and a denser scale.
    platform(d,300,193,440,440,0x263a3a);
    for(float r:{82.f,146.f,157.f,184.f})ring(d,520,413,r,brass,1,.39f,56);
    rose(d,520,413,177,.69f);
    for(float x:{300.f,740.f})for(float y:{193.f,633.f}){
        float s=x==300?1.f:-1.f,t=y==193?1.f:-1.f;
        d.line(x+94*s,y,x,y+94*t,brass,1,.45f);
        gem(d,x+44*s,y+44*t,21,brass,1,.5f);
    }
    d.text(520,165,L"潮 骨 地 窖",23,paper,0,true);
    boat(d,520,413+20*(landing.z-56),mint);
    int remaining=0;
    for(const auto& e:g.mobs) if(e.health>0){
        ++remaining;
        float x=520+20*e.p.x,y=413+20*(e.p.z-56);
        gem(d,x,y,9,flame,2);gem(d,x,y,4,flame,3);
    }
    d.text(849,253,L"亡魂",20,brass,0,true);
    d.text(849,308,std::to_wstring(g.encounter)+L" / 3",34,paper,0,true);
    d.text(849,353,remaining?L"余 "+std::to_wstring(remaining)+L" 名":L"潮水暂退",17,dim);
    if(g.save.lost>0&&!g.save.trip.graveSea&&g.save.grave.z>20)ashes(d,520+20*g.save.grave.x,413+20*(g.save.grave.z-56));
    marker(d,520+20*g.hero.p.x,413+20*(g.hero.p.z-56),g.hero.dir,g.clock);
}
void notes(Canvas& d,const Game& g){
    const auto& p=g.save;
    const auto count=[](int mask){return (mask&1)+((mask>>1)&1)+((mask>>2)&1);};
    const auto heading=[&](float y,const Text& title,const Text& status){
        d.text(1030,y,title,31,paper,-1,true);
        d.text(1518,y,status,18,brass,1);
    };
    const auto rule=[&](float y){
        d.line(1030,y,1518,y,brass,1,.34f);gem(d,1030,y,3,brass,1.5f);
    };
    heading(170,L"归钟之路",L"潮印   "+std::to_wstring(count(p.seals))+L" / 2");
    const wchar_t* routes[]={L"前往东西两岸，击败两名守印者。",L"去东岸的红叶祭坛，击败烬弓祭司。",
        L"去西岸的白霜墓园，击败守霜人。",p.trip.aftermath?L"回到钟殿可再次聆听最后的钟声。":g.seaComplete()?L"八盏已明，向北过桥击败溺冠王。":L"去北桥星盘乘船，取回八枚灯芯。"};
    d.text(1030,220,g.arena?L"击败溺冠王，躲开无法弹反的红潮。":routes[p.seals],21,dim,-1);
    seal(d,1047,270,true,(p.seals&1)!=0);
    seal(d,1047,316,false,(p.seals&2)!=0);
    d.text(1081,270,L"霜印",21,frost,-1);
    d.text(1081,316,L"焰印",21,flame,-1);
    d.text(1518,270,g.perk(1)?L"碎岳   ·   重击伤害 +35%":g.perk(2)?L"返生   ·   弹反恢复 22 生命":L"西岸  /  守霜人",19,(p.seals&1)?paper:dim,1);
    d.text(1518,316,g.perk(4)?L"集潮   ·   命中额外获得 7 潮息":g.perk(8)?L"息风   ·   体力每秒额外恢复 17":L"东岸  /  烬弓祭司",19,(p.seals&2)?paper:dim,1);
    rule(354);
    heading(394,L"无名的渡客",p.quest>=3?L"心愿已了":p.quest==2?L"等待抉择":g.cryptActive?L"潮骨地窖":p.quest==1?L"已相识":L"未相识");
    Text first=L"沉潮回廊的灯火西侧，有位摆渡人在等你。";
    Text next=p.seals?L"与他交谈，乘船前往潮骨地窖。":L"取得任意一枚潮印，可乘船前往潮骨地窖。";
    if(p.quest==1)first=L"失踪孩子的那盏灯，还在潮骨地窖里。";
    if(g.cryptActive){first=L"在潮骨地窖中抵御三波敌人。";next=L"红色菱形标记着仍在地窖中的敌人。";}
    if(p.quest==2){first=L"潮声平息，孩子的归宿由你决定。";next=L"归海可增加药剂，铸锋可唤出潮刃。";}
    if(p.quest==3){first=L"你把孩子送回了海里。";next=L"归海   ·   药剂上限 +1";}
    if(p.quest==4){first=L"刻着孩子名字的鱼钩，已熔进你的剑里。";next=L"铸锋   ·   三连击收尾时发出三道潮刃";}
    d.text(1030,445,first,20,paper,-1);d.text(1030,483,next,20,p.quest>=3?mint:dim,-1);
    rule(520);
    heading(560,L"旅途遗物",L"寻获   "+std::to_wstring(count(p.loot))+L" / 3");
    const wchar_t* names[]={L"琉璃瓶",L"溺者指骨",L"灯匠遗物"};
    const wchar_t* bonus[]={L"药剂上限 +1",L"击杀恢复 12 生命",L"一次性获得 55 余烬"};
    for(int i=0;i<3;++i){
        float y=614.f+49*i;
        bool found=(p.loot&(1<<i))!=0;
        if(found)tickMark(d,1047,y,mint);else glint(d,1047,y,brass,.88f);
        d.text(1081,y,names[i],21,found?mint:paper,-1);
        d.text(1518,y,bonus[i],19,found?paper:dim,1);
    }
}
} // namespace cityChart

void drawJournal(Canvas& d,const Game& g){
    using namespace cityChart;
    d.rect(0,0,1600,900,0x061316,.977f);
    for(float y:{113.f,768.f}){
        d.line(78,y,1522,y,brass,1,.56f);
        for(float x:{78.f,1522.f})gem(d,x,y,4,brass,1.4f);
    }
    d.text(78,66,L"行 旅 绘 卷",48,paper,-1,true);
    d.text(391,71,L"第 "+std::to_wstring(g.save.cycle)+L" 轮   /   "+(g.cryptActive?L"潮骨地窖":L"沉城舆图"),21,brass,-1,true);
    d.text(1522,67,Text(g.save.vow?L"燃命誓约     /     ":L"")+L"武器    "+weapons[g.save.weapon],23,brass,1);
    tideChart(d);
    if(g.cryptActive)crypt(d,g);else field(d,g);
    marker(d,102,727,{0,0,-1},0);d.text(128,727,L"你",19,paper,-1);
    if(g.cryptActive){
        gem(d,317,727,9,flame,2);gem(d,317,727,4,flame,3);d.text(344,727,L"敌人",19,paper,-1);
        boat(d,545,727,mint);d.text(572,727,L"登岸处",19,paper,-1);
    }else{
        lantern(d,222,727,true);d.text(248,727,L"灯火",19,paper,-1);
        seal(d,364,727,true,false);d.text(390,727,L"潮印",19,paper,-1);
        glint(d,512,727,paper);d.text(538,727,L"遗物",19,paper,-1);
        boat(d,664,727,mint);d.text(690,727,L"摆渡人",19,paper,-1);
    }
    ashes(d,849,727);d.text(875,727,L"遗烬",19,paper,-1);
    notes(d,g);
    d.text(78,823,g.save.lost?L"遗烬   "+std::to_wstring(g.save.lost)+(g.save.trip.graveSea?Text(L"   ·   ")+legend(g.save.trip.graveSea).name:g.cryptActive?L"    ·    留在沉城":L"    ·    靠近遗落处取回"):L"余烬   "+std::to_wstring(g.save.purse),20,g.save.lost?flame:dim,-1);
    d.rect(600,795,400,54,brass,.13f);
    for(float y:{795.f,849.f})d.line(600,y,1000,y,brass,1,.82f);
    gem(d,633,822,8,brass);gem(d,633,822,3,brass,3);
    d.text(669,822,L"返回旅途",24,paper,-1,true);
    d.text(974,822,g.gamepad?L"视图键   /   B":L"M   /   Esc",19,brass,1);
    d.text(1522,823,L"←  →    心愿簿     /     旅人  "+std::to_wstring(g.save.trip.returned()+(g.save.quest>=3))+L" / 9",20,dim,1);
}
}
