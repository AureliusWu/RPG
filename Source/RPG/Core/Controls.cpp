#include "Tide.h"

namespace tide {
namespace {
using W=std::wstring;
template<size_t N>bool reassign(std::array<int,N>& mapping,int index,int code){
    auto other=std::find(mapping.begin(),mapping.end(),code);
    if(other==mapping.end()){mapping[index]=code;return false;}
    bool exchanged=*other!=mapping[index];
    std::swap(mapping[index],*other);
    return exchanged;
}
}
void Game::bindPress(Input& in,int code)const{
    if(code<0||code>=29)return;
    in.keyCode=code;
    if(!actionInput()){
        if(code==22)in.up=true;
        if(code==18)in.down=true;
        if(code==0)in.left=true;
        if(code==3)in.right=true;
        if(code==4)in.use=true;
        if(code==10)in.heavy=true;
        if(code==12)in.journal=true;
        if(code==1)in.armory=true;
        return;
    }
    constexpr bool Input::* actions[]={&Input::attack,&Input::heavy,&Input::parry,&Input::roll,
        &Input::skill,&Input::heal,&Input::use,&Input::lock,&Input::journal,&Input::armory,&Input::switchArm};
    for(int i=0;i<11;++i)if(keys[4+i]==code){in.*actions[i]=true;return;}
    // Preserve the original optional L alias while the player uses defaults.
    if(code==11&&keys[6]==28&&std::find(keys.begin(),keys.end(),11)==keys.end())in.parry=true;
}
W Game::binding(int action,bool controller)const{
    if(action<0||action>=15)return {};
    if(controller){
        if(action<4)return L"左摇杆";
        constexpr const wchar_t* names[]={L"RB",L"RT",L"LB",L"B",L"LT",L"X",L"A",L"RS",L"视图键",L"Y",L"LS"};
        return names[pads[action-4]];
    }
    int code=keys[action];
    if(code<26)return W(1,wchar_t(L'A'+code));
    return code==26?L"空格":code==27?L"Tab":L"Shift";
}
W Game::directionKeys()const{
    if(gamepad)return L"左摇杆";
    if(keys[0]==22&&keys[1]==18&&keys[2]==0&&keys[3]==3)return L"WASD";
    return bindLabel(0)+L" "+bindLabel(2)+L" "+bindLabel(1)+L" "+bindLabel(3);
}
W Game::footGuide()const{
    return directionKeys()+L"  移动     "+bindLabel(4)+L"  轻斩     "+bindLabel(5)+L"  重击     "+
        bindLabel(7)+L"  翻滚     "+bindLabel(6)+L"  弹反     "+bindLabel(11)+L"  锁定     "+bindLabel(8)+(borrow.on()?L"  收势":save.aspect?L"  借相":L"  归潮");
}
int Game::controlsHit(float x,float y)const{
    if(y>=174&&y<262&&x>=178&&x<=1422)return x<800?0:1;
    if(y>=321&&y<321+7*55&&x>=178&&x<=1422)return 2+(x>=800?7:0)+int((y-321)/55);
    if(y>=723&&y<778){
        if(x>=178&&x<776)return 17;
        if(x>=824&&x<=1422)return 16;
    }
    return -1;
}
void Game::controlsMenu(Input in){
    if(assigning>=0){
        int code=bindingPad?in.padCode:in.keyCode;
        if(in.back&&(!in.pad||in.padCode<0||!bindingPad)){
            assigning=-1;cue("click");controlTip=L"已取消改键";return;
        }
        if(code<0||code>=(bindingPad?11:29))return;
        bool swapped=bindingPad?reassign(pads,assigning-4,code):reassign(keys,assigning,code);
        assigning=-1;dirty=true;cue("level");
        controlTip=swapped?L"原来的两个按键已交换，所有动作仍可用":L"新按键已保存";return;
    }
    if(in.back){
        if(confirmDefaults){confirmDefaults=false;controlTip.clear();return;}
        enter(Mode::Pause);cursor=8;cue("click");return;
    }
    int last=cursor,at=controlsHit(in.x,in.y);
    if(at>=0&&(in.mouseMoved||in.click))cursor=at;
    if(in.up)cursor=(cursor+ControlsRows-1)%ControlsRows;
    if(in.down)cursor=(cursor+1)%ControlsRows;
    if((in.left||in.right)&&cursor>=2&&cursor<16)cursor+=cursor<9?7:-7;
    if(last!=cursor){controlTip.clear();confirmDefaults=false;cue("click");}
    if((in.left||in.right)&&cursor>=16){cursor=33-cursor;confirmDefaults=false;controlTip.clear();cue("click");}
    bool confirm=in.accept||in.use||(in.click&&at>=0);
    if(cursor<=1){
        if(!in.left&&!in.right&&!confirm)return;
        auto& gain=cursor?effectsVolume:musicVolume;
        if(in.click){
            float base=cursor?1038.f:392.f;
            gain=std::clamp(std::round((in.x-base)/30.f)*.1f,0.f,1.f);
        }else gain=std::clamp((std::round(gain*10)+(in.left?-1:1))*.1f,0.f,1.f);
        if(!cursor&&gain>0)save.trip.music=true;
        dirty=true;cue("click");controlTip.clear();return;
    }
    if(!confirm)return;
    if(cursor==16){
        if(!confirmDefaults){
            confirmDefaults=true;controlTip=L"再次确认恢复默认操作和分项音量，返回取消";cue("warning");return;
        }
        keys=usualKeys;pads=usualPad;musicVolume=.75f;effectsVolume=1.f;save.trip.music=true;
        confirmDefaults=false;controlTip=L"已恢复默认按键和音量";dirty=true;cue("level");return;
    }
    bindingPad=in.pad;
    if(in.click){
        const float origin=cursor<9||cursor==17?178.f:824.f;
        bindingPad=in.x>origin+423;
    }
    if(bindingPad&&cursor<6){
        controlTip=L"移动使用左摇杆。可改键盘的四个移动方向";cue("warning");return;
    }
    assigning=cursor==17?14:cursor-2;controlTip.clear();cue("pawl");
}
}
