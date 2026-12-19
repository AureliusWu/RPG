#include "Scene.h"

// The crypt is reached by a tide gate. The first row of water joins the
// cathedral's distant sea at z=32. The only walkable area is the 22 m square.
namespace tide {
namespace crypt_detail {
constexpr V3 Center{0,0,56}, Up{0,1,0}, East{1,0,0}, South{0,0,1};
constexpr float Tau=6.28318530718f;
constexpr Color Obsidian=0x171426, Veil=0x3a2b4e, Bone=0xd2cdda, Marble=0xa19cae;
constexpr Color Pewter=0x787387, Iris=0x9b6aba, Orchid=0xffae62ff, Pearl=0xffdbbbff;

float sq(float a){return a*a;}
V3 ray(float a){return {std::sin(a),0,std::cos(a)};}
V3 sky(float a){return {std::sin(a),std::cos(a),0};}
float distanceToEdge(V3 p) {
    return 11-std::max(std::abs(p.x),std::abs(p.z-Center.z));
}

struct Vault {
    Mesh& m;
    std::uint32_t state=781355;
    float noise(float a=0,float b=1) {
        state=1664525u*state+1013904223u;
        return a+(b-a)*static_cast<float>(state>>8)/16777216.f;
    }
    Color floorLight(V3 p) {
        const float d=distanceToEdge(p);
        const float glow=.29f+.27f*std::sin(.79f*p.x+.74f*p.z)+.15f*std::cos(.55f*p.x-.48f*p.z);
        const float r=length(p-Center);
        const float pulse=std::exp(-sq((r-7.51f)/1.26f))*.14f+std::exp(-sq((r-2.25f)/1.43f))*.09f;
        const Color base=mix(0x231e30,0x473e55,.5f+.24f*std::sin(.55f*p.x)+.25f*std::cos(.41f*p.z));
        return mix(base,0xb159ee,std::max(.02f,glow)*std::exp(-sq(d/2.64f))+pulse);
    }
    void line(V3 a,V3 b,float w,Color c) {
        const V3 offset=unit(cross(Up,b-a))*(.5f*w);
        m.quad(a-offset,b-offset,b+offset,a+offset,c);
    }
    void gem(V3 p,V3 u,V3 v,Color c) {m.quad(p+u,p+v,p-u,p-v,c);}
    void circlet(V3 p,float r,float w,Color c,int n=88,float gap=0) {
        const float step=Tau/static_cast<float>(n);
        for(int i=0;i<n;++i) {
            const V3 u=ray(step*static_cast<float>(i));
            const V3 v=ray(step*(static_cast<float>(i+1)-gap));
            m.quad(p+u*r,p+u*(r+w),p+v*(r+w),p+v*r,c);
        }
    }

    // Each piece has a worn rim and an individually tinted face.
    void tile(V3 a,V3 b,V3 c,V3 d,float gain) {
        const V3 mid=(a+b+c+d)*.25f;
        V3 corners[4]={a,b,c,d};
        const float bias=noise(.89f,1.08f)*gain;
        for (int j=0;j<4;++j) {
            const V3 u=corners[j]-mid,v=corners[(j+1)%4]-mid;
            const V3 s=mid+u*.962f,t=mid+v*.962f;
            const Color tone=shade(floorLight((mid+s+t)/3),bias);
            m.tri(mid,s,t,tone);
            m.quad(s,mid+u*.987f-Up*.023f,mid+v*.987f-Up*.023f,t,shade(tone,1.21f));
        }
    }
    void floor() {
        m.box(Center-Up*1.19f,{22,2.24f,22},0x0f0a1a);
        // Enclosing tiles sit below the round dais.
        for (int j=-10;j<10;++j) for (int k=-10;k<10;++k) {
            const V3 p=Center+V3{1.1f*static_cast<float>(j),-.043f,1.1f*static_cast<float>(k)};
            if(length(p+V3{.55f,0,.55f})<7.63f) continue;
            tile(p,p+South*1.1f,p+(South+East)*1.1f,p+East*1.1f,.89f);
        }
        m.rod(Center-Up*.058f,Center-Up*.028f,8.55f,8.55f,0x120f1c,128);
        m.rod(Center-Up*.03f,Center,.91f,.91f,Veil,32);
        for (int j=0;j<8;++j) {
            const float r=.9f+.95f*static_cast<float>(j);
            const int count=(j/2+1)*12;
            const float step=Tau/static_cast<float>(count);
            for(int k=0;k<count;++k) {
                const float a=step*(static_cast<float>(k)+.5f*(j%2));
                const V3 u=ray(a),v=ray(a+step);
                tile(Center+u*r,Center+u*(r+.95f),Center+v*(r+.95f),Center+v*r,j==7?.71f:1.f);
            }
        }
        for (int i=0;i<4;++i) {
            const V3 n=ray(static_cast<float>(i)*Tau/4),along=cross(Up,n);
            for(int j=0;j<22;++j) {
                const V3 q=Center+n*10.87f+along*(static_cast<float>(j)-10.5f);
                const Color tint=shade(i==2?Marble:Pewter,noise(.77f,1.08f));
                m.box(q-Up*.16f,V3{.985f,.38f,.48f},tint,static_cast<float>(i)*Tau/4);
                m.box(q-Up*.73f,{.962f,1.39f,.61f},shade(Veil,noise(.78f,1.4f)),static_cast<float>(i)*Tau/4);
                line(q-n*.53f-along*.44f,q-n*.53f+along*.44f,.035f,Marble);
                const V3 s=q-n*.59f;
                gem(s,n*.075f,along*.12f,Iris);
            }
        }
    }

