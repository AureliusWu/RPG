#include "Scene.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

// All coordinates are metres. The only runtime geometry is glints, fire and ash.
// Keep the tall choir behind the floor and the foreground parapets in ruins.
namespace tide {
namespace cathedral_detail {

constexpr float Tau = 6.28318530718f;
constexpr V3 Up{0,1,0};
constexpr V3 East{1,0,0};
constexpr V3 South{0,0,1};
constexpr Color Slate = 0x405058, Ash = 0x657478, Coal = 0x1d292f;
constexpr Color Brass = 0xb38243, Gold = 0xe2b663, Verdigris = 0x326163;
constexpr Color Flame = 0xffffb348, Wisp = 0xff63faff, Scar = 0xffef5036;

struct Court {
    float x,z,width,depth;
    Color stone;
};
constexpr Court Districts[] = {
    {0,0,18,20,0x54666b}, {-24,0,16,16,0x516876}, {24,0,16,16,0x73605b},
    {0,-29,24,22,0x49474f}, {-12.5f,0,7,6,0x475661}, {12.5f,0,7,6,0x625653},
    {0,-14,6,8,0x514f59}
};
struct Beacon {
    float x,z;
    Color fire;
};
constexpr Beacon Lanterns[] = {
    {-7,-9.75f,Flame},{7,-9.75f,Flame},{-8.77f,4,Flame},{8.77f,4,Flame},
    {-3.6f,9.66f,Flame},{3.6f,9.66f,Flame},
    {-10,-2.9f,Wisp},{-15,-2.9f,Wisp},{10,-2.9f,Flame},{15,-2.9f,Flame},
    {-16.33f,-7.7f,Wisp},{-31.66f,-7.7f,Wisp},{-16.33f,7.7f,Wisp},{-31.66f,7.7f,Wisp},
    {16.33f,-7.7f,Flame},{31.66f,-7.7f,Flame},{16.33f,7.7f,Flame},{31.66f,7.7f,Flame},
    {-2.7f,-12,Scar},{2.7f,-12,Scar},{-2.7f,-17,Scar},{2.7f,-17,Scar},
    {-11.77f,-19,Scar},{11.77f,-19,Scar},{-11.77f,-29,Scar},{11.77f,-29,Scar},
    {-11.77f,-39,Scar},{11.77f,-39,Scar},{-4,-39,Flame},{4,-39,Flame}
};

struct Random {
    std::uint32_t seed;
    float range(float lo = 0, float hi = 1) {
        seed = seed*1664525u+1013904223u;
        return lo+(hi-lo)*(static_cast<float>(seed>>8)/16777216.0f);
    }
};
float sq(float v) { return v*v; }
float sat(float v) { return std::clamp(v,0.f,1.f); }
float distance2(V3 p, float x, float z) { return sq(p.x-x)+sq(p.z-z); }
V3 ray(float angle) { return {std::sin(angle),0,std::cos(angle)}; }
float shore(V3 p) {
    float d = 1000;
    for (const auto& zone : Districts) {
        const float x = std::abs(p.x-zone.x)-zone.width*.5f;
        const float z = std::abs(p.z-zone.z)-zone.depth*.5f;
        d = std::min(d,std::max(x,z));
    }
    return d;
}

Color lit(V3 p, Color stone) {
    for (const auto& light : Lanterns) {
        const float d = distance2(p,light.x,light.z);
        if (d >= 19) continue;
        Color tint = light.fire==Flame ? 0xffa95d : (light.fire==Wisp ? 0x65eaff : 0xff6746);
        stone = mix(stone,tint,.78f*sq(1-d/19)/(1+.17f*d));
    }
    return stone;
}

struct Mason {
    Mesh& m;
    Random rng{104452u};

    // Planar metal inlay. Keep the layering above the flagstone bevels.
    void strip(V3 a,V3 b,float w,Color c) {
        const V3 right = unit(cross(Up,b-a))*(w*.5f);
        m.quad(a-right,b-right,b+right,a+right,c);
    }
    void ring(V3 p,float radius,float width,Color c,int count=72,float gap=0) {
        const float step = Tau/static_cast<float>(count);
        for (int i=0;i<count;++i) {
            const float angle=static_cast<float>(i)*step;
            const V3 u=ray(angle), v=ray(angle+step*(1-gap));
            m.quad(p+u*radius,p+u*(radius+width),p+v*(radius+width),p+v*radius,c);
        }
    }
    void lozenge(V3 p, V3 major, V3 minor, Color c) {
        m.quad(p+major,p+minor,p-major,p-minor,c);
    }
    // Compass rose at the crossing of the nave and the two cloisters.
    void rose(V3 p,float r,Color trim,int petals) {
        const Color dark=shade(trim,.42f);
        ring(p,r*.90f,r*.115f,dark);
        p.y+=.003f;
        ring(p,r*.92f,.045f,trim);
        ring(p,r*.99f,.035f,trim);
        ring(p,r*.83f,.022f,trim);
        ring(p,r*.86f,.033f,trim,petals*6,.32f);
        ring(p,r*.31f,.13f,dark);
        ring(p,r*.37f,.033f,trim);
        ring(p,r*.20f,.06f,trim);
        const float step=Tau/static_cast<float>(petals);
        p.y+=.003f;
        for (int i=0;i<petals;++i) {
            const float a=step*static_cast<float>(i);
            const V3 u=ray(a),v=cross(Up,u);
            lozenge(p+u*(.955f*r),u*(.09f*r),v*(.038f*r),trim);
            const V3 tip=p+u*(.84f*r),root=p+u*(.32f*r);
            for (float sign : {-1.f,1.f}) {
                const V3 b=p+ray(a+sign*step*.41f)*(.53f*r);
                strip(root,b,.048f,dark);
                strip(tip,b,.045f,trim);
                strip(b,p+ray(a+sign*step*.5f)*(.76f*r),.025f,trim);
            }
            lozenge(p+u*(.59f*r),u*(.14f*r),v*(.033f*r),dark);
            lozenge(p+u*(.155f*r),u*(r*(i%2?.12f:.24f)),v*(.027f*r),trim);
        }
    }

