#include "Scene.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace tide {
namespace knights {

constexpr float halfTurn = 3.14159265f;
constexpr V3 up{0,1,0}, right{1,0,0}, front{0,0,-1};
constexpr Color midnight = 0x10131F, leather = 0x482F30, bone = 0xFFF1CB;
constexpr Color gold = 0xEBA741, silver = 0xCEE4F4, paleGold = 0xFFE8A1;
constexpr Color ember = 0xFFFF551C, frost = 0xFF82FFFF;

static float sat(float x) { return std::clamp(x, 0.f, 1.f); }

static float ramp(float a, float b, float x) {
    const float t = sat((x-a)/(b-a));
    return t*t*(3.f - 2.f*t);
}

static V3 blend(V3 a, V3 b, float amount) { return a+(b-a)*amount; }

static V3 aim(float yaw, float pitch) {
    const float horizontal = std::cos(pitch);
    return {std::sin(yaw)*horizontal, std::sin(pitch), -std::cos(yaw)*horizontal};
}

// A right-handed coordinate frame for each limb. The sword and gauntlet
// share a wrist, while the two-segment IK keeps the feet planted on turns.
struct Frame {
    V3 p{}, x = right, y = up, z = {0,0,1};
    V3 vector(V3 v) const { return x*v.x + y*v.y + z*v.z; }
    V3 operator()(V3 v) const { return p+vector(v); }
    Frame rotate(float yaw, float pitch, float roll = 0) const {
        const float a = std::cos(yaw), b = std::sin(yaw);
        const float c = std::cos(pitch), d = std::sin(pitch);
        const float e = std::cos(roll), f = std::sin(roll);
        const V3 u = x*a + z*b, w = z*a - x*b, v = y*c + w*d;
        return {p,u*e + v*f,v*e - u*f,w*c - y*d};
    }
};

static Frame along(V3 start, V3 end, V3 hint = right) {
    const V3 axis = unit(end-start);
    if (std::abs(dot(axis, hint)) > .98f)
        hint = std::abs(axis.z) > .98f ? up : front;
    const V3 z = unit(cross(hint, axis));
    return {start, cross(axis, z), axis, z};
}

static V3 joint(V3 a, V3 b, V3 bend, float length) {
    const V3 delta = b-a;
    const V3 dir = unit(delta);
    const float h = std::sqrt(std::max(0.f, length*length-.25f*dot(delta,delta)));
    return (a+b)*.5f + unit(bend - dir*dot(bend,dir))*h;
}

struct Palette {
    Color armor, edge, cloth, brass, soul;
    float scale, width;
};

static Palette colors(Kind kind, int phase,int uniform) {
    if(kind==Kind::Boss&&uniform>=1&&uniform<=7){
        static constexpr Palette rail[]={
            {0x195161,0xa3c3ba,0x136b66,0xd29950,0xffa8ffee,1.51f,1.28f},
            {0x273952,0xd7edff,0x5581bc,0xc4b6a5,0xff7cefff,1.43f,1.08f},
            {0x612e42,0xf7e5db,0xb6383d,0xe7b86a,0xfff6cbc5,1.42f,1.14f},
            {0x33243e,0xd5d2f1,0x512c63,0xe8b973,0xffff9afd,1.57f,1.03f},
            {0x135c6e,0xbdf4fb,0x384583,0xa9c0da,0xffe7fffb,1.53f,1.12f},
            {0x57312b,0xf8deb1,0xc6522b,0xf9b34d,0xffffa54e,1.51f,1.36f},
            {0x531e2d,0xffc39e,0xca2139,0xffb64e,0xffff673e,1.56f,1.19f}
        };
        auto outfit=rail[uniform-1];
        if(phase==2){
            outfit.armor=mix(outfit.armor,0x8b2422,.35f);
            outfit.edge=mix(outfit.edge,0xffc284,.37f);
            outfit.soul=0xffff6829;
        }
        return outfit;
    }
    switch (kind) {
    case Kind::Hero:
        if(phase==2)return {0x344d68,0xa3f4ff,0xf3f5ef,0xb5dce3,frost,1.f,1.f};
        return {0x94ABC7,bone,0xEE1E39,gold,frost,1.f,1.f};
    case Kind::Archer: return {0x323759,0x949DB9,0x396599,0xE0A85F,0xFF4DD7FF,.99f,.9f};
    case Kind::Brute: return {0x5F4952,0xDD975C,0x9A251E,0xDA8544,ember,1.23f,1.26f};
    case Kind::Boss:
        if (phase >= 2)
            return {0x492432,0xECB97B,0xBA1F21,0xFFAD45,0xFFFF8B19,1.52f,1.18f};
        return {0x224559,0xADCDCA,0x135A74,0xFFBF56,0xFF41ECFF,1.52f,1.18f};
    case Kind::Guard: return {0x34465D,0x90A298,0x852C3A,0xC59157,ember,1.01f,1.f};
    }
    return {};
}

// Body-space key poses. Time drives idle motion, progress drives attacks,
// so a combat hit stop also holds the corresponding key pose.
struct Motion {
    Frame hips, body, head;
    V3 grip, offHand, blade, offBlade;
    float stride = 0, run = 0, tuck = 0, collapse = 0;
    float sweep = 0, direction = 1, pitch = 0, arc = 0;
    float offSweep = 0, offPitch = 0, offArc = 0;

