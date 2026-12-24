#include "Data.hpp"
#include <algorithm>
#include <array>
#include <system_error>
#include <utility>
#include <cstdio>
#include <stdexcept>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#include <bcrypt.h>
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
namespace {
struct FileHandle {
    HANDLE value;
    explicit FileHandle(HANDLE h) : value(h) {
        if (h == INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot open update file");
    }
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;
    ~FileHandle() { CloseHandle(value); }
};
void CryptoCheck(NTSTATUS status) {
    if (status < 0) throw std::runtime_error("SHA-256 failed");
}
struct Algorithm {
    BCRYPT_ALG_HANDLE value{};
    Algorithm() { CryptoCheck(BCryptOpenAlgorithmProvider(&value, BCRYPT_SHA256_ALGORITHM, nullptr, 0)); }
    ~Algorithm() { BCryptCloseAlgorithmProvider(value, 0); }
    Algorithm(const Algorithm&) = delete;
};
struct Sha256 {
    Algorithm alg;
    BCRYPT_HASH_HANDLE value{};
    Sha256() { CryptoCheck(BCryptCreateHash(alg.value, &value, nullptr, 0, nullptr, 0, 0)); }
    ~Sha256() { BCryptDestroyHash(value); }
    Sha256(const Sha256&) = delete;
};
std::uint64_t Size(HANDLE file) {
    LARGE_INTEGER length{};
    if (GetFileType(file) != FILE_TYPE_DISK || !GetFileSizeEx(file, &length) ||
        length.QuadPart < 2 || std::uint64_t(length.QuadPart) > Update::MaxInstaller)
        throw std::runtime_error("Invalid update size");
    return std::uint64_t(length.QuadPart);
}
Update::Digest Hash(HANDLE file) {
    auto length = Size(file);
    LARGE_INTEGER zero{};
    if (!SetFilePointerEx(file, zero, nullptr, FILE_BEGIN))
        throw std::runtime_error("Cannot read update");
    Sha256 sha;
    std::array<unsigned char, 65536> buffer{};
    std::uint64_t seen = 0;
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(file, buffer.data(), DWORD(buffer.size()), &got, nullptr))
            throw std::runtime_error("Cannot read update");
        if (!got) break;
        if (!seen && (got < 2 || buffer[0] != 'M' || buffer[1] != 'Z'))
            throw std::runtime_error("Invalid executable");
        seen += got;
        if (seen > length) throw std::runtime_error("Update size changed");
        CryptoCheck(BCryptHashData(sha.value, buffer.data(), got, 0));
    }
    if (seen != length) throw std::runtime_error("Update size changed");
    Update::Digest digest{};
    CryptoCheck(BCryptFinishHash(sha.value, digest.data(), ULONG(digest.size()), 0));
    return digest;
}
std::filesystem::path RandomPath() {
    std::array<unsigned char, 16> nonce{};
    CryptoCheck(BCryptGenRandom(nullptr, nonce.data(), ULONG(nonce.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    constexpr char hex[] = "0123456789abcdef";
    std::string name = "Lumora-update-";
    for (auto n : nonce) {
        name += hex[n >> 4];
        name += hex[n & 15];
    }
    return std::filesystem::temp_directory_path() / (name + ".exe");
}
std::wstring WideAscii(std::string_view s) { return std::wstring(s.begin(), s.end()); }

// GitHub serves release assets via signed redirects. Never permit arbitrary
// redirect hosts/schemes; retain the signed query string without decoding it.
template<class Consume>
std::uint64_t ReadAsset(std::wstring url, std::uint64_t limit, Consume consume) {
    Handle session(WinHttpOpen(L"Lumora", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0));
    if (!WinHttpSetTimeouts(session.value, 8000, 8000, 15000, 30000))
        throw std::runtime_error("Update timeouts");
    for (int redirects = 0; redirects <= 4; ++redirects) {
        if (url.size() > 16384) throw std::runtime_error("Update URL too long");
        URL_COMPONENTS parts{};
        parts.dwStructSize = sizeof(parts);
        parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength =
            parts.dwUserNameLength = parts.dwPasswordLength = DWORD(-1);
        if (!WinHttpCrackUrl(url.c_str(), DWORD(url.size()), 0, &parts) ||
            parts.nScheme != INTERNET_SCHEME_HTTPS || parts.nPort != INTERNET_DEFAULT_HTTPS_PORT ||
            parts.dwUserNameLength || parts.dwPasswordLength || !parts.dwHostNameLength ||
            !parts.dwUrlPathLength || !parts.lpszUrlPath)
            throw std::runtime_error("Invalid update URL");
        std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
        if (host != L"github.com" && host != L"release-assets.githubusercontent.com" &&
            host != L"objects.githubusercontent.com")
            throw std::runtime_error("Untrusted update host");
        std::wstring target(parts.lpszUrlPath, parts.dwUrlPathLength);
        if (parts.dwExtraInfoLength) target.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
        if (target.empty() || target.front() != L'/' || target.find(L'#') != std::wstring::npos)
            throw std::runtime_error("Invalid update path");
        Handle connection(WinHttpConnect(session.value, host.c_str(), parts.nPort, 0));
        Handle request(WinHttpOpenRequest(connection.value, L"GET", target.c_str(), nullptr,
                                          nullptr, nullptr, WINHTTP_FLAG_SECURE));
        DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        if (!WinHttpSetOption(request.value, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy)) ||
            !WinHttpSendRequest(request.value, nullptr, 0, nullptr, 0, 0, 0) ||
            !WinHttpReceiveResponse(request.value, nullptr))
            throw std::runtime_error("Update request failed");
        DWORD status = 0, size = sizeof(status);
        if (!WinHttpQueryHeaders(request.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 nullptr, &status, &size, nullptr))
            throw std::runtime_error("Update response failed");
        if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) {
            DWORD bytes = 0;
            if (redirects == 4 ||
                WinHttpQueryHeaders(request.value, WINHTTP_QUERY_LOCATION, nullptr, nullptr, &bytes, nullptr) ||
                GetLastError() != ERROR_INSUFFICIENT_BUFFER || !bytes || bytes > 32770)
                throw std::runtime_error("Invalid update redirect");
            std::wstring next(bytes / sizeof(wchar_t), L'\0');
            if (!WinHttpQueryHeaders(request.value, WINHTTP_QUERY_LOCATION, nullptr, next.data(), &bytes, nullptr))
                throw std::runtime_error("Cannot read update redirect");
            next.resize(bytes / sizeof(wchar_t));
            if (!next.empty() && next.back() == L'\0') next.pop_back();
            if (next.empty() || next.find(L'\0') != std::wstring::npos)
                throw std::runtime_error("Invalid update redirect");
            url = std::move(next);
            continue;
        }
        if (status != 200) throw std::runtime_error("Update asset unavailable");
        DWORD declared = 0, declaredSize = sizeof(declared);
        bool hasLength = WinHttpQueryHeaders(request.value,
            WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
            nullptr, &declared, &declaredSize, nullptr) != FALSE;
        if (hasLength && (!declared || declared > limit))
            throw std::runtime_error("Invalid update content length");
        std::array<char, 65536> buffer{};
        std::uint64_t total = 0;
        for (;;) {
            DWORD got = 0;
            if (!WinHttpReadData(request.value, buffer.data(), DWORD(buffer.size()), &got))
                throw std::runtime_error("Update download failed");
            if (!got) break;
            total += got;
            if (total > limit || (hasLength && total > declared))
                throw std::runtime_error("Large update");
            consume(buffer.data(), got, total, hasLength ? declared : 0);
        }
        if (!total || (hasLength && declared != total))
            throw std::runtime_error("Incomplete update");
        return total;
    }
    throw std::runtime_error("Too many update redirects");
}
}

