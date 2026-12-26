#include "Hud.h"
namespace tide {
void drawControls(Canvas& d,const Game& g){
    using W=std::wstring;
    constexpr Color sea=0x08131a,quiet=0x93abb2,brass=0xebb963,ink=0xfff4dd,aqua=0x87e0dc;
    const wchar_t* const actions[]={L"向上",L"向下",L"向左",L"向右",L"轻斩",L"重击",L"弹反",L"翻滚",
        L"归潮",L"饮药",L"交互",L"锁定",L"绘卷",L"武库",L"换锋"};
    d.rect(0,0,1600,900,sea,.976f);
    d.text(176,94,L"操 作 与 声 音",47,ink,-1,true);
    d.text(1424,98,L"航行设置    /    存档   0"+std::to_wstring(g.slot+1),20,quiet,1);
    d.line(177,145,1423,145,brass,1,.67f);
    auto plate=[&](int index,float x,float y,float w,float h){
        bool current=index==g.cursor;
        d.rect(x,y,w,h,current?brass:quiet,current?.137f:.039f);
        d.line(x,y+h,x+w,y+h,current?brass:quiet,1,current?.86f:.23f);
        if(current)d.rect(x,y,3.5f,h,brass);
    };
    for(int side=0;side<2;side++){
        float x=178+646.f*side;
        plate(side,x,174,598,84);
        float gain=side?g.effectsVolume:g.musicVolume;
        d.text(x+25,216,side?L"音效与海浪":g.save.trip.music?L"配乐":L"配乐 · 已关",25,g.cursor==side?brass:ink,-1,true);
        d.text(x+571,217,std::to_wstring(int(gain*100+.5f))+L"%",21,ink,1);
        d.rect(x+214,215,300,3,quiet,.34f);
        d.rect(x+214,215,gain*300,3,aqua);
        d.rect(x+210+gain*300,205,8,23,g.cursor==side?brass:aqua);
        for(int j=0;j<3;j++)d.text(x+(j==0?24.f:j==1?324.f:499.f),295,j==0?L"动作":j==1?L"键盘":L"手柄",18,quiet,j==0?-1:0);
        for(int row=0;row<7;row++){
            int i=side*7+row;
            float y=321+55.f*row;
            plate(i+2,x,y,598,52);
            bool active=g.cursor==i+2;
            d.text(x+25,y+26,actions[i],23,active?brass:ink,-1);
            d.text(x+324,y+26,g.assigning==i&&!g.bindingPad?L"…":g.binding(i,false),22,active?ink:aqua);
            d.text(x+499,y+26,g.assigning==i&&g.bindingPad?L"…":i<4?L"左摇杆":g.binding(i,true),21,i<4?quiet:active?ink:brass);
        }
    }
    plate(17,178,723,598,52);
    d.text(203,749,actions[14],23,g.cursor==17?brass:ink,-1);
    d.text(502,749,g.assigning==14&&!g.bindingPad?L"…":g.binding(14,false),22,g.cursor==17?ink:aqua);
    d.text(677,749,g.assigning==14&&g.bindingPad?L"…":g.binding(14,true),21,g.cursor==17?ink:brass);
    plate(16,824,723,598,52);
    d.text(1123,749,g.confirmDefaults?L"确认恢复默认值":L"恢复默认操作和音量",22,g.cursor==16?brass:ink);
    if(g.assigning>=0){
        d.rect(0,0,1600,900,0x01070d,.72f);
        d.rect(390,304,820,270,sea,.995f);
        for(float h:{304.f,574.f})d.line(390,h,1210,h,brass,1.5f);
        d.text(800,367,actions[g.assigning],38,ink,0,true);
        d.text(800,437,g.bindingPad?L"按下手柄上的新按键":L"按下字母键、空格、Tab 或 Shift",25,brass);
        d.text(800,514,L"已占用的按键会互换    /    Esc 或菜单键取消",19,quiet);
    }else{
        W hint=g.controlTip.empty()?g.cursor<2?L"左右调整音量，也可以点击滑条":L"按 Enter 改键盘，按 A 改手柄，或单击对应栏位":g.controlTip;
        d.text(800,813,hint,21,brass);
        d.text(800,854,L"菜单始终使用方向键、Enter 和 Esc，或手柄十字键、A 和 B",18,quiet);
    }
}
}