    explicit Motion(const Pose& in) {
        const float t = sat(in.progress);
        const float clock = in.time;
        const bool hero = in.kind == Kind::Hero, caster = in.kind == Kind::Archer;
        const bool brute = in.kind == Kind::Brute, king = in.kind == Kind::Boss;
        const bool hammer = hero && in.weapon == 1, dual = hero && in.weapon == 2;
        const bool attacking = in.state == Act::Attack || in.state == Act::Heavy;
        const bool skill = in.state == Act::Skill;
        const bool windup = in.state == Act::Windup;
        const bool heavy = in.state == Act::Heavy || brute;
        const bool nova = king && in.variant == 2;
        const bool finisher = hero && in.state == Act::Attack && in.variant == 2;
        const bool reverse = in.variant == 1 && !heavy;
        const float breathing = std::sin(clock*2.8f);
        const float stun = in.state == Act::Stun ? 1.f-ramp(.14f,1.f,t) : 0.f;
        const float dodge = in.state == Act::Dodge ? std::sin(halfTurn*t) : 0.f;
        const float parry = in.state == Act::Parry ? ramp(0,.14f,t)*ramp(1,.48f,t) : 0.f;
        const float heal = in.state == Act::Heal ? ramp(0,.38f,t)*ramp(1,.68f,t) : 0.f;
        collapse = in.state == Act::Dead ? ramp(.03f,.86f,t) : 0.f;
        tuck = dodge*dodge;
        run = sat(in.moving) * (1.f - std::max({dodge,stun,collapse,heal}));
        stride = clock * (brute || king ? 8.f : 12.5f);
        const float swing = std::sin(stride)*run;
        const float bob = std::cos(stride*2.f)*.041f*run + .017f*breathing;
        const float hit = skill ? .45f : hero ? (heavy ? .5f : .36f) : .12f;
        const float draw = windup ? ramp(0,.83f,t) :
            (attacking || skill ? (hero || skill ? ramp(0,hit-.125f,t) : 1.f)*ramp(1,.63f,t) : 0.f);
        // The simulation owns duration. Keep the cutting edge at the hit time
        // for each weapon, even when a special changes its apparent windup.
        const float span = hammer ? .172f : dual ? .117f : .135f;
        const float cut = attacking || skill ? ramp(hit-span,hit+span,t) : 0.f;
        const float impact = std::sin(cut*halfTurn)*draw;
        direction = reverse ? -1.f : 1.f;
        const float width = hammer ? (heavy ? 1.62f : 2.23f) : finisher ? 2.31f : 1.78f;
        const float angle = nova ? 0.f : (1.f - cut*2.f)*width*direction;
        sweep = skill ? 3.7f-7.4f*cut : angle;
        pitch = heavy ? 1.29f-2.03f*cut : finisher ? -.15f+.35f*cut : (.41f-.79f*cut)*direction;

        const float roll = in.state == Act::Dodge ? -2.f*halfTurn*t : 0.f;
        hips.p = {.036f*swing,.91f+bob-.14f*impact+.08f*tuck-.68f*collapse, .26f*collapse};
        hips = hips.rotate(.13f*swing+.17f*draw*angle, roll + 1.45f*collapse);
        body = hips.rotate(-.2f*swing+.37f*draw*angle-.25f*parry+.08f,
            -.11f-.22f*run-.38f*impact+.18f*draw+.46f*stun-.4f*heal-.3f*tuck,
            -.06f*swing-.44f*stun-.1f*heal);
        if(hero&&in.grappling>0){
            const float leap=std::sin(halfTurn*in.grappling);
            body=body.rotate(-.31f*leap,-.49f*leap,.21f*leap);
        }
        head = body.rotate(-.16f*draw*angle-.09f, .13f+.12f*run-.17f*heal-.62f*stun);
        head.p = body({0,.618f,-.041f});
        grip = body({.468f, .075f+.07f*swing, -.246f+.28f*swing});
        offHand = body({-.46f, .11f-.07f*swing,-.232f-.28f*swing});
        const float restPitch = caster ? 1.27f : king || brute ? .75f : -.32f;
        blade = body.vector(aim((hero ? 1.03f : .85f)+.09f*swing, restPitch + .03f*breathing));
        if (hammer) {
            const V3 rest = body.vector(aim(1.25f+.047f*swing,.57f+.042f*breathing));
            pitch = heavy ? 1.25f-1.82f*cut : .41f-.69f*cut;
            const V3 shoulderLine = hips.p+V3{0,.321f,-.20f};
            const V3 reach = aim(sweep*.57f,pitch);
            grip = blend(body({.217f,.26f,-.375f}), shoulderLine+reach*.472f, draw);
            blade = unit(blend(rest,aim(sweep,pitch),draw));
            arc = impact;
        } else if (dual) {
            // The first two strokes alternate arms. Finishers converge from
            // both sides at different heights so the blades clear one another.
            const bool pair = skill || heavy || finisher;
            const float angleBase = skill ? 3.86f : finisher ? 2.12f : 1.82f;
            sweep = (1.f-2.f*cut)*angleBase + (pair ? .182f : 0.f);
            offSweep = -sweep;
            pitch = heavy ? 1.17f-1.8f*cut : pair ? .52f-.76f*cut : .34f-.66f*cut;
            offPitch = pair ? -.4f+.56f*cut : .49f-.83f*cut;
            grip = body({.485f,.12f+.06f*swing,-.225f+.23f*swing});
            offHand = body({-.485f,.12f-.06f*swing,-.225f-.23f*swing});
            blade = body.vector(aim(1.23f+.12f*swing,-.33f+.07f*swing));
            offBlade = body.vector(aim(-1.23f+.12f*swing,-.33f-.07f*swing));
            if (pair || !reverse) {
                const V3 pivot = hips.p+V3{.104f,pair ? .496f : .352f,-.046f};
                grip = blend(grip,pivot+aim(sweep*.71f,pitch)*.648f,draw);
                blade = blend(blade,aim(sweep,pitch),draw);
                arc = impact;
            }
            if (pair || reverse) {
                const V3 pivot = hips.p+V3{-.104f,pair ? .173f : .352f,-.071f};
                offHand = blend(offHand,pivot+aim(offSweep*.71f,offPitch)*.648f,draw);
                offBlade = blend(offBlade,aim(offSweep,offPitch),draw);
                offArc = impact;
            }
        } else if (hero && in.weapon == 3) {
            const float stab=heavy?1.03f:.92f;
            const float yaw=finisher||skill?sweep:(reverse?-.14f:.12f)*(1-2*cut);
            V3 low=body.vector(aim(.94f+.06f*swing,.32f+.063f*breathing));
            blade=unit(blend(low,aim(yaw,heavy?.22f-.38f*cut:.046f),draw));
            grip=blend(grip,hips.p+V3{.31f,.24f,.18f-stab*impact},draw);
            arc=impact;
        } else if (draw > 0 && nova) {
            // The king hoists the bell before striking the floor with its
            // pommel. This is the one attack that cannot be deflected.
            const float fall = windup ? 0.f : ramp(.01f,.12f,t);
            grip = blend(grip,{.34f,1.835f-.995f*fall,-.434f},draw);
            blade = blend(blade,up,draw);
            offHand = blend(offHand,{-.044f,1.494f-.83f*fall,-.488f},draw);
        } else if (draw > 0 && caster) {
            grip = blend(grip,body({.28f,.53f,-.62f}),draw);
            offHand = blend(offHand, body({-.29f,.42f,-.55f}),draw);
            blade = blend(blade, {0,.32f+1.12f*(1-cut),-.4f-cut},draw);
        } else if (draw > 0) {
            const V3 reach = aim(sweep*.77f, pitch*.82f);
            const V3 center = hips.p + V3{.2f,.38f,0};
            grip = blend(grip,center + reach*(.61f+.13f*impact),draw);
            blade = blend(blade, aim(sweep,pitch),draw);
            offHand = blend(offHand, body({-.62f,.27f,.13f}),draw);
            arc = impact;
        }
        if (parry > 0) {
            grip = blend(grip,{.36f,1.13f,-.57f},parry);
            offHand = blend(offHand,{-.15f,1.31f,-.46f},parry);
            blade = blend(blade,{-.75f,.79f,-.12f},parry);
        }
        if (heal > 0)
            offHand = blend(offHand, head({-.128f,.05f,-.24f}), heal);
        if (dodge > 0) {
            grip = blend(grip,body({.43f,.22f,-.28f}),dodge);
            offHand = blend(offHand,body({-.43f,.22f,-.28f}),dodge);
            blade = blend(blade,body.vector({.35f,-.15f,.9f}),tuck);
        }
        if (stun + collapse > 0) {
            grip = blend(grip,body({.64f,.13f,.024f}),stun+collapse);
            blade = blend(blade,{1.f,-.1f,.26f},stun+collapse);
        }
        if (hammer) {
            grip = blend(grip,{.251f,1.352f,-.51f},parry);
            blade = blend(blade,{.94f,.25f,-.03f},parry);
            grip = blend(grip,body({.21f,.23f,-.274f}),dodge);
            blade = unit(blend(blade,body.vector({.93f,.08f,.28f}),dodge));
            // Both grips are constrained to the same haft except when drinking.
            offHand = blend(grip-blade*.445f,offHand,heal);
        } else if (dual) {
            offHand = blend(offHand,{-.364f,1.14f,-.653f},parry);
            offBlade = blend(offBlade,{.75f,.79f,-.12f},parry);
            offBlade = unit(blend(offBlade,body.vector({-.41f,-.11f,.91f}),dodge));
        }
        if (hero && in.grappling > 0.f) {
            const float leap=std::sin(halfTurn*in.grappling);
            grip=blend(grip,body({.516f,.181f,.369f}),leap);
            blade=blend(blade,{.55f,.26f,.81f},leap);
            offHand=blend(offHand,body({-.226f,.17f,-.619f}),leap);
            offBlade=unit(blend(offBlade,{-.653f,.190f,-.703f},leap));
            head=head.rotate(.26f*leap,.25f*leap);
        }
        if (hero && in.sounding > 0.f) {
            const float press = in.sounding;
            grip = blend(grip,{.503f,1.133f,-.293f},press);
            blade = blend(blade,{.063f,-.668f,-.7414f},press);
            head = head.rotate(-.12f*press,-.23f*press);
        }
        blade = unit(blade);
        if(hero&&in.weapon==3)offHand=blend(offHand,grip+blade*.41f,ramp(0,.3f,draw)*(1.f-heal)*(1.f-dodge));
        if (brute || (king && !nova))
            offHand = blend(offHand,grip-blade*.27f,.66f);
    }
};


struct Ring {
    float y, rx, rz, z = 0;
};

struct Artisan {
    Mesh& m;
    const Pose& pose;
    const Palette c;
    const Motion motion;
    const bool hero, caster, brute, king;
    explicit Artisan(Mesh& output, const Pose& input)
        : m(output), pose(input), c(colors(input.kind, input.phase,input.driver)), motion(input),
          hero(input.kind == Kind::Hero), caster(input.kind == Kind::Archer),
          brute(input.kind == Kind::Brute), king(input.kind == Kind::Boss) {}

