// Part of Artisan. Build each uniform around animated helmet and wrist
// sockets so it follows the bow, wind-up, recoil and stagger.
    void uniform(const Frame& h) {
        const float swing=.073f*std::sin(pose.time*4);
        auto crown=[&](float brim,Color paint){
            shell(h,{{.234f,brim,brim},{.297f,brim*.86f,brim*.86f},
                {.518f,brim*.728f,brim*.728f},{.561f,0,0}},paint,10,.051f,true);
            shell(h,{{.267f,brim*.956f,brim*.956f},{.314f,brim*.95f,brim*.95f}},c.brass,10);
        };
        auto thread=[&](V3 head,float length0){
            V3 foot=head-h.y*length0+h.z*swing;
            stick(head,foot,.015f,.011f,c.brass,4);
            jewel(foot,.048f,.095f,c.soul,h.y);
        };
        switch(pose.driver){
        case 1:{ // A doubled pulley and the signalman's long peaked cap.
            crown(.421f,c.armor);
            shell(h,{{.232f,.336f,.253f,-.271f},{.274f,.324f,.239f,-.231f}},c.cloth,10,0,true);
            for(float s:{-1.f,1.f}){
                Frame wheel{h({s*.417f,.146f,0}),h.y,h.z,h.x*s};
                halo(wheel,.237f,.081f,c.brass,16);
                halo(wheel,.159f,.027f,c.soul,14);
                V3 top=h({s*.46f,.374f,.034f});
                V3 tip=h({s*.723f,.54f,.212f});
                stick(top,tip,.054f,.029f,c.edge);
                thread(tip,.627f);
            }
            jewel(h({0,.429f,-.315f}),.091f,.116f,c.soul,h.y);
            break;
        }
        case 2:{ // Waxed paper umbrella, alternating facets and hanging drops.
            V3 hub=h({0,.753f,.048f});
            for(int n=0;n<12;n++){
                auto brim=[&](int i){
                    float a=halfTurn*i/6;
                    return h({std::sin(a)*.895f,.307f,-std::cos(a)*.895f});
                };
                V3 a=brim(n),b=brim(n+1);
                m.tri(hub,a,b,n%2?c.cloth:c.armor);
                stick(hub,a,.025f,.015f,c.brass,4);
                stick(a,b,.026f,.019f,c.edge,4);
                if(n%3==1)thread(a,.18f+.058f*(n%2));
            }
            jewel(hub,.088f,.148f,c.soul,h.y);
            break;
        }
        case 3:{ // Mask of a messenger bird.
            crown(.293f,c.armor);
            V3 beak=h({0,.085f,-.733f});
            for(float s:{-1.f,1.f}){
                V3 cheek=h({s*.201f,.131f,-.106f});
                m.tri(cheek,h({0,.194f,-.21f}),beak,c.brass);
                m.tri(cheek,beak,h({0,-.031f,-.204f}),shade(c.brass,.72f));
                for(int i=0;i<5;i++){
                    V3 feather=h({s*(1.181f-i*.133f),.298f+.117f*i,.271f+i*.068f});
                    V3 a=h({s*.222f,.098f,.117f});
                    V3 b=h({s*.538f,.086f+.11f*i,.241f});
                    m.tri(a,b,feather,i%2?c.cloth:c.edge);
                    stick(b,feather,.071f,0,i%2?c.brass:c.edge,4);
                }
                jewel(h({s*.226f,.148f,-.192f}),.054f,.047f,c.soul,h.x);
            }
            break;
        }
        case 4:{ // The punch has bitten small moons out of the black veil.
            shell(h,{{.21f,.317f,.31f},{.737f,.27f,.262f},{.93f,.11f,.105f},{1.01f,0,0}},c.armor,8);
            Frame moon{h({-.124f,.414f,.233f}),h.x,h.y,h.z};
            halo(moon,.782f,.074f,c.brass,28);
            for(int i=0;i<9;i++){
                float a=i*halfTurn*.22f;
                V3 p=moon({.782f*std::cos(a),.782f*std::sin(a),.03f});
                jewel(p,.069f,.11f,c.soul,h.y);
            }
            for(float s:{-1.f,1.f})thread(h({s*.623f,.192f,.267f}),.573f);
            break;
        }
        case 5:{ // Four bevelled glass negatives arranged like a folding screen.
            crown(.328f,c.armor);
            for(float s:{-1.f,1.f})for(int i=0;i<2;i++){
                Frame photo=Frame{h({s*(.44f+i*.34f),.541f-i*.186f,.084f+i*.234f}),h.x,h.y,h.z}
                    .rotate(.48f*s,.14f,-s*(.24f+i*.173f));
                V3 a=photo({-.151f,-.447f,0}),b=photo({.151f,-.447f,0});
                V3 d=photo({-.151f,.432f,0}),e=photo({.151f,.432f,0});
                m.quad(a,b,e,d,i?c.armor:c.edge);
                m.tri(a,b,d,i?c.cloth:shade(c.edge,.68f));
                stick(a,b,.033f,.033f,c.brass);stick(e,b,.033f,.033f,c.brass);
                stick(d,e,.033f,.033f,c.brass);stick(a,d,.033f,.033f,c.brass);
                jewel(photo({0,.098f,-.04f}),.073f,.121f,c.soul,photo.y);
            }
            break;
        }
        case 6:{ // A repaired earthenware bowl worn as a cook's cap.
            shell(h,{{.255f,.648f,.661f},{.458f,.611f,.574f},
                {.722f,.469f,.418f},{.776f,.202f,.202f},{.788f,0,0}},c.cloth,9);
            shell(h,{{.225f,.681f,.691f},{.311f,.681f,.691f}},c.brass,9);
            for(float s:{-1.f,1.f}){
                V3 a=h({s*.497f,.359f,0}),b=h({s*.847f,.88f,.19f});
                stick(a,b,.045f,.068f,c.brass);jewel(b,.058f,.117f,c.soul,h.y);
                V3 k=h({s*.164f,.47f,-.549f});
                stick(k,h({s*.36f,.242f,-.537f}),.022f,.017f,c.brass);
                stick(k,h({s*.127f,.746f,-.294f}),.023f,.011f,c.brass);
            }
            break;
        }
        default:{
            crown(.372f,c.armor);
            Frame dial{h({0,.183f,.394f}),h.x,h.y,h.z};
            halo(dial,.814f,.103f,c.brass,24);
            halo(dial,.673f,.028f,c.soul,24);
            for(int i=0;i<12;i++){
                V3 ray{std::sin(i*halfTurn/6),std::cos(i*halfTurn/6),0};
                stick(dial(ray*.765f),dial(ray*(i%3?.918f:1.123f)),.073f,0,i%3?c.edge:c.brass,4);
                if(!(i%3))jewel(dial(ray*.736f),.073f,.079f,c.soul,h.z);
            }
            for(float a:{pose.time*.31f,pose.time*1.3f})
                stick(dial.p,dial({.91f*std::sin(a),.91f*std::cos(a),-.051f}),.071f,.029f,c.edge);
            break;
        }
        }
    }
    void implement(const Frame& w) {
        const V3 end=w({0,1.274f,0});
        switch(pose.driver){
        case 1: // The paired barbs pull the hawsers taut.
            for(float s:{-1.f,1.f}){
                V3 a=w({s*.22f,1.734f,0}),b=w({s*.461f,1.349f,0});
                stick(end,a,.136f,.124f,c.brass);stick(a,b,.132f,.029f,c.edge);
                jewel(b,.041f,.131f,c.soul,w.y);
            }
            stick(end,w({0,2.131f,0}),.104f,0,c.edge);
            break;
        case 2: // Shears close as the blow lands.
            for(float s:{-1.f,1.f}){
                float open=pose.state==Act::Windup?.576f:.196f;
                stick(end,w({s*open,2.21f,0}),.157f,.014f,c.edge,4);
                halo({w({-s*.15f,1.05f,0}),w.x,w.y,w.z},.171f,.051f,c.brass);
            }
            break;
        case 3:
            for(int i=-3;i<=3;i++){
                V3 tip=w({i*.224f,2.339f-.121f*std::abs(i),.13f*std::abs(i)});
                stick(end,tip,.159f,0,i%2?c.edge:c.brass,4);
            }
            break;
        case 4:
            for(float s:{1.f,-1.f}){
                V3 p=end;
                for(int i=1;i<=6;i++){
                    V3 q=w({s*std::sin(.357f*i)*.619f,1.27f+(.519f-.519f*std::cos(i*.357f)),0});
                    stick(p,q,.172f-i*.024f,.148f-i*.024f,c.edge,5);
                    p=q;
                }
            }
            break;
        case 5:{
            Frame mirror{w({0,1.703f,0}),w.x,w.y,w.z};
            halo(mirror,.51f,.118f,c.brass,8);
            halo(mirror,.38f,.068f,c.soul,8);
            jewel(mirror.p,.239f,.241f,c.edge,w.z);
            break;
        }
        case 6:{
            Frame bowl{w({0,1.664f,0}),w.x,w.z,-w.y};
            shell(bowl,{{-.32f,0,0},{-.19f,.363f,.363f},{.031f,.515f,.504f}},c.brass,10);
            shell(bowl,{{-.181f,.298f,.298f},{.027f,.497f,.487f}},c.edge,10);
            jewel(bowl.p,.232f,.114f,c.soul,w.z);
            break;
        }
        default:
            for(float s:{1.f,-1.f}){
                V3 a=w({s*.347f,1.542f,0}),point=w({0,2.354f,0});
                stick(end,a,.119f,.081f,c.brass);stick(a,point,.124f,0,c.edge);
                jewel(a,.071f,.12f,c.soul,w.y);
            }
            stick(end,w({0,2.07f,0}),.072f,.024f,c.soul);
        }
        jewel(end,.138f,.16f,c.soul,w.z);
    }
