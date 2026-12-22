#include "Modules.hpp"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <shellapi.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif
namespace Lumora {
void InitDisplay() {
#ifdef _WIN32
    using SetContext = BOOL(WINAPI*)(HANDLE);
    auto fn = reinterpret_cast<SetContext>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext"));
    if (fn)
        fn(reinterpret_cast<HANDLE>(-4));
#endif
}
void ShowFolder() {
#ifdef _WIN32
    ShellExecuteW(nullptr, L"open", L"Modules", nullptr, nullptr, SW_SHOWNORMAL);
#else
    auto child = fork();
    if (child == 0) {
        if (fork() == 0)
            execl("/usr/bin/xdg-open", "xdg-open", "Modules", static_cast<char*>(nullptr));
        _exit(0);
    }
    if (child > 0)
        waitpid(child, nullptr, 0);
#endif
}
}
