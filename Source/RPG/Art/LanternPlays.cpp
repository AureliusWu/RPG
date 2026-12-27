#include "ArchArt.h"

namespace tide::arch {
// A pair of moving lantern tableaux, like paper theatres kept on the quays.
// They fold into a brass seal when approached, so even the old mail routes
// and recoverable ashes stay on the original continuous walkable surface.
V3 pictureOrigin(int sea,int leaf){
    return chart(sea).sites[Harbour]+V3{leaf?6.36f:-6.36f,.091f,-3.86f};
}
namespace {
constexpr Color slate=0x182337,iron=0x293b4c,cherry=0xb33324,parchment=0xffdc95;
constexpr Color wood=0x713828,blackwood=0x402634,mint=0x72dbbc;
constexpr Color white=0xfff2d1,ember=0xffff8136,petal=0xffb794;
struct LanternPlay {
    Mesh& m;
    int sea,leaf;
    float t;
    bool litUp;
    Stream rng;
    LanternPlay(Mesh& mesh,const Game& g,int page):
        m(mesh),sea(g.land()),leaf(page),
        t(g.save.trip.steady?1.43f:g.worldTime+(g.viewingWish()?g.modeTime:0.f)+.37f*page),
        litUp(g.viewingWish()||g.log().request==page+2),rng{19235u+unsigned(sea)*27+unsigned(leaf)}{}