    // Four orders once shared this cathedral. The narthex bears their common rose.
    void medallion(V3 p,float r,int id) {
        if (id==0) {
            rose(p,r,0xb49b67,12);
            return;
        }
        const Color trim=id==1?0x94bdc3:(id==2?0xd49b54:0xb2734b);
        const Color inset=id==1?0x2f4656:(id==2?0x472e29:0x2e222e);
        const Color rune=id==1?0x76a3b7:(id==2?0xbc6030:0xb34237);
        ring(p,.895f*r,.115f*r,inset,96);
        p.y+=.003f;
        ring(p,.91f*r,.056f,trim,96);
        ring(p,.988f*r,.04f,trim,96);
        ring(p,.876f*r,.027f,trim,96);
        for(int i=0;i<48;++i) {
            const float a=Tau*static_cast<float>(i)/48;
            const V3 u=ray(a),v=cross(Up,u),q=p+u*(.955f*r);
            if (i%4==0) {
                lozenge(q,u*(.095f*r),v*(.031f*r),trim);
                lozenge(q+Up*.002f,u*(.045f*r),v*(.013f*r),rune);
            } else {
                strip(q-v*.093f,q+v*.093f,.033f,trim);
                strip(q-u*.094f,q+u*.094f+v*.041f,.032f,trim);
            }
        }
        p.y+=.003f;
        if (id==1) {
            // The western ossuary. A six-fold frost seal, bisected by three crystal prisms.
            ring(p,.24f*r,.16f,inset);
            ring(p,.235f*r,.036f,trim);
            ring(p,.56f*r,.034f,rune);
            for (int i=0;i<6;++i) {
                const float angle=static_cast<float>(i)*Tau/6;
                const V3 u=ray(angle),v=cross(Up,u);
                strip(p+u*.28f,p+u*(.77f*r),.086f,trim);
                lozenge(p+u*(.745f*r),u*.58f,v*.16f,trim);
                lozenge(p+u*.45f,u*.42f,v*.16f,rune);
                const V3 peak=ray(angle+Tau/12);
                for (float sign : {-1.f,1.f}) {
                    strip(p+u*1.08f,p+u*2.38f+v*(sign*1.24f),.068f,inset);
                    strip(p+u*2.16f,p+u*3.18f+v*(sign*.98f),.09f,trim);
                    strip(p+u*2.88f,p+u*3.45f+v*(sign*.49f),.059f,rune);
                    strip(p+u*1.61f,p+u*2.91f+v*(sign*1.97f),.034f,rune);
                }
                lozenge(p+peak*3.51f,peak*.42f,cross(Up,peak)*.15f,inset);
            }
        } else if (id==2) {
            // The golden garden. A stylised tree with a sun between its boughs.
            const V3 crown=p-South*2.46f;
            ring(crown,.52f,.12f,trim,32);
            ring(crown,.32f,.13f,rune,32);
            lozenge(p+South*.91f-Up*.003f,South*1.91f,East*.24f,inset);
            for(float sign : {-1.f,1.f}) {
                const V3 side=East*sign;
                strip(p+South*2.11f,p+side*.44f,.14f,trim);
                strip(p+side*.44f,p+side*1.46f-South*1.08f,.11f,trim);
                strip(p+side*1.46f-South*1.08f,p+side*1.46f-South*2.58f,.08f,trim);
                strip(p+side*1.46f-South*1.08f,p+side*2.74f-South*1.62f,.074f,trim);
                strip(p+South*1.11f,p+side*2.41f,.11f,trim);
                strip(p+side*2.41f,p+side*3.45f,.07f,trim);
                strip(p+side*2.41f,p+side*2.91f-South*.89f,.068f,trim);
                for (int j=0;j<4;++j) {
                    const float h=static_cast<float>(j);
                    const V3 toe=p+South*(3.61f-.71f*h)+side*(.71f+.82f*h);
                    const V3 knee=p+South*(2.45f-.53f*h)+side*(.13f+.61f*h);
                    strip(p+South*2.14f,knee,.11f,inset);
                    strip(knee,toe,.074f,trim);
                }
                for (int j=1;j<10;++j) {
                    const V3 u=ray(sign*(Tau*.5f-.132f*static_cast<float>(j)));
                    const V3 end=p+u*3.47f;
                    lozenge(end,u*.42f,cross(Up,u)*.16f,j%2?trim:rune);
                    lozenge(end*.82f+p*.18f,u*.18f,cross(Up,u)*.08f,inset);
                }
            }
        } else {
            // The bell king's eclipse. Leave the centre dark for enemy telegraphs.
            ring(p,.31f*r,.31f,inset);
            ring(p+Up*.004f,.323f*r,.043f,rune);
            ring(p,.61f*r,.066f,inset,96);
            ring(p+Up*.004f,.64f*r,.037f,trim,96,.12f);
            ring(p,.73f*r,.034f,rune,96);
            for (int i=0;i<24;++i) {
                const float angle=static_cast<float>(i)*Tau/24;
                const V3 u=ray(angle),v=cross(Up,u);
                const V3 root=p+u*4.53f,tip=p+u*(i%2?2.64f:1.69f)+v*.63f;
                m.tri(root-v*.31f-Up*.003f,root+v*.31f-Up*.003f,tip-Up*.003f,inset);
                strip(root-v*.31f+Up*.007f,tip+Up*.007f,.055f,trim);
                lozenge(p+u*5.74f+Up*.003f,u*.73f,v*.18f,inset);
                lozenge(p+u*5.74f+Up*.007f,u*.44f,v*.061f,rune);
            }
            for (float sign : {-1.f,1.f}) {
                const V3 a=p+East*(1.61f*sign),b=p+South*.54f,d=p-South*.54f;
                strip(a,b,.092f,trim);
                strip(a,d,.092f,trim);
            }
            lozenge(p,South*.8f,East*.31f,rune);
        }
    }

    void runner(float z,float lengthZ) {
        const V3 start{0,.014f,z};
        const V3 end=start+South*lengthZ;
        const int rows=static_cast<int>(lengthZ*4);
        for (int j=0;j<rows;++j) {
            const V3 q=start+South*(.25f*static_cast<float>(j));
            const float left=rng.range(1.12f,1.22f),right=rng.range(1.12f,1.22f);
            const Color dye=shade(lit(q,0x471e2d),rng.range(.88f,1.08f));
            m.quad(q-East*left,q-East*left+South*.25f,q+East*right+South*.25f,q+East*right,dye);
        }
        for (float sign : {-1.f,1.f}) {
            const V3 side=East*sign;
            for (float offset : {.86f,1.04f})
                strip(start+side*offset+Up*.004f,end+side*offset+Up*.004f,.032f,Brass);
            for (float k=.25f;k<lengthZ;k+=.5f)
                lozenge(start+side*.95f+Up*.006f+South*k,South*.11f,East*.072f,Brass);
        }
    }

