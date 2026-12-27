#pragma once
#include <array>
#include <memory>

namespace tide {
struct Game;
struct Input;
struct Fighter;
struct Spool;
enum class Threat { Cut, Arrow, Floor, Beam, Wreck, Extinguish };
struct Contact {
    float early=0;
    int damage=0;
    Threat kind=Threat::Cut;
    bool drinking=false,attacking=false,winded=false;
};
enum class Viewing { Off, Study, Rehearse, Result };
// History belongs to the running session. It is intentionally absent from
// copies used by frozen worlds, practice, replays, save slots and voyages.
struct SecondChance {
    std::shared_ptr<Spool> reel;
    Viewing state=Viewing::Off;
    bool paused=false;
    float head=0,duration=0,rate=.5f,elapsed=0,deadline=0,start=0;
    int retries=0,deflected=0,rolled=0,injuries=0;
    bool survived=false;
    Contact last{};
    SecondChance()=default;
    SecondChance(const SecondChance&) {}
    SecondChance(SecondChance&&) noexcept=default;
    SecondChance& operator=(const SecondChance& other){
        if(this!=&other)*this=SecondChance{};
        return *this;
    }
    SecondChance& operator=(SecondChance&&) noexcept=default;
    bool active()const{return state!=Viewing::Off;}
    bool trial()const{return state==Viewing::Rehearse;}
    bool available(const Game& game)const;
    void before(const Game& game,float dt,const Input& input);
    void after(const Game& game,float dt);
    void impact(const Game& game,const Fighter* from,bool blockable,float damage);
    bool update(Game& game,float dt,const Input& input);
    void seek(float seconds);
    void rehearsal();
    void focusLost();
    float promptY(const Game& game)const;
    const Game& scene(const Game& base)const;
    float remaining()const{return duration-head;}
    float mark(int previous)const;
    int sampleCount()const;
    int pressed(float& age)const;
};
}
