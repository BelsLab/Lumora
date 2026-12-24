#pragma once
#include "Lumora.hpp"
#ifdef _WIN32
#include "UpdateVerification.hpp"
#include <atomic>
#endif
#include <filesystem>
#include <map>
#include <optional>
#include <string>

namespace Lumora {
using String = std::string;
using Version = std::array<int, 3>;
inline constexpr Text Current = LUMORA_VERSION;
inline constexpr size_t MaxFeed = 65536;
inline constexpr size_t MaxLanguagePack = 1024 * 1024;
struct Ini {
    std::map<String, std::map<String, String>> sections;
    String Get(Text section, Text key, Text fallback = {}) const;
    static Ini Parse(Text data);
};
struct Story {
    String date, title, body;
};
struct Feed {
    String latest;
    std::vector<Story> stories;
    bool Newer() const;
    static Feed Parse(Text data, Text lang);
};
Version ParseVersion(Text s);
String Read(const std::filesystem::path& path, size_t limit = MaxFeed);
bool Write(const std::filesystem::path& path, Text data);
class LessonPlan {
public:
    explicit LessonPlan(std::filesystem::path file);
    const std::vector<String>& Ids() const;
    bool Contains(Text id) const;
    bool Toggle(Text id);
    bool Remove(size_t index);
    bool Move(size_t from, size_t to);

private:
    std::filesystem::path file;
    std::vector<String> ids;
    bool Save(std::vector<String> next);
};
String FetchFeed();
#ifdef _WIN32
class VerifiedInstaller {
    std::filesystem::path path;
    Update::Digest expected{};
    std::uint64_t bytes = 0;
    VerifiedInstaller() = default;
    friend VerifiedInstaller DownloadInstaller(Text, std::atomic<int>&);
    friend bool LaunchInstaller(VerifiedInstaller&);

public:
    VerifiedInstaller(VerifiedInstaller&&) noexcept;
    VerifiedInstaller(const VerifiedInstaller&) = delete;
    VerifiedInstaller& operator=(const VerifiedInstaller&) = delete;
    ~VerifiedInstaller();
};
VerifiedInstaller DownloadInstaller(Text version, std::atomic<int>& progress);
bool LaunchInstaller(VerifiedInstaller& installer);
#endif
}