    // Profiles leave the underside open where the next plate overlaps it.
    // Closed tips are single triangle fans, never zero-area quads.
    void shell(const Frame& f, std::initializer_list<Ring> profile, Color color,
               int n = 8, float flute = 0, bool closed = false) {
        for (int i = 0; i < n; ++i) {
            auto edgePoint = [=,&f](int index, Ring ring) {
                const float angle = (2.f*halfTurn/static_cast<float>(n))*static_cast<float>(index);
                const float radius = index%2 == 0 ? 1.f : 1.f-flute;
                return f({std::sin(angle)*ring.rx*radius,ring.y,ring.z-std::cos(angle)*ring.rz*radius});
            };
            Ring ring = *profile.begin();
            V3 a = edgePoint(i,ring), b = edgePoint(i+1,ring);
            if (closed && ring.rx != 0.f)
                m.tri(f({0,ring.y,ring.z}),a,b,color);
            const Color tint = i%3 == 1 ? shade(color,.89f) : color;
            for (const Ring* next = profile.begin()+1; next != profile.end(); ++next) {
                const V3 d = edgePoint(i,*next), e = edgePoint(i+1,*next);
                if (next->rx != 0.f) m.tri(a,d,e,tint);
                if (ring.rx != 0.f) m.tri(e,b,a,tint);
                ring = *next; a = d; b = e;
            }
            if (closed && ring.rx != 0.f)
                m.tri(f({0,ring.y,ring.z}),b,a,color);
        }
    }

    void stick(V3 a, V3 b, float r, float tip, Color color, int sides = 5) {
        // Tapered splines for forged details, ribs and horn branches.
        shell(along(a,b),{{0,r,r},{length(b-a),tip,tip}},color,sides);
    }

    void jewel(V3 at, float radius, float h, Color color, V3 axis = up) {
        shell(along(at,at+axis),{{-h,0,0},{0,radius,radius},{h,0,0}},color,5);
    }

    void halo(const Frame& f, float radius, float thickness, Color color, int sides = 18) {
        V3 last = f({radius,0,0});
        for (int i = 1; i <= sides; ++i) {
            const float a = 2.f*halfTurn*static_cast<float>(i)/static_cast<float>(sides);
            const V3 next = f({radius*std::cos(a),radius*std::sin(a),0});
            // A beveled ring with a bright inner face.
            const V3 inner0 = blend(last,f.p,thickness/radius);
            const V3 inner1 = blend(next,f.p,thickness/radius);
            m.quad(last,inner0,inner1,next,color);
            m.quad(inner0,inner0+f.z*thickness,inner1+f.z*thickness,inner1,shade(color,.65f));
            last = next;
        }
    }