    // Three moons and an inner wheel of constellations. Leave headroom below
    // enemy telegraphs (which are drawn at 9.5 cm above the walkable plane).
    void mosaic() {
        V3 p=Center+Up*.014f;
        circlet(p,7.32f,1.16f,Obsidian,120);
        p.y+=.004f;
        circlet(p,8.45f,.088f,Marble,120);
        circlet(p,8.31f,.03f,Iris,120);
        circlet(p,7.39f,.036f,Iris,120);
        circlet(p,7.26f,.086f,Marble,120);
        circlet(p,7.07f,.025f,Pewter,120);
        circlet(p,6.92f,.057f,0x9664b0,120,.31f);
        circlet(p,2.31f,.122f,Obsidian);
        circlet(p,2.21f,.036f,Marble);
        circlet(p,2.54f,.056f,Iris);
        circlet(p,3.05f,.055f,Pewter,64,.77f);
        circlet(p,4.74f,.024f,Veil);
        circlet(p,5.53f,.035f,Pewter,96,.17f);
        p.y+=.004f;
        for (int i=0;i<60;++i) {
            const float a=Tau*static_cast<float>(i)/60;
            const V3 u=ray(a),v=cross(Up,u);
            const V3 q=p+u*7.85f;
            if (i%5==0) {
                gem(q,u*.88f,v*.26f,Marble);
                gem(q+Up*.003f,u*.56f,v*.18f,Veil);
                gem(q+Up*.006f,u*.29f,v*.083f,Orchid);
                line(p+u*5.74f,p+u*6.77f,.035f,Marble);
                gem(p+u*5.76f,u*.31f,v*.086f,Marble);
            } else {
                const Color tint=i%2?0xba98d2:0x7a619b;
                line(q-u*.25f,q+u*.25f,.038f,tint);
                const V3 branch=i%3?v:-v;
                line(q+u*.19f,q+branch*.17f,.044f,tint);
                line(q+branch*.17f,q-u*.14f,.04f,tint);
                if(i%4)line(q-u*.12f,q-u*.26f-branch*.17f,.041f,tint);
            }
        }
        for (int i=0;i<3;++i) {
            const float a=Tau*(.5f+static_cast<float>(i)/3);
            const V3 u=ray(a),v=cross(Up,u);
            const V3 moon=p+u*4.26f;
            circlet(moon+Up*.004f,1.5f,.033f,Marble,48);
            for (int j=0;j<36;++j) {
                auto rim=[&](float angle,float radius) {
                    const float t=angle*Tau/72;
                    return moon+u*(std::sin(t)*radius-.45f)+v*(std::cos(t)*1.18f)+Up*.008f;
                };
                const float t=static_cast<float>(j);
                const V3 outer=rim(t,1.52f),next=rim(t+1,1.52f);
                if (j==0) m.tri(outer,rim(t+1,.81f),next,Marble);
                else if (j==35) m.tri(outer,rim(t,.81f),next,Marble);
                else m.quad(outer,rim(t,.81f),rim(t+1,.81f),next,Marble);
            }
            gem(moon-u*.31f+Up*.005f,u*.51f,v*.108f,0xc39aea);
            gem(moon-u*.31f+Up*.01f,u*.083f,v*.44f,0xc39aea);
            for (float sign : {-1.f,1.f}) {
                V3 last=p+ray(a+sign*.27f)*2.51f;
                for(int j=1;j<=16;++j) {
                    const float t=static_cast<float>(j)/16;
                    const float angle=a+sign*(.27f+.64f*t+.11f*std::sin(t*Tau));
                    const V3 next=p+ray(angle)*(2.51f+4.29f*t);
                    line(last,next,.108f-.066f*t,0x9786a8);
                    if (j%3==0) {
                        const V3 arm=ray(angle+sign*.5f);
                        gem(next+Up*.005f,arm*.26f,cross(Up,arm)*.062f,Iris);
                    }
                    last=next;
                }
            }
        }
        for(int j=0;j<12;++j) {
            const V3 u=ray(Tau*static_cast<float>(j)/12);
            const V3 v=cross(Up,u);
            const float extent=j%3?.86f:1.64f;
            gem(p+u, u*(extent*.605f),v*.118f,0x827295);
        }
        circlet(p+Up*.003f,.65f,.07f,Marble,40);
        gem(p+Up*.006f,South*.99f,East*.21f,Iris);
        gem(p+Up*.009f,South*.17f,East*.62f,Marble);
    }