VerifiedInstaller::VerifiedInstaller(VerifiedInstaller&& other) noexcept
    : path(std::move(other.path)), expected(other.expected), bytes(other.bytes) { other.path.clear(); }
VerifiedInstaller::~VerifiedInstaller() {
    if (path.empty()) return;
    std::error_code ec;
    std::filesystem::remove(path, ec);
}

VerifiedInstaller DownloadInstaller(Text version, std::atomic<int>& progress) {
    progress.store(0);
    if (ParseVersion(version) <= ParseVersion(Current))
        throw std::runtime_error("Update version must be newer");
    std::string tag = "v" + std::string(version);
    std::string basename = "Lumora-" + tag + "-windows-x64-setup.exe";
    auto base = WideAscii("https://github.com/BelsLab/Lumora/releases/download/" + tag + "/");
    std::string manifest;
    ReadAsset(base + L"SHA256SUMS.txt", Update::MaxManifest,
              [&](const char* data, DWORD n, std::uint64_t, DWORD) { manifest.append(data, n); });

    VerifiedInstaller installer;
    installer.expected = Update::ExpectedDigest(manifest, basename);
    auto path = RandomPath();
    {
        // CREATE_NEW never overwrites stale files, and deny sharing while writing/hash.
        FileHandle file(CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                                    CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
        installer.path = std::move(path);
        installer.bytes = ReadAsset(base + WideAscii(basename), Update::MaxInstaller,
            [&](const char* data, DWORD n, std::uint64_t total, DWORD declared) {
                DWORD wrote = 0;
                if (!WriteFile(file.value, data, n, &wrote, nullptr) || wrote != n)
                    throw std::runtime_error("Cannot save update");
                if (declared)
                    progress.store(int(std::min<std::uint64_t>(99, total * 100 / declared)));
            });
        if (!FlushFileBuffers(file.value) ||
            !Update::Matches(Hash(file.value), installer.expected, Size(file.value), installer.bytes))
            throw std::runtime_error("Update checksum mismatch");
    }
    progress.store(100);
    return installer;
}
bool LaunchInstaller(VerifiedInstaller& installer) {
    try {
        if (installer.path.empty()) return false;
        // Deny concurrent write/delete handles and keep this handle until the OS
        // opens/maps the verified executable. Re-hash in case the temp file has
        // changed since the asynchronous download completed.
        FileHandle file(CreateFileW(installer.path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
        BY_HANDLE_FILE_INFORMATION info{};
        if (!GetFileInformationByHandle(file.value, &info) ||
            (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
            !Update::Matches(Hash(file.value), installer.expected, Size(file.value), installer.bytes))
            return false;
        std::wstring command = L"\"" + installer.path.wstring() +
            L"\" /SILENT /SUPPRESSMSGBOXES /NORESTART /CLOSEAPPLICATIONS /LUMORARELAUNCH";
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(installer.path.c_str(), command.data(), nullptr, nullptr, FALSE,
                            0, nullptr, nullptr, &startup, &process))
            return false;
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        installer.path.clear(); // retain the successfully launched installer in the temporary directory
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
#endif
}