    void breastplate() {
        const Frame& b = motion.body;
        const Frame& hip = motion.hips;
        const float w = c.width;
        shell(b,{{-.08f,.232f*w,.155f},{.16f,.21f*w,.16f},{.4f,.35f*w,.222f},
                 {.515f,.27f*w,.17f},{.56f,.13f,.12f}}, c.armor,10);
        for (int i = 0; i < 3; ++i) {
            const float j = static_cast<float>(i), y = .072f+j*.073f, r = .222f+j*.032f;
            shell(b,{{y,r*w,.19f+j*.011f},{y+.065f,(r+.017f)*w,.201f+j*.011f}},
                  shade(c.armor,.8f+.09f*j));
        }
        for (float s : {-1.f,1.f}) {
            const V3 outer = b({.33f*s*w,.415f,-.07f}), wing = b({.2f*s*w,.48f,-.166f});
            const V3 heart = b({0,.4f,-.266f}), keel = b({0,.206f,-.227f});
            m.tri(outer,wing,heart,mix(c.armor,c.edge,.31f));
            m.tri(outer,heart,keel,mix(c.armor,c.edge,.14f));
            stick(outer,keel,.027f,.012f,c.brass,4);
            stick(wing,heart,.015f,.026f,c.brass,4);
            stick(b({s*.223f*w,.16f,-.07f}),b({0,.086f,-.195f}),.014f,.024f,c.brass,4);
        }
        jewel(b({0,.38f,-.25f}), .086f,.148f,c.brass,b.y);
        jewel(b({0,.38f,-.287f}), .062f,.108f,midnight,b.y);
        jewel(b({0,.38f,-.318f}), .045f,.08f,c.soul,b.y);
        shell(b,{{-.04f,.251f*w,.186f},{.059f,.242f*w,.182f}},leather);
        shell(b,{{.04f,.249f*w,.184f},{.066f,.246f*w,.184f}},c.brass);
        jewel(b({0,.014f,-.188f}),.068f,.065f,c.brass,b.y);
        stick(b({0,.49f,0}),b({0,.67f,0}),.123f,.115f,midnight,7);
        shell(b,{{.46f,.306f*w,.219f},{.54f,.271f*w,.258f},{.61f,.165f,.171f}},
              c.cloth,12,.09f);
        shell(b,{{.53f,.269f*w,.251f},{.57f,.248f*w,.218f,-.014f}},
              mix(c.cloth,bone,.15f),12,.06f);
        if (king) {
            shell(b,{{.452f,.455f,.305f},{.531f,.416f,.27f},{.66f,.216f,.185f}},
                  c.brass,16,.13f);
            for (int i = -5; i <= 5; ++i) {
                const float a = static_cast<float>(i)*.33f;
                const V3 base{.33f*std::sin(a),.55f,.256f*std::cos(a)};
                stick(b(base),b(base*1.56f+V3{0,.16f*std::cos(a),-.042f}),.064f,0,c.brass);
            }
        }

        // Lapped faulds and a split surcoat. A full fluted skirt distinguishes
        // the drowned sorcerers from close combat infantry at a distance.
        const float drop = caster || king ? .715f : .438f;
        if (caster || king)
            shell(hip,{{-drop,.47f*w,.396f},{-.22f,.293f*w,.233f},{0,.25f*w,.182f}},
                  shade(c.cloth,.7f),16,.13f);
        else
            shell(hip,{{-.28f,.335f*w,.24f},{0,.258f*w,.18f}},midnight);
        for (float s : {-1.f,1.f}) {
            for (int i = 0; i < 3; ++i) {
                const float j = static_cast<float>(i);
                const float y = -.06f-j*.098f, x = s*(.264f*w+j*.03f);
                const V3 top = hip({x*.88f,y+.065f,0}), bottom = hip({x*1.18f,y-.094f,-.015f});
                const V3 fore = hip({x*.71f,y-.059f,-.214f}), aft = hip({x*.71f,y-.059f,.214f});
                m.tri(top,bottom,fore,shade(c.armor,1.f+.09f*j));
                m.tri(top,bottom,aft,shade(c.armor,.83f));
                stick(bottom,fore,.014f,.009f,c.brass,4);
                stick(bottom,aft,.013f,.008f,c.brass,4);
            }
            const V3 hem = hip({.125f*s,-drop+.02f,-.32f});
            const V3 point = hip({0,-drop-.08f,-.36f});
            m.quad(hip({.103f*s,0,-.186f}),hip({0,0,-.206f}),point,hem,c.cloth);
            stick(hem,point,.012f,.019f,c.brass,4);
        }
    }


#include "Conductors.inl"

    void helmet() {
        const Frame& h = motion.head;
        const Color enamel = hero ? bone : c.armor;
        // Recessed visor under the brow, with a bright double slit.
        shell(h,{{-.054f,.103f,.112f},{.05f,.186f,.184f},{.226f,.188f,.21f},
                 {.33f,.154f,.174f},{.376f,0,0}},midnight,10);
        for (float s : {-1.f,1.f}) {
            const V3 eye = h({s*.015f,.145f,-.212f});
            const V3 temple = h({s*.161f,.186f,-.134f});
            m.quad(eye,temple,temple+h.y*.025f,eye+h.y*.05f,c.soul);
            if (!caster) {
                const V3 chin = h({0,-.032f,-.174f});
                const V3 nose = h({0,.151f,-.246f});
                const V3 jaw = h({s*.146f,.019f,-.099f});
                const V3 ear = h({s*.203f,.147f,-.068f});
                m.tri(nose,chin,jaw,enamel);
                m.tri(nose,jaw,ear,shade(enamel,.84f));
                m.tri(jaw,ear,h({s*.159f,.12f,.082f}),shade(enamel,.69f));
                stick(nose,ear,.009f,.016f,c.brass,4);
                stick(h({s*.06f,.105f,-.206f}),h({s*.063f,.022f,-.157f}),.012f,.006f,midnight,4);
                jewel(ear,.051f,.089f,c.brass,h.y);
            }
        }
        if (caster) {
            // A pointed hood drawn forward over a luminous, hollow mask.
            shell(h,{{-.073f,.302f,.232f,.086f},{.173f,.252f,.225f,.064f},
                     {.35f,.227f,.234f},{.453f,.154f,.145f,-.018f},{.563f,0,0,.136f}},
                  c.cloth,10,.06f);
            for (float s : {-1.f,1.f}) {
                const V3 edge = h({.165f*s,.234f,-.217f});
                const V3 tip = h({0,.283f,-.337f});
                const V3 side = h({.227f*s,-.088f,-.241f});
                m.tri(tip,edge,h({0,.45f,-.154f}),c.cloth);
                m.tri(edge,side,h({.23f*s,.225f,.023f}),c.cloth);
                m.tri(tip,edge,h({.23f*s,.225f,.023f}),shade(c.cloth,.7f));
                stick(tip,edge,.017f,.011f,c.brass);
                stick(edge,side,.011f,.024f,c.brass);
                jewel(side,.036f,.081f,c.soul,h.y);
            }
            jewel(h({0,.071f,-.202f}),.036f,.054f,c.soul,h.y);
            return;
        }
        shell(h,{{.205f,.226f,.234f},{.27f,.211f,.213f},{.353f,.159f,.172f,.022f},
                 {.417f,0,0,.046f}},enamel,10);
        shell(h,{{.198f,.232f,.24f},{.226f,.229f,.238f}},c.brass,10);
        // Neck lames protect the nape. Visible especially from the rear camera.
        for (float s : {-1.f,1.f}) {
            m.quad(h({.205f*s,.211f,0}),h({0,.21f,.221f}),h({0,.025f,.19f}),
                   h({.192f*s,.038f,.104f}),shade(enamel,.78f));
            stick(h({0,.201f,-.253f}),h({.213f*s,.238f,-.054f}),.026f,.018f,c.brass);
        }
        if (king&&pose.driver) {
            uniform(h);
        } else if (king) {
            shell(h,{{.233f,.252f,.248f},{.295f,.238f,.237f},{.36f,.264f,.255f}},
                  c.brass,12,.08f);
            for (int i=0; i<8; ++i) {
                const V3 spoke = aim(static_cast<float>(i)*halfTurn*.25f,0);
                const V3 base = spoke*.226f+up*.31f;
                const V3 spike = spoke*.326f+up*(i%2 ? .527f : .65f);
                stick(h(base),h(spike),.085f,0,c.brass,5);
                jewel(h(base+spoke*.074f),.035f,.064f,c.soul,h.y);
            }
            for (float s : {-1.f,1.f}) {
                const V3 root = h({.17f*s,.204f,0}), elbow = h({.471f*s,.342f,.05f});
                const V3 end = h({.624f*s,.623f,.148f});
                stick(root,elbow,.1f,.071f,c.brass,6);
                stick(elbow,end,.075f,.04f,c.brass,6);
                stick(end,h({.57f*s,.896f,.085f}),.04f,0,paleGold);
                stick(end,h({.81f*s,.796f,.164f}),.042f,0,c.brass);
                const V3 branch = h({.72f*s,.451f,.11f});
                stick(elbow,branch,.056f,.037f,c.brass);
                stick(branch,h({.86f*s,.64f,.114f}),.04f,0,paleGold);
                stick(branch,h({.922f*s,.51f,.01f}),.031f,0,c.brass);
                stick(elbow,h({.436f*s,.619f,-.036f}),.048f,0,c.brass);
                const V3 chime = branch-h.y*(.135f+.031f*std::sin(pose.time*3.f));
                stick(branch,chime,.008f,.008f,c.brass,3);
                jewel(chime,.051f,.093f,c.soul,h.y);
            }
            const Frame relic{h({0,.28f,.46f}),h.x,h.y,h.z};
            halo(relic,.56f,.019f,c.soul,26);
            halo(relic,.61f,.014f,c.brass,26);
        } else if (hero) {
            // Raised golden comb terminates in twin swept feather vanes.
            const V3 peak = h({0,.463f,.098f});
            stick(h({0,.159f,-.248f}),h({0,.318f,-.205f}),.017f,.032f,c.brass);
            stick(h({0,.318f,-.205f}),peak,.032f,.051f,c.brass);
            stick(peak,h({0,.226f,.231f}),.051f,.023f,c.brass);
            for (float s : {-1.f,1.f}) {
                const V3 root = h({s*.206f,.173f,-.057f});
                const V3 sweep = h({s*.274f,.37f,.156f});
                stick(root,sweep,.062f,.035f,c.brass);
                stick(sweep,h({s*.284f,.523f,.257f}),.036f,0,paleGold);
                stick(root,h({s*.347f,.294f,.24f}),.048f,0,bone);
            }
            jewel(h({0,.283f,-.23f}),.035f,.055f,c.soul,h.y);
        } else if (brute) {
            shell(h,{{.201f,.295f,.276f},{.273f,.25f,.236f},{.433f,.176f,.193f},
                     {.462f,0,0}},c.armor,8,.05f);
            for (float s : {-1.f,1.f}) {
                const V3 b = h({s*.325f,.274f,.026f});
                stick(h({s*.156f,.301f,0}),b,.101f,.085f,c.edge);
                stick(b,h({s*.363f,.532f,-.1f}),.091f,0,c.edge);
            }
        } else {
            shell(h,{{.201f,.317f,.286f},{.25f,.248f,.236f},{.313f,.194f,.195f}},
                  c.armor,10);
            shell(h,{{.192f,.317f,.286f},{.211f,.306f,.281f}},c.edge,10);
            stick(h({0,.37f,.031f}),h({0,.555f,.085f}),.082f,0,c.brass);
        }
    }