    // Irregular chipped stones. Open seams expose the dark mortar bed.
    void flag(V3 p,float w,float h,Color base) {
        const float x=.5f*w-rng.range(.009f,.024f), z=.5f*h-rng.range(.009f,.024f);
        const float ch=rng.range(.03f,std::min(x,z)*.6f);
        const V3 points[5] = {{-x,0,-z},{-x,0,z},{x-ch,0,z},{x,0,z-ch},{x,0,-z}};
        const float yaw= rng.range()>.5f?1.f:-1.f;
        Color stone=shade(base,rng.range(.875f,1.115f));
        p.y=rng.range(-.024f,0);
        for (int i=0;i<5;++i) {
            const V3 u=points[i]*yaw,v=points[(i+1)%5]*yaw;
            const V3 a=p+u*.953f,b=p+v*.953f;

            const float grain=rng.range(.963f,1.035f);
            auto facet=[&](V3 q,V3 r,V3 s) {
                const Color material=lit((q+r+s)/3,stone);
                m.tri(q,r,s,shade(material,grain));
            };
            const V3 pa=(p+a)*.5f,pb=(p+b)*.5f,ab=(a+b)*.5f;
            facet(p,pa,pb);
            facet(pa,a,ab);
            facet(ab,b,pb);
            facet(pa,ab,pb);
            const Color edge=lit((a+b)*.5f,stone);
            m.quad(a,p+u-Up*.04f,p+v-Up*.04f,b,shade(edge,1.14f));

        }
        if (rng.range()<.3f) {
            V3 start=p+V3{x*yaw,.002f,rng.range(-z*.7f,z*.7f)};
            for (int i=0;i<3;++i) {
                const V3 next=start+V3{-yaw*x*.44f,0,rng.range(-.14f,.14f)};
                strip(start,next,rng.range(.011f,.032f),shade(stone,.48f));
                start=next;
            }
        }
    }

    void deck(const Court& place,int id) {
        const V3 center{place.x,0,place.z};
        const bool westEast = id==4 || id==5;
        m.box(center-Up*1.35f,{place.width,2.61f,place.depth},0x202d33);
        const int columns=std::max(3,static_cast<int>(place.width/1.32f+.5f));
        const int rows=std::max(4,static_cast<int>(place.depth/1.02f+.5f));
        const float h=place.depth/static_cast<float>(rows);
        const float w=place.width/static_cast<float>(columns);
        for (int i=0;i<rows;++i) {
            const float z=place.z-.5f*place.depth+h*(static_cast<float>(i)+.5f);
            float x=place.x-.5f*place.width;
            for (int j=0;j<columns+i%2;++j) {
                const float dx=(i%2 && (!j || j==columns))?w*.5f:w;
                const V3 p{x+.5f*dx,0,z};
                Color stone=place.stone;
                if (id>=4) {
                    const float d=std::abs(westEast?z:p.x);
                    stone=shade(stone,d>1.6f?.83f:1.07f);
                } else {
                    const float d=std::sqrt(distance2(p,place.x,place.z));
                    const float radius=(id==3)?7.7f:(id==0?4.6f:4.8f);
                    stone=shade(stone,d<radius*.84f?1.05f:(d<radius*1.02f?.82f:1.f));
                }
                flag(p,dx,h,shade(stone,.68f+.32f*sat(-shore(p)*.6f)));
                x+=dx;
            }
        }
        for (bool side : {false,true}) {
            const float length=side?place.depth:place.width;
            const V3 out=side?East:South, along=side?South:East;
            for (float sign : {-1.f,1.f}) {
                for (float i=.5f;i<length;i+=1) {
                    const V3 edge=center+out*(sign*.5f*(side?place.width:place.depth))+along*(i-.5f*length);
                    if (shore(edge+out*(sign*.1f))<0) continue;
                    const Color c=lit(edge,shade(place.stone,rng.range(.8f,1.13f)));
                    const float height=rng.range(.015f,.09f);
                    m.box(edge-out*(sign*.07f)+Up*(height-.23f),along*.969f+out*.44f+Up*.46f,c);
                    m.box(edge-out*(sign*.07f)-Up*.6f,along*.99f+out*.57f+Up*.25f,shade(c,.65f));
                    m.box(edge-out*(sign*.07f)-Up*1.42f,along*.975f+out*.39f+Up*1.39f,shade(c,.47f));
                    strip(edge-out*(sign*.43f)-along*.49f+Up*.008f,edge-out*(sign*.43f)+along*.49f+Up*.008f,.041f,Brass);
                }
            }
        }
        if (id>=4) {
            const V3 out=westEast?South:East, along=westEast?East:South;
            const float length=westEast?place.width:place.depth;
            for (float sign : {-1.f,1.f}) {
                const V3 p=center+Up*.007f+out*(1.48f*sign);
                for (float t : {0.f,.19f}) {
                    const V3 q=p+out*(t*sign);
                    strip(q-along*(length*.5f),q+along*(length*.5f),.044f,Brass);
                }
                for (float i=.5f;i<length;i+=1) {
                    const V3 q=p+out*(.09f*sign)+along*(i-length*.5f);
                    lozenge(q+Up*.006f,along*.22f,out*.14f,Gold);
                }
            }
        } else {
            const float radius=id==3?7.7f:(id==0?4.6f:4.8f);
            medallion(center+Up*.016f,radius,id);
        }
    }