    // Shattered amethyst grows in distinct faceted spears. Only the tips emit.
    void crystal(V3 p,V3 axis,float w,bool luminous) {
        const V3 base=unit(cross(axis,East));
        const V3 side=unit(cross(axis,base));
        const V3 top=p+axis;
        auto point=[&](int i) {
            const float a=Tau*static_cast<float>(i)/5;
            return (base*std::cos(a)+side*std::sin(a))*w;
        };
        for(int i=0;i<5;++i) {
            const V3 a=point(i),b=point(i+1);
            const V3 r=p+axis*.68f+a*.85f,s=p+axis*.68f+b*.85f;
            const Color c=shade(luminous?0x7b35b4:0x512673,noise(.63f,1.33f));
            m.tri(p+a,p+b,r,c);
            m.tri(r,p+b,s,shade(c,1.31f));
            m.tri(r,s,top,luminous?shade(Orchid,noise(.64f,1.05f)):0x9f59bf);
        }
    }

    void clump(V3 p,float size) {
        for (int j=0;j<7;++j) {
            const V3 u=ray(static_cast<float>(j)*2.42f);
            const V3 base=p+u*size*.28f;
            crystal(base,(u*noise(.11f,.49f)+Up*noise(.49f,1.72f))*size,noise(.057f,.19f)*size,j%3==0);
        }
        for(int i=0;i<17;++i) {
            const V3 u=ray(noise(0,Tau)),v=cross(Up,u)*(.086f*size);
            const V3 bud=p+(Up*noise(.28f,.86f)+u*.51f)*size;
            const V3 tip=bud+u*size*.48f-Up*noise(.08f,.32f)*size;
            m.tri(p,bud-v,tip,0x2c3959);
            m.tri(p,tip,bud+v,0x6f3787);
        }
    }

