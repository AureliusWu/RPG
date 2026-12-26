#include "ArchArt.h"
namespace tide::arch {
namespace {
struct Beast {
    Mesh& m;
    const Fighter& f;
    float tick,pace,reach,hunch,swing,lift,rise,fold=0;
    Color shell,rim,heart,cloth;
    Beast(Mesh& data,const Fighter& foe,float time):m(data),f(foe),tick(time){
        float beat=std::sin(time*3);
        float a=foe.pct();
        bool cast=foe.state==Act::Windup,attack=foe.state==Act::Attack;
        pace=std::sin(tick*9)*foe.moving;
        hunch=cast?ease(a)*.34f:foe.state==Act::Stun?.6f:0;
        reach=attack?std::sin(std::min(1.f,a*1.72f)*3.14159f):0;
        swing=cast?-.73f*ease(a):attack?1.2f*ease(a*3.f)-.7f*ease(a):0;
        lift=cast?ease(a)*.97f:attack?1.f-ease(a*3.9f):0;
        rise=.073f*beat+.1f*std::abs(pace)-hunch;
        auto& pal=legend(f.aspect);
        shell=mix(pal.water,pal.floor,.47f);
        rim=mix(pal.edge,pearl,.22f);
        heart=f.phase>=3?0xffff4c22:lit(pal.light);
        cloth=mix(pal.floor,f.phase>1?0xcf2432:0x2e3042,.59f);
    }
    void stag(){
        V3 chest=Y*(1.96f+rise)-Z*.56f;
        V3 rump=Y*(1.82f+rise)+Z*1.03f;
        V3 nape=chest+Y*(.87f-hunch)-Z*.67f;
        V3 face=nape-Z*(.71f+reach*.63f)-Y*(hunch*1.4f+.04f);
        m.rod(rump,chest,.68f,.88f,0x8ba58c,9);
        m.ball(chest,{.92f,.9f,1},0xece4bb,9,4);
        m.ball(rump,{.68f,.74f,.79f},0xc6d598,7,4);
        m.rod(chest,nape,.78f,.43f,pearl,7);
        m.rod(nape,face,.52f,.42f,0xebe4d0,7);
        m.rod(face,face-Z*.54f-Y*.49f,.41f,.19f,0xeed9aa,6);
        m.rod(face-Z*.53f-Y*.47f,face-Z*.62f-Y*.49f,.17f,.14f,deep,6);
        for(float s:{-1.f,1.f}){
            for(float t:{-1.f,1.f}){
                float gait=s*t*pace;
                V3 shoulder=(t<0?chest:rump)+X*(s*.48f);
                V3 knee=shoulder+Z*(gait*.41f+t*.25f)+Y*(-.74f+.18f*std::max(0.f,gait));
                V3 ankle={s*.63f,.18f+std::max(0.f,gait)*.41f,shoulder.z+gait*.87f};
                m.rod(shoulder,knee,.34f,.21f,t<0?pearl:0xa5ba91,7);
                m.rod(knee,ankle,.17f,.108f,0x648976,6);
                m.rod(ankle,ankle-Y*.17f-Z*.12f,.144f,.184f,bronze,5);
                m.rod(knee,knee+Y*.18f,.226f,.21f,gilt,6);
            }
            gem(m,face+X*s*.35f-Z*.18f,.11f,.16f,heart,4,X*s);
            m.rod(face+X*s*.22f,face+X*s*.89f+Y*.33f+Z*.4f,.19f,0,pearl,5);
            V3 base=face+X*s*.27f+Y*.29f;
            for(int j=0;j<5;j++){
                V3 tip=base+V3{s*(j>2?.26f:.46f),.28f+.18f*std::cos(j*1.6f),.34f};
                m.rod(base,tip,.19f-.031f*j,.16f-.03f*j,0xad7232,6);
                V3 branch=tip+V3{.21f*s,.55f+.12f*std::sin(j*4.f+tick),-.34f};
                m.rod(tip,branch,.096f,0,gilt,5);
                for(float k:{-1.f,1.f})m.rod(branch-Y*.19f,branch+X*k*.31f,.1f,0,0x76cb52,4);
                gem(m,tip+Y*.087f,.11f,.19f,heart,5);
                base=tip;
            }
            for(int j=0;j<8;j++){
                V3 a=chest+V3{s*.64f,.4f,j*.24f};
                m.rod(a,a+V3{s*(.72f-j*.04f),.5f+.12f*std::sin(tick*3+j),.71f},.28f,0,j%2?0x408358:0x8bb846,5);
            }
        }
        gem(m,face-Y*.06f-Z*.41f,.13f,.34f,heart);
    }
    void machine(bool molten){
        V3 trunk={0,1.94f+rise,-reach*.26f};
        V3 head=trunk+Y*.96f-Z*.18f;
        Color steel=molten?0x493443:0x275264;
        m.rod(trunk-Y*.87f,trunk+Y*.57f,.77f,1.22f,steel,10);
        for(int i=0;i<4;i++)m.rod(trunk-Y*(.71f-i*.31f),trunk-Y*(.59f-i*.31f),.91f+.094f*i,.92f+.1f*i,i%2?bronze:rim,9);
        m.ball(head,{.77f,.82f,.68f},molten?0x6d5141:0xb48641,9,5);
        m.rod(head-Z*.44f,head-Z*.77f,.58f,.49f,deep,10);
        m.rod(head-Z*.78f,head-Z*.809f,.42f,.42f,heart,10);
        for(int n=-2;n<=2;n++){
            m.rod(head-Z*.83f+X*(n*.14f)-Y*.44f,head-Z*.83f+X*(n*.14f)+Y*.44f,.037f,.036f,bronze,4);
        }
        for(float s:{-1.f,1.f}){
            V3 hip=trunk+X*(s*.45f)-Y*.58f;
            V3 knee=hip+V3{.24f*s,-.61f,pace*s*.42f-.16f};
            V3 boot={s*.69f,.24f+.17f*std::max(0.f,s*pace),s*pace*.77f+.23f};
            m.rod(hip,knee,.38f,.31f,steel,7);m.rod(knee,boot,.38f,.46f,bronze,6);
            m.box(boot-Z*.12f,{.92f,.49f,1.07f},steel,.14f*s);
            V3 shoulder=trunk+X*s*1.18f+Y*.57f;
            V3 elbow=shoulder+V3{s*.46f,-.41f+lift*.52f,.3f-reach*.85f};
            V3 palm=elbow+V3{s*.18f+swing*.32f,-.76f+lift*1.97f,-.79f-reach*.86f};
            m.ball(shoulder,{.69f,.66f,.78f},rim,8,4);
            m.rod(shoulder,elbow,.47f,.36f,steel,7);
            m.rod(elbow,palm,.48f,.61f,molten?0x71382c:0x5b7e7b,8);
            for(int n=0;n<3;n++){
                V3 a=elbow+(palm-elbow)*(.34f*n);
                m.rod(a,a+(palm-elbow)*.12f,.54f+.05f*n,.56f+.05f*n,n==1?heart:rim,7);
            }
            m.ball(palm,{.59f,.64f,.53f},steel,7,4);
            if(molten){
                m.box(palm-Z*.44f,{1.27f,1.18f,.69f},steel,.16f*s);
                for(int n=-1;n<=1;n++)m.box(palm+X*(.36f*n)-Z*.81f,{.19f,.78f,.09f},heart);
                V3 stack=shoulder+Z*.47f+Y*1.46f;
                m.rod(shoulder+Z*.3f,stack,.35f,.26f,steel,8);
                m.rod(stack,stack+Y*(.39f+.22f*std::sin(tick*8+s)),.27f,0,fire,6);
            }else if(s<0){
                V3 vector=unit(V3{-.41f+.32f*swing,.95f-.76f*reach,-.77f});
                V3 hook=palm+vector*(1.94f+.5f*reach);
                V3 sideDir=unit(cross(Z,vector));
                m.rod(palm-vector*.61f,hook,.115f,.168f,bronze,7);
                for(float k:{-1.f,1.f}){
                    V3 tip=hook+sideDir*.97f*k-vector*.55f;
                    m.rod(hook,tip,.19f,.119f,steel,6);
                    m.rod(tip,tip-vector*.51f,.22f,0,gilt,5);
                }
                gem(m,hook,.16f,.37f,heart,5,vector);
            }else{
                for(int n=0;n<5;n++){
                    V3 a=palm+V3{.25f*std::sin(tick*4)*n*.34f,-.23f*n,.12f*n};
                    orbit(m,a,X*.16f,Y*.19f,.061f,rim,10);
                }
            }
        }
        gem(m,trunk-Z*1.12f,.24f,.38f,heart,6);
    }
    void dragon(){
        V3 prev{};
        for(int j=16;j>=0;--j){
            float u=j/16.f,waveA=tick*2.4f-u*7.2f;
            float w=(.89f-u*.69f);
            V3 vertebra={std::sin(waveA)*(.37f+1.83f*u),2.48f+rise+.48f*std::sin(waveA+1.45f)-1.88f*u,-1+u*6.3f-reach*(1.29f-u)};
            if(j<16)m.rod(prev,vertebra,w*.94f,w,0x173b4b,8);
            m.ball(vertebra,V3{1.08f,1.09f,1.16f}*w,j%2?0x365b68:0x193044,7,3);
            m.rod(vertebra+Y*.75f*w,vertebra+Y*1.85f*w+Z*w,.21f*w,0,j%3?heart:pearl,5);
            for(float s:{-1.f,1.f}){
                V3 fin=vertebra+X*w*.78f*s;
                m.rod(fin,fin+Z*w*1.28f+X*s*w*.78f+Y*.45f*w,.25f*w,0,j%3?rim:heart,5);
            }
            prev=vertebra;
        }
        V3 head=prev-Y*.36f;
        m.ball(head,{1.05f,.79f,1.1f},0x405564,10,5);
        V3 snout=head-Z*1.33f;
        V3 lower=head+V3{0,-.49f-.57f*lift-.21f*reach,-1.39f};
        m.rod(head,snout,.69f,.48f,0xd6c4a6,7);
        m.rod(head-Y*.38f,lower,.52f,.37f,0x54434b,7);
        m.rod(head-Y*.19f,snout-Y*.35f,.41f,.26f,heart,8);
        for(float s:{-1.f,1.f}){
            V3 temple=head+X*s*.79f+Y*.46f;
            V3 horn=temple+V3{.74f*s,.65f,.57f};
            m.rod(temple,horn,.31f,.18f,pearl,6);
            m.rod(horn,horn+V3{.21f*s,.57f,.79f},.18f,0,gilt,5);
            m.rod(head+X*s*.53f-Z*.88f,temple,.08f,.14f,heart,6);
            for(int j=0;j<4;j++){
                V3 fang=snout+X*s*.36f+Z*(.21f*j)-Y*.17f;
                m.rod(fang,fang-Y*(j==0?.48f:.34f),.12f,0,pearl,5);
            }
            V3 hair=snout+X*s*.36f;
            for(int j=0;j<8;j++){
                V3 tip=hair+V3{.31f*s,.2f*std::cos(j*.7f+tick*3),.102f*j};
                m.rod(hair,tip,.053f-j*.005f,.05f-j*.005f,heart,4);
                hair=tip;
            }
            for(int j=0;j<3;++j){
                V3 claw=head+X*s*(1.4f+.22f*j)-Y*1.14f+Z*.42f;
                m.rod(head+Z*.42f,claw,.25f,.13f,shell,5);
                m.rod(claw,claw-Z*.52f-Y*.53f,.15f,0,gilt,5);
            }
        }
    }
    void silk(){
        const bool moth=f.aspect==2,actor=f.aspect==6;
        V3 chest=Y*(2.33f+rise)-Z*.42f*reach;
        V3 face=chest+Y*.69f-Z*.18f;
        m.rod(chest-Y*1.1f,chest,.4f,.56f,cloth,7);
        for(int j=0;j<14;j++){
            V3 a=ray(j*tau/14),b=ray((j+1)*tau/14);
            V3 tip=chest+a*(1.15f+.34f*lift)-Y*(1.92f+.22f*std::sin(j+3*tick));
            m.tri(chest+a*.37f,chest+b*.37f,tip,j%2?cloth:shell);
            m.tri(chest+b*.37f,chest+b*1.04f-Y*1.91f,tip,mix(cloth,rim,.21f));
            if(j%2==0)m.rod(chest+a*.37f,tip,.024f,.016f,rim,4);
        }
        m.ball(face,{.47f,.59f,.46f},actor?0xf0dfc1:deep,8,4);
        m.rod(face+Y*.26f,face+Y*.56f,.56f,.42f,rim,9);
        for(float s:{-1.f,1.f}){
            V3 d=X*s;
            V3 shoulder=chest+d*.52f;
            V3 hand=chest+d*1.5f+Y*(.21f+lift*.93f+s*swing*.6f)-Z*(.75f+reach*.85f);
            m.rod(shoulder,hand,.26f,.19f,cloth,6);
            m.rod(hand,hand-Y*.7f+Z*.42f,.27f,0,rim,5);
            gem(m,hand,.16f,.36f,heart,4);
            m.rod(face-Z*.46f+d*.061f,face-Z*.38f+d*.33f+Y*.11f,.047f,.07f,actor?0x941424:heart,5);
            m.rod(face+d*.29f+Y*.36f,face+d*.74f+Y*1.02f,.14f,.025f,gilt,6);
            if(moth){
                float flap=.71f*std::sin(tick*3.85f)+lift*.63f;
                V3 axis=d*std::cos(flap)+Z*std::sin(flap);
                V3 root=chest+Z*.29f;
                for(int j=0;j<9;j++){
                    float k=j/8.f;
                    V3 tip=root+axis*((3.35f+.45f*std::sin(k*7.1f)-1.16f*k)*(1-.32f*fold))+Y*(2.39f-4.16f*k);
                    V3 notch=tip-axis*.54f-Y*.34f;
                    V3 vein=root+(tip-root)*.68f;
                    m.tri(root,tip,notch,j%2?0xd93425:0xe48322);
                    m.tri(vein,tip,tip+Y*.28f,j%2?0xffc13d:0xf2833a);
                    m.rod(root,tip,.067f,.026f,j%3?bronze:heart,5);
                    gem(m,vein,.12f,.23f,j%2?heart:deep,4,unit(tip-root));
                }
                orbit(m,root+axis*1.84f+Y*.86f-Z*.16f,axis*.47f,Y*.62f,.11f,heart,12);
            }else if(actor){
                V3 pole=shoulder+d*.61f+Z*.46f+X*(fold*1.55f);
                m.rod(shoulder,pole+Y*2.3f,.045f,.03f,bronze,4);
                m.rod(pole+Y*2.3f,hand,.018f,.012f,heart,4);
            }
        }
        if(actor){
            V3 top=chest+Y*(2.61f-.38f*fold)+Z*(.43f+.52f*fold)+X*(fold*1.73f);
            for(int j=0;j<18;++j){
                auto end=[&](int k){return top+ray(k*tau/18+tick*.19f)*(2.58f-1.44f*fold)-Y*(.91f+.72f*fold+.14f*std::sin(k*1.4f));};
                V3 b=end(j+1);
                if(j%2==0)b=b+(end(j)-b)*fold*.79f;
                m.tri(top,end(j),b,j%2?0x892149:0xce344f);
                m.rod(top,end(j),.061f,.027f,rim,4);
                if(j%2==1)gem(m,end(j)-Y*.29f,.075f,.31f,heart,5);
            }
            for(float k:{-1.f,1.f}){
                V3 mask=face+X*k*1.9f+Y*(.45f+.31f*std::sin(k+tick*3));
                m.ball(mask,{.4f,.55f,.33f},pearl,7,3);
                for(float x:{-1.f,1.f})gem(m,mask+X*x*.17f-Z*.31f,.071f,.13f,0xb7002d);
            }
        }else if(!moth)skyDisk(m,chest+Z*.23f,2.18f-.65f*fold,tick*.62f,heart);
    }
    void twins(){
        // Two porcelain figures share a hit point pool. The following blade
        // is preceded by a matching crosswise telegraph on the ground.
        for(float k:{-1.f,1.f}){
            float lag=k>0?.18f:0.f;
            auto begin=m.faces.size();
            Pose pose={Kind::Guard,f.state,std::max(0.f,f.pct()-lag),f.moving,tick+lag,
                k>0?1:f.variant,1,0};
            knight(m,pose);
            V3 root=X*k*(.73f+lift*.53f)+Z*(k*.22f+std::sin(tick*2)*.23f)+Y*(.06f+.079f*std::sin(tick*3+k));
            for(auto j=begin;j<m.faces.size();j++){
                auto& face=m.faces[j];
                for(auto q:{&face.a,&face.b,&face.c})*q=*q*1.38f+root;
                face.color=mix(face.color,k>0?0x9ef9ff:0x255aa5,.49f);
            }
            for(int j=0;j<6;j++){
                V3 v=ray(tick*1.1f*k+j*tau/6)*.79f;
                gem(m,root+Y*2.51f+v,.12f,.47f,j%2?heart:pearl);
            }
        }
    }
    void build(){
        switch(f.aspect){
        case 1:machine(false);break;
        case 2:case 6:case 7:silk();break;
        case 3:stag();break;
        case 4:twins();break;
        case 5:machine(true);break;
        case 8:dragon();break;
        default:break;
        }
    }
};
}
void portrait(Mesh& mesh,const Fighter& foe,float t,float fold){
    Beast draw(mesh,foe,t);
    draw.fold=fold;draw.build();
}
}