    // Profiled pillars, pointed arcades and hanging funeral cloth.
    void pillar(V3 foot,float height,float radius,bool spire=true) {
        const Color stone=shade(Slate,rng.range(.84f,1.08f));
        auto layer=[&](float a,float b,float ra,float rb,Color c) {
            m.rod(foot+Up*a,foot+Up*b,ra*radius,rb*radius,c,8);
        };
        m.box(foot+Up*.26f,{radius*2.6f,.52f,radius*2.6f},shade(stone,.7f));
        layer(.49f,.71f,1.36f,1.15f,Ash);
        layer(.71f,height-.28f,1,.86f,stone);
        layer(.74f,.83f,1.09f,1.09f,Brass);
        if (height<1.2f) return;
        for (int i=0;i<8;++i) {
            const V3 u=ray(Tau*static_cast<float>(i)/8)*radius;
            m.rod(foot+Up*.76f+u*.97f,foot+Up*(height-.32f)+u*.85f,.125f*radius,.11f*radius,Ash,5);
        }
        layer(height-.49f,height-.4f,.97f,1.07f,Brass);
        layer(height-.4f,height-.14f,1.07f,1.28f,Ash);
        layer(height-.14f,height,1.32f,1.32f,stone);
        if (!spire) return;
        const float cap=height+radius*2.9f;
        layer(height,cap,1.18f,.07f,Verdigris);
        layer(cap,cap+radius,.16f,.01f,Gold);
        for (float sign : {-1.f,1.f}) {
            const V3 q=foot+Up*height+East*(sign*radius);
            m.rod(q,q+Up*radius*1.48f,.3f*radius,.012f,Brass,5);
        }
    }

    // A two-centred lancet arch. Build each side from its spring line to the apex.
    void lancet(V3 p,float radius,float rise,float thickness,Color c,bool trim=true) {
        for (float sign : {-1.f,1.f}) {
            V3 last=p+East*(sign*radius);
            for (int i=1;i<=8;++i) {
                const float t=static_cast<float>(i)/8;
                const V3 next=p+East*(sign*radius*(1-t*t))+Up*(rise*(1.44f*t-.44f*t*t));
                m.rod(last,next,thickness,thickness,shade(c,rng.range(.87f,1.1f)),6);
                if (trim) {
                    const V3 shift=South*thickness+Up*(thickness*.32f);
                    m.rod(last+shift,next+shift,thickness*.18f,thickness*.18f,Brass,4);
                }
                last=next;
            }
        }
        if (trim) {
            const V3 key=p+Up*rise;
            m.rod(key-Up*thickness,key+Up*thickness*2,.84f*thickness,.05f,Gold,5);
        }
    }

    void banner(V3 top,float width,float drop,Color c) {
        m.rod(top-East*width*.68f,top+East*width*.68f,.063f,.063f,Gold,6);
        const auto point=[&](float u,float v) {
            const float waves=.075f*std::sin(13*u+.8f*v)+.22f*std::sin(v*3.5f);
            return top+V3{width*(u-.5f)+.13f*v*v,-drop*v,waves+.12f};
        };
        for (int i=0;i<14;++i) {
            const float u=static_cast<float>(i)/14,v=static_cast<float>(i+1)/14;
            const float end=1-std::abs(u-.46f)*.4f-rng.range(0,.08f);
            const Color dye=(i==1||i==12)?Brass:shade(c,rng.range(.79f,1.13f));
            for (int k=0;k<6;++k) {
                const float a=static_cast<float>(k)*.13f,b=a+.13f;
                m.quad(point(u,a),point(u,b),point(v,b),point(v,a),dye);
            }
            m.tri(point(u,.78f),point(u,end),point(v,.78f),dye);
            m.tri(point(u,end),point(v,end-rng.range(0,.12f)),point(v,.78f),shade(dye,.84f));
        }
        // The bell's slit eye sewn into each banner.
        for (float sign : {-1.f,1.f}) {
            const V3 n=South*.13f;
            const V3 a=point(.5f,.18f)+n,b=point(.5f+sign*.19f,.32f)+n,d=point(.5f,.46f)+n;
            m.rod(a,b,.024f,.024f,Gold,4);
            m.rod(b,d,.024f,.024f,Gold,4);
        }
        m.rod(point(.5f,.12f)+South*.16f,point(.5f,.63f)+South*.16f,.042f,.017f,Gold,4);
    }

    void arcade(float x,float z,float span,float spring,int bays,bool broken=false) {
        const float center=x-static_cast<float>(bays)*span*.5f;
        for (int i=0;i<=bays;++i) {
            const V3 foot{center+static_cast<float>(i)*span,-2.4f,z};
            const float top=spring+2.4f;
            const bool ruin=broken && (i==0 || i==bays);
            pillar(foot,ruin?top*.47f:top,.68f,!ruin);
            if (!i || ruin || (broken && i==1)) continue;
            const V3 p=foot+Up*(top-.28f)-East*span*.5f;
            lancet(p,span*.5f,span*.65f,.34f,Ash);
            for (float side : {-1.f,1.f}) {
                const V3 root=p+East*(side*span*.205f);
                lancet(root,span*.2f,span*.29f,.11f,Ash,false);
            }
            m.rod(p-Up*top,p+Up*.1f,.125f,.125f,Ash,6);
            const V3 crown=p+Up*span*.4f;
            for (int j=0;j<12;++j) {
                const float angle=static_cast<float>(j)*Tau/12;
                const V3 a=crown+(East*std::cos(angle)+Up*std::sin(angle))*span*.118f;
                const V3 b=crown+(East*std::cos(angle+Tau/12)+Up*std::sin(angle+Tau/12))*span*.118f;
                m.rod(a,b,.071f,.071f,Brass,4);
            }
        }
    }