    void growth() {
        for (float sign : {-1.f,1.f}) {
            for (int j=0;j<9;++j) {
                const float dist=2.51f*static_cast<float>(j)-10;
                const float size=noise(.65f,1.81f);
                clump(Center+V3{sign*(11.57f+size),-.56f,dist},size);
                clump(Center+V3{dist,-.46f,-11.96f},size*.81f);
                clump(Center+V3{dist,-.12f,10.83f*sign},noise(.17f,.38f));
                clump(Center+V3{10.8f*sign,-.14f,dist},noise(.2f,.49f));
            }
        }
        for(int j=0;j<780;++j) {
            const V3 p=Center+V3{noise(-10.65f,10.65f),.038f,noise(-10.65f,10.65f)};
            const float d=distanceToEdge(p);
            if (d>2.61f && noise()<.78f) continue;
            const V3 u=ray(noise(0,Tau)),v=cross(Up,u);
            if (d<1.53f && noise()<.21f) {
                crystal(p-Up*.1f,u*.11f+Up*noise(.18f,.61f),noise(.04f,.13f),j%7==0);
            } else if (d<2.8f && j%4==0) {
                for(int k=0;k<7;++k) {
                    const V3 dir=ray(noise(0,Tau)),w=cross(Up,dir)*noise(.021f,.058f);
                    const V3 q=p+dir*.08f-Up*.095f;
                    m.tri(q-w,q+w,q+dir*.23f+Up*noise(.13f,.44f),shade(0x764ca8,noise(.5f,1)));
                }
            } else {
                gem(p,u*noise(.033f,.13f),v*.043f,shade(j%3?Iris:Marble,noise(.48f,1.21f)));
            }
        }
        for (int j=0;j<24;++j) {
            const V3 u=ray(Tau*static_cast<float>(j)/24);
            const V3 tangent=cross(Up,u);
            V3 root=Center+u*(10.91f/std::max(std::abs(u.x),std::abs(u.z)))+Up*.021f;
            for (int k=0;k<9;++k) {
                const V3 next=root-u*noise(.17f,.44f)+tangent*noise(-.39f,.39f);
                if (length(next-Center)<8.62f) break;
                line(root,next,.136f-.012f*static_cast<float>(k),Veil);
                line(root+Up*.004f,next+Up*.004f,.032f,0x9660c6);
                if(k%2==0) {
                    const V3 offshoot=next-u*.4f+tangent*noise(-.77f,.77f);
                    line(next,offshoot,.033f,0x9660c6);
                }
                root=next;
            }
        }
    }

    // White veiled mourners cast in stone, with layered wings and blank visors.
    void angel(V3 base,float scale) {
        auto at=[&](float x,float y,float z){return base+V3{x,y,z}*scale;};
        auto block=[&](float height,V3 size,Color c) {
            m.box(at(0,height,0),size*scale,c);
        };
        block(-.91f,{1.62f,2.15f,1.56f},Veil);
        block(.18f,{2,.33f,1.89f},Marble);
        block(.48f,{1.61f,.26f,1.51f},Bone);
        m.rod(at(0,.55f,0),at(0,2.64f,0),scale*.69f,scale*.32f,Marble,9);
        for(int j=-3;j<=3;++j) {
            const V3 u=ray(static_cast<float>(j)*.47f);
            m.rod(at(0,.65f,0)+u*(scale*.61f),at(0,2.32f,0)+u*(scale*.33f),scale*.11f,scale*.08f,Bone,4);
        }
        m.rod(at(0,2.24f,0),at(0,2.83f,0),scale*.42f,scale*.53f,Bone,7);
        m.ball(at(0,3.26f,.13f),{.47f*scale,.61f*scale,.48f*scale},Bone,9,4);
        m.ball(at(0,3.18f,.3f),{.31f*scale,.47f*scale,.42f*scale},Veil,8,4);
        m.rod(at(0,3.11f,.727f),at(0,3.38f,.698f),scale*.039f,.0f,Pearl,4);
        for(float sign : {-1.f,1.f}) {
            const V3 elbow=at(.57f*sign,2.18f,.21f);
            m.rod(at(.38f*sign,2.71f,0),elbow,scale*.245f,scale*.17f,Marble,6);
            m.rod(elbow,at(.13f*sign,2.43f,.62f),scale*.19f,scale*.088f,Bone,6);
            for(int j=0;j<10;++j) {
                const float t=static_cast<float>(j)/9;
                const V3 root=at(.36f*sign,2.69f-.52f*t,-.27f);
                const V3 mid=at(sign*(1.05f+.35f*t),3.15f-1.92f*t,-.12f);
                const V3 tip=at(sign*(1.76f+.71f*std::sin(t*3.6f)),4.77f-3.88f*t,-.73f);
                const V3 ridge=mid+South*scale*.15f,w=Up*scale*.17f;
                m.tri(root,mid-w,ridge,Marble);
                m.tri(root,ridge,mid+w,Bone);
                m.tri(mid-w,tip,ridge,Bone);
                m.tri(ridge,tip,mid+w,0xe5e1e9);
            }
        }
        crystal(at(0,2.06f,.76f),Up*scale*.79f,scale*.125f,true);
        const V3 halo=at(0,3.39f,-.29f);
        for (int i=0;i<22;++i) {
            const V3 u=sky(Tau*static_cast<float>(i)/22);
            const V3 v=sky(Tau*static_cast<float>(i+1)/22);
            m.quad(halo+u*.75f*scale,halo+v*.75f*scale,halo+v*.83f*scale,halo+u*.83f*scale,Iris);
            if(i%2) m.tri(halo+u*.83f*scale,halo+v*.83f*scale,halo+(u+v)*.58f*scale,Bone);
        }
    }

