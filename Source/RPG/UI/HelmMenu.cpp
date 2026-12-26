#include "Hud.h"

namespace tide {
namespace {
using W=std::wstring;
constexpr Color ink=0x06111b,sea=0x102332,fog=0x9ab9be,white=0xf4efe2,yellow=0xf0c687,green=0x90e2d4,red=0xff956f;
W num(int n){return std::to_wstring(n);}
void compass(Canvas& d,float x,float y,float r,Color hue){
    for(int k=0;k<4;++k){
        float a=k*1.5707963f;
        V3 tip={std::cos(a)*r,0,std::sin(a)*r};
        V3 side={-tip.z*.19f,0,tip.x*.19f};
        for(float q:{-1.f,1.f})d.line(x+tip.x,y+tip.z,x+tip.x*.19f+side.x*q,y+tip.z*.19f+side.z*q,hue,1.8f);
    }
}
W banner(int flag){
    return flag?W(course(Crossings+flag-1).token)+L"   /   "+stow(flag):L"暂无    ·    完成港口邮筒的远航，取得新船旗";
}
void trim(Canvas& d,const Game& g,int row,const W& title,const W& description,bool arrow=false){
    float y=436.f+row*80;
    bool on=g.cursor==row;
    d.rect(352,y,896,74,on?yellow:sea,on?.109f:.57f);
    if(on){
        d.line(352,y,1248,y,yellow,1.3f,.73f);d.line(352,y+74,1248,y+74,yellow,1.3f,.73f);
        compass(d,390,y+37,13,yellow);
    }
    d.text(423,y+22,title,24,on?white:green,-1,true);
    d.text(423,y+53,description,18,on?yellow:fog,-1);
    if(arrow)for(float i:{-1.f,1.f}){
        float tip=1187.f+i*22;
        for(float j:{-1.f,1.f})d.line(tip,y+36,tip-i*8,y+36+j*8,on?yellow:fog,2);
    }
}
}
void helmMenu(Canvas& d,const Game& g){
    auto& s=g.boat;const auto& a=s.area();auto mode=g.mode;
    bool failed=mode==Mode::Wreck,land=mode==Mode::Landfall,help=mode==Mode::Pilot,upgrade=mode==Mode::Refit;
    Color tint=failed?red:land?green:yellow;
    const auto& log=g.save.charts;
    const int n=int(a.legs.size());
    d.rect(0,0,1600,900,ink,.71f);d.rect(292,69,1016,755,ink,.938f);
    d.line(292,69,1308,69,tint,1.2f,.71f);d.line(292,824,1308,824,tint,1,.34f);
    d.text(800,114,s.offShore()?L"八   海   远   航     /     港  口  来  信":L"夜     航     /     灯  塔  水  道",19,tint);
    W title=failed?L"桅杆折了":land?L"船已靠岸":upgrade?L"船匠的赠礼":help?L"操船手记":a.name;
    d.text(800,184,title,51,white,0,true);
    for(int i=0;i<n;i++){
        float x=800+(i-(n-1)*.5f)*67;
        if(i+1<n)d.line(x+14,247,x+53,247,i<s.leg||land?tint:fog,1.28f,.49f);
        if(i==s.leg&&!land)compass(d,x,247,14,tint);
        else if(i<s.leg||land)d.rect(x-4,243,8,8,tint);
        else d.rect(x-3,244,6,6,fog,.5f);
    }
    W line=W(L"水道   ")+num(s.leg+1)+L" / "+num(n)+L"     ·     "+s.now().title;
    W note,third;
    if(failed){
        note=L"已经通过的水道仍然开放。船员获救，遗烬与随身物品没有损失。";
        third=L"换船重试也保留这次远航选过的改装。";
    }else if(land){
        line=W(a.name)+L"     /     击沉 "+num(s.score)+L"     ·     弹反 "+num(s.parries);
        note=a.close;
        third=s.repeat?L"重游完成   ·   改装不会带回港口":s.offShore()?W(L"收获船旗「")+a.token+L"」    "+stow(s.route-Crossings+1):
            L"领航灯已点亮。下次从这里渡海，可以直接抵达对岸。";
    }else if(upgrade){
        note=L"挑选一件零件。船沉后仍可用，抵达终点后归还船匠。";
        third=W(L"船型    ")+rigName(s.rig)+L"      ·      船旗    "+banner(s.flag);
    }else if(help){
        line=g.directionKeys()+L"  操船      "+g.bindLabel(4)+L"  齐射      "+g.bindLabel(5)+L"  重弩破甲      "+g.bindLabel(11)+L"  换目标";
        note=g.bindLabel(6)+L"  反弹金色飞弹      "+g.bindLabel(7)+L"  冲出浪区      "+g.bindLabel(10)+L"  换潮震敌";
        third=g.bindLabel(9)+L"  修补船体      "+g.bindLabel(8)+L"  潮息满时，震伤敌船并清空飞弹和浪区";
    }else{
        note=a.start;
        third=g.directionKeys()+L"  操船      "+g.bindLabel(7)+L"  冲浪      "+g.bindLabel(12)+L"  航行中查看操船手记";
    }
    d.text(800,291,line,22,tint);d.text(800,345,note,21,white);d.text(800,391,third,19,fog);
    W assist=log.wrecks?L"护航会降低战斗与航行时承受的伤害，放宽弹反时机。":L"降低承受的伤害，放宽弹反时机。可随时关闭。";
    if(failed||mode==Mode::Charter){
        trim(d,g,0,failed?L"重试本段":s.repeat?L"重游水道":s.leg?L"接续航程":L"解缆出发",
             W(L"下一段    ")+s.now().title+L"      /      "+(s.leg||s.repeat?L"每段开始时重新补满船体和修补材料。":L"水道逐段存档，沉船只需重试当前一段。"));
        trim(d,g,1,W(L"船型    ")+rigName(log.rig),rigHelp(log.rig),true);
        if(failed)trim(d,g,2,g.save.trip.gentle?L"护航    开":L"护航    关",assist,true);
        else trim(d,g,2,W(L"船旗     ")+num(log.treasures())+L" / 8",banner(log.pennant),true);
        trim(d,g,3,L"留在原港",s.repeat?L"重游可随时重新开始。":L"返回出发处，保留已经通过的水道。");
    }else if(land){
        trim(d,g,0,s.offShore()?L"回到港口":L"踏上对岸",s.offShore()?L"再次查看邮筒可以重游。":L"船匠已经备好下一班船。");
    }else if(upgrade){
        for(int j=0;j<3;j++){
            int i=s.pick(j);
            constexpr const wchar_t* helpText[]={L"自动射击距离增加 3.4，弩箭初速提高。",L"反弹飞弹后修复 13 点船体，同时补满风力。",L"装配时立即修补船体，适合正面交锋。",
                L"穿越急流、追逐漂流物时更灵活。",L"反复敲舷钟可刷新护盾，最多抵消一次伤害。",L"伴随自动射击触发，无需消耗风力。"};
            trim(d,g,j,windfall(i),helpText[i]);
        }
    }else if(help){
        trim(d,g,0,L"继续航行",L"接近敌船会自动发射船弩。沿双箭头前进，航图上的菱形是目标。");
        trim(d,g,1,g.save.trip.gentle?L"护航    开":L"护航    关",assist);
        trim(d,g,2,L"收帆返港",L"保留已通过的水道，放弃当前这一段。");
    }
    d.text(800,787,g.gamepad?L"方向键   选择与切换       A   确定":L"方向键   选择与切换       回车   确定       也可用鼠标点选",18,fog);
}
}
