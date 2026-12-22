#pragma once
#include "Lumora.hpp"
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
void Validate(std::span<const Entry> entries);
String FetchFeed();
}