    void stele(V3 p,float h) {
        m.box(p+Up*(.5f*h-1),{1.22f,h+2,1.31f},Marble);
        m.box(p+Up*h,{1.41f,.28f,1.52f},Bone);
        m.rod(p+Up*h,p+Up*(h+1.81f),.89f,.04f,Marble,4);
        const V3 q=p+South*.688f;
        m.box(q+Up*(h*.45f),{.62f,h*.88f,.1f},Obsidian);
        for(float sign : {-1.f,1.f}) {
            const V3 e=q+East*(sign*.48f);
            m.rod(e-Up*.61f,e+Up*h,.136f,.084f,Bone,5);
            m.rod(e+Up*h,e+Up*(h+.62f),.19f,.012f,Bone,4);
        }
        const V3 seal=q+Up*(h*.54f)+South*.073f;
        m.rod(seal-Up*.65f,seal+Up*.65f,.042f,.038f,Orchid,4);
        m.rod(seal-East*.17f,seal+East*.17f,.052f,.052f,Iris,4);
    }


    void moon() {
        const V3 p=Center+V3{0,2.18f,-13.87f};
        m.rod(p-South*.34f,p+South*.05f,2.14f,2.14f,Obsidian,48);
        for(int j=0;j<72;++j) {
            const float a=Tau*static_cast<float>(j)/72;
            const V3 u=sky(a),v=sky(a+Tau/72);
            auto arc=[&](float r,float w,Color c) {
                const V3 q=p+South*.08f;
                m.quad(q+u*r,q+v*r,q+v*(r+w),q+u*(r+w),c);
            };
            arc(2.08f,.092f,Pearl);
            arc(2.37f,.046f,Iris);
            arc(2.81f,.119f,Marble);
            arc(3.13f,.029f,Orchid);
            if(j%2) {
                m.tri(p+u*2.93f,p+v*2.93f,p+unit(u+v)*(j%6==1?4.05f:3.31f),Bone);
            }
        }
        const V3 offset=p+South*.21f-Up*.83f;
        for(int i=0;i<48;++i) {
            const float a=Tau*static_cast<float>(i)/96;
            const V3 u=sky(a),v=sky(a+Tau/96);
            m.quad(offset+East*u.y*1.77f+Up*(.94f*u.x),
                   offset+East*v.y*1.77f+Up*(.94f*v.x),
                   offset+East*v.y*1.77f+Up*(1.47f*v.x+.03f),
                   offset+East*u.y*1.77f+Up*(1.47f*u.x+.03f),0xd6d0ec);
        }
        crystal(p+South*.45f-Up*1.58f,Up*3.13f,.39f,true);
        for(float sign : {-1.f,1.f}) {
            angel(Center+V3{sign*5.81f,0,-12.72f},1.05f);
            angel(Center+V3{sign*14.28f,0,-8.23f},.84f);
            for(int j=0;j<4;++j) {
                const float x=3.94f+static_cast<float>(j)*2.64f;
                stele(Center+V3{x*sign,0,-15.95f},noise(2.03f,5.6f));
                stele(Center+V3{sign*13.19f,0,-4.9f+static_cast<float>(j)*3.8f},noise(1.6f,3.34f));
            }
        }
    }

    void sea() {
        auto sample=[](float x,float z) {
            if(z<=32) return V3{x,-1.64f,32};
            return V3{x+.42f*std::sin(x+z*5),-1.62f+.05f*std::cos(3*z-x),z+.31f*std::cos(x*3+z)};
        };
        for(int j=0;j<32;++j) {
            const float z=32+1.63f*static_cast<float>(j);
            for (int i=-19;i<19;++i) {
                const float x=2.55f*static_cast<float>(i);
                const V3 a=sample(x,z),b=sample(x,z+1.63f),c=sample(x+2.55f,z+1.63f),d=sample(x+2.55f,z);
                const float fringe=std::exp(-sq(distanceToEdge(a)/2.68f));
                const Color local=mix(0x151329,0x533d80,fringe*.61f+.27f*noise());
                const Color farWater=mix(0x102e39,0x29566b,.31f+.23f*std::cos(x*1.67f));
                const Color tint=mix(farWater,local,std::clamp((z-32.f)/8.15f,0.f,1.f));
                m.tri(a,b,c,tint);
                m.tri(a,c,d,shade(tint,noise(.72f,1.52f)));
            }
        }
        for (int i=0;i<1700;++i) {
            const V3 p=Center+V3{noise(-24,24),-1.55f,noise(-21,21)};
            const float d=distanceToEdge(p);
            if(d>0 || (d<-4 && noise()<.67f)) continue;
            const Color c=d>-1.18f?Iris:0x533c84;
            gem(p,East*noise(.14f,1.15f),-South*noise(.016f,.07f),shade(c,noise(.68f,1.31f)));
        }
    }


