// D3D11 and XAudio2 startup, mouse hit testing and independent save folders.
// Both play folders are disposable copies made here, never the input bundle.
#include "PrivateWindow.h"
#include "../Source/RPG/UI/HudViewport.h"
namespace {
void click(const Session& own,float x,float y){
    RECT client{};
    check(GetClientRect(own.window,&client)!=FALSE,"Missing client area");
    tide::HudViewport page(float(client.right),float(client.bottom));
    LPARAM point=MAKELPARAM(int(page.x(x)),int(page.y(y)));
    send(own,WM_MOUSEMOVE,0,point);
    send(own,WM_LBUTTONDOWN,MK_LBUTTON,point);
    Sleep(85);
    send(own,WM_LBUTTONUP,0,point);
    Sleep(295);
}
bool assist(const fs::path& path){
    std::istringstream text(read(path));
    std::string field;
    for(int i=0;i<=26;i++)check(bool(text>>field),"Incomplete save in preview");
    check(field=="1"||field=="0","Unexpected assist flag");
    return field=="1";
}
void record(const fs::path& path){
    for(int n=0;n<45;n++){
        if(read(path).starts_with("ASH14 "))return;
        Sleep(80);
    }
    throw std::runtime_error("Missing independent ASH14 save");
}
void test(const Session& own,const fs::path& dir,int pass){
    focus(own);
    const auto first=dir/L"bell-01.sav",second=dir/L"bell-02.sav";
    if(pass==1){
        press(own,VK_F11);Sleep(500);
        check((GetWindowLongPtr(own.window,GWL_STYLE)&WS_POPUP)!=0,"Full screen failed");
        press(own,VK_F11);Sleep(500);
        check((GetWindowLongPtr(own.window,GWL_STYLE)&WS_CAPTION)!=0,"Windowed mode failed");
        check(!fs::exists(first),"Virgin title wrote a profile");
        click(own,223,424);record(first);
        check(!assist(first),"Unexpected assist on a new save");
        press(own,VK_RETURN);press(own,VK_ESCAPE);
        click(own,1239,476);click(own,1320,110);press(own,VK_UP);
        press(own,VK_RETURN);
        click(own,780,541);Sleep(350);
        check(assist(first),"Click after reading the index did not enable assist");
        click(own,785,487);
        auto saved=read(first);
        click(own,468,672);click(own,211,423);record(second);
        check(read(first)==saved&&!assist(second),"Second slot changed first save or inherited assist");
        std::puts("PASS D3D11 window, fullscreen, new game by click, pause, guide, mouse settings and independent slot.");
    }else if(pass==2){
        const auto previous=read(first);
        press(own,VK_RETURN);Sleep(410);
        send(own,WM_KILLFOCUS);Sleep(210);focus(own);
        click(own,818,539);Sleep(410);
        check(assist(second)&&read(first)==previous,"Auto-pause, resume or latest slot selection failed");
        std::puts("PASS restart into slot two, focus-loss auto pause, independent settings.");
    }else{
        check(!fs::exists(first),"Legacy preview title wrote a profile");
        click(own,217,786);press(own,VK_RIGHT);press(own,VK_RIGHT);press(own,VK_ESCAPE);
        press(own,VK_RETURN);record(first);
        press(own,VK_RETURN);press(own,VK_RETURN);Sleep(600);
        check(read(first).find(" BELLS 0 0 -1 1 ")!=std::string::npos,"Legacy preview did not disembark at the new quay");
        std::puts("PASS working index on old title, continue old clear, sail, disembark, save new quay.");
    }
}
void launch(HDESK isolated,std::wstring& desktop,const fs::path& folder,int pass){
    Session own; own.windowClass=L"LastBellPreview";
    bool failed=false;
    try{
        const auto binary=folder/L"AshTide.exe";
        std::wstring command=L"\""+binary.wstring()+L"\" --silent";
        STARTUPINFOW si{};si.cb=sizeof(si);si.lpDesktop=desktop.data();
        // Its private desktop is never displayed. Let the application show
        // its window when the renderer and assets are actually ready.
        PROCESS_INFORMATION pi{};
        ULONGLONG start=GetTickCount64();
        check(CreateProcessW(binary.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,
              folder.c_str(),&si,&pi)!=FALSE,"Preview launch failed");
        CloseHandle(pi.hThread);own.process=pi.hProcess;own.pid=pi.dwProcessId;
        while(GetTickCount64()-start<35000){
            check(WaitForSingleObject(own.process,30)==WAIT_TIMEOUT,"Preview exited on startup");
            if(!own.window)EnumDesktopWindows(isolated,locate,reinterpret_cast<LPARAM>(&own));
            if(own.window&&IsWindowVisible(own.window))break;
        }
        check(own.window&&IsWindowVisible(own.window),"No preview window on private desktop");
        std::printf("READY pass=%d visible_ms=%llu\n",pass,GetTickCount64()-start);
        Sleep(690);
        test(own,folder/L"Save",pass);
    }catch(const std::exception& error){
        std::fprintf(stderr,"FAIL pass %d: %s\n",pass,error.what());failed=true;
    }
    if(own.window)try{send(own,WM_CLOSE);}catch(...){failed=true;}
    if(own.process){
        if(WaitForSingleObject(own.process,12000)==WAIT_TIMEOUT){
            TerminateProcess(own.process,4);WaitForSingleObject(own.process,3500);failed=true;
        }
        DWORD code=1;GetExitCodeProcess(own.process,&code);CloseHandle(own.process);
        if(code)failed=true;
    }
    check(!failed,"Preview window acceptance failed");
}
}
int wmain(int argc,wchar_t** argv){
    if(argc!=4){std::puts("usage: PreviewInput package/AshTide victory.test empty-folder");return 2;}
    auto old=GetThreadDesktop(GetCurrentThreadId());
    std::wstring desktop=L"AshTideLight_"+std::to_wstring(GetCurrentProcessId())+L"_"+std::to_wstring(GetTickCount64());
    auto isolated=CreateDesktopW(desktop.c_str(),nullptr,nullptr,0,
        DESKTOP_CREATEWINDOW|DESKTOP_CREATEMENU|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS|DESKTOP_ENUMERATE,nullptr);
    if(!isolated||!SetThreadDesktop(isolated))return 2;
    int result=0;
    try{
        const fs::path bundle=fs::absolute(argv[1]),root=fs::absolute(argv[3]);
        const auto victory=read(argv[2]);
        check(victory.starts_with("ASH5 1 3 ")&&fs::is_regular_file(bundle/L"AshTide.exe")&&
              !fs::exists(root)&&fs::create_directories(root),"Require a new check directory, preview folder and ASH5 victory fixture");
        for(int pass=1;pass<=3;pass++){
            auto work=root/(pass==3?L"从试玩版继续":L"新的旅途");
            const auto save=work/L"Save";
            if(pass!=2){
                check(fs::create_directories(save),"Could not create isolated folder");
                fs::copy_file(bundle/L"AshTide.exe",work/L"AshTide.exe");
                fs::copy(bundle/L"Content",work/L"Content",fs::copy_options::recursive);
            }
            if(pass==3)std::ofstream(save/L"eight-seas.sav",std::ios::binary)<<victory;
            launch(isolated,desktop,work,pass);
            if(pass==3)check(read(save/L"eight-seas.sav")==victory,"Preview touched the old save");
        }
    }catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());result=1;}
    SetThreadDesktop(old);CloseDesktop(isolated);return result;
}
