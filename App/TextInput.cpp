#include "TextInput.hpp"
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <imm.h>
#include <string>

namespace TextInput {
namespace {
HWND window = nullptr;
WNDPROC previous = nullptr;
std::vector<int> pending;
wchar_t high = 0;

void append(wchar_t unit) {
    if (unit >= 0xd800 && unit <= 0xdbff) {
        high = unit;
        return;
    }
    int cp = unit;
    if (unit >= 0xdc00 && unit <= 0xdfff && high)
        cp = 0x10000 + ((int(high) - 0xd800) << 10) + (int(unit) - 0xdc00);
    high = 0;
    if (cp == 8)
        pending.push_back(-1);
    else if (cp >= 32 && cp != 127)
        pending.push_back(cp);
}
void appendCodepoint(unsigned cp) {
    if (cp >= 0x10000 && cp <= 0x10ffff) {
        cp -= 0x10000;
        append(wchar_t(0xd800 + (cp >> 10)));
        append(wchar_t(0xdc00 + (cp & 0x3ff)));
    } else if (cp <= 0xffff) {
        append(wchar_t(cp));
    }
}
LRESULT CALLBACK hook(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_CHAR) {
        append(wchar_t(w & 0xffff));
        return CallWindowProcW(previous, h, msg, w, l);
    }
    if (msg == WM_UNICHAR) {
        if (w != UNICODE_NOCHAR) {
            appendCodepoint(unsigned(w));
            return 0;
        }
        return CallWindowProcW(previous, h, msg, w, l);
    }
    if (msg == WM_IME_CHAR) {
        append(wchar_t(w & 0xffff));
        return 0;
    }
    if (msg == WM_IME_COMPOSITION) {
        if (l & GCS_RESULTSTR) {
            if (HIMC context = ImmGetContext(h)) {
                LONG bytes = ImmGetCompositionStringW(context, GCS_RESULTSTR, nullptr, 0);
                if (bytes > 0) {
                    std::wstring text(size_t(bytes / sizeof(wchar_t)), L'\0');
                    LONG copied = ImmGetCompositionStringW(context, GCS_RESULTSTR, text.data(), bytes);
                    for (size_t i = 0; i < text.size() && i * sizeof(wchar_t) < size_t(copied); i++)
                        append(text[i]);
                }
                ImmReleaseContext(h, context);
            }
        }
        return 0;
    }
    return CallWindowProcW(previous, h, msg, w, l);
}
}
void Install(void* handle) {
    if (window || !handle)
        return;
    auto h = static_cast<HWND>(handle);
    window = h;
    previous = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(h, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(hook)));
    if (!previous)
        window = nullptr;
}
void Uninstall() {
    if (!window)
        return;
    if (previous)
        SetWindowLongPtrW(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
    window = nullptr;
    previous = nullptr;
    pending.clear();
    high = 0;
}
std::vector<int> Take() {
    std::vector<int> out;
    out.swap(pending);
    high = 0;
    return out;
}
void Clear() {
    pending.clear();
    high = 0;
}
}
#else
namespace TextInput {
void Install(void*) {}
void Uninstall() {}
std::vector<int> Take() {
    return {};
}
void Clear() {}
}
#endif