    void mantle() {
        const Frame& b = motion.body;
        const float run = motion.run;
        const float clock = pose.time;
        const float reach = (hero ? .95f : king ? 1.43f : caster ? 1.27f : .85f);
        const int panels = hero || king ? 10 : 6;
        const int seams = hero || king ? 6 : 4;
        auto point = [&](int i, int j) {
            const float s = 2.f*static_cast<float>(i)/static_cast<float>(panels)-1.f;
            const float t = static_cast<float>(j)/static_cast<float>(seams);
            const float gust = std::sin(3.2f*clock-4.f*t+s*1.3f);
            const float fold = i%2 ? .078f : 0.f;
            const float torn = i%3 == 1 ? .133f : .021f;
            const float drop = reach * t * (1.f-.29f*run-.34f*motion.tuck);
            const float width = .29f*c.width + (king ? .62f : hero ? .23f : .305f)*t;
            return b({s*width + t*t*(.16f*gust-(hero ? .33f : .24f)),
                      .513f - drop + .07f*t*gust + (j == seams ? torn : 0.f),
                      .227f + t*(.37f+.6f*run+.13f*gust) - .092f*s*s + fold});
        };
        for (int i = 0; i < panels; ++i) {
            for (int j=0; j<seams; ++j) {
                const V3 a = point(i,j), d = point(i,j+1);
                const V3 e = point(i+1,j+1), f = point(i+1,j);
                m.quad(a,d,e,f,shade(c.cloth,(i%2 ? .78f : 1.04f) - .03f*static_cast<float>(j)));
                const V3 upstage = b.z*.009f;
                if (j == seams-1)
                    m.quad(d+upstage,e+upstage,blend(e,f,.12f)+upstage,blend(d,a,.12f)+upstage,c.brass);
                if (i == 0 || i == panels-1) {
                    const float edge = i == 0 ? 0.f : .84f;
                    m.quad(blend(a,f,edge)+upstage,blend(d,e,edge)+upstage,
                           blend(d,e,edge+.16f)+upstage,blend(a,f,edge+.16f)+upstage,c.brass);
                }
            }
        }
        if (hero || king) {
            // A gold bell-knot embroidered along the folds, directly on the
            // same control points as the moving cape. It faces the camera
            // while the player is advancing up the causeway.
            const auto stitch = [&](int i, int j) {
                return point(i,j)+b.z*.018f;
            };
            for (int s : {-1,1}) {
                const V3 corner = stitch(5+2*s,2);
                stick(stitch(5,1),stitch(5+s,1),.015f,.019f,c.brass,4);
                stick(stitch(5+s,1),corner,.019f,.015f,c.brass,4);
                stick(corner,stitch(5+s,3),.015f,.018f,c.brass,4);
                stick(stitch(5+s,3),stitch(5,4),.018f,.009f,paleGold,4);
            }
            stick(stitch(5,1),stitch(5,3),.029f,.014f,paleGold,4);
            jewel(stitch(5,2),.048f,.083f,king ? c.soul : paleGold,b.y);
            // Split streaming scarf. The two strips move out of phase.
            for (float s : {-1.f,1.f}) {
                V3 last = b({s*.064f,.553f,.15f}), side = b.x*.081f;
                for (int i=1; i<=8; ++i) {
                    const float t = static_cast<float>(i)*.125f;
                    const float wave = std::sin(6.f*clock-5.f*t+s);
                    const float trail = (s > 0 ? 1.1f : 1.54f)*(1.f-.73f*motion.tuck);
                    const V3 next = b({t*(-.82f+.28f*s+.23f*wave),
                        .565f+t*(.14f*wave-.22f+.23f*run), .2f+t*trail});
                    const V3 nextSide = (b.x+b.y*wave*.56f)*(.086f-.063f*t*t);
                    m.quad(last-side,next-nextSide,next+nextSide,last+side,
                           s > 0 ? shade(c.cloth,.83f) : mix(c.cloth,bone,.09f));
                    last = next; side = nextSide;
                }
            }
        }
    }


