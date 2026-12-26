#include "Shipyard.h"

namespace tide::yard {
namespace {
constexpr Color basalt=0x172637,ink=0x242037,amber=0xeab561;
void pillar(Mesh& m,V3 p,float h,const Swatch& c,float w){
    m.rod(p-Y*2.68f,p+Y*h,w*.95f,w*.74f,c.base,8);
    for(float k:{0.f,.84f,.94f})
        m.rod(p+Y*(k*h),p+Y*(k*h+.18f),w*1.11f,w*1.05f,c.trim,8);
    for(int i=0;i<6;i++){
        V3 v=ray(i*tau/6),q=p+v*(w*.825f)+Y*(h*.69f);
        m.rod(q-v*(w*.06f),q+v*(w*.038f),w*.159f,w*.126f,c.burn,5);
    }
}
void pleated(Mesh& m,V3 origin,V3 u,V3 v,float width,float depth,Color cloth,bool flag){
    V3 normal=unit(cross(u,v));
    for(int i=0;i<7;i++){
        float x=width*(i/7.f-.5f);
        V3 top=origin+u*x,rt=top+u*(width/7.f);
        V3 a=top+normal*(i%2?.094f:-.062f),b=rt+normal*(i%2?-.062f:.094f);
        float len=flag?depth*(.83f+.12f*std::sin(i*.928f)):.91f*depth;
        V3 dx=v*len+u*(flag?.14f:0);
        Color colour=i==0||i==6?shade(cloth,1.41f):i%2?cloth:shade(cloth,.83f);
        m.quad(a,b,b+dx,a+dx,colour);
        m.tri(a+dx,b+dx,(a+b)*.5f+dx+v*(i%2?.21f:.33f),i%2?amber:colour);
    }
}
void fanRoof(Mesh& m,V3 base,const Swatch& c,float r,float h){
    // Arched eaves with a raised rim, shaped in three courses.
    for(int j=0;j<8;++j){
        V3 l=ray((j+.5f)*tau/8)*r,v=ray((j+1.5f)*tau/8)*r;
        V3 p=base+l,q=base+v,f=base+l*.46f+Y*h*.32f,g=base+v*.46f+Y*h*.32f;
        m.quad(p-Y*.14f,q-Y*.14f,q,p,c.trim);
        m.quad(p,q,g,f,j%2?c.cloth:shade(c.cloth,.84f));
        m.tri(f,g,base+Y*h,j%2?c.deck:c.cloth);
        m.rod(p,f,.06f,.037f,c.trim,4);
    }
    gem(m,base+Y*(h+.13f),.121f,.4f,c.burn,5);
}
void clockCase(Mesh& m,V3 p,float a,const Swatch& c,float k,bool inverted){
    V3 out=ray(a),across=cross(Y,out),up=inverted?-Y:Y;
    m.rod(p-out*.38f,p,1.86f*k,1.83f*k,c.trim,16);
    m.rod(p,p+out*.079f,1.67f*k,1.67f*k,basalt,18);
    V3 q=p+out*.12f;
    orbit(m,q,across*1.31f*k,up*1.31f*k,.048f,c.burn,24,.087f);
    for(int i=0;i<12;i++){
        float angle=i*tau/12;
        V3 d=across*std::sin(angle)+up*std::cos(angle),right=cross(out,d);
        V3 end=q+d*(1.57f*k);
        m.tri(end-right*(.083f*k),end+right*(.083f*k),end-d*((i%3?.376f:.862f)*k),i%3?c.trim:c.burn);
    }
    m.rod(q+out*.023f,q+(up*.96f+across*.44f)*k+out*.07f,.081f,.036f,c.trim,5);
    m.rod(q+out*.032f,q+(up*.313f-across*.79f)*k+out*.12f,.096f,.049f,c.burn,5);
    gem(m,q+out*.109f,.139f,.141f,pearl,7,out);
    for(int i=0;i<3;++i){
        float width=k*(.552f+.168f*i);
        m.rod(p+up*(k*(1.62f+.29f*i)),p+up*(k*(1.9f+.29f*i)),width,width*.83f,i==1?c.cloth:c.trim,7);
    }
}
void archway(Mesh& m,V3 p,V3 u,float w,float h,const Swatch& c){
    V3 top=p+Y*h;
    for(float s:{-1.f,1.f}){
        V3 a=p+u*(w*s);
        pillar(m,a,h,c,.28f);
        m.rod(a+Y*h,top+u*(.55f*w*s)+Y*.91f,.18f,.27f,c.trim,6);
        m.rod(top+u*(.55f*w*s)+Y*.91f,top+Y*1.19f,.27f,.162f,c.trim,6);
        gem(m,a+Y*(h+.041f),.21f,.611f,c.burn,6);
    }
    gem(m,top+Y*1.24f,.262f,.42f,c.burn,6);
}
void pipeBank(Mesh& m,V3 base,V3 axis,const Swatch& c,float scale,int n){
    for(int i=0;i<n;i++){
        float h=(2.87f+2.f*std::abs(std::sin(i*1.14f)))*scale;
        V3 p=base+axis*((i-(n-1)*.5f)*.653f);
        m.rod(p-Y*2.46f,p+Y*h,.319f,.265f,i%2?c.base:c.deck,7);
        m.rod(p+Y*(h-.77f),p+Y*(h+.26f),.303f,.305f,c.trim,7);
        m.rod(p+Y*(h+.26f),p+Y*(h+.279f),.237f,.238f,basalt,7);
        m.box(p+Y*(h-.37f)+Z*.251f,{.197f,.263f,.084f},ink);
        m.box(p+Y*(h-.44f)+Z*.289f,{.196f,.081f,.047f},c.burn);
    }
}
void mirrorGate(Mesh& m,V3 p,V3 d,const Swatch& c,float tilt){
    V3 right=cross(Y,d);
    for(int i=0;i<5;i++){
        V3 root=p+right*((i-2)*.86f)+d*(.31f*std::abs(i-2.f));
        float h=2.77f+1.45f*std::sin(i*.86f);
        V3 q=root+Y*h+right*(-.38f*float(i-2))+d*tilt;
        V3 pos=root+Y*(h*.4f);
        gem(m,pos,.806f,h*.89f,i%2?c.cloth:0x4589ad,4,unit(q-root));
        m.tri(q,pos+right*.54f+d*.52f,pos+d*.34f-Y*1.26f,i%2?0x8cc6de:0x95d7f9);
        m.rod(q,pos+right*.54f+d*.52f,.038f,.065f,c.burn,4);
    }
}
void quarter(Mesh& m,const Berth& b,int id,const Swatch& c,int index,float side){
    float r=b.size();
    V3 p=b.pos(),in=-X*side,d=unit(in*.72f+Z);
    V3 at=p+X*(side*(r+1.81f))-Z*(r*.716f);
    float h=3.69f+.33f*((index+id)%3);
    switch(id){
    case 5:{
        // Clock faces hang below their stone supports.
        V3 head=at+Y*(h+1.29f);
        m.rod(head,head-Y*1.4f,2.48f,1.23f,c.base,8);
        m.rod(head,head+Y*.24f,2.61f,2.56f,c.trim,8);
        clockCase(m,at+Y*(h-.91f)+d*.84f,std::atan2(d.x,d.z),c,1.01f,true);
        for(float s:{1.f,-1.f}){
            V3 cord=head+cross(Y,d)*(s*1.69f);
            rope(m,cord,cord-Z*1.39f-Y*5.99f,.37f,bronze,.068f,5);
            m.rod(cord-Y*3.76f,cord-Y*3.48f,.22f,.176f,c.burn,6);
        }
        m.rod(head-Y*1.3f,head-Y*6.9f,1.37f,.18f,c.cloth,7);
        break;}
    case 6:{
        archway(m,at,Z,2.47f,h,c);
        for(int j=-1;j<=1;++j){
            V3 seat=at+Z*(1.29f*j);
            m.box(seat+Y*.66f,{1.931f,3.87f,1.41f},c.base);
            V3 top=seat+Y*(h+.09f+std::sin(j*1.78f)*.32f);
            m.rod(top,top-Y*1.42f,.519f,.723f,amber,9);
            m.rod(top-Y*1.43f,top-Y*1.52f,.764f,.753f,c.burn,9);
            gem(m,top-Y*1.71f,.15f,.29f,bronze);
        }
        break;}
    case 7:{
        pillar(m,at,h,c,1.26f);
        clockCase(m,at+d*.99f+Y*(h-.68f),std::atan2(d.x,d.z),c,1.24f,false);
        for(float s:{-1.f,1.f}){
            V3 v=at+Z*(s*2.86f);
            m.box(v,{1.41f,4.29f,1.39f},c.base);
            m.rod(v+Y*2.13f,v+Y*3.23f,.69f,.26f,c.cloth,6);
            gem(m,v+Y*3.36f,.147f,.49f,c.burn);
        }
        break;}
    case 8:{
        for(int i=-1;i<=2;i++){
            V3 v=at+Z*(i*1.63f);
            pillar(m,v,h*.59f,c,.53f);
            v+=Y*(h*.48f);
            for(float s:{1.f,-1.f}){
                V3 dx=X*(s*1.47f);
                V3 peak=v+Y*1.54f;
                m.quad(v+dx-Z*.86f,v+dx+Z*.86f,peak+Z*.86f,peak-Z*.86f,i%2?c.cloth:c.deck);
                m.rod(v+dx-Z*.86f,v+dx+Z*.86f,.092f,.083f,c.trim,5);
            }
            if(i%2)shrine(m,v+in*1.37f-Y*1.77f,c.burn,.74f);
        }
        break;}
    case 9:{
        V3 u=cross(Y,d);
        archway(m,at,u,2.46f,h,c);
        for(float s:{1.f,-1.f}){
            V3 edge=at+u*(1.38f*s)+Y*h;
            pleated(m,edge,u,-Y,1.86f,h*.94f,c.cloth,true);
            rope(m,edge,edge-u*(s*1.4f),.65f,gilt,.067f);
        }
        V3 mask=at+Y*(h*.58f)+d*.14f;
        m.ball(mask,{1.01f,1.14f,.83f},pearl,9,4);
        for(float s:{1.f,-1.f}){
            V3 eye=mask+d*.82f+u*(s*.357f);
            m.tri(eye-u*.28f+Y*.18f*s,eye+u*.28f-Y*.18f*s,eye-Y*.196f,ink);
            m.rod(mask+Y*.87f+u*(.661f*s),mask+Y*1.67f+u*(1.44f*s),.363f,.038f,c.trim,7);
        }
        gem(m,mask+d*.75f-Y*.416f,.16f,.22f,c.burn,5);
        break;}
    case 10:{
        V3 u=cross(Y,d);
        for(int n=0;n<3;n++){
            V3 level=at+Y*(n*1.33f+.28f);
            m.box(level,{2.67f,1.28f,2.99f},n==1?c.cloth:c.base);
            m.box(level+Y*.58f,{2.91f,.16f,3.26f},c.trim);
            for(int j=-1;j<=1;j++){
                V3 drawer=level+in*1.367f+Z*(j*.94f);
                m.box(drawer,{.118f,.251f,.73f},ink);
                if(j+n!=0)m.box(drawer+in*.068f,{.19f,.094f,.54f},c.burn);
            }
        }
        fanRoof(m,at+Y*3.69f,c,2.45f,1.24f);
        V3 mail=at+d*1.98f+Y*2.91f;
        m.quad(mail-u-Y*.72f,mail+u-Y*.72f,mail+u+Y*.72f,mail-u+Y*.72f,pearl);
        for(float s:{1.f,-1.f})m.rod(mail+u*s+Y*.72f+d*.047f,mail+d*.056f-Y*.28f,.035f,.024f,bronze,4);
        gem(m,mail+d*.099f-Y*.23f,.162f,.201f,0xb74728);
        break;}
    case 11:{
        pipeBank(m,at,Z,c,1.02f,7);
        rope(m,at-Z*2.66f+Y*4.62f,at+Z*2.61f+Y*4.8f,1.03f,c.trim,.084f);
        break;}
    case 12:{
        V3 along=Z*2.57f;
        for(float s:{1.f,-1.f})pillar(m,at+along*s,h*.68f,c,.391f);
        V3 top=at+Y*(h*.69f);
        m.box(top,{3.76f,.27f,6.38f},c.trim);
        for(int k=-3;k<=3;++k){
            V3 v=top+Z*(k*.92f);
            m.rod(v-X*1.93f,v+X*1.93f,.51f,.53f,k%2?c.cloth:c.deck,7);
        }
        for(int i=0;i<2;++i)shrine(m,at+in+Z*(i?1.72f:-1.72f),c.burn,1.09f);
        clockCase(m,top+d*1.45f+Y*.86f,std::atan2(d.x,d.z),c,.63f,false);
        break;}
    case 13:{
        V3 left=at-Z*2.57f;
        archway(m,at,Z,2.31f,h+.72f,c);
        greatBell(m,at+Y*(h+1.29f),1.96f,c.burn);
        pipeBank(m,left-X*side*.51f,in,c,.93f,4);
        pleated(m,at+Y*3+Z*2.69f,X,-Y,2.41f,3.83f,c.cloth,true);
        break;}
    case 14:mirrorGate(m,at,d,c,.45f);break;
    default:{
        ship(m,at+Z*.69f-Y*.13f,1.03f,.29f*side,c,true);
        archway(m,at-Z*2.33f,X,1.72f,h,c);
        for(int j=0;j<4;++j)shrine(m,at+in*1.12f+Z*(j*1.08f),c.burn,.64f);
        break;}
    }
}
void marble(Mesh& m,const Berth& b,const Swatch& c,int id,int index){
    // The inlay is deliberately quiet through the playable centre. Gilt
    // corners survive the wide boss camera without competing with warnings.
    float r=b.size();
    V3 p=b.pos()+Y*.049f;
    Color line=mix(c.trim,c.deck,.41f);
    Color sepia=mix(c.cloth,c.base,.46f);
    for(int quadrant=0;quadrant<4;++quadrant){
        V3 out=ray(tau*.25f*quadrant),u=cross(Y,out);
        V3 at=p+(out+u)*(r-.82f);
        V3 tip=at-(out+u)*2.87f;
        m.tri(at,at-out*3.91f,at-u*3.91f,sepia);
        band(m,at-out*3.91f,at-u*3.91f,.09f,line);
        for(float d:{.41f,.89f}){
            V3 corner=at-(out+u)*d;
            band(m,corner,corner-out*2.25f,.074f,line);
            band(m,corner,corner-u*2.25f,.074f,line);
        }
        V3 arc=unit(out+u),across=cross(Y,arc);
        m.tri(tip,tip+arc*1.24f+across*.44f,tip+arc*1.24f-across*.44f,line);
        if(b.boss()||b.refuge())for(int j=0;j<7;j++){
            V3 q=p+out*(r-.932f)+u*(3.46f+.53f*j);
            m.tri(q-u*.237f,q+u*.237f,q-out*(j%2?.56f:.961f),line);
        }
    }
    if(b.refuge()){
        // Blue and red runners lead to the ferry and rest posts.
        for(int k=0;k<2;++k){
            V3 d=unit(wardPost(k)),side=cross(Y,d),a=p+d*1.96f,q=p+d*8.11f;
            band(m,a,q,2.41f,k?0x6c3436:0x154b5c);
            for(float s:{-1.f,1.f}){
                auto dx=side*(s*1.07f)+Y*.003f;
                band(m,a+dx,q+dx,.067f,amber);
            }
            for(int i=0;i<3;++i){
                auto v=q-d*(.43f+i*.493f)+Y*.007f;
                band(m,v-side*.69f,v+side*.69f,.074f,c.trim);
            }
        }
    }
    if(b.job==Job::Wheel||b.job==Job::Slipway||b.job==Job::Ferry){
        disk(m,p,3.67f,.18f,line,38,.047f);
        disk(m,p,3.94f,.071f,line,38,.054f);
        for(int i=0;i<12;i++){
            V3 v=ray(i*tau/12.f);
            band(m,p+v*3.93f,p+v*4.459f,.499f,line);
        }
    }
    if(!b.fight())return;
    V3 base=p+Y*.017f;
    if(id==9||id==14||id==13){
        int n=id==9?8:id==14?6:12;
        for(int i=0;i<n;++i){
            V3 q=base+ray(i*tau/n)*(.68f*r);
            V3 v=base+ray((i+.5f)*tau/n)*(.39f*r);
            V3 w=base+ray((i+1)*tau/n)*(.68f*r);
            band(m,q,v,.053f,line);band(m,v,w,.053f,line);
            V3 a=unit(v-base),k=cross(Y,a);
            m.tri(v-a*.68f,v-k*.22f,v+k*.22f,line);
        }
    }else if(id==8||id==6||id==5){
        disk(m,base,r*.49f,.052f,line,12,.084f);
        disk(m,base,r*.51f,.033f,line,12,.084f);
        for(int i=0;i<8;i++){
            V3 center=base+ray(i*tau/8+.39269f)*r*.61f;
            disk(m,center,.467f,.049f,line,4);
        }
    }else{
        for(int i=0;i<60;i++){
            V3 v=ray(i*tau/60);
            band(m,base+v*(.77f*r),base+v*(.801f*r),i%5?.072f:.18f,line);
        }
        int rays=3+(index%4);
        for(int i=0;i<rays;++i){
            V3 v=ray(i*tau/rays);
            disk(m,base+v*r*.453f,r*.182f,.067f,line,16,.074f);
        }
    }
}
}
void clockCity(Mesh& m,const Berth& b,const Swatch& c,int id,int index){
    marble(m,b,c,id,index);
    for(float s:{1.f,-1.f}){
        quarter(m,b,id,c,index,s);
        float r=b.size();
        V3 p=b.pos(),edge=p+X*((r+1.02f)*s);
        V3 end=edge+Z*(r*.741f),post=end+Y*2.21f;
        pillar(m,end,2.01f,c,.267f);
        if(id==14)gem(m,post,.621f,1.67f,c.burn,4);
        else if(id==8)fanRoof(m,post,c,1.31f,.773f);
        else shrine(m,post-Y*.28f,c.burn,.633f);
        if(b.boss()||b.refuge()||b.job==Job::Ferry){
            V3 a=p+X*(r*.77f*s)-Z*(r+.68f);
            V3 top=a+Y*2.32f;
            pillar(m,a,2.46f,c,.307f);
            m.rod(top-X*.961f,top+X*.961f,.074f,.076f,gilt,5);
            pleated(m,top+Z*.124f,X,-Y,1.66f,2.02f,c.cloth,true);
            rope(m,top,edge+Y*3.51f-Z*(r*.69f),.94f,c.trim,.051f);
            if(b.boss()){
                V3 nearSide=p+X*(s*(r+1.41f))+Z*2.11f;
                if(id==Zenith)pipeBank(m,nearSide,Z,c,.84f,6);
                if(id==LookingGlass)mirrorGate(m,nearSide,-X*s,c,.61f);
            }
        }
    }
}
void skyMotion(Mesh& m,const Game& g,const Swatch& c){
    int id=g.save.bells.place;
    float t=g.worldTime;
    bool steady=g.save.trip.steady;
    if(id==7||id==11||id==5||id==13||id==6){
        for(auto& b:g.reachMap().ports){
            if(length(g.hero.p-b.pos())>23.f)continue;
            for(float s:{1.f,-1.f}){
                V3 q=b.pos()+X*(b.size()+1.86f)*s-Z*4.38f;
                V3 v=unit(Z-X*.75f*s);
                float theta=(steady?.11f:.396f)*s*t;
                V3 at=q+Y*(id==7?1.97f:1.03f);
                float r=id==7?1.67f:.96f;
                orbit(m,at,v*r,Y*r,.23f,c.trim,24);
                orbit(m,at,v*.36f,Y*.36f,.117f,c.burn,9);
                for(int i=0;i<12;i++){
                    float a=theta+i*tau/12;
                    V3 d=v*std::sin(a)+Y*std::cos(a),across=v*std::cos(a)-Y*std::sin(a);
                    stripe(m,at+d*(i%2?r-.081f:.18f),at+d*(r+.26f),across,.265f,bronze);
                }
            }
        }
    }
    if(steady)return;
    V3 base=g.hero.p;
    float x0=std::floor(base.x/37)*37,z0=std::floor(base.z/32)*32;
    for(int i=0;i<84;i++){
        float f=std::fmod(i*.8317f+t*.176f,1.f);
        V3 point=V3{x0+i*7.031f,5.f*f,z0+i*11.923f};
        point.x-=std::floor((point.x-base.x+18.5f)/37.f)*37.f;
        point.z-=std::floor((point.z-base.z+16.0f)/32.f)*32.f;
        V3 a=point+X*(.24f*std::sin(i+t));
        if(id==8){
            V3 v={.081f,.573f,.085f};
            m.tri(a-X*.014f,a+X*.014f,a+v,shade(foam,.55f));
        }else if((id==10||id==9||id==15)&&i%3==0){
            V3 right=ray(t*.71f+i)*.171f,up={.011f,.094f,.029f};
            m.tri(a-right+up,a+right*.637f+up-Y*.147f,a+right-up*1.03f,i%2?pearl:c.cloth);
            m.tri(a-right+up,a-right-up,a+right-up*1.03f,i%2?pearl:c.cloth);
        }else if(id==14&&i%4==0){
            m.tri(a-X*.051f,a+X*.061f,a+Y*.26f,foam);
        }
    }
}
}
