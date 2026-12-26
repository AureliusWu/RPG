#include "Hud.h"

namespace tide {
namespace {
using W=std::wstring;
constexpr Color coal=0x06121a,slate=0x102630,blue=0x88dedd,paper=0xf7efd7,green=0xa8deb3,
    grey=0xacc2c5,red=0xfd9766,gold=0xf1c174;
W count(int n){return std::to_wstring(n);}
void cut(Canvas& d,V3 p,float r,Color color,float w=2){
    for(float k:{-1.f,1.f})for(float j:{-1.f,1.f})d.line(p.x+r*k,p.z,p.x,p.z+r*j,color,w);
}
void row(Canvas& d,const Game& g,int id,const W& line,const W& details){
    bool survey=g.mode==Mode::Survey;
    float x=survey?1030.f:411.f,y=survey?436.f+73*id:490.f+86*id;
    float width=survey?430.f:778.f,h=survey?67.f:78.f;
    bool on=g.cursor==id;
    d.rect(x,y,width,h,on?gold:slate,on?.12f:.65f);
    if(on){
        cut(d,{x+27,0,y+h*.5f},7,gold);d.rect(x,y,width,1,gold,.66f);d.rect(x,y+h,width,1,gold,.6f);
    }
    d.text(x+54,y+(survey?19.f:24.f),line,survey?21.f:24.f,on?paper:blue,-1,true);
    d.text(x+54,y+(survey?47.f:56.f),details,survey?16.f:18.f,on?gold:grey,-1);
}
void map(Canvas& d,const Game& g,V3 p,float width,float height,bool tiny){
    auto& a=g.cave();auto& book=g.carved();
    float l=999,r=-999,n=999,s=-999;
    for(auto& v:a.rooms){l=std::min(v.x,l);r=std::max(v.x,r);n=std::min(v.z,n);s=std::max(v.z,s);}
    float k=std::min(width/(r-l),height/(s-n));
    auto project=[&](V3 v){return p+(v-V3{(l+r)*.5f,0,(n+s)*.5f})*k;};
    V3 hero=project(g.hero.p);
    int goal=g.vaultGoal();
    for(auto& tr:a.paths){
        V3 u=project(a.rooms[tr.a].spot()),v=project(a.rooms[tr.b].spot());
        bool allow=tr.open(book.done);
        Color c=allow?(tr.cable()?blue:gold):0x50616b;
        int m=tr.cable()?6:1;
        for(int i=0;i<m;i++){
            V3 a0=u+(v-u)*(float(i)/m),a1=u+(v-u)*((i+(m==1?1.f:.61f))/m);
            d.line(a0.x,a0.z,a1.x,a1.z,c,tiny?1.5f:3.2f,allow?.92f:.61f);
        }
        if(!allow&&!tiny){
            V3 q=(u+v)*.5f;
            for(float e:{-1.f,1.f})d.line(q.x-5,q.z+5*e,q.x+5,q.z-5*e,red,2);
        }
    }
    for(int i=0;i<=a.last();++i){
        auto& b=a.rooms[i];V3 pos=project(b.spot());
        Color c=book.cleared(i)?green:b.boss()?red:b.camp()?blue:b.kind==Stone::Hoard?gold:grey;
        if(tiny){
            d.rect(pos.x-2.7f,pos.z-2.7f,5.4f,5.4f,c);
            if(goal==i)cut(d,pos,6,gold,1.8f);
        }else{
            d.rect(pos.x-12,pos.z-12,24,24,coal);
            cut(d,pos,12,c,2);
            if(goal==i)cut(d,pos,19,gold,2.3f);
            if(book.cleared(i)){
                d.line(pos.x-5,pos.z,pos.x-1,pos.z+4,c,1.8f);
                d.line(pos.x-1,pos.z+4,pos.x+5,pos.z-5,c,1.8f);
            }
            if(b.boss()||b.kind==Stone::Hoard||b.camp()){
                d.text(pos.x+24,pos.z,b.boss()?L"王":b.camp()?L"灯":L"匣",15,c);
            }
            float w=b.boss()?157.f:128.f;
            d.rect(pos.x-w*.5f,pos.z+16,w,24,coal,.95f);
            d.text(pos.x,pos.z+27,b.name,b.boss()?16.f:18.f,goal==i?gold:c);
        }
    }
    float dim=tiny?4.2f:6.31f;
    d.rect(hero.x-dim,hero.z-dim,dim*2,dim*2,paper);
    if(!tiny)d.text(hero.x,hero.z-22,L"所在",16,paper);
    if(g.ashHere()){
        auto v=project(g.save.grave);if(tiny)cut(d,v,5,red,2);else d.text(v.x-21,v.z-3,L"烬",18,red);
    }
}
void survey(Canvas& d,const Game& g){
    const auto& a=g.cave();auto& book=g.carved();
    d.rect(64,67,1472,766,coal,.967f);
    d.line(108,171,1492,171,gold,1,.69f);
    d.text(118,121,W(legend(g.land()).name)+L"    /    "+a.name,34,paper,-1,true);
    d.text(1484,121,L"探索    "+count(countBits(book.done))+L"  /  "+count(a.last()+1),23,blue,1);
    map(d,g,{531,0,460},687,454,false);
    d.rect(963,196,1,538,gold,.43f);
    int goal=g.vaultGoal();
    d.text(1028,227,g.delve.room>=0?L"考验中":g.delve.pinned>=0?L"已标记":L"引路",20,blue,-1);
    d.text(1028,282,a.rooms[goal].name,31,paper,-1,true);
    d.text(1028,342,g.delve.room>=0?L"先通过当前考验。":L"白块是你，金框是下一处目标。",20,grey,-1);
    d.text(1028,383,L"蓝虚线需在绞盘旁按 "+g.bindLabel(10)+L" 使用钩索。",19,grey,-1);
    row(d,g,0,L"继续探索",L"左右切换目标，空白时自动引路");
    row(d,g,1,L"归潮战技",W(L"已装配    ")+runeName(g.save.scraps.rune));
    row(d,g,2,L"返回井下灯火",W(L"休整处    ")+a.rooms[book.camp].name);
    row(d,g,3,L"回到地面",L"保留成果，回到海域的中继灯台");
    d.text(133,774,L"金线可步行    ·    交叉处的路被封住，先解开附近的机关。",18,gold,-1);
    d.text(1459,774,g.gamepad?L"A   选择     B   返回":L"回车   选择     Esc   返回",18,grey,1);
}
}
void drawVaultMenu(Canvas& d,const Game& g){
    const auto& a=g.cave();auto& book=g.carved();
    d.rect(0,0,1600,900,coal,.71f);
    if(g.mode==Mode::Survey){survey(d,g);return;}
    d.rect(325,78,950,755,coal,.957f);d.rect(325,78,950,2,gold,.71f);
    int island=g.land();auto& scroll=g.save.scraps;
    bool runes=g.mode==Mode::Runes;
    d.text(800,129,W(legend(island).name)+L"     /     灯   下   遗   迹",19,blue);
    if(runes){
        d.text(800,186,L"为归潮选择一种刻印",35,paper,0,true);
        for(int i=0;i<9;i++){
            float y=236.f+i*56;
            bool on=i==g.cursor,open=scroll.unlocked(i);
            d.rect(415,y,770,52,on?gold:slate,on?.14f:.57f);
            if(on)cut(d,{438,0,y+26},6,gold,2.1f);
            d.text(465,y+26,runeName(i),22,on?paper:open?blue:grey,-1,true);
            d.text(589,y+26,i?legend(i).name:L"初始",19,open?paper:grey,-1);
            d.text(873,y+26,i?grotto(i).name:L"无刻印",19,grey);
            d.text(1140,y+26,scroll.rune==i?L"使用中":open?L"装配":L"未取得",17,scroll.rune==i?gold:open?green:grey,1);
        }
        d.text(800,779,runeDetail(g.cursor),19,gold);
        return;
    }
    bool first=g.mode==Mode::VaultDoor;
    int id=first?0:std::clamp(g.delve.read,0,a.last());
    bool won=id==a.last();
    d.text(800,216,first?a.name:a.rooms[id].name,45,paper,0,true);
    d.rect(654,274,292,1,gold,.57f);cut(d,{800,0,274},9,gold);
    d.text(800,335,first?a.hint:won?a.release:a.rooms[id].kind==Stone::Tablet?a.discovery:a.memory,21,paper);
    if(first){
        d.text(800,395,L"在绞盘旁按 "+g.bindLabel(10)+L" 飞渡。空中按轻击或重击，落地时震开敌人。",20,grey);
        d.text(800,438,L"击败守灯者，取得新的归潮战技「"+W(runeName(island))+L"」",20,gold);
        row(d,g,0,book.done==1?L"沿井索下行":L"接续探索",W(L"井下灯火    ")+a.rooms[book.camp].name+L"    /    已到达 "+count(countBits(book.done))+L" 处");
        row(d,g,1,L"归潮战技",W(L"当前    ")+runeName(scroll.rune)+L"      ·      从收集的刻印中选择一种。");
        row(d,g,2,L"留在灯台",L"此处为可选支路，可随时回来。");
    }else if(won){
        d.text(800,395,W(L"刻印    ")+runeName(island)+L"                  当前装备    "+runeName(scroll.rune),21,gold);
        d.text(800,437,runeDetail(island),18,grey);
        row(d,g,0,L"继续探索",L"寻找没去过的地方。再次调查守灯者的钟，可以重读这一页。");
        row(d,g,1,L"装配刻印",L"原本的归潮始终可用。战技也能带回八海与钟城。");
        row(d,g,2,L"回到灯台",L"从地面继续启程。");
    }else{
        d.text(800,402,a.rooms[id].kind==Stone::Tablet?L"刻痕已存入地形图。":L"旧匣里的字迹仍然很清楚。",20,blue);
        row(d,g,0,L"收好碑文",L"返回身边的机关。已通过的考验和打开的路径会保留。");
    }
    d.text(800,793,g.gamepad?L"方向键   选择      A   确定      B   返回":L"方向键   选择      回车   确定      Esc   返回",18,grey);
}
void drawRuin(Canvas& d,const Game& g){
    if(!g.inVault()){
        if(g.frontier()&&g.zone==Oasis&&g.run.site<0&&g.nearby()!=16){
            d.rect(1190,177,350,77,coal,.79f);
            d.text(1210,198,L"西南侧   ·   灯下遗迹",19,gold,-1);
            d.text(1210,230,W(g.cave().name)+L"    /    "+runeName(g.land()),18,paper,-1);
        }
        if(g.resonance.ward>0||g.resonance.tempo>0||g.resonance.growth>0){
            d.rect(130,145,169,31,coal,.77f);
            d.text(146,160,W(runeName(g.resonance.kind))+L"   生效中",17,blue,-1);
        }
        return;
    }
    auto& mapData=g.cave();auto& s=g.delve;
    d.text(1539,99,mapData.name,23,paper,1,true);
    d.text(1539,133,W(L"刻印   ")+runeName(g.save.scraps.rune)+L"      /      "+count(countBits(g.carved().done))+L" · "+count(mapData.last()+1),18,blue,1);
    if(g.save.trip.tracker&&s.room<0){
        d.rect(1310,500,222,230,coal,.76f);
        map(d,g,{1421,0,597},177,155,true);
        d.text(1421,707,g.bindLabel(12)+L"    地形图",17,gold);
    }
    W goal=g.nextGoal();
    float wide=std::clamp(16.f+10.17f*float(goal.size()),172.f,336.f);
    d.rect(104-wide*.02f,711,wide*2,47,coal,.87f);
    d.text(104+wide,734,goal,19,gold);
    if(s.room>=0&&mapData.rooms[s.room].kind==Stone::Chimes){
        W tune=L"石钟    ";
        for(int i=s.progress;i<g.glyphCount();i++){
            for(int j=0;j<4;j++)if(length(g.glyph(i)-g.glyph(-1-j))<.1f){
                tune+=W(1,L"北东南西"[j]);tune+=L"   ";
            }
        }
        d.rect(563,221,474,44,coal,.84f);d.text(800,243,tune,21,gold);
    }
    auto prompt=g.cliffPrompt();
    if(!prompt.empty()){
        d.rect(575,636,450,50,coal,.89f);d.text(800,660,g.bindLabel(10)+L"    "+prompt,22,paper);
    }
}
}