    void bell() {
        const V3 center{0,1.25f,-42.5f};
        const Color bronze=0x9b6a3e;
        auto tier=[&](float y0,float y1,float r0,float r1,Color c) {
            m.rod(center+Up*y0,center+Up*y1,r0,r1,c,28);
        };
        tier(-.7f,.7f,.19f,.14f,Brass);
        m.ball(center-Up*.77f,{.36f,.44f,.36f},Gold,12,6);
        tier(0,.13f,2.5f,2.51f,Gold);
        tier(.13f,.47f,2.5f,2.02f,bronze);
        tier(.47f,.67f,2.05f,2.05f,Brass);
        tier(.67f,1.44f,2,1.66f,bronze);
        tier(1.44f,3.63f,1.66f,1.38f,0x805638);
        tier(3.63f,4.1f,1.39f,.97f,Brass);
        tier(4.1f,4.32f,.97f,.46f,bronze);
        tier(4.32f,5.5f,.25f,.25f,Brass);
        tier(.91f,.99f,1.94f,1.9f,Gold);
        tier(1.34f,1.46f,1.76f,1.72f,Brass);
        tier(3.31f,3.46f,1.5f,1.49f,Gold);
        for (int i=0;i<16;++i) {
            const float a=Tau*static_cast<float>(i)/16;
            const V3 low=center+ray(a)*1.67f+Up*1.48f;
            const V3 high=center+ray(a)*1.5f+Up*3.32f;
            for (float sign : {-1.f,1.f}) {
                const V3 mid=center+ray(a+sign*.145f)*1.63f+Up*2.52f;
                m.rod(low,mid,.029f,.064f,Brass,4);
                m.rod(high,mid,.029f,.064f,Brass,4);
            }
            m.rod(center+ray(a)*1.62f+Up*2.15f,center+ray(a)*1.55f+Up*2.8f,.087f,.026f,Scar,4);
        }
        // A radial crown of forged thorns behind the bell.
        const V3 halo=center+Up*2.4f-South*1.45f;
        for (int j=0;j<48;++j) {
            const float a=Tau*static_cast<float>(j)/48;
            const V3 u=East*std::cos(a)+Up*std::sin(a);
            const V3 v=East*std::cos(a+Tau/48)+Up*std::sin(a+Tau/48);
            m.rod(halo+u*3.45f,halo+v*3.45f,.067f,.067f,Brass,5);
            m.rod(halo+u*3.35f,halo+v*3.35f,.021f,.021f,Scar,4);
            m.rod(halo+u*3.45f,halo+u*(j%3?3.81f:4.55f),.1f,.005f,Gold,4);
        }
        m.box(center+Up*5.54f,{10,.55f,.74f},Coal);
        for (float sign : {-1.f,1.f}) {
            const V3 p{sign*4.9f,-2.5f,-42.5f};
            pillar(p,9.8f,1.19f);
            banner(p+Up*8.7f+South*1.2f,1.74f,5.82f,0x891e22);
        }
        lancet(center+Up*5.86f,4.9f,5,.51f,Slate);
        for (float sign : {-1.f,1.f}) {
            arcade(sign*8.7f,-43.5f,4.1f,4,2);
        }
    }

    void lamp(const Beacon& light) {
        const V3 p{light.x,0,light.z};
        const Color stone=mix(Slate,light.fire,.31f);
        m.box(p+Up*.1f,{.73f,.24f,.73f},stone,Tau/8);
        m.rod(p+Up*.2f,p+Up*.32f,.42f,.31f,Brass);
        m.rod(p+Up*.32f,p+Up*.91f,.26f,.185f,stone);
        m.rod(p+Up*.91f,p+Up*1.19f,.22f,.46f,Brass);
        m.rod(p+Up*1.19f,p+Up*1.25f,.46f,.46f,Coal);
        m.rod(p+Up*1.25f,p+Up*1.29f,.41f,.37f,light.fire);
        for (int i=0;i<5;++i) {
            const V3 u=ray(Tau*static_cast<float>(i)/5);
            m.rod(p+Up*1.19f+u*.42f,p+Up*1.59f+u*.47f,.069f,0,Gold,4);
        }
        for (int j=0;j<6;++j) {
            const V3 q=p+ray(rng.range(0,Tau))*rng.range(.52f,.87f);
            const float h=rng.range(.11f,.44f);
            if (shore(q)>.12f) continue;
            const V3 wick=q+Up*h;
            m.rod(q,wick,.061f,.059f,0xf3daaa,5);
            m.rod(wick,wick+Up*.14f,.049f,0,light.fire,4);
        }
    }

    void grass(V3 p,int kind) {
        const Color straw=kind==1?0x619aa6:(kind==2?0xc68c41:0x87804c);
        for (int k=0;k<10;++k) {
            const float angle=rng.range(0,Tau);
            const V3 outward=ray(angle),v=cross(Up,outward)*rng.range(.017f,.052f);
            const V3 root=p+outward*rng.range(.01f,.18f)-Up*.046f;
            const V3 tip=root+Up*rng.range(.13f,.53f)+outward*rng.range(.055f,.21f);
            m.tri(root-v,root+v,tip,shade(straw,rng.range(.44f,1.12f)));
        }
    }

    void branch(V3 p,V3 dir,float radius,int depth,bool autumn) {
        const V3 next=p+dir;
        m.rod(p,next,radius,radius*.7f,autumn?0x5d4030:0x3a5058,5);
        if (depth>0) {
            const float turn=rng.range(0,Tau);
            for (float sign : {-1.f,1.f}) {
                const V3 fork=dir*.74f+ray(turn)*sign*length(dir)*rng.range(.27f,.75f)+Up*rng.range(-.23f,.23f);
                branch(next,fork,radius*.64f,depth-1,autumn);
            }
        } else if (autumn) {
            for (int k=0;k<4;++k) {
                const V3 q=next+ray(rng.range(0,Tau))*rng.range(.06f,.7f)+Up*rng.range(-.16f,.22f);
                const Color c=shade(k%3?0xe4982e:0xbc5024,rng.range(.7f,1.21f));
                for (int j=0;j<10;++j) {
                    const V3 u=ray(rng.range(0,Tau)),w=cross(Up,u);
                    const V3 a=q+u*rng.range(.04f,.56f);
                    m.tri(a-w*.12f,a+w*.13f,a+u*.28f+Up*rng.range(-.44f,.39f),shade(c,rng.range(.7f,1.28f)));
                }
            }
        } else if (rng.range()<.13f) {
            const V3 end=next-Up*rng.range(.28f,.92f);
            m.rod(next,end,.018f,.018f,Ash,4);
            m.rod(end,end-Up*.21f,.08f,0,Wisp,4);
        }
    }
    void tree(V3 p,bool autumn,float size) {
        const auto firstFace=m.faces.size();
        const V3 fork=p+Up*(size*2.33f)+East*(size*.47f);
        m.rod(p-Up*.51f,fork,.7f*size,.39f*size,autumn?0x4f3228:0x3b494f,7);
        for (int i=0;i<8;++i) {
            const V3 u=ray(Tau*static_cast<float>(i)/8);
            m.rod(p+Up*size,p+u*(size*1.62f),.29f*size,.024f,Coal,5);
            const V3 first=u*rng.range(.61f,1.67f)+Up*rng.range(.24f,1.65f);
            branch(fork,first*size,size*.25f,4,autumn);
        }
        // Wind prunes each crown away from the playable lanes and the camera.
        auto prune=[&](V3& v) {
            const bool shoreTree=p.x>34.f;
            const float intrusion=shoreTree?p.x-v.x:v.z-p.z;
            if (intrusion<=.35f) return;
            const float bend=intrusion-.35f;
            if (shoreTree) v.x+=bend-bend/(1+bend*.25f);
            else v.z-=bend-bend/(1+bend*.79f);
        };
        for (auto i=firstFace;i<m.faces.size();++i) {
            auto& face=m.faces[i];
            prune(face.a);
            prune(face.b);
            prune(face.c);
        }
    }

