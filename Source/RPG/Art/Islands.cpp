#include "ArchArt.h"

namespace tide {
namespace arch {
namespace {
struct Archipelago {
    Mesh& m;
    const int sea;
    const Chart& map;
    const Legend& pal;
    Stream rand;
    Color dark,trim,firefly;
    Archipelago(Mesh& out,int region):m(out),sea(region),map(chart(sea)),pal(legend(sea)),
        rand{0x84c9fu+unsigned(sea)*25451u},dark(shade(pal.floor,.46f)),trim(pal.edge),firefly(lit(pal.light)){}

    void bay(){
        // Low tessellation at sea level keeps the silhouette faceted without
        // eating the upload budget of the playable platforms.
        auto point=[&](int x,int z){
            float px=x*5.f,pz=z*5.f;
            return V3{px+.88f*std::cos(pz+.67f*x),-1.67f+.26f*std::cos(x*7.56f+z*1.93f),
                      pz+1.22f*std::sin(z*137.f+x*.51f)};
        };
        for(int z=-12;z<int(map.height*.2f)+12;z++)for(int x=-12;x<int(map.width*.2f)+12;x++){
            V3 a=point(x,z),b=point(x,z+1),c=point(x+1,z+1),d=point(x+1,z);
            Color water=shade(pal.water,rand.between(.77f,1.45f));
            m.tri(a,b,c,water);m.tri(a,c,d,shade(water,rand.between(.78f,1.32f)));
            if(rand.unitFloat()<.23f){
                V3 p=(a+c)*.5f+Y*.27f;
                m.tri(p-X*1.38f,p+Z*.086f,p+X*1.34f,mix(water,pal.light,.41f));
            }
        }
        // Far islands and mooring stones on the outside of the shipping lanes.
        for(int i=0;i<145;i++){
            V3 p={rand.between(-26,map.width+26),-2,rand.between(-29,map.height+23)};
            int n=map.nearest(p);V3 offset=p-map.sites[n];
            if(std::max(std::abs(offset.x),std::abs(offset.z))<radius(n)+6)continue;
            if(std::min(std::abs(offset.x),std::abs(offset.z))<6)continue;
            float size=rand.between(.41f,2.22f);
            m.rod(p,p+Y*(size*2.34f),size*1.54f,size*.19f,shade(dark,.82f),5);
            if(i%3==0)gem(m,p+Y*(size*2.19f),.16f,.48f,firefly);
        }
    }
    bool linked(int index,V3 dir)const{
        for(int j=0;j<SiteCount;j++)
            if(map.adjacent(index,j)&&dot(dir,map.sites[j]-map.sites[index])>map.spacing*.95f)return true;
        return false;
    }
    void compassRose(V3 p,float r,int i){
        Color ink=mix(pal.floor,0x161421,.67f);
        Color line=mix(trim,pal.floor,.38f);
        int count=sea==7?12:sea==3||sea==8?6:8;
        bool high=i==Throne||captain(i)||i==Secret;
        p.y=.043f;
        disk(m,p,r,.12f,ink,48);disk(m,p,r-.31f,.055f,line,48);
        disk(m,p,r-.57f,.077f,trim,count*4,.27f);
        disk(m,p,r*.41f,.083f,ink,32);
        disk(m,p,r*.23f,.115f,line,24);
        p.y+=.008f;
        for(int j=0;j<count;j++){
            float a=j*tau/count;
            V3 d=ray(a),b=cross(Y,d);
            V3 nose=p+d*r*(j%2?.73f:.88f),tail=p+d*(r*.17f);
            V3 mid=p+d*r*.46f;
            for(float s:{-1.f,1.f}){
                V3 left=mid+b*s*r*.096f;
                m.tri(tail,left,nose,s<0?line:ink);
                if(high)band(m,nose,p+ray(a+s*tau/count*.5f)*(r*.65f),.051f,trim);
            }
            if(high){
                m.quad(p+d*r*.97f,p+ray(a+.057f)*r*.89f,p+d*r*.8f,p+ray(a-.057f)*r*.89f,trim);
            }
        }
        if(sea==7||sea==4||sea==2)disk(m,p+Y*.012f,r*.59f,.08f,trim,count);
    }
    void deck(int i){
        V3 p=map.sites[i];const float r=radius(i);
        Color base=pal.floor;
        if(sanctuary(i))base=mix(base,0xd6b386,.15f);
        else if(errand(i))base=mix(base,0x288c84,.2f);
        else if(captain(i)||i==Throne||i==Secret)base=mix(base,0x291929,.27f);
        const bool wood=sea==1||sea==6;
        float yaw=std::sin(i*14.f)*.15f;
        m.box(p-Y*1.34f,{r*2+1.74f,1.38f,r*2+1.44f},shade(dark,1.16f),yaw);
        m.box(p-Y*.54f,{r*2+.76f,1.03f,r*2+.76f},dark);
        int nx=wood?5:11,nz=wood?26:12;
        float dx=2*r/nx,dz=2*r/nz;
        // A continuous collision plane with staggered rows of cut stone.
        for(int z=0;z<nz;z++)for(int x=0;x<nx+(z&1);x++){
            float lo=std::max(-r,-r+dx*(x-(z&1)*.5f));
            float hi=std::min(r,-r+dx*(x+1-(z&1)*.5f));
            float back=-r+dz*z;
            V3 a=p+V3{lo+.023f,.003f,back+.025f};
            V3 b=a+Z*(dz-.044f),right=X*(hi-lo-.05f);
            float stain=(1-std::abs((hi+lo)*.5f/r)*std::abs(back/r)*.22f);
            Color c=shade(base,rand.between(.84f,1.11f)*stain);
            if(wood&&z%3==0)c=mix(c,0x993c1b,.14f);
            if(!wood&&(z==0||x==0||x==nx-1||z==nz-1))c=mix(c,trim,.18f);
            m.quad(a,b,b+right,a+right,c);
            m.quad(a,a+Z*.037f,a+Z*.037f+right,a+right,mix(c,pearl,.19f));
            if(rand.unitFloat()<.145f){
                V3 v=a+right*.4f+Y*.007f;
                m.tri(v,v+X*.035f,v+Z*.35f+X*.32f,dark);
            }
        }
        float rr=sanctuary(i)?3.08f:errand(i)?4.77f:captain(i)?7.1f:i==Throne?9.3f:5.88f;
        if(sanctuary(i)){
            if(sea==1)compassRose(p,i==Harbour?5.17f:4.55f,i);
            else inlay(m,sea,i,p,i==Harbour?6.16f:5.08f);
            disk(m,p+Y*.085f,1.73f,.076f,trim,32,.07f);
            if(i==Harbour)for(int j=0;j<2;j++){
                V3 plaque=pictureOrigin(sea,j);
                disk(m,plaque,2.11f,.166f,dark,12);
                disk(m,plaque+Y*.011f,2.14f,.061f,trim,12);
                disk(m,plaque+Y*.009f,2.31f,.043f,trim,12,.25f);
            }
        }else if(sea==1)compassRose(p,rr,i);
        else inlay(m,sea,i,p,rr);
        for(V3 dir:{X,-X,Z,-Z}){
            V3 side=cross(Y,dir);
            bool open=linked(i,dir);
            V3 edge=p+dir*(r+.21f);
            for(float k:{-1.f,1.f}){
                V3 delta=side*k;
                V3 a=edge+delta*(open?BridgeWidth+.12f:0),b=edge+delta*(r+.19f);
                band(m,a+Y*.03f,b+Y*.03f,.52f,trim);
                band(m,a+Y*.039f,b+Y*.039f,.38f,dark);
                band(m,a+Y*.036f-dir*.68f,b+Y*.036f-dir*.68f,.06f,trim);
                for(int n=0;n<(open?3:4);n++){
                    V3 at=a+(b-a)*((n+.4f)/(open?3.f:4.f));
                    float height=rand.between(.45f,.97f);
                    m.rod(at-Y*1.81f,at+Y*.14f,height*1.8f,height*1.4f,shade(base,.73f),5);
                    if(sea==1||sea==5)m.rod(at,at+Y*.33f,.23f,.22f,bronze,5);
                    if(rand.unitFloat()<.34f)foliage(m,sea,at+dir*.19f,height*.83f,rand);
                }
                if(open){
                    V3 v=edge+delta*(BridgeWidth+.42f);
                    m.rod(v-Y,v+Y*1.17f,.45f,.21f,dark,6);
                    m.rod(v+Y*1.05f,v+Y*1.31f,.31f,.32f,trim,6);
                    gem(m,v+Y*1.56f,.18f,.36f,firefly,5);
                    band(m,p+dir*(rr+.25f)+delta*1.2f+Y*.016f,edge+delta*1.2f+Y*.016f,.073f,trim);
                }
            }
        }
        // Tiny high-contrast pieces of salt, leaf litter, chips and cinders.
        for(int n=0;n<89;++n){
            V3 d=ray(rand.unitFloat()*tau);
            V3 a=p+d*rand.between(.6f*r,.98f*r)+Y*.067f;
            V3 b=a+d*rand.between(.08f,.23f);
            Color c=rand.unitFloat()<.34f?trim:sea==2?0xe1431e:shade(dark,1.3f);
            m.tri(a,b,b+cross(Y,d)*.092f,c);
        }
    }
    void coast(int i){
        V3 p=map.sites[i];float r=radius(i);
        float u=i==Throne?1.31f:sanctuary(i)?1.07f:.8f;
        bool north=linked(i,-Z);
        if(!north)dockOrnament(m,sea,i,p-Z*(r+2.72f),u);
        for(float s:{-1.f,1.f}){
            V3 a=p+X*(s*(r+2.44f))-Z*(r-1.82f);
            V3 b=p+X*(s*(r+.66f))+Z*(r-.91f);
            m.rod(a-Y*2.2f,a+Y*.28f,3.8f*u,2.64f*u,dark,7);
            m.rod(a+Y*.29f,a+Y*.48f,2.71f*u,2.53f*u,trim,8);
            if(north||i==Throne||s==1||i%2)landmark(m,sea,a+Y*.41f,u*(s==1?.89f:1.02f),s,rand);
            else for(int n=-1;n<=1;n++)foliage(m,sea,a+Y*.52f+Z*(n*1.1f),u*1.54f,rand);
            for(int j=0;j<4;j++)foliage(m,sea,b-Z*(j*1.35f)+X*(s*rand.between(.13f,.94f)),u*rand.between(.68f,1.29f),rand);
            if(!linked(i,X*s)){
                V3 c=p+X*s*(r+1.18f);
                if(sea==2||sea==4||sea==8)landmark(m,sea,c,.46f,s,rand);
                else for(int n=-3;n<=3;n++)foliage(m,sea,c+Z*(1.4f*n),rand.between(.67f,1.54f),rand);
            }
        }
    }
    void bridge(int i,int j){
        V3 a=map.sites[i],b=map.sites[j];
        V3 dir=unit(b-a),side=cross(Y,dir);
        a+=dir*radius(i);b-=dir*radius(j);
        float span=length(b-a);
        V3 middle=(a+b)*.5f;
        bool wood=sea==1||sea==3||sea==6;
        bool x=std::abs(dir.x)>.5f;
        float w=BridgeWidth;
        auto slab=[&](V3 at,float width,float depth,float h,Color color){
            m.box(at,x?V3{depth,h,width}:V3{width,h,depth},color);
        };
        slab(middle-Y*.47f,2*w,span,.74f,dark);
        int count=int(span/(wood?.83f:1.63f))+1;
        for(int k=0;k<count;k++){
            V3 q=a+dir*(span*(k+.5f)/count);
            Color floor=wood?(sea==6?0x84414b:0x895c3d):pal.floor;
            slab(q-Y*.097f,w*2+rand.between(-.09f,.12f),span/count-.056f,.19f,shade(floor,rand.between(.81f,1.24f)));
            if(k%3==1)slab(q+Y*.015f,2*w,.056f,.02f,trim);
        }
        for(float s:{-1.f,1.f}){
            V3 v=side*s*(w+.05f);
            V3 prev=a+v+Y;
            for(int k=0;k<=5;k++){
                V3 q=a+v+dir*(span*k*.2f);
                float h=k==0||k==5?1.22f:.73f;
                m.rod(q-Y*1.6f,q+Y*h,.21f,.143f,wood?0x634534:dark,5);
                m.rod(q+Y*h,q+Y*(h+.15f),.21f,.18f,trim,5);
                if(k>0)rope(m,prev,q+Y*h,.22f,trim,.032f,3);
                prev=q+Y*h;
            }
            band(m,a+v*.84f+Y*.026f,b+v*.84f+Y*.026f,.079f,trim);
            for(int c=0;c<4;++c){
                V3 q=a+dir*(span*(c+.46f)/4)+v*.92f+Y*.029f;
                band(m,q-dir*.53f,q+dir*.53f,.077f,firefly);
            }
        }
        if(j==Throne||i==Throne){
            for(float s:{-1.f,1.f}){
                V3 q=middle+side*s*(w+.63f);
                m.rod(q-Y*1.76f,q+Y*3.88f,.58f,.32f,dark,8);
                m.rod(q+Y*3.87f,q+Y*4.1f,.55f,.41f,gilt,8);
                gem(m,q+Y*4.55f,.31f,.61f,firefly);
            }
        }
    }
    void render(){
        bay();
        for(int i=0;i<SiteCount;i++){
            deck(i);coast(i);
            for(int j=i+1;j<SiteCount;j++)if(map.adjacent(i,j))bridge(i,j);
        }
    }
};
}
}
void seascape(int land,Mesh& m){arch::Archipelago(m,land).render();}
void deckHull(Mesh& m);
void trainStatic(Mesh& m,int id);
void dreamStreets(Mesh& m,int id);
void buildStatic(int land,Mesh& out){
    out.faces.clear();
    if(land>=RailScenery)trainStatic(out,land-RailScenery);
    else if(land>=DreamScenery)dreamStreets(out,land-DreamScenery+1);
    else if(land==HomeScenery)deckHull(out);
    else if(land>=WatchScenery)watchStatic(out,land-WatchScenery);
    else if(land>=WaterStage+CourseCount)cavern(out,land-WaterStage-CourseCount+1);
    else if(land>=WaterStage)buildCurrent(out,land-WaterStage);
    else if(land>SeaCount)buildWharf(land-SeaCount-1,out);
    else if(land)seascape(land,out);
    else {cathedral(out);crypt(out);}
}
}
