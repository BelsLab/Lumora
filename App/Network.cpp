#include "Data.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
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
#ifdef _WIN32
static std::wstring Widen(Text s) {
    if (s.empty())
        return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    if (n <= 0)
        throw std::runtime_error("Encode failed");
    std::wstring out(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), out.data(), n);
    return out;
}
std::filesystem::path InstallerPath(Text version) {
    return std::filesystem::temp_directory_path() /
           ("Lumora-v" + std::string(version) + "-windows-x64-setup.exe");
}
void DownloadInstaller(Text version, const std::filesystem::path& path, std::atomic<int>& progress) {
    progress.store(0);
    std::string tag = "v" + std::string(version);
    std::string url = "https://github.com/BelsLab/Lumora/releases/download/" + tag + "/Lumora-" + tag +
                      "-windows-x64-setup.exe";
    auto wideUrl = Widen(url);
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    wchar_t host[256]{}, target[2048]{};
    parts.lpszHostName = host;
    parts.dwHostNameLength = DWORD(std::size(host));
    parts.lpszUrlPath = target;
    parts.dwUrlPathLength = DWORD(std::size(target));
    if (!WinHttpCrackUrl(wideUrl.c_str(), DWORD(wideUrl.size()), 0, &parts) ||
        parts.nScheme != INTERNET_SCHEME_HTTPS)
        throw std::runtime_error("Invalid update URL");
    Handle session(WinHttpOpen(L"Lumora", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0));
    WinHttpSetTimeouts(session.value, 8000, 8000, 15000, 30000);
    Handle connection(WinHttpConnect(session.value, host, parts.nPort, 0));
    Handle request(WinHttpOpenRequest(connection.value, L"GET", target, nullptr, nullptr, nullptr,
                                      WINHTTP_FLAG_SECURE));
    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    if (!WinHttpSetOption(request.value, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy)) ||
        !WinHttpSendRequest(request.value, nullptr, 0, nullptr, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.value, nullptr))
        throw std::runtime_error("Update request failed");
    DWORD status = 0, headerSize = sizeof(status);
    if (!WinHttpQueryHeaders(request.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr,
                             &status, &headerSize, nullptr) ||
        status != 200)
        throw std::runtime_error("Update not found");
    DWORD totalSize = 0, sizeLength = sizeof(totalSize);
    if (!WinHttpQueryHeaders(request.value, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, nullptr,
                             &totalSize, &sizeLength, nullptr))
        totalSize = 0;
    auto part = path;
    part += ".part";
    std::ofstream file(part, std::ios::binary | std::ios::trunc);
    if (!file)
        throw std::runtime_error("Cannot save update");
    std::array<char, 65536> buffer{};
    unsigned long long total = 0;
    for (;;) {
        DWORD got = 0;
        if (!WinHttpReadData(request.value, buffer.data(), DWORD(buffer.size()), &got)) {
            file.close();
            std::error_code ec;
            std::filesystem::remove(part, ec);
            throw std::runtime_error("Update download failed");
        }
        if (!got)
            break;
        file.write(buffer.data(), std::streamsize(got));
        if (!file) {
            file.close();
            std::error_code ec;
            std::filesystem::remove(part, ec);
            throw std::runtime_error("Cannot save update");
        }
        total += got;
        if (totalSize > 0)
            progress.store(int(std::min<unsigned long long>(99ULL, total * 100ULL / totalSize)));
    }
    file.close();
    bool valid = file.good() && total >= 2 && (totalSize == 0 || total == totalSize);
    if (valid) {
        std::ifstream check(part, std::ios::binary);
        char magic[2]{};
        check.read(magic, 2);
        valid = check.good() && magic[0] == 'M' && magic[1] == 'Z';
    }
    if (!valid) {
        std::error_code ec;
        std::filesystem::remove(part, ec);
        throw std::runtime_error("Invalid update file");
    }
    std::error_code ec;
    std::filesystem::remove(path, ec);
    ec.clear();
    std::filesystem::rename(part, path, ec);
    if (ec) {
        std::filesystem::remove(part, ec);
        throw std::runtime_error("Cannot save update");
    }
    progress.store(100);
}
bool LaunchInstaller(const std::filesystem::path& path) {
    const wchar_t* args = L"/SILENT /SUPPRESSMSGBOXES /NORESTART /CLOSEAPPLICATIONS /LUMORARELAUNCH";
    auto file = path.wstring();
    auto result = ShellExecuteW(nullptr, L"open", file.c_str(), args, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(result) > 32;
}
#endif
}
