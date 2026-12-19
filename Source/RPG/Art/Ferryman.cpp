#include "Scene.h"

#include <cmath>

namespace tide {
namespace ferryArt {

constexpr float turn = 6.283185307f;
constexpr Color pearl = 0xE6F2F1, silk = 0x9AB2C5, silver = 0xCEE2F5;
constexpr Color midnight = 0x132639, sash = 0x206D82, frame = 0xB78543;
constexpr Color trim = 0xEABC68, fog = 0xFFA4F5FF, fire = 0xFFFFCE74;
constexpr V3 rise{0,1,0};

// A little faceted bell lamp suspended from the crooked end of the staff.
// The pendulum hangs freely below its chain as the keeper shifts his weight.
void lantern(Mesh& m, V3 hook, float time, bool settled) {
    const Color glow = settled ? fire : fog;
    const V3 top = hook + V3{.057f*std::sin(2.37f*time),-.202f,.03f*std::cos(2.37f*time)};
    const V3 base = top-rise*.371f;
    m.rod(hook,top,.01f,.014f,trim,5);
    m.rod(top,top-rise*.112f,.054f,.192f,frame,6);
    m.rod(top-rise*.102f,top-rise*.13f,.201f,.199f,trim,6);
    m.rod(top-rise*.131f,base,.126f,.11f,glow,6);
    m.rod(base,base-rise*.054f,.161f,.11f,trim,6);
    for (int i=0; i<6; ++i) {
        const float theta = turn*static_cast<float>(i)/6.f;
        const V3 out{std::cos(theta),0,std::sin(theta)};
        m.rod(top+out*.154f-rise*.123f,base+out*.129f,.018f,.014f,midnight,4);
        m.rod(top+out*.177f-rise*.117f,top+out*.222f-rise*.055f,.024f,0,trim,4);
    }
    const V3 clapper = base-rise*.113f;
    m.rod(base,clapper,.011f,.008f,trim,4);
    m.ball(clapper,{.037f,.061f,.037f},glow,5,2);
}

// A flickering will-o'-the-wisp with a hooked tail and two dark eyes.
void wisp(Mesh& m,V3 center,float time) {
    const float pulse = .111f + .009f*std::sin(time*5.f);
    m.ball(center,{pulse,.128f,pulse},fog,8,5);
    for (float sign : {-1.f,1.f}) {
        const V3 eye = center+V3{sign*.044f,.038f,.097f};
        m.ball(eye,{.014f,.024f,.014f},midnight,5,3);
        const V3 fin = center+V3{sign*.071f,.048f,-.015f};
        m.rod(fin,fin+V3{sign*.082f,.092f,-.037f},.038f,0,0xFF53CBDD,5);
    }
    V3 last = center-rise*.048f;
    for (int i=1; i<=6; ++i) {
        const float t = static_cast<float>(i)/6.f;
        const V3 next = center+V3{-.102f*t+.094f*std::sin(time*4.f-t*5.f)*t,
            -.048f-.214f*t,-.073f*t};
        m.rod(last,next,.087f*(1.f-t+1.f/6.f),.087f*(1.f-t),0xFF60D9F5,5);
        last = next;
    }
    for (int i=0; i<5; ++i) {
        const float u = static_cast<float>(i)*turn/5.f+time*1.84f;
        const V3 mote = center+V3{.221f*std::cos(u),.141f*std::sin(u*2.f),.166f*std::sin(u)};
        m.ball(mote,{.016f,.027f,.016f},fog,4,2);
    }
}

} // namespace ferryArt

void ferryman(Mesh& m, V3 p, float time, bool settled) {
    using namespace ferryArt;
    const float lift = .023f*std::sin(time*2.2f);
    const float breeze = .045f*std::sin(time*1.74f);
    const Color lining = settled ? 0xA3693E : sash;
    const Color light = settled ? fire : fog;
    const V3 robe = p+V3{0,lift,0};
    const V3 face = robe+V3{.018f*breeze,1.748f,.055f};
    const V3 palm = robe+V3{.568f,settled ? 1.079f : 1.249f,.267f};
    const V3 pole = p+V3{-.552f,.007f,.19f};
    const V3 grip = pole+V3{-.023f,1.173f+lift,0};

    // Deep pleats at the hem, tapering into a silver cord above the sash.
    constexpr int facets = 20;
    const auto point = [&](int i,float w,float h,float d,float sway) {
        const float theta = turn*static_cast<float>(i)/static_cast<float>(facets);
        const float fold = i%2 ? .882f : 1.f;
        return robe+V3{w*fold*std::sin(theta)+sway*breeze,h,d*fold*std::cos(theta)};
    };
    for (int i=0; i<facets; ++i) {
        auto rows = [&](int n, V3* r) {
            r[0]=point(n,.407f,.06f,.337f,1.f);
            r[1]=point(n,.425f,.105f,.373f,1.f);
            r[2]=point(n,.264f,.916f,.218f,.1f);
            r[3]=point(n,.261f,1.044f,.207f,.1f);
            r[4]=point(n,.357f,1.39f,.237f,0.f);
            r[5]=point(n,.433f,1.264f,.323f,.25f);
            r[6]=point(n,.45f,1.303f,.329f,.25f);
            r[7]=point(n,.382f,1.477f,.289f,0.f);
            r[8]=point(n,.21f,1.59f,.188f,0.f);
        };
        V3 a[9], b[9];
        rows(i,a);
        rows(i+1,b);
        const Color robes = i%2 ? shade(silver,.81f) : silver;
        const Color tint[] = {trim,robes,lining,robes,midnight,trim,i%2 ? silk : pearl,lining};
        for (int j=0; j<8; ++j) m.quad(a[j],b[j],b[j+1],a[j+1],tint[j]);
    }
    // Front stole, pendant and two low sweeping sleeves.
    for (float sign : {-1.f,1.f}) {
        const V3 lower = robe+V3{sign*.136f+breeze,.193f,.389f};
        const V3 waist = robe+V3{sign*.094f,1.044f,.231f};
        const V3 tip = robe+V3{breeze,.09f,.392f};
        m.quad(lower,waist,robe+V3{0,1.044f,.244f},tip,lining);
        m.rod(lower,waist,.014f,.01f,trim,4);
        m.rod(lower,tip,.012f,.014f,trim,4);
        const V3 shoulder = robe+V3{sign*.281f,1.352f,.047f};
        const V3 elbow = robe+V3{sign*.392f,1.04f,.119f};
        const V3 hand = sign > 0 ? palm : grip;
        const V3 cuff = hand+(elbow-hand)*.27f;
        m.rod(shoulder,elbow,.127f,.156f,silk,8);
        m.rod(elbow,cuff,.154f,.168f,silver,8);
        m.rod(cuff,cuff+(hand-cuff)*.371f,.173f,.136f,trim,8);
        m.ball(hand,{.081f,.067f,.074f},midnight,7,4);
        m.rod(robe+V3{sign*.277f,1.416f,.206f},robe+V3{0,1.183f,.324f},.014f,.012f,trim,4);
    }
    const V3 clasp = robe+V3{0,1.19f,.334f};
    m.ball(clasp,{.094f,.128f,.061f},trim,6,2);
    m.ball(clasp+V3{0,.005f,.039f},{.055f,.076f,.038f},light,6,2);

    // A dark interior framed by a high, open hood. The eyes stay visible
    // from the overhead camera, making this pilgrim distinct from archers.
    m.ball(face+V3{0,-.015f,.037f},{.178f,.19f,.166f},midnight,10,6);
    for (float sign : {-1.f,1.f}) {
        const V3 eye = face+V3{sign*.073f,.058f,.186f};
        m.rod(eye,eye+V3{-sign*.036f,-.012f,.012f},.018f,.022f,light,5);
        const V3 corner = face+V3{sign*.177f,.147f,.192f};
        const V3 hem = face+V3{sign*.224f,-.198f,.204f};
        const V3 side = face+V3{sign*.294f,.027f,-.051f};
        const V3 peak = face+V3{0,.24f,.271f};
        const V3 tip = face+V3{0,.352f,-.112f};
        const V3 back = face+V3{0,.063f,-.301f};
        const V3 neck = face+V3{sign*.242f,-.211f,-.155f};
        m.tri(peak,corner,tip,pearl);
        m.tri(corner,side,tip,silver);
        m.tri(tip,side,back,silk);
        m.tri(hem,side,corner,pearl);
        m.tri(hem,neck,side,silk);
        m.tri(neck,back,side,silver);
        m.tri(neck,back,face+V3{0,-.203f,-.236f},silk);
        m.rod(peak,corner,.027f,.017f,trim,5);
        m.rod(corner,hem,.018f,.021f,trim,5);
        m.rod(hem,hem-rise*.223f,.024f,.011f,lining,5);
        m.ball(hem-rise*.23f,{.033f,.054f,.034f},trim,6,2);
    }
    m.ball(face+V3{0,.211f,.284f},{.036f,.079f,.033f},light,5,2);

    const V3 crook = pole+V3{-.071f,2.013f,0};
    const V3 elbow = crook+V3{-.132f,.21f,.048f};
    const V3 hook = elbow+V3{-.283f,-.055f,.048f};
    m.rod(pole,grip,.028f,.04f,0x634534,7);
    m.rod(grip,crook,.039f,.054f,0x634534,7);
    m.rod(crook,elbow,.075f,.052f,frame,7);
    m.rod(elbow,hook,.058f,.039f,trim,7);
    m.rod(crook,crook+V3{.063f,.285f,-.021f},.057f,0,trim,6);
    m.rod(pole,pole+rise*.183f,.048f,.039f,trim,6);
    m.ball(crook,{.084f,.105f,.085f},light,6,2);
    lantern(m,hook,time,settled);
    const V3 home = settled ? robe+V3{.374f,1.814f,-.054f} : palm+rise*.398f;
    wisp(m,home+V3{.096f*std::sin(time*1.59f),.061f*std::sin(time*2.86f),.053f*std::cos(time*1.59f)},time);
}

} // namespace tide