    void wick(V3 a,float scale,Color glow=light){
        m.rod(a-Y*(.24f*scale),a+Y*(.21f*scale),.166f*scale,.149f*scale,glow,6);
        for(float s:{-1.f,1.f}){
            auto h=a+Y*(s*.22f*scale);
            m.rod(h,h+Y*(.07f*s*scale),.211f*scale,.138f*scale,bronze,6);
        }
        m.rod(a-Y*(.27f*scale),a-Y*(.45f*scale),.038f*scale,.076f*scale,cherry,4);
    }
    void cloud(V3 a,float size,Color col){
        for(int n=0;n<5;n++){
            float f=std::fmod(t*.42f+n*.2f,1.f),w=.064f+.08f*f;
            V3 q=a+V3{.24f*std::sin(f*4.7f+t*1.2f),f*1.72f,.16f*std::cos(f*4+t)}*size;
            gem(m,q,w*size*(1-f),.21f*size*(1-f),col,4);
        }
    }
    void platform(){
        Color c=litUp?leaf?0xffdaabff:0xff8df5c9:legend(sea).edge;
        m.rod({},{0,.105f,0},1.93f,1.82f,slate,12);
        m.rod({0,.106f,0},{0,.186f,0},1.85f,1.795f,bronze,12);
        m.rod({0,.187f,0},{0,.273f,0},1.79f,1.63f,mix(slate,legend(sea).floor,.44f),12);
        orbit(m,Y*.281f,X*1.62f,Z*1.62f,.072f,c,24,.16f,t*.075f);
        for(int i=0;i<6;i++){
            V3 q=ray(i*tau/6.f)*1.876f;
            gem(m,q+Y*.18f,.101f,.163f,c,4);
        }
        if(litUp)for(int i=0;i<13;i++){
            float k=std::fmod(t*.194f+i*.33f,1.f);
            V3 at=ray(t*.32f+i*5.4f)*(1.91f-.39f*k)+Y*(.2f+k*2.74f);
            gem(m,at,.037f,.124f*std::sin(k*3.14f),c,4);
        }
    }
    void boat(bool ferry){
        // Three strakes per side, a bent mast and three bellied panels.
        const V3 root=Y*(.6f+.062f*std::sin(t*1.34f));
        auto bow=[&](float k){return root+X*(2.11f*k)+Y*(.33f*k*k)-Z*k*.43f;};
        for(float s:{-1.f,1.f}){
            for(int i=-4;i<4;i++){
                float a=i*.25f,b=a+.25f;
                V3 p=bow(a),q=bow(b),d=Z*s*(.04f+.67f*(1-a*a)),h=Z*s*(.04f+.67f*(1-b*b));
                m.quad(p-Y*.28f,p+d+Y*.24f,q+h+Y*.24f,q-Y*.28f,i%2?wood:blackwood);
                m.quad(p+Y*.24f,q+Y*.24f,q+h+Y*.24f,p+d+Y*.24f,i%2?bronze:0x986139);
                m.rod(p+d+Y*.24f,q+h+Y*.24f,.057f,.057f,gilt,4);
                m.rod(p+d*.69f+Y*.07f,q+h*.69f+Y*.07f,.022f,.022f,ferry?mint:cherry,4);
            }
        }
        V3 foot=root-X*.22f,mast=foot+Y*3.1f;
        m.rod(foot,mast,.082f,.042f,blackwood,6);
        for(float s:{-1.f,1.f})rope(m,mast,bow(s)+Y*.26f,.21f,gilt,.019f);
        for(int i=0;i<3;i++){
            float a=i*.68f+.66f;
            V3 p=foot+Y*a;
            float width=1.34f-i*.214f;
            V3 l=p-X*(width*.82f),r=p+X*width;
            V3 belly=Z*(.22f+.05f*std::cos(t*2+i));
            V3 mid=Y*.34f+belly,high=Y*.656f;
            Color cloth=ferry?0x469eac:litUp?0xd54624:0xe8be86;
            m.quad(l,r,r+mid,l+mid,shade(cloth,.88f));
            m.quad(l+mid,r+mid,r+high,l+high,cloth);
            m.rod(l,r,.031f,.031f,bronze,4);
            for(float f:{.14f,.19f,.83f}){
                V3 a1=l+(r-l)*f;
                stripe(m,a1,a1+mid,X,.042f,pearl);
                stripe(m,a1+mid,a1+high,X,.042f,pearl);
            }
        }
        V3 v=mast+V3{.88f,-.12f,.23f*std::sin(t*2)};
        m.tri(mast,mast-Y*.27f,v,ferry?foam:cherry);
        wick(bow(1)+Y*.64f,.72f,litUp?light:ember);
        if(litUp)for(int i=0;i<3;i++)wick(bow(-.88f+i*.24f)+Y*.46f+Z*.49f,.44f);
    }
    void hoist(){
        V3 base=-X*.91f+Y*.3f,top=base+Y*2.91f,tip=top+X*2.64f-Y*.48f;
        m.box(base+Y*1.49f,{.31f,3.1f,.33f},wood);
        m.rod(top-X*.53f,tip,.136f,.093f,wood,6);
        m.rod(base+Y*.36f,tip-X*.52f,.123f,.085f,bronze,5);
        for(float k:{.36f,2.53f,2.89f})m.box(base+Y*k,{.46f,.124f,.46f},gilt);
        V3 block=tip-Y*(1.43f+.32f*std::cos(t*1.1f));
        m.rod(tip,block,.03f,.03f,gilt,4);
        m.rod(tip-Z*.15f,tip+Z*.15f,.214f,.214f,slate,10);
        for(int n=0;n<6;n++){
            V3 at=base+Z*.33f+Y*1.35f;
            float a=n*tau/6+t*.57f;
            m.rod(at,at+X*(.72f*std::sin(a))+Y*(.72f*std::cos(a)),.052f,.052f,gilt,5);
            if(!n)orbit(m,at,X*.68f,Y*.68f,.097f,bronze,20);
        }
        if(litUp){
            m.rod(block-Y*.36f,block,.63f,.61f,wood,7);
            for(int i=0;i<13;i++){
                V3 at=block+ray(i*2.41f)*std::sqrt(float(i))*.129f;
                m.rod(at,at+Y*(.062f+.086f*(i%4)),.132f,.134f,i%2?gilt:0xfff39139,7);
            }
        }else{
            m.box(block-Y*.34f,{.94f,.67f,.74f},wood);
            for(float s:{-1.f,1.f})m.box(block+X*(s*.31f)-Y*.34f,{.09f,.72f,.76f},bronze);
        }
        wick(top-X*.41f-Y*.36f,.87f,litUp?light:ember);
    }
    void branch(V3 a,float w,bool scarlet){
        // A hand-shaped silhouette, with separate polygon fans for the
        // leaves. The highest branch leans towards the open centreline.
        V3 mid=a+V3{-.54f,1.15f,.12f}*w,top=a+V3{.42f,2.42f,-.28f}*w;
        m.rod(a,mid,.33f*w,.216f*w,blackwood,7);m.rod(mid,top,.21f*w,.13f*w,wood,6);
        for(int i=0;i<8;i++){
            V3 b=mid+(top-mid)*(.14f+i*.106f),dir=ray(i*2.403f);
            V3 c=b+dir*w*(1.55f-.081f*i)+Y*w*(.21f+i*.083f);
            m.rod(b,c,w*.106f,w*.043f,wood,5);
            for(int j=0;j<5;j++){
                V3 pos=c+ray(j*2.44f)*w*(.35f+.16f*std::cos(t*.64f+i))+
                    Y*w*rng.between(-.02f,.32f);
                float size=w*rng.between(.4f,.76f);
                Color col=scarlet?(j%2?0xe55215:0xae201c):(j%2?0x659339:0x2c7854);
                if(j%4==0)col=scarlet?0xff9630:0xb5c34b;
                m.ball(pos,{size,size*.42f,size*.81f},col,5,2);
                if(j==1&&(i%3==0||litUp))wick(pos-Y*(.42f*w),w*.68f,litUp?light:ember);
            }
        }
    }
    void crane(V3 at,float a,float s){
        V3 u=ray(a)*s,v=cross(Y,u),h=Y*s;
        V3 head=at+u*.71f+h*.47f;
        m.tri(at+u*.52f,at,head,parchment);
        m.tri(head,head-h*.19f,head+u*.25f-h*.13f,ember);
        for(float side:{-1.f,1.f}){
            V3 edge=at+v*side*1.13f+h*(.51f+.51f*std::sin(t*3+a));
            m.tri(at+u*.45f,edge,at-u*.53f,side>0?white:parchment);
            m.tri(at-u*.51f,at-u*.91f+h*.29f,at+v*(side*.25f),petal);
        }
    }
    void trellis(){
        for(float side:{-1.f,1.f}){
            V3 q=X*side*1.25f;
            m.rod(q+Y*.24f,q+Y*2.93f,.179f,.124f,cherry,8);
            for(float k:{.42f,.64f,2.24f,2.62f})m.rod(q+Y*k,q+Y*(k+.09f),.208f,.198f,gilt,6);
            wick(q+Y*1.72f-X*side*.35f,.91f,litUp?light:ember);
        }
        m.box(Y*2.31f,{3.71f,.155f,.28f},cherry);
        for(int i=-4;i<4;i++){
            auto ridge=[&](int j){return X*(j*.51f)+Y*(2.81f+.024f*j*j);};
            m.rod(ridge(i),ridge(i+1),.21f,.21f,blackwood,6);
            m.rod(ridge(i)+Y*.19f,ridge(i+1)+Y*.19f,.058f,.058f,bronze,4);
        }
        rope(m,{-1.16f,2.2f,0},{1.16f,2.2f,0},.44f,gilt,.028f);
        for(int j=-2;j<=2;j++){
            V3 at=X*(j*.314f)+Y*(1.78f+.031f*j*j);
            m.quad(at-X*.073f,at+X*.073f,at+X*.098f-Y*.42f,at-X*.07f-Y*.44f,parchment);
        }
    }
    void petalled(V3 p,float w,Color c){
        for(int i=0;i<14;i++){
            float a=i*2.396f;
            V3 d=ray(a),v=cross(Y,d)*w*.23f;
            V3 mid=p+d*(w*.41f)+Y*(.16f*w);
            V3 end=p+d*(w*(.91f-.025f*i))+Y*w*(.26f+.049f*i+.04f*std::sin(t*.74f+i));
            m.tri(mid-v,p,end,shade(c,.76f));m.tri(p,mid+v,end,c);
            m.rod(mid-v,end,.02f*w,.006f*w,pearl,3);
        }
        gem(m,p+Y*.55f*w,w*.19f,w*.31f,light);
    }
    void bower(){
        m.rod(Y*.24f,Y*.52f,1.14f,1.38f,0x487958,10);
        m.rod(Y*.52f,Y*.53f,1.31f,1.31f,0x376467,10);
        for(int i=0;i<6;i++){
            V3 d=ray(i*tau/6.f),b=d*1.24f+Y*.55f;
            m.rod(b,b+Y*1.55f,.047f,.039f,bronze,4);
            b+=Y*1.55f;
            for(int j=1;j<=5;j++){
                float a=j*tau/20.f;
                V3 next=d*(1.24f*std::cos(a))+Y*(2.1f+1.39f*std::sin(a));
                m.rod(b,next,.043f,.042f,gilt,4);b=next;
            }
        }
        disk(m,Y*2.1f,1.28f,.09f,gilt,12);
        disk(m,Y*2.73f,1.15f,.046f,bronze,12);
        gem(m,Y*3.56f,.124f,.29f,light);
        petalled(Y*.58f,1.25f,litUp?0xfb777a:0x6ed4a0);
        if(litUp)for(int j=0;j<8;j++)petalled(ray(j*tau/8)*1.26f+Y*.44f,.38f,0xffbc96);
    }
    void tea(V3 base,float size,bool lamp){
        auto at=[&](float h){return base+Y*(h*size);};
        m.rod(base,at(.12f),.61f*size,.48f*size,0x35537c,12);
        m.rod(at(.1f),at(.36f),.48f*size,.83f*size,0x97bccf,12);
        m.rod(at(.36f),at(.95f),.83f*size,1.02f*size,0xcaf2fc,12);
        m.rod(at(.95f),at(1),1.04f*size,1.04f*size,gilt,16);
        disk(m,at(1.011f),.96f*size,.938f*size,lamp?0x4884a4:0x9b6141,16);
        for(int i=0;i<7;i++){
            float a=tau*i/7;
            V3 p=at(.32f)+ray(a)*.81f*size,q=at(.68f)+ray(a+.213f)*size,r=at(.97f)+ray(a-.08f)*1.08f*size;
            m.rod(p,q,.036f*size,.044f*size,bronze,4);m.rod(q,r,.04f*size,.019f*size,gilt,4);
        }
        if(lamp){
            m.rod(at(1),at(1.35f),.359f*size,.34f*size,pearl,7);
            gem(m,at(1.61f),.21f*size,.38f*size,light,6);
        }else if(litUp)cloud(at(1.03f),size,white);
    }
    void thaw(){
        V3 ring=Y*1.42f;
        for(int i=0;i<9;i++){
            V3 q=ray(tau*i/9.f)*1.39f+Y*.24f;
            float h=std::max(.3f,1.3f-q.z)*rng.between(.54f,1.12f);
            V3 a=q+Y*h+Z*.19f;
            m.rod(q,a,.356f,.2f,0x4787bc,5);
            m.rod(a,a+Y*(h*.43f),.207f,0,0xa3dced,5);
        }
        if(leaf){
            orbit(m,ring,X*1.34f,Y*1.34f,.07f,gilt,32);
            tea(Y*(.63f+.08f*std::sin(t*1.57f)),1.01f,true);
            if(litUp)for(int i=0;i<5;i++){
                V3 p=Y*(.78f+.19f*std::sin(t*1.61f+i*1.73f))+ray(t*.41f+tau*i/5)*1.51f;
                tea(p,.241f,true);
            }
        }else{
            tea(X*.72f+Y*.32f+Z*.186f,.735f,false);
            tea(-X*.69f+Y*.32f-Z*.26f,.617f,false);
            if(litUp)petalled(Y*.94f-Z*.83f,.89f,0x8ee8f3);
        }
    }
    void foundry(){
        for(float s:{-1.f,1.f}){
            m.rod(X*s*1.44f+Y*.27f,X*s*1.44f+Y*2.41f,.23f,.125f,iron,6);
            m.rod(X*s*1.44f+Y*1.6f,X*s*1.44f+Y*1.94f,.272f,.27f,bronze,6);
        }
        m.box(Y*2.37f,{3.47f,.189f,.39f},wood);
        if(!leaf){
            for(int i=0;i<6;i++){
                V3 p=ray(i*tau/6)*.57f;
                m.rod(p+Y*.28f,p+Y*.47f,.23f,.22f,coal,5);
                gem(m,p+Y*.62f,.142f,.24f+.063f*std::sin(t*6+i),ember,5);
            }
            m.rod(Y*.65f,Y*.94f,.68f,1.07f,iron,10);
            m.rod(Y*.94f,Y*1.47f,1.07f,1.18f,slate,10);
            m.rod(Y*1.46f,Y*1.57f,1.23f,1.2f,bronze,12);
            disk(m,Y*1.584f,1.1f,1.07f,litUp?parchment:0x90452b,12);
            orbit(m,Y*1.48f,X*1.19f,Y*.79f,.085f,gilt,12,0,0,tau*.5f);
            for(float s:{-1.f,1.f})if(litUp)cloud(Y*1.61f+X*(s*.47f),.72f,white);
            m.rod(X*.61f+Y*1.17f,X*1.57f+Y*2.37f,.061f,.079f,wood,5);
        }else{
            const V3 high=Y*2.37f;
            V3 up=unit(Y+X*(.138f*std::sin(t*(litUp?3.f:.7f))));
            auto at=[&](float drop){return high-up*drop;};
            m.rod(at(0),at(.24f),.1f,.17f,gilt,6);
            m.rod(at(.24f),at(.52f),.23f,.57f,bronze,10);
            m.rod(at(.52f),at(1.23f),.57f,.77f,0x907334,10);
            m.rod(at(1.23f),at(1.53f),.77f,.94f,bronze,10);
            for(float h:{.52f,.63f,1.2f,1.55f}){
                float r=.39f+.388f*h;
                m.rod(at(h),at(h+.068f),r,r,gilt,10);
            }
            gem(m,at(1.78f),.16f,.262f,litUp?light:gilt);
            for(int k=0;k<8;k++){
                V3 d=ray(tau*k/8);
                gem(m,at(.93f)+d*.68f,.112f,.179f,litUp?ember:gilt,4);
            }
            if(litUp){
                float phase=std::fmod(t,1.04f);
                disk(m,at(1.97f),.9f+.8f*phase,.048f*(1.1f-phase),light,28,.14f);
            }
        }
        V3 p=Y*2.49f-Z*.34f;
        orbit(m,p,X*.89f,Y*.89f,.157f,bronze,20);
        for(int j=0;j<12;j++){
            float a=tau*j/12+t*.34f;
            V3 d=X*std::sin(a)+Y*std::cos(a);
            m.rod(p+d*(j%2?.73f:0),p+d*.96f,.083f,.076f,gilt,4);
        }
        m.rod(p-Z*.14f,p+Z*.146f,.154f,.154f,ember,6);
    }
    void silk(){
        for(float s:{-1.f,1.f}){
            V3 foot=X*(1.49f*s)+Y*.27f;
            m.rod(foot,foot+Y*2.71f,.123f,.125f,wood,6);
            for(int j=0;j<5;j++){
                auto drape=[&](int i,float f){
                    float a=i*.2f;
                    float gather=f*f*.53f;
                    return foot-X*(s*(1.46f-.932f*std::sin(f*3.14159f*.86f)-gather)*a)+
                        Y*((1.f-f)*(2.68f-.57f*a)+.15f)+Z*(i%2?.127f:.01f);
                };
                for(int k=0;k<9;k++){
                    float a=k/9.f,b=(k+1)/9.f;
                    m.quad(drape(j,a),drape(j,b),drape(j+1,b),drape(j+1,a),k==8?gilt:j%2?0xe14266:0x7c2248);
                }
            }
            wick(foot+Y*1.15f+Z*.28f,.76f,litUp?0xffffb68e:0xffde588e);
        }
        m.box(Y*3.01f,{3.61f,.17f,.34f},blackwood);
        for(int j=-4;j<=4;j++){
            V3 q=Y*2.312f+X*(.335f*j)+Z*.21f;
            wick(q,.431f,j%2?0xfff18867:0xffffba84);
        }
        if(leaf){
            V3 face=Y*(1.41f+.087f*std::sin(t*2))+Z*.27f;
            m.ball(face,{.61f,.76f,.42f},pearl,9,6);
            for(float s:{-1.f,1.f}){
                auto eye=face+X*(s*.23f)+Z*.379f;
                m.tri(eye-X*(s*.16f),eye+Y*.093f,eye+X*(s*.23f)+Y*.082f,blackwood);
                gem(m,eye+X*(s*.105f)-Y*.116f,.083f,.117f,cherry,4);
                m.rod(face+X*(s*.39f)+Y*.378f,face+X*(s*.55f)+Y*.89f,.2f,0,bronze,5);
            }
            m.ball(face+Z*.37f-Y*.29f,{.124f,.063f,.051f},cherry,5,2);
        }else{
            V3 pole=Y*1.69f+Z*.23f;
            m.rod(Y*.3f,pole,.038f,.035f,bronze,6);
            for(int j=0;j<16;j++){
                float a=tau*j/16+t*.31f;
                V3 l=pole+ray(a)*1.14f-Y*.45f,r=pole+ray(a+tau/16)*1.14f-Y*.45f;
                m.tri(pole,l,r,j%2?0xcd2952:0x871534);
                m.rod(pole,l,.024f,.031f,gilt,4);
            }
            if(litUp)for(int i=-3;i<=3;i++)wick({i*.34f,.56f,1.21f-.044f*i*i},.49f);
        }
    }
    void astrolabe(){
        V3 sun=Y*1.83f;
        m.rod(Y*.26f,Y*.715f,.74f,.412f,slate,8);
        m.rod(Y*.613f,sun,.18f,.116f,bronze,6);
        m.ball(sun,{.36f,.36f,.36f},litUp?light:0xffcca5ff,11,6);
        for(int i=0;i<4;i++){
            V3 s=ray(i*1.94f+t*(.21f+i*.095f));
            V3 u=cross(Y,s),v=unit(Y*(i+1.f)+s*(2.2f-i));
            float a=t*(i%2?.58f:-.55f)+i,r=.73f+i*.356f;
            orbit(m,sun,u*r,v*r,.092f,i%2?gilt:0x9e80c3,32);
            orbit(m,sun,u*(r+.087f),v*(r+.087f),.044f,litUp?0xffd1afff:gilt,24,.72f);
            gem(m,sun+(u*std::sin(a)+v*std::cos(a))*r,.166f,.226f,i%2?0xff86f5ff:light,6);
        }
        if(leaf){
            V3 p=sun+Z*.6f;
            m.rod(p,p+V3{.59f,.814f,.45f},.24f,.39f,bronze,7);
            m.rod(p+V3{.59f,.814f,.45f},p+V3{.6f,.825f,.46f},.37f,.364f,foam,7);
        }else{
            V3 tip=sun+Y*1.66f;
            for(int i=0;i<8;i++){
                float a=i*tau/8;
                m.tri(tip+X*.124f,tip-X*.124f+Y*.08f,(X*std::sin(a)+Y*std::cos(a))*(i%2?.34f:.62f)+tip,light);
            }
        }
    }
    void watchfire(){
        if(!leaf){
            m.rod(Y*.27f,Y*2.38f,.643f,.381f,0x96917e,8);
            m.rod(Y*2.29f,Y*2.41f,.73f,.77f,bronze,10);
            m.rod(Y*2.42f,Y*3.04f,.43f,.42f,litUp?light:0xff64cfce,8);
            for(int i=0;i<6;i++){
                V3 v=ray(tau*i/6)*.441f;
                m.rod(v+Y*2.42f,v+Y*3.04f,.05f,.045f,coal,4);
                gem(m,v*1.18f+Y*.26f*(i+3.f),.105f,.234f,iron,4);
            }
            m.rod(Y*3.04f,Y*3.54f,.72f,.114f,0x813527,8);
            if(litUp){
                V3 d=ray(t*.91f),a=Y*2.73f+d*.572f,crossbar=cross(Y,d)*.462f;
                m.tri(a,a+d*1.93f+crossbar,a+d*1.93f-crossbar,0xffe7a767);
            }
        }else{
            V3 lamp=Y*(1.59f+.122f*std::sin(t*1.739f));
            wick(lamp,2.38f,litUp?light:foam);
            for(int i=0;i<7;i++){
                V3 d=ray(i*tau/7+t*.18f);
                m.rod(lamp+d*.55f-Y*.6f,lamp+d*.48f+Y*.58f,.056f,.048f,bronze,5);
            }
            orbit(m,lamp+Y*.578f,X*.32f,Y*.48f,.074f,gilt,14);
        }
        for(float side:{-1.f,1.f})for(int j=0;j<5;j++){
            V3 a=Z*(j*.519f-1.05f)+X*side*1.26f+Y*.275f;
            V3 b=a+V3{side*.41f,.82f+.356f*j,.087f};
            V3 c=b+V3{side*(-.48f-.128f*j),.59f+.15f*j,-.218f};
            m.rod(a,b,.247f,.169f,0x6e858e,5);
            m.rod(b,c,.185f,0,0xb5bdba,5);
            gem(m,b,.088f,.127f,foam,5);
        }
    }
    void draw(V3 p,float scale){
        auto begin=m.faces.size();
        platform();
        switch(sea){
        case 1:if(leaf)hoist();else boat(false);break;
        case 2:
            if(leaf)trellis();else branch(Y*.25f,1.f,true);
            for(int j=0;j<(litUp?(leaf?6:3):1);j++){
                float a=j*1.93f+t*.84f;
                crane(ray(a)*(leaf?1.62f:2.45f)+Y*(1.3f+.47f*std::cos(a*1.23f)),a+1.57f,leaf?.46f:.57f);
            }break;
        case 3:if(leaf){branch(Y*.27f,.82f,false);petalled(Y*.4f+Z*.8f,1.04f,0xe69bb4);}else bower();break;
        case 4:thaw();break;
        case 5:foundry();break;
        case 6:silk();break;
        case 7:astrolabe();break;
        case 8:watchfire();break;
        }
        float a=(leaf?-1.f:1.f)*.156f;
        V3 x={std::cos(a),0,-std::sin(a)},z={std::sin(a),0,std::cos(a)};
        auto transform=[&](V3 v){return p+(x*v.x+Y*v.y+z*v.z)*scale;};
        for(size_t i=begin;i<m.faces.size();i++){
            auto& f=m.faces[i];
            f.a=transform(f.a);f.b=transform(f.b);f.c=transform(f.c);
        }
    }
};
}
void harbourPictures(Mesh& m,const Game& g){
    if(g.echo.mail||g.run.site>=0)return;
    for(int i=0;i<2;i++){
        V3 p=pictureOrigin(g.land(),i);
        if(g.viewingWish()&&i!=g.run.pavilion)continue;
        V3 d=g.hero.p-p;
        // Fold the paper scenery near the hero and along the line of sight.
        float side=std::abs(d.x);
        float k=g.viewingWish()?1.f:ease((std::sqrt(d.x*d.x+d.z*d.z)-1.25f)*.429f);
        if(!g.viewingWish()&&d.z<0)k*=std::max(ease((side-.53f)*.47f),ease((-d.z-3.7f)*.48f));
        if(k>.001f)LanternPlay(m,g,i).draw(p,k);
    }
}
}
