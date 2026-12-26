#include "Carvings.h"

namespace tide::basalt {
// The objects worn by the lighthouse keepers came from their professions.
// The moving parts open before a room attack, independently of the hand
// weapon. The brief reset at zero also works without a sound cue.
void insignia(Mesh& m,const Game& g,const Fighter& f,V3 origin){
    const int id=g.land();
    const auto& stone=colours(id);
    const float t=g.worldTime, ready=ease((1.38f-g.delve.timer)*.92f);
    const float wave=g.save.trip.steady?0.f:std::sin(t*2.1f);
    const float reach=1.f+.19f*ready+(f.phase>=2?.13f:0);
    Color wick=ready>.73f?light:stone.lamp, enamel=stone.accent;
    V3 hub=origin+Z*.43f+Y*.16f;
    auto cone=[&](V3 p,V3 d,float r,Color c){m.rod(p,p+d,r,0,c,5);};
    if(id==1){
        // A balance and the two salt pans. The beam levels for the strike.
        V3 beam=X*(reach*1.71f)+Y*(.35f*(1-ready)*wave);
        m.rod(hub-Y*.92f,hub+Y*.57f,.15f,.09f,bronze,6);
        m.rod(hub-beam,hub+beam,.094f,.094f,gilt,6);
        gem(m,hub+Y*.56f,.21f,.45f,wick);
        for(float sign:{-1.f,1.f}){
            V3 eye=hub+beam*sign, pan=eye-Y*.83f;
            for(int i=0;i<3;i++)m.rod(eye,pan+ray(i*tau/3)*.4f,.024f,.024f,gilt,4);
            m.rod(pan-Y*.21f,pan,.19f,.5f,bronze,8);
            m.rod(pan,pan+Y*.067f,.5f,.49f,gilt,8);
            gem(m,pan+Y*.15f,.18f,.25f,wick,4);
        }
    }else if(id==2){
        // Three suspended paper lanterns, one for each successive detonation.
        for(int i=-1;i<=1;i++){
            V3 p=hub+X*(i*1.47f*reach)+Y*(i?.17f+.17f*i*wave:1.23f);
            m.rod(hub-Y*.65f,p+Y*.56f,.08f,.037f,bronze,5);
            m.rod(p-Y*.51f,p+Y*.46f,.28f,.31f,enamel,7);
            m.rod(p-Y*.31f,p+Y*.29f,.335f,.35f,wick,7);
            m.rod(p+Y*.33f,p+Y*.55f,.49f,.13f,deep,7);
            for(int j=0;j<4;j++)m.rod(p+ray(j*tau/4)*.35f-Y*.39f,p+ray(j*tau/4)*.35f+Y*.32f,.026f,.026f,bronze,4);
            gem(m,p-Y*.74f+Z*(wave*.12f),.071f,.27f,fire);
        }
    }else if(id==3){
        // The medicine tree grows inwards on the second beat.
        for(float side:{-1.f,1.f}){
            V3 p=hub-Y*.83f;
            for(int i=0;i<4;i++){
                V3 q=p+X*(side*(.79f-.146f*i)*reach)+Y*(.26f+.15f*i)+Z*(.12f*wave);
                m.rod(p,q,.22f-i*.042f,.17f-i*.044f,0x60412f,5);
                V3 shoot=q+Y*(.49f+.07f*i)-X*(.19f*side);
                cone(q,shoot-q,.122f,bronze);
                gem(m,shoot,.17f,.42f,i%2?wick:0x70a851,4,unit(Y-X*side));
                gem(m,q+X*(.24f*side),.116f,.48f,0x4c9559,4,unit(X*side+Y*.37f));
                p=q;
            }
        }
    }else if(id==4){
        // Two displaced mirror faces.
        for(float sign:{-1.f,1.f}){
            V3 p=hub+X*(1.5f*sign*reach)+Y*(.42f+sign*wave*.32f);
            m.rod(hub-Y*.75f,p,.139f,.053f,enamel,5);
            orbit(m,p,X*.74f,Y*.9f,.098f,gilt,18);
            m.ball(p,{.55f,.716f,.25f},sign<0?0xfaf2e3:0x202d49,8,5);
            for(int i:{-1,1}){
                V3 eye=p-Z*.26f+X*(i*.23f);
                gem(m,eye,.072f,.173f,sign<0?enamel:wick,4,unit(X+Y*(i*.35f)));
                cone(eye+Y*.44f,Y*.61f+X*(i*.26f),.144f,gilt);
            }
            gem(m,p-Z*.28f-Y*.36f,.075f,.146f,wick);
        }
    }else if(id==5){
        // Furnace stacks raise their caps when the boiler is about to vent.
        for(int i=-1;i<=1;i++){
            V3 chimney=hub+X*(1.24f*i)+Y*(i?.42f:1.22f)+Z*.38f;
            m.rod(chimney-Y*1.91f,chimney,.48f,.343f,deep,7);
            for(int j=0;j<4;j++)m.rod(chimney-Y*(.44f*j),chimney-Y*(.44f*j-.12f),.443f,.44f,j%2?bronze:enamel,7);
            m.rod(chimney+Y*.014f,chimney+Y*(.33f+ready*.45f),.264f,.26f,wick,7);
            V3 lid=chimney+Y*(.33f+ready*.45f);
            m.rod(lid,lid+Y*.19f,.56f,.21f,bronze,7);
        }
    }else if(id==6){
        // The theatre understudy carries a folding screen with two faces.
        V3 pivot=hub-Y*1.21f;
        const float aperture=(.95f+.29f*ready+.077f*wave);
        for(int i=-7;i<7;i++){
            auto spoke=[&](float v){float a=aperture*v/7;return X*std::sin(a)+Y*std::cos(a);};
            V3 a=spoke(float(i)),b=spoke(float(i+1));
            m.quad(pivot+a*1.3f,pivot+b*1.3f,pivot+b*2.84f,pivot+a*2.84f,i%2?enamel:0x651d45);
            m.rod(pivot,pivot+a*2.99f,.052f,.031f,gilt,4);
            m.rod(pivot+a*2.84f,pivot+b*2.84f,.056f,.053f,gilt,4);
            if(i%2)gem(m,pivot+a*2.48f-Z*.046f,.096f,.256f,wick,4,a);
        }
        for(float s:{-1.f,1.f}){
            V3 p=pivot+X*(s*2.06f)+Y*(1.11f+s*.17f*wave);
            gem(m,p,.29f,.61f,pearl);
            m.rod(p-Z*.24f-X*.16f,p-Z*.24f+X*.16f,.049f,.049f,deep,4);
        }
    }else if(id==7){
        // Two planes of a brass astrolabe, meeting at the crossing safe gap.
        float r=1.89f*reach;
        orbit(m,hub,X*r,Y*r,.089f,gilt,40);
        orbit(m,hub,X*r,(Z*.52f+Y*.48f)*r,.071f,enamel,34,.09f);
        for(int i=0;i<8;i++){
            float a=i*tau/8+(g.save.trip.steady?0.f:t*.39f);
            V3 u=X*std::cos(a)+Y*std::sin(a);
            if(!(i%2))m.rod(hub,hub+u*r,.052f,.073f,bronze,5);
            gem(m,hub+u*r,.16f,i%2?.24f:.566f,i%2?pearl:wick,4,u);
        }
    }else{
        // Whale fins, with a line of baleen and two blue leading edges.
        for(float side:{-1.f,1.f}){
            auto fin=[&](float x,float y){return hub+X*(side*x*reach)+Y*(y+x*wave*.10f)+Z*(x*.58f);};
            V3 root=fin(0,-.61f),elbow=fin(1.09f,.69f),tip=fin(2.51f,1.47f),tail=fin(1.86f,.07f);
            m.tri(root,elbow,tail,0x213a5e);m.tri(elbow,tip,tail,0x3a6596);
            m.rod(root,elbow,.15f,.10f,pearl,5);cone(elbow,tip-elbow,.108f,wick);
            for(int i=0;i<7;i++){
                V3 p=fin(.65f+.182f*i,-.4f+.08f*i);
                cone(p,Y*(-.38f-.168f*i)-X*(side*.39f),.106f,i==0?wick:pearl);
            }
        }
    }
}
}
