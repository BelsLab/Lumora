#include "Data.hpp"
#include <iostream>
#include <stdexcept>
using namespace Lumora;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error("Test failed");
}
template <class F> void reject(F action) {
    try {
        action();
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error("Accepted invalid input");
}
int main() {
    check(Catalog().empty());
    reject([] { Ini::Parse("[A]\nx=\xf0\x80"); });
    reject([] { Ini::Parse("[A]\nx=\xed\xa0\x80"); });
    check(Ini::Parse("[A]\nx=🔎").Get("A", "x") == "🔎");
    check(ParseVersion("2.10.1") > ParseVersion("2.9.12"));
    for (auto s : {"", "1.2", "1.2.3.4", "-1.0.0", "0.2.x", "01.1.1", "0.42949672960.1"})
        reject([&] { ParseVersion(s); });
    auto ini = Ini::Parse("\xef\xbb\xbf[ABC]\r\nName=Tiếng Việt\n");
    check(ini.Get("ABC", "Name") == "Tiếng Việt");
    check(ini.Get("Unknown", "X", "OK") == "OK");
    reject([] { Ini::Parse("[A]\nx=1\nx=2"); });
    reject([] { Ini::Parse("Name=wrong"); });
    reject([] { Feed::Parse("[Release]\nVersion=bad", "vi"); });
    reject([] { Feed::Parse(String(MaxFeed + 1, 'a'), "vi"); });
    check(Feed::Parse("[Release]\nVersion=999.0.0", "vi").Newer());
    auto raw = Read("Resources/Feed.ini");
    auto vi = Feed::Parse(raw, "vi"), en = Feed::Parse(raw, "en");
    check(!vi.stories.empty() && vi.stories.at(0).body != en.stories.at(0).body);
    check(Feed::Parse(raw, "fr").stories.at(0).body == vi.stories.at(0).body);
    auto pack = Ini::Parse(Read("Resources/Languages/en.ini"));
    check(pack.Get("General", "UpdateTitle") == "Updates");
    Entry e{};
    e.id = "Duplicate";
    std::array<Entry, 2> entries{e, e};
    reject([&] { Validate(entries); });
    std::cout << "Core checks passed\n";
}
