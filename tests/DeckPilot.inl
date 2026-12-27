// Enter via the same Rest action as keyboard, pointer and pad. The traveller
// has to earn every ember through the normal route before buying a berth.
bool homestead=false,emergency=false,toured=false;
int spent=0,visits=0;
std::array<int,9> actions{},reached{};
void fitOut(bool early){
    if(!homestead||!completionist||g.save.seals!=3)return;
    auto& house=g.save.house;
    if(early&&(g.below()||!g.frontier()||house.built(g.land())))return;
    std::array<int,8> work{};
    int budget=g.save.purse,orders=0;
    if(!early&&g.save.stats!=std::array<int,3>{8,8,8})return;
    for(int pass=0;pass<2;pass++)for(int id=1;id<=8;id++){
        if(early&&(id!=g.land()||pass))continue;
        if(!canFrame(id,g.save.trip))continue;
        if(!pass&&house.built(id))continue;
        if(pass&&(house.tuned(id)||!g.save.trip.owns(id)||(!house.built(id)&&!work[id-1])))continue;
        int price=pass?cabin(id).refit:cabin(id).price;
        if(budget<price)continue;
        work[id-1]++;budget-=price;++orders;
    }
    int next=g.below()?1+(g.save.bells.place+4)%8:g.land();
    if(emergency&&g.below()&&house.built(8))next=8;
    bool carry=!early&&house.built(next)&&next!=house.friendId;
    if(!orders&&!carry)return;
    auto checkpointId=g.stage();
    key({.journal=true});VERIFY(g.mode==Mode::Deck);visits++;
    if(visits==1){
        for(int i=0;i<fps/2;i++)key({.move={0,0,-1}});
        for(int i=0;i<fps/2;i++)key({.move={-1,0,0}});
        if(g.houseboat.nearby()){
            key({.use=true});VERIFY(g.mode==Mode::Cabinet);pick(3);
        }
        key({.heavy=true});
    }
    if(pictures&&!toured&&house.brass==255){
        // Walk the fitted-out length of the ship, without using its manifest.
        // Confirm that visitors, desks and their props still leave a full aisle.
        const int before=g.save.purse,friendBefore=house.friendId;
        for(int i=0;i<fps*3;i++)key({.move={0,0,-1}});
        for(int i=0;i<fps/2;i++)key({.move={1,0,0}});
        VERIFY(g.mode==Mode::Deck&&g.houseboat.p.z<-10.f&&g.houseboat.nearby()==8);
        key({.use=true});VERIFY(g.mode==Mode::Cabinet&&g.houseboat.station==8);
        pick(3);VERIFY(g.mode==Mode::Deck&&before==g.save.purse&&friendBefore==house.friendId);
        std::puts("HULL walked bow to stern and spoke at the eighth desk.");
        toured=true;
    }
    auto inspect=[&](int i){
        key({.journal=true});VERIFY(g.mode==Mode::Manifest);
        // Exercise stick navigation, both columns, and wrap-around.
        for(int k=0;k<4&&g.cursor/2!=(i-1)/2;k++)key({.down=true});
        if(g.cursor!=i-1)key({.right=true});
        VERIFY(g.cursor==i-1);key({.accept=true});
        VERIFY(g.houseboat.nearby()==i&&g.mode==Mode::Deck);
        key({.use=true});VERIFY(g.mode==Mode::Cabinet&&g.houseboat.station==i);
    };
    for(int i=1;i<=SeaCount;i++)if(work[i-1]){
        inspect(i);
        for(int k=0;k<work[i-1];k++){
            int price=g.orderCost();
            pick(0);VERIFY(g.mode==Mode::Order);
            pick(1);VERIFY(g.mode==Mode::Cabinet&&house.built(i));
            spent+=price;checkpoint();
        }
        pick(3);
    }
    VERIFY(budget==g.save.purse);
    if(next>0&&house.built(next)&&next!=house.friendId){
        inspect(next);pick(1);VERIFY(house.friendId==next);pick(3);
    }
    VERIFY(g.mode==Mode::Deck);
    key({.back=true});VERIFY(g.mode==Mode::Rest&&checkpointId==g.stage());
    std::printf("   deck visit %d stage %d cabins=%02x tuned=%02x active=%d paid=%d left=%d\n",
                visits,g.stage(),house.berths,house.brass,house.friendId,spent,g.save.purse);
}
void reportDeck()const{
    if(pictures)VERIFY(toured);
    std::printf("HOUSE visits=%d spent=%d balance=%d rooms=%02x artisans=%02x\n",visits,spent,g.save.purse,
                g.save.house.berths,g.save.house.brass);
    for(int i=1;i<=8;i++)std::printf("   helper %d triggers=%d contacts=%d\n",i,actions[i],reached[i]);
    if(emergency)VERIFY(reached[3]&&reached[8]);
    VERIFY(g.save.house.berths==255&&g.save.house.brass==255&&spent==34510&&visits>=8);
}