    void leg(float s) {
        const Frame& hip = motion.hips;
        const float run = motion.run;
        const float swing = s*std::sin(motion.stride)*run;
        const float lift = std::max(0.f,s*std::cos(motion.stride))*run;
        const V3 socket = hip({.153f*s,0,0});
        const V3 foot{(.215f+.036f*run)*s,.122f+.24f*lift,s*.111f-.38f*swing};
        const V3 tucked = hip({s*.185f,-.426f,-.03f});
        V3 ankle = blend(foot,tucked,motion.tuck);
        ankle = blend(ankle,hip({.24f*s,-.721f,.019f}),motion.collapse);
        if(hero&&pose.grappling>0){
            float leap=std::sin(halfTurn*pose.grappling);
            V3 folded=s>0?V3{.25f,-.42f,-.22f}:V3{-.213f,-.421f,.627f};
            ankle=blend(ankle,hip(folded),leap);
        }
        const V3 knee = joint(socket,ankle,hip.vector({s*.245f,0,-1}),.437f);
        const Frame shin = along(ankle,knee,hip.x);
        const float len = length(knee-ankle);
        stick(socket,knee,.136f,.101f,midnight,7);
        shell(shin,{{0,.087f,.083f},{.12f,.097f,.088f},{len-.083f,.123f,.119f},
                    {len,.111f,.109f}},c.armor,7);
        stick(shin({0,.05f,-.086f}),shin({0,len-.03f,-.124f}),.009f,.023f,c.brass,4);
        jewel(knee+shin.z*(-.047f),.135f,.152f,c.edge,shin.y);
        Frame boot = Frame{ankle}.rotate(.24f*s,-.37f*lift);
        if (motion.tuck+motion.collapse > .08f)
            boot = {ankle,hip.x,hip.y,hip.z};
        shell(boot,{{-.116f,.107f,.194f,-.087f},{-.034f,.113f,.203f,-.088f},
                    {.053f,.102f,.131f,-.011f}},shade(c.armor,.69f),7,0,true);
    }

    void arm(float s) {
        const Frame& b = motion.body;
        const V3 wrist = s > 0 ? motion.grip : motion.offHand;
        const V3 shoulder = b({s*.335f*c.width,.421f,0});
        const V3 elbow = joint(shoulder,wrist,b.vector({s*.61f,-.62f,1.f}),.333f);
        stick(shoulder,elbow,.104f,.087f,midnight,6);
        const Frame fore = along(wrist,elbow,b.x);
        const float len = length(wrist-elbow);
        shell(fore,{{0,.089f,.089f},{.067f,.092f,.096f},
                    {len-.059f,.125f,.124f},{len,.106f,.103f}},c.armor,7);
        stick(wrist,wrist+fore.y*.072f,.098f,.108f,c.brass,7);
        jewel(wrist,.116f,.14f,shade(c.armor,.64f),fore.y);
        jewel(elbow,.109f,.115f,leather,fore.y);
        const float size = brute || king ? .257f : .186f;
        const Frame paul{shoulder,b.x,b.y,b.z};
        shell(paul,{{-.113f,size,size*.89f},{.027f,size*1.09f,size},
                    {.144f,size*.57f,size*.59f},{.16f,0,0}}, c.edge,8);
        shell(paul,{{-.09f,size*1.108f,size},{-.036f,size*1.15f,size*1.013f},
                    {.069f,size*.99f,size*.951f}},c.armor,8);
        shell(paul,{{-.099f,size*1.127f,size},{-.074f,size*1.16f,size*1.02f}},c.brass,8);
        if (king || brute) {
            for (float k : {-1.f,0.f,1.f}) {
                const V3 p = paul({.11f*s,.063f,.128f*k});
                stick(p,paul({s*(.4f-.09f*std::abs(k)),.36f,.225f*k}),
                      .092f,0,king ? c.brass : c.edge);
            }
        }
        if (s < 0 && hero) {
            if (pose.state == Act::Heal) {
                const V3 vial = wrist+b.y*.115f;
                jewel(vial,.088f,.15f,0xFFFFBB42,b.y);
                stick(vial+b.y*.084f,vial+b.y*.156f,.052f,.038f,c.brass);
            } else if (pose.weapon == 0) {
                const bool block = pose.state == Act::Parry;
                const V3 normal = unit(block ? V3{0,0,-1} : b.vector({-.74f,0,-.56f}));
                const Frame shield = along(wrist+normal*.072f,wrist+normal,up);
                shell(shield,{{0,.224f,.224f},{.069f,.226f,.226f},{.11f,.077f,.077f}},
                      c.brass,10);
                shell(shield,{{.079f,.196f,.196f},{.128f,0,0}},c.armor,10);
                jewel(shield({0,.132f,0}),.083f,.088f,block ? frost : paleGold,normal);
            }
        }
    }

    // A broad fading wake behind the hammer, or a pair of narrow ribbons
    // traced from the actual curved tips of the sabres.
    void wake(V3 tip, float turn, float power, bool ice) {
        if (power < .065f) return;
        const V3 center = motion.hips.p + V3{0,.334f,0};
        const V3 ray = tip - center;
        const float radius = length(ray);
        const float bearing = std::atan2(ray.x,-ray.z);
        const float elevation = std::asin(std::clamp(ray.y/radius,-1.f,1.f));
        const float extent = (pose.state == Act::Skill ? 3.47f : ice ? 2.23f : 1.81f)*power;
        const float drop = pose.state == Act::Heavy ? .58f : ice ? .19f : .12f;
        const Color hot = ice ? 0xFFB7FFFF : 0xFFFFA146;
        const Color cold = ice ? 0xFF3486D2 : 0xFFC6170E;
        V3 a = tip, b = tip - unit(ray)*(.039f*power);
        V3 d = tip - unit(ray)*(power*(ice ? .212f : .122f));
        for (int i=1; i<=20; ++i) {
            const float u = static_cast<float>(i)*.05f;
            const V3 tangent = aim(bearing+turn*extent*u,elevation+drop*u*extent);
            const V3 e = center + tangent*(radius-.245f*u*u);
            const V3 f = e - tangent*(.039f*power*(1.f-u));
            const V3 g = e - tangent*((ice ? .212f : .122f)*power*(1.f-u));
            if (i < 20) {
                m.quad(a,e,f,b,mix(hot,cold,u));
                m.quad(b,f,g,d,shade(cold,1.f-.62f*u));
            } else {
                m.tri(a,e,b,cold);
                m.tri(b,e,d,cold);
            }
            if (i%3 == 1) {
                const V3 fleck = e + tangent*(.054f+.21f*u) + up*(.154f*std::sin(i*1.2f));
                jewel(fleck,ice ? .038f : .019f,.069f,hot,tangent);
            }
            a=e; b=f; d=g;
        }
    }

