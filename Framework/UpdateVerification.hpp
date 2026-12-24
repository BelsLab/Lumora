#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace Lumora::Update {
using Digest = std::array<unsigned char, 32>;
inline constexpr std::size_t MaxManifest = 65536;
inline constexpr std::uint64_t MaxInstaller = 512ULL * 1024 * 1024;

inline unsigned hex(char c) {
    if (c >= '0' && c <= '9') return unsigned(c - '0');
    if (c >= 'a' && c <= 'f') return unsigned(c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return unsigned(c - 'A' + 10);
    throw std::runtime_error("Invalid SHA-256 digest");
}

// Release.yml emits GNU sha256sum's '<64 hex>  <basename>' rows. Also accept
// its binary marker and CRLF; reject ambiguous/invalid records rather than
// accepting a digest supplied for a different asset.
inline Digest ExpectedDigest(std::string_view manifest, std::string_view basename) {
    constexpr std::string_view safe = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.";
    auto validName = [&](std::string_view n) {
        return !n.empty() && n != "." && n != ".." && n.size() <= 255 &&
               n.find_first_not_of(safe) == std::string_view::npos;
    };
    if (manifest.empty() || manifest.size() > MaxManifest || !validName(basename))
        throw std::runtime_error("Invalid SHA-256 manifest");
    Digest expected{};
    bool found = false;
    while (!manifest.empty()) {
        auto end = manifest.find('\n');
        auto row = manifest.substr(0, end);
        manifest.remove_prefix(end == std::string_view::npos ? manifest.size() : end + 1);
        if (row.ends_with('\r')) row.remove_suffix(1);
        if (row.size() < 67 || row[64] != ' ' || (row[65] != ' ' && row[65] != '*') ||
            !validName(row.substr(66)))
            throw std::runtime_error("Malformed SHA-256 manifest");
        Digest d{};
        for (std::size_t i = 0; i < d.size(); ++i)
            d[i] = static_cast<unsigned char>((hex(row[2*i]) << 4) | hex(row[2*i + 1]));
        if (row.substr(66) != basename) continue;
        if (found) throw std::runtime_error("Duplicate update checksum");
        expected = d;
        found = true;
    }
    if (!found) throw std::runtime_error("Missing update checksum");
    return expected;
}

inline bool Matches(const Digest& actual, const Digest& expected, std::uint64_t bytes,
                    std::uint64_t expectedBytes) {
    return bytes >= 2 && bytes <= MaxInstaller && bytes == expectedBytes && actual == expected;
}
}
