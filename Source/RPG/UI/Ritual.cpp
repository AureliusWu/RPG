#include "Mariner.h"

namespace tide::ink {
void passengerPage(Canvas& d,const Game& g){
    const auto& b=g.log();
    const Legend& story=legend(g.land());
    bool finished=b.request>=2,choose=b.errands()==3&&!finished;
    d.rect(0,0,1600,900,dusk,.887f);
    ring(d,800,132,52,brass,1,.54f,8,g.clock*.074f);
    monogram(d,g.land(),800,132,2.1f,green);
    d.text(800,222,W(story.npc)+L"    /    "+story.tale,34,white,0,true);
    rule(d,387,1213,270);
    d.text(800,332,b.request==2?story.closingA:b.request==3?story.closingB:choose?story.proof:story.intro,24,white,0,true);
    W offer=L"护符   ·   "+W(story.charm)+L"      "+story.power;
    d.text(800,395,finished||choose?offer:W(story.wish),21,fog,0,true);
    for(int i=0;i<3;++i){
        float x=605+195.f*i;
        bool got=b.done(Petition+i);
        if(got)checkMark(d,x-70,455,green);
        else gem(d,x-70,455,6,brass);
        d.text(x,455,story.landmark[i],18,got?green:brass);
    }
    for(int i=0;i<g.rows();i++){
        float y=503+98.f*i;
        W action=finished?L"告别":choose?(i?story.echo:story.mercy):
            i?L"稍后再来":b.request?L"再次标记线索":L"记下心愿    ·    寻找三处线索";
        bool selected=g.cursor==i;
        strip(d,387,y,826,79,selected,brass);
        if(selected)gem(d,435,y+40,9,brass,2.3f);
        d.text(478,choose?y+25:y+40,action,25,selected?white:fog,-1,true);
        if(choose)d.text(478,y+59,i?L"终战    紫灯    ·    回复 55 潮息":L"终战    青灯    ·    回复 45 生命与 24 体力",17,i?heather:green,-1);
    }
    d.text(800,739,choose?L"旅人会在钟殿留下一盏灯。两种选择都可获得护符。":finished?L"这段归途已经写入心愿簿。":L"青色菱形标记线索，集齐后回到初航灯台。",19,brass);
    d.text(800,811,g.gamepad?L"方向键  选择      A  确认      B  返回":L"↑ ↓  选择      Enter  确认      Esc  返回",19,fog);
}

namespace {
void beams(Canvas& d,const Dial& board){
    int cell=0,dir=1;
    for(int i=0;i<65;i++){
        V3 at=dialTile(cell);
        int out=dir^((board.tiles&mark(cell))?3:1);
        V3 a=at-heading(dir)*54,b=at+heading(out)*54;
        for(V3 end:{a,b}){
            d.line(end.x,end.z,at.x,at.z,green,10,.22f);
            d.line(end.x,end.z,at.x,at.z,green,3.4f);
        }
        dir=out;
        int x=cell%4+int(heading(dir).x),y=cell/4+int(heading(dir).z);
        if(x<0||x>3||y<0||y>3)break;
        cell=y*4+x;
    }
}
void grid(Canvas& d,const Dial& board){
    bool mirror=board.type==Puzzle::Mirrors,light=board.type==Puzzle::Lights,ice=board.type==Puzzle::Ice;
    for(int i=0;i<16;i++){
        V3 p=dialTile(i);float x=p.x,y=p.z;
        bool active=board.selected==i;
        bool lit=(board.tiles&mark(i))!=0;
        Color c=active?brass:steel;
        d.rect(x-50,y-50,100,100,active?brass:steel,active?.15f:.46f);
        for(int s:{-1,1}){
            d.line(x-50,y+s*50,x+50,y+s*50,c,active?2.6f:1.f);
            d.line(x+s*50,y-50,x+s*50,y+50,c,active?2.6f:1.f);
        }
        if(mirror){
            float slope=lit?30.f:-30.f;
            d.line(x-30,y-slope,x+30,y+slope,active?brass:white,5);
            ring(d,x,y,7,brass,1.5f);
            if(i==15)gem(d,x,y,38,brass,2);
        }else if(light){
            ring(d,x,y,32,lit?green:ash,2,.69f,8);
            gem(d,x,y,lit?19.f:9.f,lit?green:ash,lit?4.f:2.f);
            if(lit)gem(d,x,y,8,white,4);
        }else{
            if(board.walls&mark(i)){
                d.rect(x-42,y-42,84,84,ash,.31f);
                for(int j=0;j<5;j++)d.line(x-36,y-35+j*12.f,x+36,y-13+j*12.f,ash,3);
            }else if(i==board.goal){
                gem(d,x,y,32,brass,3);gem(d,x,y,21,brass);
                if(board.stone!=i)d.text(x,y,L"终",17,brass);
            }else if(lit&&!ice&&board.stone!=i)checkMark(d,x,y,green,1.72f);
            if(board.stone==i){
                ring(d,x,y,24,green,4,1,12);
                gem(d,x,y,12,green,5);
            }
        }
    }
    if(mirror){beams(d,board);gem(d,563,282,11,green,3);}
}
}
void puzzlePage(Canvas& d,const Game& g){
    const Dial& board=g.run.dial;
    int i=int(board.type);
    constexpr const wchar_t* names[]={L"折 光",L"长 明",L"滑 冰",L"结 绳"};
    constexpr const wchar_t* rules[]={
        L"旋转镜面，使左上角射入的青光从右下角金色菱形射出。",
        L"敲击一盏灯，连同上下左右的灯一起反转。点亮全部十六盏灯。",
        L"每次滑到边缘或障碍前停下。让冰珠正好停在金色终点上。",
        L"每格只能踩一次。踏过全部格子后，最后一步抵达金色终点。"
    };
    d.rect(0,0,1600,900,dusk,.957f);
    d.text(800,96,L"解 印    /    "+W(names[i]),46,white,0,true);
    d.text(800,169,rules[i],22,fog);rule(d,338,1262,207);
    grid(d,board);
    d.text(337,343,L"机关",19,brass,0,true);
    d.text(337,402,n(board.moves)+L" 步",34,white,0,true);
    if(i==1||i==3)d.text(337,476,n(countBits(board.tiles))+L"   /   16",21,green);
    d.text(1266,344,g.gamepad?L"方向键":L"W A S D  /  方向键",21,brass);
    d.text(1266,392,i<2?L"移动光标":L"移动石子",20,white);
    d.text(1266,482,g.gamepad?L"A":L"Enter  /  E",21,brass);
    d.text(1266,529,i==0?L"旋转镜子":i==1?L"翻转灯盏":L"重新开始",20,white);
    strip(d,620,718,360,64,false,brass);
    rule(d,620,980,718);rule(d,620,980,782);
    d.text(800,750,g.gamepad?L"Y     以武力破印":L"K     以武力破印",23,brass);
    d.text(800,836,g.gamepad?L"B  暂离机关      也可以拔剑迎战两队守卫":L"Esc  暂离机关      也可以拔剑迎战两队守卫",18,fog);
}
}