    void greathammer() {
        constexpr Color glacier = 0x8CD9F2, steel = 0x335477, core = 0xFF52D9FF;
        const V3 grip = motion.grip;
        const Frame shaft = along(grip,grip+motion.blade,unit({0,.91f,-.72f}));
        const auto at = [&](float y) { return shaft({0,y,0}); };
        stick(at(-.66f),at(1.4f),.057f,.071f,steel,8);
        for (int i=-3; i<=4; ++i) {
            const float y = .188f*static_cast<float>(i);
            stick(at(y),at(y+.048f),.071f,.073f,i%2 ? silver : gold,7);
        }
        jewel(at(-.718f),.114f,.163f,glacier,shaft.y);
        stick(at(.752f),at(1.12f),.082f,.178f,glacier,8);
        const Frame h{at(1.241f),shaft.z,shaft.x,shaft.y};
        // Faceted twin anvils mounted on a dark, diamond-cut steel socket.
        shell(h,{{-.646f,.247f,.278f},{-.533f,.337f,.34f},
                 {-.304f,.305f,.321f},{-.192f,.241f,.248f},
                 {.192f,.241f,.248f},{.304f,.305f,.321f},
                 {.533f,.337f,.34f},{.646f,.247f,.278f}},glacier,8,.044f,true);
        shell(h,{{-.238f,.326f,.345f},{0,.368f,.39f},{.238f,.326f,.345f}},steel,8);
        for (float s : {-1.f,1.f}) {
            const auto span = [&](float y) { return h({0,y*s,0}); };
            stick(span(.195f),span(.258f),.352f,.338f,paleGold,8);
            stick(span(.394f),span(.462f),.344f,.357f,core,8);
            stick(span(.524f),span(.565f),.353f,.337f,silver,8);
            jewel(h({.344f*s,0,0}),.143f,.189f,paleGold,h.z);
            jewel(h({.411f*s,0,0}),.098f,.138f,core,h.z);
            for (float q : {-1.f,1.f}) {
                const V3 root = h({.091f*q,.282f*s,.201f});
                const V3 peak = h({.142f*q,.486f*s,.479f});
                stick(root,peak,.108f,0,glacier);
                stick(h({.12f*q,.497f*s,.178f}),h({.157f*q,.61f*s,.361f}),.081f,0,core);
            }
        }
        stick(at(1.559f),at(1.908f),.176f,0,silver,6);
        wake(at(1.785f),motion.direction,motion.arc,true);
    }

    void sabre(bool left) {
        const float side = left ? -1.f : 1.f;
        const V3 wrist = left ? motion.offHand : motion.grip;
        const V3 axis = left ? motion.offBlade : motion.blade;
        const Frame h = along(wrist,wrist+axis,unit({side*.24f,.68f,-.74f}));
        constexpr Color scarlet = 0xEB2C17, coal = 0xA51B1C, fire = 0xFFFF682C;
        stick(h({0,-.239f,0}),h({0,.176f,0}),.047f,.051f,midnight,6);
        jewel(h({0,-.236f,0}),.078f,.107f,gold,h.y);
        for (float s : {-1.f,1.f}) {
            const V3 spur = h({s*.169f,.194f,0});
            stick(h({0,.147f,0}),spur,.064f,.04f,gold);
            stick(spur,h({s*.254f,.326f,0}),.046f,0,paleGold);
        }
        jewel(h({0,.19f,0}),.101f,.114f,scarlet,h.y);
        // The bright cutting edge follows the outside of the crescent.
        auto edge = [&](float t, float x, float z) {
            const float size = (1.f-t*t*t*t)*(1.f+.37f*t);
            return h({.37f*t*t*t-.084f*t + x*size, .217f + t*1.133f, z*size});
        };
        for (int i=0; i<12; ++i) {
            const float t = static_cast<float>(i)/12.f;
            const float u = static_cast<float>(i+1)/12.f;
            for (float s : {-1.f,1.f}) {
                auto band = [&](float x1, float z1, float x2, float z2, Color color) {
                    const V3 a = edge(t,x1,s*z1), b = edge(t,x2,s*z2);
                    const V3 d = edge(u,x1,s*z1), e = edge(u,x2,s*z2);
                    if (i == 11) m.tri(a,b,d,color);
                    else m.quad(a,b,e,d,color);
                };
                band(-.104f,0,-.066f,.017f,fire);
                band(-.066f,.017f,.026f,.044f,mix(scarlet,0xFF861D,t*.79f));
                band(.026f,.044f,.057f,.026f,coal);
                band(.057f,.026f,.076f,0,0xFFFF4024);
            }
        }
        wake(edge(1.f,0,0),side,left ? motion.offArc : motion.arc,false);
    }

