// Exercise the same scene, HUD and camera functions used by UE Shipping.
// This catches unsafe art code and invalid geometry that control-only tests
// cannot see. Pixel and timing checks still require a packaged executable.
#include "../Source/RPG/Core/Proof.h"
#include "../Source/RPG/Art/Sightlines.h"
#include "../Source/RPG/Art/Carvings.h"
#include "../Source/RPG/UI/Hud.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <set>

namespace {
using namespace tide;
size_t step=0;
#define REQUIRE(e) do { if(!(e)){std::fprintf(stderr,"Frame %zu, line %d: %s\n",step,__LINE__,#e);std::exit(2);} }while(0)
constexpr int landscapes=SceneryCount;
bool finite(V3 v){return std::abs(v.x)<10000.f&&std::abs(v.z)<10000.f&&std::abs(v.y)<10000.f;}
void verify(const Mesh& m){
    for(auto& f:m.faces)REQUIRE(finite(f.a)&&finite(f.b)&&finite(f.c));
}
struct Slate:Canvas{
    int words=0,phases=0;
    float nameBand=0;
    void rect(float x,float y,float w,float h,Color,float alpha)override{
        REQUIRE(finite({x,y,w})&&std::isfinite(h)&&std::isfinite(alpha));
        // A boss label must remain legible even on the whale's golden ring.
        if(y<=742&&y+h>=776&&alpha>=.7f&&w<780&&std::abs(x+w/2-800)<.5f)
            nameBand=std::max(nameBand,w);
    }
    void line(float x,float y,float xx,float yy,Color,float width,float alpha)override{
        REQUIRE(finite({x,y,width})&&finite({xx,yy,alpha}));
    }
    void text(float x,float y,const std::wstring& message,float size,Color,int align,bool,float alpha)override{
        REQUIRE(finite({x,y,size})&&std::isfinite(alpha)&&align>=-1&&align<=1&&size>0);
        if(!message.empty())++words;
        if(x==800&&y==758&&(message.ends_with(L"初潮")||message.ends_with(L"怒潮")||message.ends_with(L"绝潮"))){
            float estimated=0;
            for(wchar_t c:message)estimated+=size*(c==L' '?.33f:1.f);
            REQUIRE(nameBand>=estimated+12.f);
            ++phases;
        }
    }
    void picture(Plate id,float x,float y,float w,float h)override{
        REQUIRE(id>=Plate::Title&&id<Plate::Count&&finite({x,y,w})&&w>0&&h>0);
    }
};
void viewports(){
    for(auto page:{HudViewport(),HudViewport(1024,768),HudViewport(2560,1080),HudViewport(3440,1440),
                   HudViewport(1366,768),HudViewport(960,540),HudViewport(1280,800)}){
        REQUIRE(std::abs(page.x(800)-page.width/2)<.001f);
        REQUIRE(std::abs(page.y(450)-page.height/2)<.001f);
        REQUIRE(page.left>-.001f&&page.top>-.001f);
        for(float u:{0.f,127.f,440.f,783.f,1502.f})REQUIRE(std::abs(page.pageX(page.x(u))-u)<.001f);
        for(float v:{0.f,200.f,416.f,810.f,900.f})REQUIRE(std::abs(page.pageY(page.y(v))-v)<.001f);
        float u=0,v=0,w=1600,h=900;
        page.bleed(u,v,w,h);
        REQUIRE(std::abs(page.x(u))<.001f&&std::abs(page.y(v))<.001f);
        REQUIRE(std::abs(page.x(u+w)-page.width)<.001f&&std::abs(page.y(v+h)-page.height)<.001f);
        auto tower=fitPlate(Plate::Lightkeeper,u,v,w,h,1672,941);
        REQUIRE(tower.x<=u+.01f&&tower.y<=v+.01f);
        REQUIRE(tower.x+tower.w>=u+w-.01f&&tower.y+tower.h>=v+h-.01f);
        REQUIRE(tower.y+tower.h*.05f>v+h*.015f); // pagoda roof stays clear of the bezel
        REQUIRE(tower.y+tower.h*.59f<v+h);       // and the handheld light stays in frame
        for(float p:{-6.f,-1.7f,3.2f,5.5f}){
            float x=page.width*(.5f+p/(34*std::tan(page.horizontalFov()*.5f)));
            float y=page.height*(.5f+p/(34*std::tan(page.verticalFov()*.5f)));
            REQUIRE(std::abs(page.x(800+HudViewport::focal*p/17)-x)<.002f);
            REQUIRE(std::abs(page.y(450+HudViewport::focal*p/17)-y)<.002f);
        }
    }
    std::puts("7 window sizes: lens, markers, pointer and full-screen pictures agree.");
}
void soundtracks(){
    Game g;
    REQUIRE(g.soundtrack()==score::Coast);
    g.reset(true);
    REQUIRE(g.soundtrack()==score::Shore);
    g.hero.p={0,0,0};REQUIRE(g.soundtrack()==score::Coast);
    g.arena=true;REQUIRE(g.soundtrack()==score::Duel);
    g.arena=false;
    for(int i=1;i<=SeaCount;++i){
        g.save.trip.sea=i;
        for(int j=0;j<SiteCount;++j){
            g.hero.p=chart(i).sites[j];
            REQUIRE(g.soundtrack()==(sanctuary(j)?score::Shore:score::Coast));
        }
    }
    g.save.trip.music=false;g.arena=true;
    REQUIRE(g.soundtrack()==score::Coast);
}
void pieces(){
    viewports();
    soundtracks();
    std::set<Color> used;
    for(int island=1;island<=SeaCount;++island)used.insert(basalt::colours(island).lamp);
    REQUIRE(int(used.size())==SeaCount);
    size_t total=0;
    for(int s=0;s<landscapes;++s){
        Mesh a,b;
        buildStatic(s,a);
        REQUIRE(!a.faces.empty());
        verify(a);
        buildStatic(s,b);
        REQUIRE(a.faces.size()==b.faces.size());
        for(size_t i=0;i<a.faces.size();++i){
            auto& l=a.faces[i];auto& r=b.faces[i];
            REQUIRE(l.color==r.color&&length(l.a-r.a)==0&&length(l.b-r.b)==0&&length(l.c-r.c)==0);
        }
        total+=a.faces.size();
    }
    std::printf("Rebuilt %d static environments twice, %zu triangles per pass, %zu light palettes.\n",
        landscapes,total,used.size());
}
void run(const wchar_t* path){
    std::ifstream in(path,std::ios::binary);
    REQUIRE(in);
    std::string bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    proof::Playback tape;
    REQUIRE(tape.read(bytes.data(),bytes.size()));
    Game game;
    Slate draw;
    Mesh moving,front;
    std::set<int> scenes;
    int previous=-1,sampled=0,handoffs=0,foreseen=0,previousMode=-1,previousReview=-1;
    int lastScenery[landscapes]={};
    size_t maximum=0;
    while(!tape.done()){
        step=tape.index+1;
        REQUIRE(tape.step(game));
        int scene=game.scenery();
        REQUIRE(scene>=0&&scene<landscapes);
        Destinations hints=sightlines(game);
        for(int id:{hints.first,hints.second})REQUIRE(id>=-1&&id<landscapes&&id!=scene);
        REQUIRE(hints.first<0||hints.first!=hints.second);
        scenes.insert(scene);
        bool changed=scene!=previous;
        if(changed&&previous>=0){
            ++handoffs;
            if(lastScenery[scene]>=60)++foreseen;
            else std::printf("Short look-ahead frame=%zu old=%d new=%d lead=%d\n",step,previous,scene,lastScenery[scene]);
        }
        for(int id=0;id<landscapes;++id){
            if(id==hints.first||id==hints.second)++lastScenery[id];
            else if(id!=scene)lastScenery[id]=0;
        }
        if(changed||int(game.mode)!=previousMode||int(game.review.state)!=previousReview||step%97==1||tape.done()){
            const Game& view=game.visible();
            REQUIRE(finite(cameraTarget(view))&&finite(cameraOffset(view))&&length(cameraOffset(view))>1&&cameraScale(view)>.5f&&cameraScale(view)<3.f);
            buildFrame(view,moving,&front);
            verify(moving);verify(front);
            if(game.playing())REQUIRE(!moving.faces.empty());
            maximum=std::max(maximum,moving.faces.size());
            draw.nameBand=0;
            drawHud(draw,game);
            ++sampled;
        }
        previous=scene;previousMode=int(game.mode);previousReview=int(game.review.state);
    }
    REQUIRE(draw.words>0);
    std::printf("Checked %d boss captions over their contrast bands.\n",draw.phases);
    std::printf("PASS inputs=%zu samples=%d scenes=%zu peakFaces=%zu labels=%d handoffs=%d longLead=%d\n",
        tape.index,sampled,scenes.size(),maximum,draw.words,handoffs,foreseen);
}
}
int wmain(int count,wchar_t** arguments){
    pieces();
    for(int i=1;i<count;++i)run(arguments[i]);
    return 0;
}