    // Night lilies and dangling roots soften the raised stone foundation.
    void gardens() {
        for (int i=0;i<4;++i) {
            const float angle=static_cast<float>(i)*Tau/4;
            const V3 out=ray(angle),along=cross(Up,out);
            for(int k=0;k<11;++k) {
                const V3 p=Center+out*11.19f+along*(2.f*static_cast<float>(k)-10);
                m.box(p-Up*.83f,{.78f,1.36f,.37f},Obsidian,angle);
                m.box(p-Up*.18f,{.94f,.17f,.45f},Pewter,angle);
                gem(p+out*.21f-Up*.81f,along*.123f,Up*.44f,Iris);
                gem(p+out*.23f-Up*.82f,along*.038f,Up*.24f,Orchid);
                const V3 vine=p+out*.44f+Up*.03f;
                for(float sign : {-1.f,1.f}) {
                    V3 last=vine+along*(.26f*sign);
                    for(int j=0;j<5;++j) {
                        const V3 next=last+along*noise(-.23f,.23f)-Up*noise(.17f,.39f);
                        const V3 w=along*.031f;
                        m.quad(last-w,next-w,next+w,last+w,0x584285);
                        m.tri(last,next,next+along*(.21f*sign)+Up*.12f,j%2?0x6848aa:Iris);
                        last=next;
                    }
                }
                const V3 q=p-out*noise(.87f,1.41f);
                for(int j=0;j<3;++j) {
                    const V3 root=q+along*noise(-.43f,.43f);
                    const V3 bud=root+Up*noise(.12f,.34f)+out*.09f;
                    m.tri(root-Up*.06f-along*.021f,root-Up*.06f+along*.021f,bud,0x688099);
                    for (int n=0;n<7;++n) {
                        const V3 u=ray(Tau*static_cast<float>(n)/7);
                        const V3 wing=cross(Up,u)*.044f;
                        const V3 petal=bud+u*.113f+Up*.052f;
                        const V3 tip=petal+u*.06f+Up*.075f;
                        m.tri(bud,petal-wing,tip,Iris);
                        m.tri(bud,tip,petal+wing,n%2?0xd699ee:0x8860aa);
                    }
                    m.rod(bud,bud+Up*.093f,.048f,0,k%3?Orchid:Pearl,4);
                }
            }
        }
        // Triangular lancets span the paired memorial spires.
        for(float sign : {-1.f,1.f}) {
            for(int j=0;j<3;++j) {
                const V3 axis=Center+V3{sign*(5.26f+static_cast<float>(j)*2.64f),1.24f,-15.95f};
                for(float side : {-1.f,1.f}) {
                    V3 prev=axis+East*(side*1.31f);
                    for(int k=1;k<=5;++k) {
                        const float t=static_cast<float>(k)/5;
                        const V3 next=axis+East*(side*1.31f*(1-t*t))+Up*(2.68f*t-.68f*t*t);
                        m.rod(prev,next,.147f,.147f,Pewter,5);
                        m.rod(prev+South*.143f,next+South*.143f,.031f,.031f,Iris,4);
                        prev=next;
                    }
                }
                const V3 crown=axis+Up*2;
                m.rod(crown,crown-Up*.68f,.025f,.025f,Marble,4);
                crystal(crown-Up*.97f,Up*.35f,.07f,true);
            }
        }
    }

    void build() {
        sea();
        floor();
        mosaic();
        moon();
        growth();
        gardens();
    }
};
} // namespace crypt_detail

void crypt(Mesh& m) {
    crypt_detail::Vault{m}.build();
}
} // namespace tide
