#include "Hud.h"

namespace tide {
void drawFirstBell(Canvas& d,const Game& g){
    const FirstBell& f=g.film;
    const Color ink=0x020809,paper=0xffedd1,brass=0xf1b55e,blue=0x8fe4dd;
    const bool guide=g.mode==Mode::Guide;
    float t=f.at;
    // Keep the inner edge aligned to the captions in the shared design
    // rectangle. Only the outer edges extend over unused 4:3 or wide space.
    const auto page=d.viewport();
    float left=page.pageX(0)-1.f,top=page.pageY(0)-1.f;
    d.rect(left,top,1600-2*left,82-top,ink,.976f);
    d.rect(left,775,1600-2*left,125-top,ink,.976f);
    d.text(82,41,L"序   幕     /     舱板下的人",21,brass,-1,true);
    for(int i=0;i<4;i++){
        float x=728.f+i*47.f;
        Color c=i==f.cut()?paper:i<f.cut()?brass:0x534936;
        for(float u:{1.f,-1.f})for(float v:{1.f,-1.f})d.line(x+u*7,42,x,42+v*7,c,2);
        if(i==f.cut())d.rect(x-2.f,40.f,4,4,paper);
    }
    std::wstring skip=g.gamepad?(guide?L"B   跳过":L"左摇杆   跳过"):L"Enter   跳过";
    d.text(1518,42,skip,19,0xc2c8bc,1);
    const wchar_t* line=nullptr;
    if(t<6.8f)line=L"盐港的规矩，每上岸一个人，敲一声钟。";
    else if(t<13.f)line=L"那晚，钟响了十六声。可船还没靠岸。";
    else if(t<19.6f)line=L"溺冠王取走八海的灯芯，铸了一顶王冠。";
    else if(t<23.35f)line=L"潮水退去时，你听见舱板底下有人敲了三下。";
    else if(t<28.25f&&f.reply<0)line=L"“守灯人？你在上面吗？”";
    else if(f.reply>=0&&t<f.reply+1.11f)line=L"你也敲了三下。";
    else line=f.reply>=0?L"“好。等你点亮那八盏灯，我就能回家了。”":L"“点亮海上的灯吧。我找不到回家的路了。”";
    d.text(800,831,line,31,paper,0,true);
    if(f.listening()){
        std::wstring key=guide?(g.gamepad?L"A":L"E"):g.bindLabel(10);
        d.rect(651,687,298,63,ink,.89f);
        d.line(651,749,651+298*(f.last-t)/(f.last-f.answer),749,blue,2);
        d.text(800,719,key+L"    敲回三下",24,blue);
    }
    if(t>=f.knock){
        for(int j=0;j<3;j++){
            float begin=j==0?0:j==1?.299f:.795f,x=765.f+35*j;
            Color c=f.reply>=0&&t-f.reply>=begin?brass:t-f.knock>=begin?blue:ink;
            d.rect(x-5,871,10,3,c);
        }
    }
    float veil=std::max(1.f-t*1.48f,1.f-(f.end-t)*.91f);
    if(veil>0)d.rect(0,0,1600,900,ink,veil);
}
}
