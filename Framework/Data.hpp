#pragma once
#include "Lumora.hpp"
#include <atomic>
#include <filesystem>
#include <map>
#include <optional>
#include <string>

namespace Lumora {
using String = std::string;
using Version = std::array<int, 3>;
inline constexpr Text Current = LUMORA_VERSION;
inline constexpr size_t MaxFeed = 65536;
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
std::filesystem::path InstallerPath(Text version);
void DownloadInstaller(Text version, const std::filesystem::path& path, std::atomic<int>& progress);
bool LaunchInstaller(const std::filesystem::path& path);
#endif
}
