// Present the frame to an actual Win64 window on a private desktop.
// Never make the test desktop interactive or send messages to another process.
#include "PrivateWindow.h"

int wmain(int argc, wchar_t** argv)
{
    if (argc != 5) return 2;
    const auto exe = fs::absolute(argv[1]);
    const std::wstring options = argv[2];
    if (_wcsicmp(exe.filename().c_str(), L"RPG-Win64-Shipping.exe") != 0 ||
        !fs::is_regular_file(exe) || options.find(L"-VoyageProof ") == std::wstring::npos ||
        options.find(L"-ProofWindow ") == std::wstring::npos ||
        options.find(L"-unattended ") == std::wstring::npos ||
        options.find(L"-UserDir=") == std::wstring::npos) return 2;
    auto home = GetThreadDesktop(GetCurrentThreadId());
    std::wstring name = L"AshTideRoute" + std::to_wstring(GetCurrentProcessId()) + L"_" + std::to_wstring(GetTickCount64());
    HDESK test = CreateDesktopW(name.c_str(), nullptr, nullptr, 0,
        DESKTOP_CREATEWINDOW | DESKTOP_CREATEMENU | DESKTOP_READOBJECTS | DESKTOP_WRITEOBJECTS | DESKTOP_ENUMERATE, nullptr);
    if (!test) return 2;
    if (!SetThreadDesktop(test)) { CloseDesktop(test); return 2; }
    Session own;
    int result = 1;
    try
    {
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.lpDesktop = name.data();
        startup.dwFlags = STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION child{};
        std::wstring command = L"\"" + exe.wstring() + L"\" " + options;
        check(CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
            exe.parent_path().c_str(), &startup, &child) != FALSE, "Window build did not start");
        CloseHandle(child.hThread);
        own.process = child.hProcess;
        own.pid = child.dwProcessId;
        const auto started = GetTickCount64();
        RECT r{};
        int stable=0;
        while (GetTickCount64()-started < 45000)
        {
            check(WaitForSingleObject(own.process, 100)==WAIT_TIMEOUT, "Window build exited before first frame");
            own.window=nullptr;
            EnumDesktopWindows(test, locate, reinterpret_cast<LPARAM>(&own));
            if (!own.window) { stable=0; continue; }
            if (!IsWindowVisible(own.window) || IsIconic(own.window))
            {
                ShowWindowAsync(own.window, SW_RESTORE);
                stable=0;
                continue;
            }
            if (!GetClientRect(own.window, &r) || r.right!=_wtoi(argv[3]) || r.bottom!=_wtoi(argv[4]))
            {
                stable=0;
                continue;
            }
            if (++stable>=5) break;
        }
        check(own.window && stable>=5, "No stable window at the requested size");
        focus(own);
        check(GetClientRect(own.window,&r) && r.right==_wtoi(argv[3]) && r.bottom==_wtoi(argv[4]) &&
            IsWindowVisible(own.window) && !IsIconic(own.window), "Window changed during activation");
        std::printf("WINDOW private=1 visible=1 width=%ld height=%ld\n", r.right, r.bottom);
        std::fflush(stdout);
        check(WaitForSingleObject(own.process, INFINITE)==WAIT_OBJECT_0, "Window wait failed");
        DWORD code=1;
        check(GetExitCodeProcess(own.process,&code) && code==0, "Window build failed");
        result=0;
    }
    catch(const std::exception& error)
    {
        std::fprintf(stderr, "Window test: %s\n", error.what());
        if (own.window && WaitForSingleObject(own.process,0)==WAIT_TIMEOUT)
            try { send(own,WM_CLOSE); } catch (...) {}
        if (own.process && WaitForSingleObject(own.process,15000)==WAIT_TIMEOUT)
        {
            TerminateProcess(own.process,4);
            WaitForSingleObject(own.process,5000);
        }
    }
    if (own.process) CloseHandle(own.process);
    SetThreadDesktop(home);
    CloseDesktop(test);
    return result;
}
