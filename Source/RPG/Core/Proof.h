#pragma once
#include "Tide.h"
#include <cstring>

// Offline Windows validation. Data contains sampled controls and expectations,
// never positions, timers or health to inject into the running game.
namespace tide::proof {
inline constexpr char signature[]="ASHTIDE_INPUT_04";
struct Frame {
    float dt=0,mx=0,mz=0,x=-1,y=-1;
    uint32_t buttons=0,expected=0;
    static uint32_t state(const Game& game){
        const uint32_t scene=uint32_t(game.stage());
        const uint32_t site=uint32_t((game.below()?game.echo.active:game.run.site)+1);
        uint32_t result=(uint32_t(game.mode)&31u)|(scene<<5)|(site<<10)|
                      (uint32_t(game.save.trip.lamps())<<15)|(uint32_t(game.save.kills&4095)<<19);
        if(game.logSheet>=0)result^=uint32_t(1+game.logSheet)*81349u+uint32_t(game.logRow)*863u;
        if(game.viewingWish())result^=uint32_t(game.run.pavilion+1)*23251u;
        if(game.review.active()){
            const auto& v=game.visible();
            result^=uint32_t(game.review.state)*40517u+uint32_t(game.review.retries)*26783u+
                uint32_t(game.review.paused)*55001u+uint32_t(v.hero.state)*11117u+
                uint32_t(std::max(0.f,v.hero.health))*503u+uint32_t(game.review.injuries)*1861u;
        }
        if(game.riding()||game.railMenu()){
            const auto& tr=game.train;
            result^=uint32_t(game.mode)*30103u+uint32_t(tr.line+1)*17377u+uint32_t(tr.number()+1)*8011u+
                uint32_t(tr.signal)*1039u+uint32_t(tr.beam+1)*8903u+uint32_t(tr.sequence)*7027u+
                uint32_t(tr.rail)*8753u+uint32_t(tr.leaps)*20479u+uint32_t(tr.parcel)*62047u;
        }
        if(game.save.tickets.pending>=0||game.save.tickets.total()){
            for(const auto& v:game.save.tickets.lines)result=result*13u+v.punched+uint32_t(v.progress)*33u+uint32_t(v.carrying);
            result^=uint32_t(game.save.tickets.benefit)*19051u;
        }
        if(game.film.active){
            result^=101507u+uint32_t(game.film.cut())*17659u+uint32_t(game.film.reply>=0)*3079u;
        }
        if(game.save.reserve>=0){
            result^=uint32_t(game.save.reserve+1)*9517u+uint32_t(game.save.weapon)*811u+
                    uint32_t(game.exchange.offer>0)*719u+uint32_t(game.exchange.primed>0)*6217u+
                    uint32_t(game.exchange.special)*173u;
        }
        if(game.mode==Mode::Faces||game.save.aspect||game.borrow.on()||!game.borrow.traces.empty()){
            result^=uint32_t(game.mode)*13877u+uint32_t(game.save.aspect)*21127u+
                    uint32_t(game.borrow.active)*42937u+uint32_t(game.borrow.heat)*5051u+
                    uint32_t(game.borrow.traces.size())*10267u+uint32_t(game.borrow.paired)*1579u;
        }
        if(game.aboard()||game.save.house.berths){
            auto& h=game.save.house;
            result^=h.berths*9749u+h.brass*5783u+uint32_t(h.friendId)*7319u+
                    game.pet.activations*1619u+game.pet.contacts*71249u;
            if(game.aboard())result^=uint32_t(game.mode)*671u+uint32_t(game.houseboat.nearby())*2909u+
                    uint32_t(game.houseboat.station)*5749u+uint32_t(game.save.purse)*367u;
        }
        if(game.dreaming()){
            const auto& d=game.dream;
            result^=uint32_t(d.room+1)*9973u+uint32_t(d.part)*1699u+uint32_t(d.step)*5333u+
                    uint32_t(d.wall)*38053u+uint32_t(d.failed)*211u+uint32_t(game.mode)*1181u;
        }
        for(int i=0;i<SeaCount;i++){
            const auto& p=game.save.past[i];
            if(p.visited)result^=uint32_t(37+i*18)*(p.visited*19237u+p.camp*293u+p.decree*9421u);
        }
        if(game.practicing()){
            const auto& p=game.school;
            result^=uint32_t(game.mode)*941u+uint32_t(p.lesson)*3119u+uint32_t(p.weapon)*47u+
                    uint32_t(p.result())*40127u+uint32_t(p.round)*8191u+uint32_t(p.hits)*17u+
                    uint32_t(p.defeats)*23u+uint32_t(p.passed);
        }
        if(game.watching()){
            const auto& w=game.watch;
            result^=uint32_t(game.mode)*2861u+uint32_t(w.chapter)*913u+uint32_t(w.round)*149u+
                    uint32_t(w.score)*7261u+uint32_t(w.wards)*73u+uint32_t(w.links)*191u+
                    uint32_t(w.hearts+1)*457u+uint32_t(w.hasShade)*33203u+uint32_t(w.weapon)*91u+
                    uint32_t(w.passed)*487u+uint32_t(w.harsh)*211u+uint32_t(w.wick)*479u+
                    uint32_t(game.save.vigil.complete())*349u+uint32_t(game.save.vigil.light)*7177u;
        }
        if(game.below()){
            const auto& page=game.sheet();
            result^=page.done*1783u+page.seen*37u+uint32_t(page.high)*73u+
                uint32_t(game.save.bells.finish)*139u+uint32_t(game.echo.step)*113u;
        }
        if(game.inVault()||game.vaultMenuOpen()){
            result^=uint32_t(game.mode)*467u+game.carved().done*13727u+uint32_t(game.land())*617u+
                uint32_t(game.delve.room+1)*85451u+uint32_t(game.delve.progress)*91u+
                uint32_t(game.delve.target+1)*1823u+uint32_t(game.save.scraps.rune)*67u;
        }
        if(game.afloat()||game.boatMenuOpen()){
            auto& s=game.boat;
            result^=uint32_t(game.mode)*17659u+uint32_t(s.route+1)*4327u+
                uint32_t(s.leg)*122783u+uint32_t(s.score)*277u+uint32_t(s.step)*193u+
                uint32_t(s.high)*823u+uint32_t(s.round)*7789u+uint32_t(s.parries)*51u+
                uint32_t(s.hp*4)*911u+s.tactics*2749u;
        }
        return result;
    }
    static constexpr bool Input::*bindings[]={
        &Input::attack,&Input::heavy,&Input::roll,&Input::parry,&Input::skill,&Input::heal,
        &Input::use,&Input::back,&Input::lock,&Input::up,&Input::down,&Input::accept,&Input::left,
        &Input::right,&Input::click,&Input::mouseMoved,&Input::help,&Input::journal,&Input::armory,&Input::pad,&Input::rightClick,&Input::switchArm
    };
    static Frame sample(float elapsed,const Input& in,const Game& game){
        Frame f{elapsed,in.move.x,in.move.z,in.x,in.y,0,state(game)};
        uint32_t bit=1;
        for(auto key:bindings){if(in.*key)f.buttons|=bit;bit<<=1;}
        return f;
    }
    bool valid()const{
        return dt>=.002f&&dt<=.1f&&std::abs(mx)<512.f&&std::abs(mz)<512.f&&
            x>=-1&&x<=1600&&y>=-1&&y<=900&&buttons<(1u<<22);
    }
    Input controls()const{
        Input user;
        user.move={mx,0,mz};user.x=x;user.y=y;
        uint32_t bit=1;
        for(auto key:bindings){user.*key=(buttons&bit)!=0;bit<<=1;}
        return user;
    }
};
static_assert(sizeof(Frame)==28);
struct Playback {
    std::vector<Frame> frames;
    size_t index=0;
    double elapsed=0;
    bool read(const void* data,size_t size){
        if(size<=sizeof(signature)||size>40*1024*1024||std::memcmp(data,signature,sizeof(signature)))return false;
        size-=sizeof(signature);
        if(size%sizeof(Frame))return false;
        frames.resize(size/sizeof(Frame));
        std::memcpy(frames.data(),static_cast<const uint8_t*>(data)+sizeof(signature),size);
        for(const auto& f:frames)if(!f.valid())return false;
        index=0;elapsed=0;
        return true;
    }
    bool done()const{return index==frames.size();}
    bool step(Game& game){
        if(done())return false;
        const auto& frame=frames[index++];
        game.update(frame.dt,frame.controls());
        elapsed+=frame.dt;
        return frame.expected==Frame::state(game);
    }
};
}
