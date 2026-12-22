#include "Data.hpp"
#include <cstdio>
#include <stdexcept>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winhttp.h>
#endif
namespace Lumora {
#ifdef _WIN32
struct Handle {
    HINTERNET value;
    explicit Handle(HINTERNET h) : value(h) {
        if (!h)
            throw std::runtime_error("HTTP init");
    }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    ~Handle() {
        WinHttpCloseHandle(value);
    }
};
#endif
String FetchFeed() {
    String result;
    std::array<char, 4096> buffer{};
#ifdef _WIN32
    Handle session(WinHttpOpen(L"Lumora", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0));
    WinHttpSetTimeouts(session.value, 4000, 4000, 5000, 5000);
    Handle host(WinHttpConnect(session.value, L"raw.githubusercontent.com", INTERNET_DEFAULT_HTTPS_PORT, 0));
    Handle request(WinHttpOpenRequest(host.value, L"GET", L"/BelsLab/Lumora/main/Resources/Feed.ini", nullptr,
                                      nullptr, nullptr, WINHTTP_FLAG_SECURE));
    DWORD status = 0, size = sizeof(status), policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if (!WinHttpSetOption(request.value, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy)) ||
        !WinHttpSendRequest(request.value, nullptr, 0, nullptr, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.value, nullptr) ||
        !WinHttpQueryHeaders(request.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr,
                             &status, &size, nullptr) ||
        status != 200)
        throw std::runtime_error("Download failed");
    for (;;) {
        DWORD n = 0;
        if (!WinHttpReadData(request.value, buffer.data(), DWORD(buffer.size()), &n))
            throw std::runtime_error("Read failed");
        if (!n)
            break;
        if (result.size() + n > MaxFeed)
            throw std::runtime_error("Large feed");
        result.append(buffer.data(), n);
    }
#else
    auto* p = popen("/usr/bin/curl -q -fsS --max-time 12 --max-filesize 65536 "
                    "https://raw.githubusercontent.com/BelsLab/Lumora/main/Resources/Feed.ini",
                    "r");
    if (!p)
        throw std::runtime_error("Missing curl");
    while (auto n = fread(buffer.data(), 1, buffer.size(), p)) {
        result.append(buffer.data(), n);
        if (result.size() > MaxFeed)
            break;
    }
    bool bad = ferror(p);
    if (pclose(p) != 0 || bad || result.size() > MaxFeed)
        throw std::runtime_error("Download failed");
#endif
    return result;
}
}