    void rubble(V3 position,float r,Color c) {
        const float h=r*rng.range(.22f,.66f);
        m.rod(position-Up*.07f,position+Up*h,r,.69f*r,c,5);
    }
    void dress(const Court& area,int id) {
        const V3 center{area.x,0,area.z};
        const Color leaf=id==1?0x8aaeb1:(id==2?0xe4992e:(id==3?0x9f3828:0xb18b51));
        const int litter=static_cast<int>(area.width*area.depth*(id==2?3.1f:1.36f));
        for (int i=0;i<litter;++i) {
            const V3 p=center+V3{rng.range(-.5f,.5f)*area.width,.033f,rng.range(-.5f,.5f)*area.depth};
            const float edge=shore(p);
            // Leave the centres legible from above, put larger stones on the perimeter.
            if (edge>-.2f || (edge<-2 && rng.range()<.69f)) continue;
            const float roll=rng.range();
            if (edge>-1.66f && roll<.14f) {
                grass(p,id);
            } else if (roll<.36f) {
                const Color rock=shade(area.stone,rng.range(.57f,1.39f));
                rubble(p,rng.range(.045f,edge>-.9f?.41f:.17f),rock);
            } else {
                const V3 u=ray(rng.range(0,Tau))*rng.range(.045f,.14f);
                const V3 v=cross(Up,u)*.52f;
                m.quad(p+u,p+v,p-u+Up*.036f,p-v,shade(leaf,rng.range(.61f,1.19f)));
            }
        }
        for (bool side : {false,true}) {
            const float dist=side?area.depth:area.width;
            const V3 along=side?South:East, out=side?East:South;
            for (float sign : {-1.f,1.f}) {
                for (float t=1;t<dist;t+=2) {
                    const V3 edge=center+out*(sign*.5f*(side?area.width:area.depth))+along*(t-.5f*dist);
                    if (shore(edge+out*(sign*.15f))<0) continue;
                    const bool fallen=rng.range()<.64f;
                    const float height=fallen?rng.range(.07f,.36f):rng.range(.55f,1.15f);
                    bool clearPost=std::abs(edge.x)<1.3f && edge.z>9;
                    for (const auto& b : Lanterns)
                        clearPost=clearPost || distance2(edge,b.x,b.z)<.76f;
                    if (!clearPost) {
                        m.box(edge+Up*(height*.5f),{.6f,height,.6f},lit(edge,area.stone));
                        m.box(edge+Up*height,{.72f,.15f,.72f},lit(edge,Ash));
                        if (!fallen)
                            m.rod(edge+Up*(height+.08f),edge+Up*(height+.48f),.23f,.02f,Brass,4);
                    }
                    if (fallen) {
                        for (int j=0;j<3;++j) {
                            const V3 q=edge+out*sign*rng.range(.45f,.96f)+along*rng.range(-.6f,.6f)-Up*rng.range(.34f,1.51f);
                            const float r=rng.range(.28f,.69f);
                            m.rod(q-Up*1.8f,q,r*1.43f,r,shade(area.stone,rng.range(.38f,.94f)),6);
                        }
                    }
                }
            }
        }
    }

    void relics() {
        // The western reliquary has half-flooded votive stones and blue corpse lights.
        for (int i=0;i<27;++i) {
            const V3 p{rng.range(-34,-17),-.4f,rng.range(-11.2f,-8.45f)};
            const float h=rng.range(1.05f,2.26f);
            const Color c=shade(Ash,rng.range(.68f,1.12f));
            const float w=rng.range(.53f,.92f);
            m.box(p,{w*1.35f,2.77f,.62f},Coal);
            m.box(p+Up*h*.5f,{w,h,.24f},c);
            m.box(p+Up*h,{w*1.16f,.19f,.35f},Brass);
            m.rod(p+Up*h,p+Up*(h+.49f),w*.56f,0,c,4);
            const V3 seal=p+Up*(h-.4f)+South*.14f;
            m.rod(seal-Up*.28f,seal+Up*.31f,.03f,.03f,Wisp,4);
            m.rod(seal-East*.17f,seal+East*.17f,.03f,.03f,Verdigris,4);
        }
        for (int j=0;j<10;++j) {
            const V3 p{-33.4f,0,static_cast<float>(j)*1.6f-7};
            for (int i=0;i<4;++i) {
                const float h=rng.range(.91f,3.25f);
                const V3 axis=Up*h+ray(rng.range(0,Tau))*.48f;
                const V3 mid=p+axis*.54f;
                m.rod(p-Up*2,mid,.49f,.24f,Verdigris,5);
                m.rod(mid,p+axis,.24f,0,i?0x5eb8cd:Wisp,5);
            }
        }

        // Isolated broken towers mark the causeway, leaving its entire width clear.
        for (float sign : {-1.f,1.f}) {
            pillar({sign*4.62f,-2.5f,-10.85f},5.5f,.78f);
            banner({sign*4.62f,2.88f,-9.85f},1.43f,2.86f,0x902823);
            pillar({sign*9.76f,-2.5f,-6.53f},6.2f,.72f);
            pillar({sign*9.76f,-2.5f,5.55f},4.11f,.72f,false);
            pillar({sign*15.15f,-2.5f,-4.35f},5.72f,.68f);
            banner({sign*15.15f,3.15f,-3.63f},1.24f,2.84f,sign<0?0x306c74:0xab452a);
            for (int i=0;i<6;++i) {
                const V3 p{sign*13.27f,-2.5f,-39.f+static_cast<float>(i)*3.74f};
                pillar(p,rng.range(4.7f,7.65f),.88f,i%2==0);
            }
        }
        arcade(-24,-12.55f,4.28f,2.46f,5,true);
        arcade(24,-12.55f,4.28f,2.11f,5,true);
        tree({-27,0,-10.12f},false,1.08f);
        tree({27,-.4f,-9.24f},true,.93f);
        tree({35.87f,0,1},true,.69f);
        tree({-10.42f,0,-11.42f},false,.66f);
        bell();
    }


