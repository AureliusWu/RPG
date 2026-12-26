#include "Hud.h"
#include <cmath>

namespace tide {
namespace {
// The weapons are drawn at the scale of the open folio. The bevel, grip and
// cross guard use the same shapes as the much smaller in-world silhouettes.
using W=std::wstring;
constexpr Color salt=0xfff1d4,brass=0xe8b973,pearl=0xc1d5d4,teal=0x78eed8,steel=0x718892,ink=0x07141c;
constexpr Color family[]={0xb2efff,0x89c1fc,0xff8a64,0x65e7cf,0xff9bd1};
constexpr float tau=6.28318530718f;
struct Sketch {
    Canvas& d;
    float x,y,a;
    void mark(float u,float v,float s,float t,Color color,float width=2,float opacity=1)const{
        const float c=std::cos(a),b=std::sin(a);
        d.line(x+c*u-b*v,y+b*u+c*v,x+c*s-b*t,y+b*s+c*t,color,width,opacity);
    }
    void lozenge(float u,float v,float r,Color color,float thick=2)const{
        for(int i:{-1,1})for(int j:{-1,1})mark(u+i*r,v,u,v+j*r,color,thick);
    }
    void wrap(float start,float end,Color accent)const{
        mark(start,0,end,0,ink,19);
        mark(start,0,end,0,0x70493d,14);
        for(float t=start+10;t<end-6;t+=11){
            mark(t+8,6,t,-6,0xb37950,3);
            mark(t,-6,t+7,-6,brass,1.7f);
        }
        for(float t:{start,end}){
            mark(t,-10,t,10,brass,7);
            mark(t-3,-9,t-3,9,salt,1.5f);
        }
        lozenge(start-15,0,10,brass,4);
        mark(start-19,0,start-11,0,accent,6);
    }
    void crest(float u,Color accent)const{
        lozenge(u,0,24,ink,13);
        lozenge(u,0,26,brass,4);
        lozenge(u,0,17,salt,2);
        lozenge(u,0,6,accent,8);
    }
    void dagger(float offset,bool flip)const{
        const float k=flip?-1.f:1.f;
        const Sketch b{d,x+offset,y,a+(flip?.042f:-.042f)};
        b.wrap(-222,-124,0xff7343);
        for(int i=0;i<26;i++){
            auto at=[&](float n,float z){
                float t=n/26.f;
                return k*(42*t*t*t-12*t+z*(1-t*t*t*t));
            };
            float start=-110.f+13*i;
            for(float row:{-10.f,0.f,9.f}){
                b.mark(start,at(float(i),row),start+13.5f,at(i+1.f,row),
                       row<0?0xffd188:row==0?0xd04b30:0x853024,1.5f+10.4f*(1-std::pow((i+.5f)/26.f,4.f)));
            }
        }
        for(int sign:{-1,1}){
            b.mark(-129,0,-93,sign*26.f,brass,7);
            b.mark(-93,sign*26.f,-68,sign*31.f,salt,2.5f);
        }
        b.lozenge(-115,0,10,0xffb963,6);
    }
    void weapon(int id)const{
        if(id==2){
            Sketch one{d,x+22,y-36,a},two{d,x-22,y+36,a};
            one.dagger(0,false);two.dagger(0,true);return;
        }
        if(id==0){
            wrap(-258,-140,family[id]);
            for(int sign:{-1,1}){
                mark(-148,0,-118,sign*63.f,brass,9);
                mark(-122,sign*61.f,-95,sign*68.f,salt,3);
                mark(-134,0,211,0,sign<0?pearl:steel,12);
                mark(-119,sign*13.f,211,sign*9.f,sign<0?0xdbf0f5:0x5d8794,19);
                for(int i=0;i<10;i++)
                    mark(207.f+i*7,sign*(9.f-i*.89f),215.f+i*7,sign*(8.f-i*.89f),
                         sign<0?0xe1f9fc:0x6e94a2,18-i*1.74f);
                mark(-102,sign*22.f,212,sign*18.f,family[id],1.8f);
            }
            mark(-110,0,193,0,0x224e63,6);mark(-110,-3,214,-3,0x75b6ce,2);
            for(int k=0;k<4;k++)lozenge(-68.f+23*k,0,6,brass,2);
            crest(-137,family[id]);
        }else if(id==1){
            wrap(-237,-106,family[id]);mark(-102,0,211,0,0x325567,19);
            mark(-102,-7,206,-7,steel,4);
            for(int i=0;i<6;++i)mark(-81+32.f*i,-11,-81+32.f*i,11,brass,6);
            mark(147,-73,147,73,0x375877,117);mark(147,-78,147,78,0x79aabb,88);
            for(int k:{-1,1}){
                mark(78,82.f*k,216,82.f*k,0x324456,23);
                mark(74,94.f*k,220,94.f*k,family[id],5.7f);
                mark(84,70.f*k,210,70.f*k,brass,5);
                mark(108,65.f*k,147,28.f*k,ink,4);
                mark(186,65.f*k,147,28.f*k,ink,4);
                lozenge(147,k*53.f,10,family[id],5);
            }
            mark(89,0,230,0,0x183852,33);mark(220,-22,220,22,brass,9);
            crest(147,family[id]);
        }else if(id==3){
            mark(-272,0,181,0,0x2b6578,14);mark(-272,-5,181,-5,0x89c4cc,2);
            wrap(-229,-136,family[id]);
            for(float p:{-255.f,-40.f,73.f,85.f,120.f})mark(p,-12,p,12,brass,6);
            for(int sign:{-1,1}){
                mark(196,0,150,sign*34.f,brass,10);
                mark(150,sign*34.f,85,sign*51.f,family[id],6);
                mark(122,sign*12.f,158,sign*24.f,pearl,7);
                mark(158,sign*24.f,290,0,family[id],4);
                mark(147,sign*5.f,225,sign*5.f,sign<0?pearl:0x3f8b92,10);
            }
            mark(163,0,280,0,brass,2);crest(142,family[id]);
        }else{
            wrap(-197,-45,family[id]);
            for(int k=-3;k<=3;k++){
                float t=k*.166f;
                float bx=205*std::cos(t)-36,by=205*std::sin(t);
                if(k<3){
                    Color paint=k%2?0x654173:0x863e5a;
                    for(int j=0;j<14;j++){
                        float s=t+.012f*j;
                        mark(-35,0,-36+196*std::cos(s),196*std::sin(s),paint,3);
                    }
                    mark(bx,by,205*std::cos(t+.166f)-36,205*std::sin(t+.166f),family[id],5);
                }
                mark(-36,0,bx,by,k%2?brass:pearl,3.2f);
                lozenge(bx,by,5,family[id],3);
            }
            crest(-36,family[id]);
        }
    }
};
void halo(Canvas& d,float x,float y,Color color){
    for(int k=0;k<72;++k){
        float a=k*tau/72,b=(k+.94f)*tau/72;
        d.line(x+104*std::cos(a),y+104*std::sin(a),x+104*std::cos(b),y+104*std::sin(b),color,1,.23f);
        if(k%3==0){
            float z=k%9?109.f:115.f;
            d.line(x+101*std::cos(a),y+101*std::sin(a),x+z*std::cos(a),y+z*std::sin(a),color,1.6f,.52f);
        }
    }
}
}
void drawArmory(Canvas& d,const Game& g){
    const int index=g.cursor;
    const bool primary=index==g.save.weapon,unlocked=g.armed(index);
    const int backup=g.reserveArm();
    d.rect(0,0,1600,900,ink,.956f);
    d.text(111,103,L"守 灯 人 的 武 库",46,salt,-1,true);
    d.text(1490,107,L"轻击三连、重击破势、弹反或极限翻滚成功后，趁金条还在时换锋。",20,brass,1);
    d.line(111,151,1490,151,brass,1.3f,.54f);
    const wchar_t* style[]={L"防守反击",L"大范围破势",L"贴身连段",L"牵引与突进",L"闪避后折返"};
    const wchar_t* unlock[]={L"",L"夺得白霜墓园的霜印",L"夺得红叶祭坛的焰印",
        L"前往十七号船腹，取回渔枪",L"击败封港堤的收锚人"};
    const wchar_t* base[]={L"弹反或极限翻滚后，下一次近战攻击伤害提高 25%。",
        L"挥动慢，能击中身侧的敌人。重击可以快速打空架势。",
        L"出刀快而短。第三段轻斩每击中一名敌人恢复 9 体力。",
        L"弹反后轻击可拉近小敌人，重击可突进到敌人身旁。",
        L"极限翻滚后轻击会折返追击。也可以保持距离，避开余波。"};
    const wchar_t* follow[]={L"剑鸣    ·    下一刀伤害提高 25%，命中返还 15 体力。",
        L"崩霜    ·    向四周震击，锤头能打到更远的地方。",
        L"焚羽    ·    下一次轻斩从第三段起手，命中恢复体力。",
        L"潮钩    ·    立即获得牵引和突进的机会，无须先弹反。",
        L"回帆    ·    立即获得一次轻斩折返的机会，无须先翻滚。"};
    for(int i=0;i<5;i++){
        const float y=192.f+i*91;
        const bool here=i==index;
        Color tone=here?brass:g.armed(i)?pearl:steel;
        d.rect(110,y,540,82,here?brass:steel,here?.146f:.047f);
        if(here){
            d.rect(110,y,4,82,brass);
            d.line(110,y+82,650,y+82,brass,1,.69f);
        }
        Sketch{d,147,y+41,0}.lozenge(0,0,here?11.f:8.f,tone,1.6f);
        if(here)Sketch{d,147,y+41,0}.lozenge(0,0,4,brass,4);
        d.text(181,y+40,weapons[i],26,here?salt:tone,-1,true);
        d.text(356,y+41,style[i],18,tone,-1);
        d.text(623,y+41,i==g.save.weapon?L"主武器":i==backup?L"副武器":g.armed(i)?L"已取回":L"封印",18,i==backup?teal:i==g.save.weapon?brass:tone,1);
    }
    d.rect(701,192,789,245,ink,.69f);
    d.text(726,220,L"0"+std::to_wstring(index+1)+L"    /    05",17,steel,-1);
    d.text(1464,220,weapons[index],19,family[index],1,true);
    halo(d,1096,314,family[index]);
    Sketch{d,1096,314,index==1?-.065f:index==4?-.019f:-.165f}.weapon(index);
    constexpr int light[]={16,24,12,18,15},heavy[]={31,40,23,34,28};
    int cost=heavy[index]-(g.charm(5)?8:0);
    d.text(705,480,L"轻击   "+std::to_wstring(light[index])+L"    /    重击   "+std::to_wstring(cost)+L"    体力",21,family[index],-1);
    if(!unlocked)d.text(1490,480,unlock[index],19,brass,1);
    d.text(705,529,base[index],22,salt,-1);
    d.line(702,568,1490,568,steel,1,.5f);
    d.text(705,611,follow[index],22,teal,-1);
    auto tile=[&](float left,float width,const W& name,Color tone){
        d.rect(left,687,width,68,tone,.095f);
        d.line(left,755,left+width,755,tone,1.3f,.54f);
        d.text(left+width*.5f,720,name,21,tone);
    };
    tile(110,257,W(L"‹   借相    /    ")+shapeName(g.save.aspect),g.save.aspect?teal:pearl);
    tile(381,269,W(L"护符    /    ")+(g.save.trip.charm?legend(g.save.trip.charm).charm:L"未佩戴")+L"   ›",pearl);
    tile(702,242,primary?L"已装备":W(g.gamepad?L"A":L"Enter")+L"   装备",unlocked?brass:steel);
    tile(962,249,index==backup?L"已设为副武器":W(g.gamepad?L"View":L"M")+L"   设为副武器",unlocked&&!primary?teal:steel);
    tile(1229,261,g.gamepad?L"RT   试剑场":L"K   试剑场",salt);
    d.text(111,821,g.gamepad?L"B    返回":L"Esc    返回",21,pearl,-1);
    d.text(1485,821,g.bindLabel(14)+L"   换锋     ·     接刃时限 1.55 秒     ·     试剑不会改变进度，封印中的武器也可试用",19,brass,1);
}
}
