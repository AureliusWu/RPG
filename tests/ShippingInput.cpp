#include "PrivateWindow.h"
#include <chrono>
namespace {
void current(const fs::path& root,int mode,int row,int slot,int review=-1,int tries=40,int sheet=-2){
    const std::string expected="mode="+std::to_string(mode)+" row="+std::to_string(row)+" slot="+std::to_string(slot)+" ";
    std::string last;
    for(int i=0;i<tries;++i){
        const auto text=read(root/L"Saved"/L"window-test.log");
        size_t at=text.rfind("mode=");
        if(at!=std::string::npos)last=text.substr(at);
        if(last.starts_with(expected)&&(review<0||last.find(" review="+std::to_string(review))!=std::string::npos)&&
           (sheet==-2||last.find(" sheet="+std::to_string(sheet)+" ")!=std::string::npos))return;
        Sleep(75);
    }
    std::fprintf(stderr,"Expected %s but saw %s\n",expected.c_str(),last.c_str());
    check(false,"Window state did not follow input");
}
bool sameExceptTime(const std::string& a,const std::string& b){
    std::istringstream x(a),y(b);
    std::string first,second;
    int i=0;
    while(x>>first){
        if(!(y>>second))return false;
        if(first!=second&&i!=15)return false;
        ++i;
    }
    return i>70&&!(y>>second);
}
void run(const Session& own,int pass,const fs::path& base,bool extended){
    const auto dir=base/L"Saved"/L"SaveGames",first=dir/L"bell-01.sav",second=dir/L"bell-02.sav";
    RECT r={};GetClientRect(own.window,&r);
    std::printf("Startup pass=%d width=%ld height=%ld private pid=%lu\n",pass,r.right,r.bottom,own.pid);std::fflush(stdout);
    check((pass==1&&r.right==1280&&r.bottom==720)||(pass==2&&r.right==1024&&r.bottom==768)||
          (pass==3&&r.right==2560&&r.bottom==1080)||(pass>=4&&r.right==1920&&r.bottom==1080),"Window ignored requested resolution");
    if(!IsWindowVisible(own.window))ShowWindowAsync(own.window,SW_SHOW);
    focus(own);
    auto button=[&](int key){press(own,key);};
    current(base,0,0,pass==4||pass==11?3:pass==1||pass>=5?1:2);
    if(pass==10){
        const auto original=read(first),broken=read(second);
        check(!original.empty()&&!broken.empty(),"Missing damaged records");
        button(VK_RIGHT);current(base,0,0,2);
        button(VK_RETURN);current(base,8,0,2);
        button(VK_ESCAPE);current(base,0,0,2);
        button(VK_LEFT);current(base,0,0,1);
        check(read(first)==original&&read(second)==broken,"Switching slots replaced an invalid record");
        button(VK_RETURN);current(base,1,0,1);
        button(VK_ESCAPE);current(base,4,0,1);
        for(int k=0;k<3;++k)button(VK_DOWN);
        button(VK_RETURN);current(base,0,0,1);
        check(read(dir/L"bell-01.sav.bad")==original,"Damaged primary not archived on repair");
        button(VK_RIGHT);current(base,0,0,2);
        button(VK_RIGHT);current(base,0,0,3);
        button(VK_RETURN);current(base,1,0,3);
        button(VK_ESCAPE);current(base,4,0,3);
        for(int k=0;k<3;++k)button(VK_DOWN);
        button(VK_RETURN);current(base,0,0,3);
        check(read(second)==broken,"Aborted rebuild changed slot two");
        std::puts("PASS cancelled rebuild, previous copy and interrupted first write in three separate slots.");
    }else if(pass==11){
        button(VK_RETURN);current(base,1,0,3);
        button(VK_ESCAPE);current(base,4,0,3);
        std::puts("PASS recovered third slot selected on restart, entered actual play.");
    }else if(pass==1){
        if(extended){
            button('K');current(base,0,0,1,-1,40,0);
            button(VK_RIGHT);current(base,0,0,1,-1,40,1);
            button(VK_RIGHT);current(base,0,0,1,-1,40,2);
            button(VK_ESCAPE);current(base,0,0,1,-1,40,-1);
            std::puts("PASS voyage index in saved title, three pages, kept original slot.");
        }
        check(!fs::exists(first),"Title wrote progress");
        button(VK_RETURN);Sleep(1100); // ASH5 victory
        std::printf("Continue wrote an ASH14 profile = %d\n",int(fs::exists(first)));
        button(VK_RETURN);Sleep(990); // travel to the salt port
        button(VK_RETURN);Sleep(1200); // disembark
        check(read(first).find(" BELLS 0 0 -1 1 ")!=std::string::npos,"ASH5 did not sail into shipyard");
        button('E');Sleep(1290);
        button('M');current(base,20,1,1);button(VK_ESCAPE);
        button('B');current(base,12,0,1);button(VK_ESCAPE);
        if(extended){
            button('F');button('B');current(base,12,1,1); // quick draw the hammer
            button(VK_DOWN);button('M');current(base,12,2,1); // twins as reserve
            button('K');current(base,38,6,1);button(VK_RETURN);current(base,1,0,1);
            button(VK_ESCAPE);current(base,39,0,1);
            button(VK_UP);button(VK_RETURN);current(base,12,2,1);
            button(VK_ESCAPE);button('F');button('B');current(base,12,2,1);button(VK_ESCAPE);
            check(read(first).find(" EDGE 1 5 10 HOME 0 0 0 FORM 0 TALES ")!=std::string::npos,"Reserve was lost after practice");
            std::puts("PASS armory, two battle weapon switches, reserve pin, seventh lesson and exact return.");
            press(own,'D',574);press(own,'W',507);button('E');current(base,2,0,1);
            button('M');current(base,46,0,1);button('K');
            button('M');current(base,49,0,1);button(VK_RETURN);current(base,46,0,1);
            button('E');current(base,47,0,1);button(VK_RETURN);current(base,48,0,1);
            button(VK_ESCAPE);current(base,47,0,1);
            check(read(first).find(" HOME 0 0 0 FORM 0 TALES ")!=std::string::npos,"Cancel spent currency");
            button(VK_RETURN);button(VK_DOWN);button(VK_RETURN);current(base,47,1,1);
            check(read(first).find(" HOME 1 0 1 FORM 0 TALES ")!=std::string::npos,"Workshop not saved");
            button(VK_ESCAPE);current(base,46,0,1);
            button(VK_ESCAPE);current(base,2,0,1);button(VK_ESCAPE);current(base,1,0,1);
            std::puts("PASS walk to lamp, board, map, cancel, build, equip gull, return.");
            button('B');button(VK_LEFT);current(base,50,0,1);
            button(VK_UP);button('K');current(base,1,0,1);
            button('Q');Sleep(976);button('K');button(VK_ESCAPE);current(base,39,0,1);
            button(VK_UP);button(VK_RETURN);current(base,50,8,1);
            check(read(first).find(" HOME 1 0 1 FORM 0 TALES ")!=std::string::npos,"Shape trial changed the coast");
            button(VK_RETURN);current(base,1,0,1);
            check(read(first).find(" HOME 1 0 1 FORM 8 TALES ")!=std::string::npos,"Dragon was not equipped");
            std::puts("PASS enter a borrowed shape, try dragon breath, leave without writes, then equip.");
        }
        button(VK_ESCAPE);
        if(extended){
            button('K');current(base,4,0,1,-1,40,0);
            button(VK_LEFT);current(base,4,0,1,-1,40,2);
            button(VK_UP);button(VK_RETURN);current(base,4,0,1,-1,40,-1);
            std::puts("PASS voyage index while paused, wrap at both edges, return keeps exact focus.");
        }
        for(int k=0;k<3;k++)button(VK_DOWN);
        button(VK_RETURN);Sleep(300); // save and title
        auto text=read(first);
        check(text.starts_with("ASH14 1 3 "),"New profile missing");
        check(text.find(" BELLS 0 0 -1 1 0 0 0 0 0 0 0 0 1 0 0 ")!=std::string::npos,"Expected ebb after leaving ship");
        button(VK_RIGHT);button(VK_RETURN);Sleep(740);
        check(read(second).starts_with("ASH14 1 0 "),"Slot two did not start");
        check(read(first)==text,"Slot two overwrote slot one");
        std::puts("PASS first launch, real Continue, victory, ebb, map, arsenal and a separate slot.");
    }else if(pass==2){
        std::string untouched=read(first);
        check(!untouched.empty(),"Missing slot one before reload");
        if(extended)check(untouched.find(" EDGE 1 5 10 HOME 1 0 1 FORM 8 TALES ")!=std::string::npos,"Reserve or helper missing at restart");
        button(VK_RETURN);Sleep(740); // latest save must be second
        if(extended){
            button(VK_ESCAPE);button(VK_UP);button(VK_RETURN); // Controls
            button(VK_LEFT);button(VK_DOWN);button(VK_LEFT);
            button(VK_DOWN);button(VK_RETURN);button('Z'); // W -> Z
            button(VK_ESCAPE);button(VK_ESCAPE);Sleep(430);
        }
        send(own,WM_KILLFOCUS);send(own,WM_ACTIVATE,WA_INACTIVE);send(own,WM_ACTIVATEAPP,FALSE);
        Sleep(520);focus(own); // auto-pause on focus loss
        current(base,4,0,2);
        auto text=read(second);
        check(text.starts_with("ASH14 1 0 "),"Second slot was not kept");
        if(extended)check(text.find(" KEYS 25 ")!=std::string::npos,"Key binding was not saved");
        check(untouched==read(first),"Unexpected edit to slot one");
        std::puts("PASS reload, inactive and active messages, slot isolation.");
    }else if(pass==3){
        const auto a=read(first),b=read(second);
        check(b.find(" KEYS 25 ")!=std::string::npos&&b.find(" AUDIO 0.699")!=std::string::npos&&
              b.find(" 0.900")!=std::string::npos,"Reloaded controls or gains differ");
        button(VK_F1);current(base,5,0,2);button(VK_RIGHT);button('K');current(base,38,0,2);
        for(int i=0;i<3;++i)button(VK_DOWN);
        button(VK_RIGHT);button(VK_RETURN);current(base,1,0,2);
        Sleep(730);button(VK_ESCAPE);current(base,39,0,2);
        button(VK_UP);button(VK_RETURN);current(base,0,0,2);
        check(read(first)==a&&read(second)==b,"Returning from training changed an existing slot");
        button(VK_F1);button('K');button(VK_RETURN);current(base,1,0,2);
        std::puts("PASS ultrawide, persistent controls and gains, school entry, pause and return.");
    }else if(pass==4){
        button(VK_RETURN);Sleep(1140);current(base,1,0,3);
        press(own,'A',587);button('E');current(base,21,14,3);
        for(int k=0;k<3;k++)button(VK_DOWN);
        button(VK_RETURN);current(base,41,5,3);
        button('M');button(VK_RIGHT);button(VK_RETURN);current(base,1,0,3);
        button('E');button('J');button('M');current(base,45,0,3);
        button(VK_ESCAPE);button(VK_ESCAPE);current(base,42,0,3);
        button(VK_UP);button(VK_RETURN);current(base,41,5,3);
        button(VK_ESCAPE);current(base,21,17,3);
        button(VK_RETURN);button(VK_RETURN);current(base,1,0,3);
        std::puts("PASS 1080p, walk to ferry, choose watch six, summon, pause, book, back and re-enter.");
    }else if(pass==9){
        check(!fs::exists(first),"Review checks need an empty profile");
        button(VK_RETURN);Sleep(920);current(base,1,0,1,0);
        press(own,'W',761); // Leave the opening film. Let the first guard decide.
        current(base,6,0,1,0,640);
        Sleep(1420);
        std::string original=read(first);
        check(original.starts_with("ASH14 "),"Death did not write a profile");
        button('M');current(base,6,0,1,1);
        button(VK_RETURN);button(VK_LEFT);button(VK_DOWN);
        button('K');current(base,6,0,1,2);
        button(VK_ESCAPE);current(base,6,0,1,1);
        button(VK_ESCAPE);current(base,6,0,1,0);
        check(read(first)==original,"Taking control rewrote the defeat slot");
        button(VK_RETURN);current(base,1,0,1,0);
        button(VK_ESCAPE);current(base,4,0,1);
        std::puts("PASS new profile, real defeat, review, seek, change speed, take over, leave and recover.");
    }else if(pass>=7){
        button(VK_RETURN);Sleep(1100);current(base,57,0,1);
        button('M');current(base,58,0,1);button(VK_ESCAPE);current(base,57,0,1);
        button(VK_RETURN);Sleep(900);current(base,1,0,1);
        button('E');Sleep(551);
        button('M');current(base,58,0,1);
        button(VK_ESCAPE);current(base,59,0,1);
        if(pass==7){
            button(VK_RETURN);current(base,1,0,1);
            button(VK_ESCAPE);current(base,59,0,1);
            std::puts("PASS aboard, guide, leap request, pause and resume.");
        }else{
            button(VK_DOWN);button(VK_DOWN);button(VK_RETURN);current(base,1,0,1);
            button('M');current(base,58,0,1);
            std::puts("PASS through ticket survives application restart; retry and guide.");
        }
    }else{
        button(VK_RETURN);Sleep(1080);current(base,1,0,1);
        button('E');current(base,2,0,1);
        button('K');current(base,51,0,1);
        button(VK_RETURN);current(base,1,0,1);
        button('M');current(base,52,1,1);
        button(VK_ESCAPE);current(base,1,0,1);
        button('Q');Sleep(630);button('Q');Sleep(690);
        button(VK_ESCAPE);current(base,53,0,1);
        if(pass==5){
            button(VK_UP);button(VK_RETURN);current(base,2,0,1);
            button('K');button(VK_RETURN);current(base,1,0,1);
            std::puts("PASS Summit, enter a memory, switch forms twice, map, pause, wake and re-enter.");
        }else{
            button(VK_DOWN);button(VK_RETURN);current(base,52,1,1);
            std::puts("PASS memory restart and map from pause.");
        }
    }
    check(!fs::exists(dir/L"bell-01.sav.part")&&!fs::exists(dir/L"bell-02.sav.part"),"Staged file left behind");
}
}
int wmain(int argc,wchar_t** argv){
    if(argc<4){std::puts("InputCheck Shipping.exe victory.test new-folder [extended [night-6.test [tale-1.test [rail-0.test]]]] or: Shipping.exe victory.test new-folder recovery quay.test");return 2;}
    const fs::path exe=fs::absolute(argv[1]),area=fs::absolute(argv[3]);
    const fs::path dir=area/L"Saved"/L"SaveGames",profile=dir/L"eight-seas.sav";
    const auto old=read(argv[2]);
    if(!old.starts_with("ASH5 1 3 ")||fs::exists(area)||!fs::is_regular_file(exe)||
        exe.filename()!=L"RPG-Win64-Shipping.exe"||!fs::create_directories(dir))return 2;
    std::ofstream(profile,std::ios::binary)<<old;
    const bool recovery=argc==6&&std::wstring(argv[4])==L"recovery";
    const auto point=recovery?read(argv[5]):std::string();
    if(recovery){
        // Use a generated chapter waypoint. The simulated damage is confined
        // to the fresh test desktop's UserDir. Never change a supplied file.
        if(!point.starts_with("ASH14 ")||!point.ends_with(" END"))return 2;
        std::ofstream(dir/L"bell-02.sav",std::ios::binary)<<"damaged two";
        fs::last_write_time(dir/L"bell-02.sav",fs::file_time_type::clock::now()-std::chrono::minutes(2));
        std::ofstream(dir/L"bell-01.sav",std::ios::binary)<<point.substr(0,point.size()-2);
        std::ofstream(dir/L"bell-01.sav.prev",std::ios::binary)<<point;
        std::ofstream(dir/L"bell-03.sav.part",std::ios::binary)<<point;
    }
    const auto original=GetThreadDesktop(GetCurrentThreadId());
    std::wstring name=L"AshTideTest"+std::to_wstring(GetCurrentProcessId())+L"_"+std::to_wstring(GetTickCount64());
    HDESK isolated=CreateDesktopW(name.c_str(),nullptr,nullptr,0,
        DESKTOP_CREATEWINDOW|DESKTOP_CREATEMENU|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS|DESKTOP_ENUMERATE,nullptr);
    if(!isolated||!SetThreadDesktop(isolated))return 2;
    int status=0;
    const int last=recovery?11:argc>7?9:argc>6?6:argc>5?4:argc>4?3:2;
    for(int pass=recovery?10:1;pass<=last&&!status;++pass){
        const auto first=dir/L"bell-01.sav",second=dir/L"bell-02.sav";
        const std::string priorA=read(first),priorB=read(second);
        const auto third=dir/L"bell-03.sav";
        if(pass==4){
            if(fs::exists(third)||!fs::copy_file(argv[5],third))return 2;
            fs::last_write_time(third,fs::file_time_type::clock::now());
        }
        const fs::path sandbox=recovery?area:pass==9?area/L"Review":pass>=7?area/L"Train":pass>=5?area/L"OldTown":area;
        const auto tale=sandbox/L"Saved"/L"SaveGames"/L"bell-01.sav";
        if(pass==5&&(!fs::create_directories(tale.parent_path())||!fs::copy_file(argv[6],tale)))return 2;
        if(pass==7&&(!fs::create_directories(tale.parent_path())||!fs::copy_file(argv[7],tale)))return 2;
        if(pass==9&&!fs::create_directories(tale.parent_path()))return 2;
        Session own;
        try{
            STARTUPINFOW si{};si.cb=sizeof(si);si.lpDesktop=name.data();
            si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
            PROCESS_INFORMATION pi{};
            std::wstring command=L"\""+exe.wstring()+L"\" -UserDir=\""+sandbox.wstring()+
                L"\" -windowed -nosound -unattended -VoyageWindowTest -NoSplash -NoCrashDialog -NoScreenMessages -ForceRes -VSync "+
                (pass==1?L"-ResX=1280 -ResY=720":pass==2?L"-ResX=1024 -ResY=768":
                    pass==3?L"-ResX=2560 -ResY=1080":L"-ResX=1920 -ResY=1080");
            const auto log=sandbox/L"Saved"/L"window-test.log";
            const size_t recorded=read(log).size();
            const ULONGLONG started=GetTickCount64();
            check(CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,exe.parent_path().c_str(),&si,&pi)!=FALSE,"Launch failed");
            CloseHandle(pi.hThread);own.pid=pi.dwProcessId;own.process=pi.hProcess;
            for(int i=0;i<450&&!own.window;i++){
                check(WaitForSingleObject(own.process,100)==WAIT_TIMEOUT,"Exit on startup");
                EnumDesktopWindows(isolated,locate,reinterpret_cast<LPARAM>(&own));
            }
            check(own.window,"No game window");
            const ULONGLONG window=GetTickCount64();
            while(read(log).size()<=recorded&&GetTickCount64()-started<50000)
                check(WaitForSingleObject(own.process,40)==WAIT_TIMEOUT,"Early exit");
            check(read(log).size()>recorded,"No first tick recorded");
            std::printf("READY pass=%d window_ms=%llu first_title_tick_ms=%llu\n",pass,window-started,GetTickCount64()-started);
            std::fflush(stdout);
            Sleep(1450);
            check(fs::is_directory(sandbox/L"Saved"/L"Config"),"User dir not isolated");
            run(own,pass,sandbox,argc>4);
            send(own,WM_CLOSE);
        }catch(const std::exception& e){
            std::fprintf(stderr,"FAIL pass %d: %s\n",pass,e.what());status=1;
            if(own.window)try{send(own,WM_CLOSE);}catch(...){}
        }
        if(own.process){
            if(WaitForSingleObject(own.process,15000)==WAIT_TIMEOUT){
                std::fprintf(stderr,"Unresponsive child pid %lu\n",own.pid);
                TerminateProcess(own.process,4);WaitForSingleObject(own.process,3500);status=1;
            }
            DWORD code=1;GetExitCodeProcess(own.process,&code);CloseHandle(own.process);
            if(code)status=1;
        }
        if(pass==3){
            if(read(first)!=priorA||read(second)!=priorB){std::fputs("Closing in training changed saves.\n",stderr);status=1;}
            else if(!status)std::puts("PASS both profiles unchanged after closing the game in a lesson.");
        }
        if(pass==4){
            if(read(first)!=priorA||read(second)!=priorB||!sameExceptTime(read(argv[5]),read(third))){
                std::fputs("Closing mid-watch changed a protected value.\n",stderr);status=1;
            }else if(!status)std::puts("PASS all three save records intact after closing mid-watch, except for elapsed time.");
        }
        if(recovery){
            if(!sameExceptTime(point,read(first))||!sameExceptTime(point,read(third))||
               !sameExceptTime(point,read(dir/L"bell-01.sav.prev"))||!sameExceptTime(point,read(dir/L"bell-03.sav.prev"))||
               read(dir/L"bell-01.sav.bad")!=point.substr(0,point.size()-2)||read(second)!="damaged two"||
               fs::exists(dir/L"bell-02.sav.bad")||fs::exists(dir/L"bell-03.sav.part")||read(argv[5])!=point){
                std::fputs("Repair changed a protected field or file.\n",stderr);status=1;
            }else if(!status)std::puts("PASS main, previous, rejected bytes, legacy and source waypoint intact.");
        }else if(pass==9){
            if(read(first)!=priorA||read(second)!=priorB||!read(tale).starts_with("ASH14 1 0 ")){
                std::fputs("Independent review changed another slot.\n",stderr);status=1;
            }else if(!status)std::puts("PASS the failure and the rehearsal remained independent of existing profiles.");
        }else if(pass>=7){
            const auto ticket=read(argv[7]);
            if(read(first)!=priorA||read(second)!=priorB||!sameExceptTime(ticket,read(tale))){
                std::fputs("Campaign or cargo changed on the train.\n",stderr);status=1;
            }else if(!status)std::puts("PASS through ticket, hero and train progress intact, except for elapsed time.");
        }else if(pass>=5){
            auto expected=read(argv[6]);
            auto at=expected.find(" TALES 0 0 0 ");
            if(at==std::string::npos)return 2;
            expected[at+7]='1';
            if(read(first)!=priorA||read(second)!=priorB||!sameExceptTime(expected,read(tale))){
                std::fputs("Coastal items changed in the memory.\n",stderr);status=1;
            }else if(!status)std::puts("PASS only memory progress and elapsed time persisted.");
        }
        if(read(profile)!=old){std::fprintf(stderr,"Legacy file altered\n");status=1;}
    }
    SetThreadDesktop(original);CloseDesktop(isolated);
    return status;
}
