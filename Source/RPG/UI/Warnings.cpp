#include "Hud.h"

namespace tide {
namespace {
enum class Response { None, Reflect, Dodge };
Response threat(const Game& g){
    if(g.inv>.11f||g.echo.ward)return Response::None;
    V3 p=g.hero.p;
    for(const auto& h:g.run.dangers){
        if(h.life<=.28f&&h.life>=-h.linger&&hazardCovers(h,p))return Response::Dodge;
    }
    if(g.echo.shieldTime<=0)for(const auto& hit:g.echo.blasts){
        if(hit.kind!=1&&hit.left>0&&hit.left<=.31f&&length(hit.where-p)<=hit.radius)return Response::Dodge;
    }
    bool reflect=false;
    for(const auto& foe:g.mobs){
        if(foe.health<=0||!foe.alert)continue;
        bool ready=foe.state==Act::Windup||(!foe.hit&&foe.state==Act::Attack);
        if(!ready||foe.kind==Kind::Archer)continue;
        float remaining=(foe.state==Act::Windup?foe.duration:0)-foe.elapsed+.085f+std::max(0.f,foe.shift);
        V3 d=p-foe.p;
        if(foe.pattern==Pattern::Wheel&&length(d)<(foe.major()?5.2f:3.75f)&&remaining<.28f)return Response::Dodge;
        if(remaining>.219f)continue;
        float facing=dot(unit(d),foe.dir),distance=length(d);
        switch(foe.pattern){
        case Pattern::Charge:
            if(std::abs(foe.dir.x*d.z-foe.dir.z*d.x)<1.34f&&dot(d,foe.dir)>=-.55f&&dot(d,foe.dir)<=9)reflect=true;
            break;
        case Pattern::Slash:
            if(distance<(foe.lord()?4.6f:foe.major()?4.f:foe.kind==Kind::Brute?3.5f:2.8f)&&facing>.06f)reflect=true;
            break;
        case Pattern::Sweep:if(distance<(foe.major()?4.75f:3.5f)&&facing>-.62f)reflect=true;break;
        case Pattern::Sickle:if(distance<3.25f&&facing>-.36f)reflect=true;break;
        default:break;
        }
    }
    for(const auto& shot:g.shots){
        if(shot.friendly)continue;
        V3 d=p-shot.p;float speed=length(shot.velocity),along=dot(d,unit(shot.velocity));
        if(along>=0&&along<.58f+speed*.19f&&length(d-unit(shot.velocity)*along)<.7f)reflect=true;
    }
    return reflect?Response::Reflect:Response::None;
}
}
void drawTells(Canvas& d,const Game& g,V3 player,bool overlap){
    // The diamond above an enemy is the lock. A low pair of cyan brackets
    // only appears when a large model obscures the character's feet.
    if(overlap){
        for(float s:{-1.f,1.f})for(int line=0;line<2;line++){
            float x=player.x+23*s,y=player.y+4;
            Color c=line?0x8effdf:0x102229;
            float w=line?2.5f:5.f;
            d.line(x-s*6,y-5,x,y,c,w);d.line(x,y,x-s*6,y+5,c,w);
        }
    }
    const auto alert=threat(g);
    if(alert==Response::None)return;
    bool dodge=alert==Response::Dodge;
    Color c=dodge?0xff966a:0xffda86;
    if(!g.save.trip.gentle){
        // The icon and written verb remain legible in grayscale.
        float x=player.x,y=player.y+41;
        d.rect(x-41,y-15,82,30,0x07141d,.95f);
        if(dodge){
            d.line(x-29,y+6,x-21,y-7,c,2.1f);
            d.line(x-21,y-7,x-13,y+6,c,2.1f);
            d.line(x-13,y+6,x-29,y+6,c,2.1f);
        }else{
            for(float side:{-1.f,1.f}){
                d.line(x-21,y-8,x-21+side*8,y,c,2.1f);
                d.line(x-21,y+8,x-21+side*8,y,c,2.1f);
            }
        }
        d.text(x+12,y,dodge?L"避":L"反",20,0xfff4de);
        return;
    }
    d.rect(player.x-77,player.y+28,154,37,0x051013,.92f);
    d.line(player.x-77,player.y+28,player.x+77,player.y+28,c,2);
    d.text(player.x,player.y+46,g.bindLabel(dodge?7:6)+(dodge?L"   翻滚":L"   弹反"),21,c);
}
}