    // Foam clings to the base of the masonry, breaking into triangular flecks.
    void foam() {
        for (const auto& area : Districts) {
            const V3 center{area.x,-1.466f,area.z};
            for (bool side : {false,true}) {
                const float width=side?area.depth:area.width;
                const float depth=side?area.width:area.depth;
                for (float sign : {-1.f,1.f}) {
                    const V3 n=side?East*sign:South*sign;
                    const V3 tangent=cross(Up,n);
                    const V3 start=center+n*(depth*.5f)-tangent*(width*.5f);
                    float last=.26f;
                    for (float d=0;d<width;d+=.25f) {
                        const V3 q=start+tangent*d;
                        if (shore(q+n*.31f)<0) continue;
                        const float outer=rng.range(.21f,.66f);
                        const V3 next=q+tangent*.25f;
                        const Color surf=shade(0x5da4b3,rng.range(.61f,1.1f));
                        m.quad(q,q+n*last,next+n*outer,next,surf);
                        if (rng.range()<.58f) {
                            const V3 crest=q+n*last;
                            m.tri(crest,crest+n*rng.range(.06f,.41f),next+n*outer,shade(surf,1.37f));
                        }
                        last=outer;
                    }
                }
            }
        }
    }

    void sea() {
        // Fixed topology, irregular facets. Highlights move independently above it.
        auto sample=[](float x,float z) {
            return V3{x+.32f*std::sin(8.4f*z+3*x),-1.55f+.053f*std::sin(3*x+6.4f*z),
                      z+.19f*std::sin(7*x-5.14f*z)};
        };
        for (int j=-60;j<28;++j) {
            const float z=static_cast<float>(j)*.96f;
            for (int i=-34;i<=34;++i) {
                const float x=static_cast<float>(i)*1.54f;
                const float d=shore({x,0,z});
                if (d<-3.f) continue;
                const float gleam=.5f+.5f*std::cos(1.7f*x+std::sin(8*z));
                Color seaColor=mix(0x102e39,0x29566b,gleam*.64f+.27f*std::sin(z*3-x));
                seaColor=mix(seaColor,0x357f82,sq(sat(1-d*.5f))*.88f);
                seaColor=shade(lit({x,0,z},seaColor),.86f);
                const V3 a=sample(x,z), b=sample(x,z+.96f),
                         c=sample(x+1.54f,z+.96f), e=sample(x+1.54f,z);
                m.tri(a,b,c,seaColor);
                m.tri(c,e,a,shade(seaColor,rng.range(.71f,1.23f)));
            }
        }
        for (int i=0;i<9700;++i) {
            const V3 p{rng.range(-48,48),-1.49f,rng.range(-52,21)};
            const float d=shore(p);
            if (d<.1f || (d>1.5f && rng.range()<.79f)) continue;
            const V3 u=East*rng.range(.08f,.81f),v=South*rng.range(.021f,.089f);
            lozenge(p,u,v,shade(d<1.36f?0x78babc:0x528399,rng.range(.43f,1.24f)));
        }
    }

    // Bake a soft directional shadow into the stone, so both render backends read
    // the same environment. Only elevated geometry casts, only the deck receives.
    void bakeShade() {
        constexpr int Width=576,Height=464;
        constexpr float Scale=8.f;
        std::vector<float> depth(Width*Height,0.f);
        auto project=[](V3 p) {
            return V3{(p.x+.60f*p.y+36)*Scale,p.y,(p.z+.433f*p.y+44)*Scale};
        };
        for (const auto& face : m.faces) {
            if (std::max({face.a.y,face.b.y,face.c.y}) < .16f || face.color>>24) continue;
            const V3 a=project(face.a),b=project(face.b),c=project(face.c);
            const V3 u=b-a,v=c-a;
            const float det=u.x*v.z-v.x*u.z;
            if (std::abs(det)<.001f) continue;
            const int x0=std::max(0,static_cast<int>(std::min({a.x,b.x,c.x})));
            const int x1=std::min(Width-1,static_cast<int>(std::max({a.x,b.x,c.x})));
            const int z0=std::max(0,static_cast<int>(std::min({a.z,b.z,c.z})));
            const int z1=std::min(Height-1,static_cast<int>(std::max({a.z,b.z,c.z})));
            for (int j=z0;j<=z1;++j) {
                const float dz=static_cast<float>(j)+.5f-a.z;
                for (int i=x0;i<=x1;++i) {
                    const float dx=static_cast<float>(i)+.5f-a.x;
                    const float s=(dx*v.z-dz*v.x)/det,t=(dz*u.x-dx*u.z)/det;
                    if (s<0 || t<0 || s+t>1) continue;
                    float& h=depth[j*Width+i];
                    h=std::max(h,a.y+u.y*s+v.y*t);
                }
            }
        }
        for (auto& face : m.faces) {
            const V3 p=(face.a+face.b+face.c)/3;
            if (p.y<-.1f || p.y>.14f || face.color>>24) continue;
            const V3 q=project(p);
            const int x=static_cast<int>(q.x),z=static_cast<int>(q.z);
            if (x<4 || x>=Width-4 || z<4 || z>=Height-4) continue;
            float weight=0;
            for (int j=-3;j<=3;++j) {
                for (int i=-3;i<=3;++i) {
                    if (depth[(z+j)*Width+x+i]>.13f)
                        weight+=static_cast<float>((4-std::abs(i))*(4-std::abs(j)));
                }
            }
            face.color=mix(face.color,0x0f1d2b,weight*(.31f/256));
        }
    }

