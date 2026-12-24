#pragma once
#include <cstddef>
#include <string>
#include <string_view>

namespace Lumora::SearchText {
// Keep the existing 72-byte limit while never splitting a UTF-8 character.
inline constexpr std::size_t MaxBytes = 72;

inline bool Printable(unsigned cp) {
    return cp >= 32 && !(cp >= 0x7f && cp <= 0x9f) && !(cp >= 0xd800 && cp <= 0xdfff) && cp <= 0x10ffff;
}

inline bool AppendCodepoint(std::string& query, unsigned cp) {
    if (!Printable(cp))
        return false;
    const std::size_t n = cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
    if (query.size() > MaxBytes || n > MaxBytes - query.size())
        return false;
    if (n == 1)
        query += static_cast<char>(cp);
    else {
        const unsigned prefix = n == 2 ? 0xc0 : n == 3 ? 0xe0 : 0xf0;
        query += static_cast<char>(prefix | (cp >> (6 * (n - 1))));
        for (auto i = n - 1; i > 0; --i)
            query += static_cast<char>(0x80 | ((cp >> (6 * (i - 1))) & 0x3f));
    }
    return true;
}

// Paste the first nonblank line, as in PR #2; tabs within that line become spaces.
// Reject malformed/overlong UTF-8 and control characters rather than introducing
// invalid bytes into the query (raylib's decoder is permissive about these).
inline bool AppendClipboard(std::string& query, std::string_view text) {
    const auto start = text.find_first_not_of(" \t\r\n");
    if (start == std::string_view::npos)
        return false;
    text.remove_prefix(start);
    text = text.substr(0, text.find_first_of("\r\n"));
    text = text.substr(0, text.find_last_not_of(" \t") + 1);
    const auto previous = query.size();
    for (std::size_t offset = 0; offset < text.size() && query.size() < MaxBytes;) {
        const auto first = static_cast<unsigned char>(text[offset]);
        const std::size_t n = first < 0x80 ? 1 : first >= 0xc2 && first <= 0xdf ? 2
                                             : first >= 0xe0 && first <= 0xef ? 3
                                             : first >= 0xf0 && first <= 0xf4 ? 4 : 0;
        unsigned cp = n == 1 ? first : n ? first & (0x7f >> n) : 0;
        bool valid = n && n <= text.size() - offset;
        for (std::size_t i = 1; valid && i < n; ++i) {
            const auto b = static_cast<unsigned char>(text[offset + i]);
            valid = (b & 0xc0) == 0x80;
            cp = (cp << 6) | (b & 0x3f);
        }
        valid = valid && (n == 1 || cp >= (n == 2 ? 0x80u : n == 3 ? 0x800u : 0x10000u)) &&
                !(cp >= 0xd800 && cp <= 0xdfff) && cp <= 0x10ffff;
        if (!valid) {
            ++offset;
            continue;
        }
        offset += n;
        if (cp == '\t')
            cp = ' ';
        if (Printable(cp) && !AppendCodepoint(query, cp))
            break;
    }
    return query.size() != previous;
}
}