    void harpoon() {
        const V3 wrist=motion.grip;
        const Frame h=along(wrist,wrist+motion.blade,unit({.44f,.81f,.35f}));
        constexpr Color jade=0xFF72FFE6;
        auto at=[&](float t){return h({0,t,0});};
        stick(at(-.72f),at(1.77f),.053f,.062f,0x2C5869,7);
        jewel(at(-.74f),.085f,.17f,silver,h.y);
        for(float t:{-.59f,.49f,1.36f,1.59f,1.72f})stick(at(t),at(t+.072f),.086f,.079f,gold,8);
        stick(at(1.74f),at(2.08f),.064f,.196f,0x4DB9BC,6);
        stick(at(2.08f),at(2.78f),.196f,0,silver,6);
        for(float s:{1.f,-1.f}){
            const V3 barb=h({s*.387f,1.79f,0});
            stick(at(2.f),barb,.129f,.046f,paleGold,5);
            stick(barb,h({s*.321f,1.52f,0}),.081f,0,jade,5);
            stick(h({0,1.92f,s*.16f}),h({0,2.78f,0}),.048f,.017f,jade,4);
        }
        wake(at(2.68f),motion.direction,motion.arc,false);
    }
    void foldingBlade() {
        const Frame h=along(motion.grip,motion.grip+motion.blade,unit({.4f,.66f,-.71f}));
        stick(h({0,-.31f,0}),h({0,.24f,0}),.062f,.064f,midnight);
        const float spread=.21f+.83f*motion.arc;
        for(int i=-3;i<=3;++i){
            float a=spread*i/3.f;
            V3 u=h({0,.23f,0}),v=h({std::sin(a)*1.43f,.29f+std::cos(a)*1.48f,.041f*i});
            stick(u,v,.055f,.02f,i%2?gold:0xD9DDF6,5);
            if(i<3){
                float next=spread*(i+1)/3.f;
                V3 w=h({std::sin(next)*1.43f,.29f+std::cos(next)*1.48f,.041f*(i+1)});
                m.tri(u,v,w,i%2?0x7536B4:0xAB518A);
                stick(v,w,.043f,.028f,0xFFFFABED,4);
            }
            if(!i)wake(v,motion.direction,motion.arc,false);
        }
        jewel(h({0,.23f,.08f}),.134f,.125f,gold,h.z);
    }
    void weapon() {
        if(hero&&pose.weapon==3){harpoon();return;}
        if(hero&&pose.weapon==4){foldingBlade();return;}
        if (hero && pose.weapon == 1) {
            greathammer();
            return;
        }
        if (hero && pose.weapon == 2) {
            sabre(false);
            if (pose.state != Act::Heal) sabre(true);
            return;
        }
        const V3 hand = motion.grip, aimDir = motion.blade;
        const V3 guide = unit(V3{1.f,.44f,.11f});
        const Frame w = along(hand,hand+aimDir,guide);
        const float shaft = caster ? .944f : king || brute ? 1.272f : .25f;
        const float butt = caster ? -.8f : king || brute ? -.654f : -.292f;
        stick(w({0,butt,0}),w({0,shaft,0}),.039f,.043f,leather,7);
        stick(w({0,.123f,0}),w({0,shaft,0}),.046f,.043f,c.brass,6);
        jewel(w({0,butt,0}),.08f,.116f,c.brass,aimDir);
        if(king&&pose.driver){implement(w);return;}
        if (caster) {
            const V3 core = w({0,1.206f,0});
            halo({core,w.x,w.y,w.z},.265f,.029f,c.brass);
            const float rotation = pose.time*2.11f;
            halo(Frame{core,w.x,w.y,w.z}.rotate(rotation,0),.206f,.014f,c.soul);
            jewel(core,.103f,.187f,c.soul,aimDir);
            for (float s : {-1.f,1.f}) {
                stick(w({0,.731f,0}),w({s*.285f,1.214f,0}),.047f,.025f,c.brass);
                stick(w({s*.285f,1.214f,0}),w({s*.16f,1.562f,0}),.031f,0,c.brass);
            }
            return;
        }
        if (brute) {
            const Frame hammer{w({0,1.066f,0}),w.z,w.x,w.y};
            shell(hammer,{{-.561f,.25f,.246f},{-.469f,.296f,.297f},
                {-.268f,.236f,.23f},{.268f,.236f,.23f},{.469f,.296f,.297f},
                {.561f,.25f,.246f}},c.armor,8,0,true);
            for (float s : {-1.f,1.f}) {
                stick(hammer({0,s*.343f,0}),hammer({0,s*.435f,0}),.282f,.301f,c.brass,8);
                stick(hammer({0,s*.235f,0}),hammer({0,s*.302f,0}),.246f,.255f,c.soul,8);
                jewel(hammer({s*.239f,0,0}),.113f,.154f,c.soul,hammer.z);
            }
            stick(w({0,1.258f,0}),w({0,1.56f,0}),.139f,0,c.brass);
            return;
        }

        // Diamond cross-section. The two faces are independently tinted, so
        // the bevel survives a distant, unlit render as well as a lit closeup.
        const float guard = king ? 1.13f : .192f;
        const float span = king ? .366f : .256f;
        const float bladeLen = king ? 1.142f : hero ? 1.447f : 1.256f;
        const float thickness = king ? .193f : hero ? .099f : .115f;
        for (float s : {-1.f,1.f}) {
            const V3 hook = w({s*span,guard+.058f,0});
            stick(w({0,guard,0}),hook,.071f,.038f,c.brass,6);
            stick(hook,w({s*(span+.079f),guard+.17f,0}),.049f,0,paleGold);
            if (king) {
                stick(hook,w({s*.433f,guard+.435f,0}),.136f,0,c.brass,4);
                stick(hook,w({s*.354f,guard-.236f,0}),.081f,0,c.edge);
            }
        }
        shell(w,{{guard-.051f,.091f,.073f},{guard+.152f,thickness,.059f},
                 {guard+bladeLen*.79f,.71f*thickness,.038f},{guard+bladeLen,0,0}},
              hero ? silver : c.edge,4,0,true);
        for (float s : {-1.f,1.f}) {
            const V3 base = w({0,guard,.074f*s});
            jewel(base,.064f,.115f,c.soul,w.y);
            stick(w({0,guard+.125f,.059f*s}),w({0,guard+bladeLen*.845f,.032f*s}),
                  king ? .032f : .018f,0,c.soul,4);
        }
        if (king) {
            // An inverted bronze bell hangs from the glaive pommel.
            shell(w,{{-.744f,.193f,.193f},{-.67f,.161f,.161f},{-.483f,.115f,.115f},
                     {-.42f,0,0}},c.brass,8,.07f);
            jewel(w({0,-.76f,0}),.073f,.107f,c.soul,w.y);
        }
    }

    void trail() {
        if (hero && pose.weapon != 0) return;
        if (motion.arc < .055f) return;
        const float radius = king ? 2.82f : brute ? 2.03f : 2.28f;
        const V3 origin = motion.hips.p+V3{.16f,.386f,0};
        const bool heavy = pose.state == Act::Heavy || brute;
        const float depth = (pose.state == Act::Skill ? 3.51f : 1.65f)*motion.arc;
        const Color hue = hero ? (heavy ? 0xFFFFCE61 : 0xFFB9FAFF) : c.soul;
        V3 prevA = origin + motion.blade*radius;
        V3 prevB = origin + motion.blade*(radius-.106f*motion.arc);
        for (int i = 1; i <= 17; ++i) {
            const float u = static_cast<float>(i)/17.f;
            const float pitch = motion.pitch+depth*u*(heavy ? .51f : .18f);
            const V3 dir = aim(motion.sweep+depth*u*motion.direction,pitch);
            const V3 a = origin+dir*(radius-.135f*u);
            const V3 b = a-dir*(.106f*motion.arc*(1.f-u));
            const Color color = mix(hue,c.cloth,u*.86f);
            if (i < 17) m.quad(prevA,a,b,prevB,color);
            else m.tri(prevA,a,prevB,color);
            prevA = a; prevB = b;
        }
    }

    void draw() {
        const std::size_t first = m.faces.size();
        breastplate();
        helmet();
        mantle();
        for (float side : {-1.f,1.f}) {
            leg(side);
            arm(side);
        }
        weapon();
        trail();
        const bool dying = pose.state == Act::Dead;
        const float flash = sat(pose.flash) * (dying ? ramp(.21f,0.f,pose.progress) : 1.f);
        const float ashes = dying && !hero ? ramp(.24f,1.f,pose.progress) : 0.f;
        std::size_t kept = first;
        for (std::size_t i=first; i<m.faces.size(); ++i) {
            Face face = m.faces[i];
            if (ashes > 0.f) {
                // Scatter the armour into individual motes. Use model-local
                // indices so other fighters entering the frame never change
                // which facets remain, nor the direction in which they rise.
                const unsigned int id = static_cast<unsigned int>(i-first)*2654435761u;
                const float delay = static_cast<float>(id & 255u)/255.f;
                const float phase = ramp(.64f*delay,.36f+.64f*delay,ashes);
                if (phase > .98f) continue;
                if (phase > 0.f) {
                    const V3 center = (face.a + face.b + face.c)/3.f;
                    const V3 drift{static_cast<float>((id>>8)&255u)*.005f-.64f,
                        .78f+delay,static_cast<float>((id>>16)&255u)*.005f-.64f};
                    const V3 offset = drift*(phase*phase);
                    face.a = blend(face.a,center,phase)+offset;
                    face.b = blend(face.b,center,phase)+offset;
                    face.c = blend(face.c,center,phase)+offset;
                    if ((id & 7u) == 4u) face.color = c.soul;
                    else face.color = mix(face.color,midnight,phase);
                }
            }
            if (c.scale != 1.f) {
                face.a = face.a*c.scale;
                face.b = face.b*c.scale;
                face.c = face.c*c.scale;
            }
            if (flash > 0)
                face.color = mix(face.color,bone,flash*.53f);
            m.faces[kept++] = face;
        }
        m.faces.resize(kept);
    }
};

} // namespace knights

void knight(Mesh& m, const Pose& pose) {
    knights::Artisan(m,pose).draw();
}

} // namespace tide