    void skyline() {
        // The drowned city continues beyond the choir. Deep foundations keep
        // the horizon covered even at the extreme corners on wide displays.
        for (float x=-92;x<92;x+=4) {
            for (float z=-84;z<32;z+=4) {
                if (x>=-48 && x<48 && z>=-56 && z<24) continue;
                const V3 p{x,-1.64f,z};
                const float mist=.5f+.5f*std::cos(1.67f*x+std::sin(4.3f*z));
                m.quad(p,p+South*4,p+South*4+East*4,p+East*4,mix(0x102e39,0x29566b,mist*.61f));
            }
        }
        for (int i=-13;i<=13;++i) {
            const float x=static_cast<float>(i)*2.35f;
            const float height=rng.range(1.2f,5.8f);
            const V3 base{x,-1.67f,rng.range(-59,-54)};
            const Color wall=shade(0x203340,rng.range(.83f,1.21f));
            m.box(base+Up*(height*.5f),{2.2f,height,2.4f},wall);
            m.box(base+Up*height,{2.44f,.24f,2.7f},0x375362);
            m.rod(base+Up*height,base+Up*(height+4.9f),1.53f,0,0x243f4a,6);
            for (float side : {-1.f,0.f,1.f}) {
                const V3 q=base+East*(side*.53f)+South*1.21f;
                const Color recess=rng.range()<.22f?0x70817b:0x152832;
                m.quad(q-East*.11f,q+East*.11f,q+East*.11f+Up*(height-.51f),q-East*.11f+Up*(height-.51f),recess);
                m.tri(q-East*.11f+Up*(height-.51f),q+East*.11f+Up*(height-.51f),q+Up*(height-.23f),recess);
            }
        }
    }

    void build() {
        m.faces.reserve(235000);
        sea();
        for (int i=0;i<7;++i) {
            deck(Districts[i],i);
            dress(Districts[i],i);
        }
        for (const auto& b : Lanterns) lamp(b);
        relics();
        runner(-10,5.25f);
        runner(4.75f,5.25f);
        skyline();
        foam();
        bakeShade();
    }

    void animate(V3 hero,float time,int seals,int phase) {
        for (const auto& light : Lanterns) {
            if (distance2(hero,light.x,light.z)>480) continue;
            const V3 p{light.x,1.27f,light.z};
            const float beat=light.x*4+light.z*9+time*7;
            const float clearance=sat((distance2(hero,light.x,light.z)-.16f)*1.2f);
            const float height=(.8f+.13f*std::sin(beat))*(.19f+.81f*clearance);
            const V3 drift{.14f+.11f*std::sin(1.57f*beat),0,.09f*std::sin(.71f*beat)};
            const bool awakened=(light.z<-10 && seals>=2);
            const Color hot=light.fire==Wisp ? 0xffeaffff : 0xfffff5b5;
            const Color c=(awakened && phase>=2) ? 0xffff852f : light.fire;

            // Broken mirror trails on the sea beneath the braziers.
            for (int j=0;j<22;++j) {
                const float v=static_cast<float>(j)/22;
                const float wave=11*v+time*3+light.x;
                const V3 q{light.x+std::sin(3.8f*wave)*(.04f+v*.31f),
                           -1.455f,light.z+.4f+3.56f*v+std::sin(wave)*.17f};
                if (shore(q)<.12f) continue;
                const float width=(.36f+.19f*std::sin(wave*6))*(1-.51f*v);
                const Color reflected=mix(0x1f5058,c,(1-v)*.73f);
                lozenge(q,East*width,South*(.024f+.039f*sq(std::sin(wave))),reflected);
            }

            m.rod(p,p+drift+Up*height,.33f,0,c,6);
            m.rod(p+South*.2f,p+drift+Up*(height*.79f)+South*.21f,.19f,0,hot,5);
            for (int i=0;i<6;++i) {
                const float a=static_cast<float>(i)*Tau/6;
                const V3 start=p+ray(a)*.33f;
                m.rod(start,start+drift+Up*((.37f+.21f*std::sin(beat+a*9.45f))*(.23f+.77f*clearance)),.09f,0,c,4);
                const float t=std::fmod(time*.76f+a,1.f);
                const V3 ember=start+drift*t+East*t*.43f+Up*(t*1.36f+.27f);
                lozenge(ember,Up*(.033f-.023f*t),East*.019f,hot);
            }
        }
        // Arrange glints on fixed cells to prevent popping while the camera tracks.
        for (int i=0;i<10000;++i) {
            const V3 p{rng.range(-48,48),-1.47f,rng.range(-52,21)};
            if (distance2(hero,p.x,p.z)>425) continue;
            const float d=shore(p);
            if (d<.16f) continue;
            const float t=static_cast<float>(i%271)*2.542f+time*2.15f;
            const float amp=sq(sat(std::sin(t)));
            if (amp<.1f) continue;
            const V3 q=p+East*(.31f*std::cos(t));
            const V3 u=East*((i%7?.52f:1.15f)*amp);
            const V3 v=South*(.031f*amp);
            const Color tint=d<1.35f?0xffabd7dd:0x82d1e4;
            lozenge(q,u,v,shade(tint,.62f+.38f*amp));
        }
        // Copper leaves on the eastern shore, pale ash on the west.
        for (int i=0;i<460;++i) {
            const float a=rng.range(0,Tau);
            const float t=std::fmod(time*.17f+rng.range(),1.f);
            const V3 p{rng.range(-35,35)+t*3.7f+std::cos(a+6*t),5.7f*(1-t),rng.range(-42,12)+std::sin(a+t*8)};
            if (distance2(hero,p.x,p.z)>320) continue;
            const V3 u=ray(a+time*2.42f);
            const V3 v=(cross(Up,u)+Up*std::sin(a+time*4))*.035f;
            const Color c=p.x>16?0xffdd922d:(p.z<-17?0xffcb4421:0x98b2b8);
            lozenge(p,u*(p.x>16?.079f:.034f),v,shade(c,sat(10*t)*sat((1-t)*10)));
        }
    }
};
} // namespace cathedral_detail

void cathedral(Mesh& m) {
    cathedral_detail::Mason{m}.build();
}
void tideEffects(Mesh& m,V3 hero,float time,int seals,int phase) {
    cathedral_detail::Mason{m}.animate(hero,time,seals,phase);
}
} // namespace tide
