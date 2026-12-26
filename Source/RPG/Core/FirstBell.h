#pragma once

namespace tide {
// A tableau is a view of the world, never a save location or encounter.
// Replaying it from the handbook leaves the entire voyage where it was.
struct FirstBell {
    static constexpr float tower=6.8f,crown=13.f,wreck=19.6f,knock=22.25f,
                           answer=23.35f,last=28.25f,end=32.f;
    bool active=false;
    float at=0,reply=-1;
    int cut()const{return at<tower?0:at<crown?1:at<wreck?2:3;}
    float progress()const{
        constexpr float edits[]={0,tower,crown,wreck,end};
        int i=cut();
        return (at-edits[i])/(edits[i+1]-edits[i]);
    }
    bool listening()const{return reply<0&&at>=answer&&at<last;}
};
}
