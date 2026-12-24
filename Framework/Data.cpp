#include "Data.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>
namespace Lumora {
static Text Trim(Text s) {
    size_t a = s.find_first_not_of(" \t\r");
    if (a == Text::npos)
        return {};
    return s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
}
String Read(const std::filesystem::path& path, size_t limit) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        throw std::runtime_error("Open failed");
    String data(limit + 1, 0);
    f.read(data.data(), data.size());
    if (f.bad() || size_t(f.gcount()) > limit)
        throw std::runtime_error("Invalid size");
    data.resize(f.gcount());
    return data;
}
bool Write(const std::filesystem::path& path, Text data) {
    auto temp = path;
    temp += ".tmp";
    std::ofstream f(temp, std::ios::binary | std::ios::trunc);
    f.write(data.data(), data.size());
    f.close();
    if (!f)
        return false;
    std::error_code ec;
    std::filesystem::rename(temp, path, ec);
    return !ec;
}
// The shipped files use PascalCase IDs. Keep compatibility with simple ASCII C++
// identifiers from manually compiled modules as the ABI loader also accepts these.
// Limit missing entries to a practical filename component length before rendering.
static bool validPlanId(Text id) {
    if (id.empty() || id.size() > 255 || id == "General")
        return false;
    auto initial = [](char ch) {
        return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
    };
    return initial(id.front()) && std::all_of(id.begin(), id.end(), [&](char ch) {
        return initial(ch) || (ch >= '0' && ch <= '9');
    });
}
LessonPlan::LessonPlan(std::filesystem::path path) : file(std::move(path)) {
    try {
        auto contents = Read(file);
        if (contents.starts_with("\xef\xbb\xbf"))
            contents.erase(0, 3);
        std::istringstream data(contents);
        std::set<String> seen;
        for (String id; std::getline(data, id);) {
            if (id.ends_with('\r'))
                id.pop_back();
            if (validPlanId(id) && seen.insert(id).second)
                ids.push_back(std::move(id));
        }
    } catch (const std::runtime_error&) {
    }
}
const std::vector<String>& LessonPlan::Ids() const {
    return ids;
}
bool LessonPlan::Contains(Text id) const {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}
bool LessonPlan::Toggle(Text id) {
    if (!validPlanId(id))
        return false;
    auto next = ids;
    if (!std::erase(next, id))
        next.emplace_back(id);
    return Save(std::move(next));
}
bool LessonPlan::Remove(size_t index) {
    if (index >= ids.size())
        return false;
    auto next = ids;
    next.erase(next.begin() + index);
    return Save(std::move(next));
}
bool LessonPlan::Move(size_t from, size_t to) {
    if (from >= ids.size() || to >= ids.size())
        return false;
    if (from == to)
        return true;
    auto next = ids;
    auto id = std::move(next[from]);
    next.erase(next.begin() + from);
    next.insert(next.begin() + to, std::move(id));
    return Save(std::move(next));
}
bool LessonPlan::Save(std::vector<String> next) {
    // Read rejects oversized files. Don't overwrite an existing plan that we
    // could not load for that reason; leave its contents intact for recovery.
    std::error_code ec;
    auto size = std::filesystem::file_size(file, ec);
    if (!ec && size > MaxFeed)
        return false;
    String data;
    for (const auto& id : next) {
        data += id;
        data += '\n';
    }
    if (data.size() > MaxFeed || !Write(file, data))
        return false;
    ids = std::move(next);
    return true;
}
String Ini::Get(Text section, Text key, Text fallback) const {
    auto i = sections.find(String(section));
    if (i != sections.end()) {
        auto j = i->second.find(String(key));
        if (j != i->second.end() && !j->second.empty())
            return j->second;
    }
    return String(fallback);
}
static bool validText(Text data) {
    for (size_t i = 0; i < data.size();) {
        unsigned char a = data[i++];
        if (a < 128) {
            if (a < 32 && a != 9 && a != 10 && a != 13)
                return false;
            continue;
        }
        if (a < 0xc2 || a > 0xf4)
            return false;
        size_t n = a < 0xe0 ? 1 : a < 0xf0 ? 2 : 3;
        if (data.size() - i < n)
            return false;
        unsigned char b = data[i];
        if ((a == 0xe0 && b < 0xa0) || (a == 0xed && b >= 0xa0) || (a == 0xf0 && b < 0x90) ||
            (a == 0xf4 && b >= 0x90))
            return false;
        while (n--)
            if ((data[i++] & 0xc0) != 0x80)
                return false;
    }
    return true;
}
Ini Ini::Parse(Text data) {
    if (!validText(data))
        throw std::runtime_error("Invalid UTF-8");
    Ini out;
    String section;
    if (data.starts_with("\xef\xbb\xbf"))
        data.remove_prefix(3);
    while (!data.empty()) {
        auto end = data.find('\n');
        auto row = Trim(data.substr(0, end));
        data.remove_prefix(end == Text::npos ? data.size() : end + 1);
        if (row.empty() || row.front() == '#' || row.front() == ';')
            continue;
        if (row.size() > 4096)
            throw std::runtime_error("Long line");
        if (row.front() == '[' && row.back() == ']') {
            section = Trim(row.substr(1, row.size() - 2));
            if (section.empty())
                throw std::runtime_error("Empty section");
            continue;
        }
        auto pos = row.find('=');
        auto key = Trim(row.substr(0, pos));
        if (pos == Text::npos || section.empty() || key.empty() ||
            !out.sections[section].emplace(key, Trim(row.substr(pos + 1))).second)
            throw std::runtime_error("Invalid entry");
    }
    return out;
}
Version ParseVersion(Text s) {
    Version v{};
    for (int i = 0; i < 3; i++) {
        auto pos = s.find('.');
        auto part = s.substr(0, pos);
        if (part.empty() || (i == 2) != (pos == Text::npos) ||
            part.find_first_not_of("0123456789") != Text::npos || (part.size() > 1 && part.front() == '0'))
            throw std::runtime_error("Invalid version");
        auto r = std::from_chars(part.data(), part.data() + part.size(), v[i]);
        if (r.ec != std::errc{})
            throw std::runtime_error("Overflow");
        if (i < 2)
            s.remove_prefix(pos + 1);
    }
    return v;
}
bool Feed::Newer() const {
    return ParseVersion(latest) > ParseVersion(Current);
}
Feed Feed::Parse(Text data, Text lang) {
    if (data.size() > MaxFeed)
        throw std::runtime_error("Large feed");
    auto cfg = Ini::Parse(data);
    Feed f;
    f.latest = cfg.Get("Release", "Version");
    ParseVersion(f.latest);
    for (auto it = cfg.sections.rbegin(); it != cfg.sections.rend(); ++it) {
        auto& id = it->first;
        if (!id.starts_with("News."))
            continue;
        auto date = id.substr(5);
        if (date.size() != 10 || date[4] != '-' || date[7] != '-' ||
            date.find_first_not_of("0123456789-") != String::npos)
            throw std::runtime_error("Invalid date");
        auto get = [&](String key) {
            return cfg.Get(id, key + "." + String(lang), cfg.Get(id, key + ".vi"));
        };
        auto title = get("Title"), body = get("Body");
        if (title.empty() || body.empty() || title.size() > 180 || body.size() > 550 ||
            f.stories.size() >= 32)
            throw std::runtime_error("Invalid news");
        f.stories.push_back({date, title, body});
    }
    return f;
}
}
