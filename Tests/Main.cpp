#include "Data.hpp"
#include "Modules.hpp"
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
static void checkLessonPlan(const std::filesystem::path& folder) {
    auto path = folder / "LessonPlan.txt";
    LessonPlan plan(path);
    check(plan.Ids().empty());
    check(plan.Toggle("DayNight") && plan.Toggle("MoonPhases") && plan.Toggle("MissingModule"));
    check(plan.Contains("MoonPhases") && !plan.Contains("SolarSystem"));
    check(plan.Move(2, 0) && plan.Move(1, 2));
    check((plan.Ids() == std::vector<String>{"MissingModule", "MoonPhases", "DayNight"}));
    check(LessonPlan(path).Ids() == plan.Ids());
    check(plan.Toggle("MoonPhases") && plan.Remove(0));
    check((LessonPlan(path).Ids() == std::vector<String>{"DayNight"}));
    check(!plan.Toggle("Two\nLines") && !plan.Move(0, 1) && !plan.Remove(1));
    check(plan.Remove(0) && LessonPlan(path).Ids().empty());

    check(Write(path, "MoonPhases\r\n\r\nDayNight\r\nMoonPhases\r\n"));
    check((LessonPlan(path).Ids() == std::vector<String>{"MoonPhases", "DayNight"}));
    LessonPlan unwritable(folder / "MissingFolder" / "LessonPlan.txt");
    check(!unwritable.Toggle("DayNight") && unwritable.Ids().empty());
    std::filesystem::remove(path);
}
int main(int argc, char** argv) {
    check(argc == 2);
    namespace fs = std::filesystem;
    fs::path fixture = fs::absolute(argv[1]);
    auto folder = fixture.parent_path() / "Check";
    fs::create_directories(folder);
    auto target = folder / fixture.filename();
    Modules catalog;
    fs::copy_file(fixture, target, fs::copy_options::overwrite_existing);
    for (int i = 0; i < 20; i++) {
        catalog.scan(folder);
        check(catalog.entries.size() == 1 && catalog.entries[0].grade == 12 && catalog.entries[0].animated);
        auto instance = catalog.entries[0].create();
        instance->Update(.01);
        reject([&] { instance->Update(-1); });
    }
    fs::remove(target);
    check(Write(target, "invalid"));
    catalog.scan(folder);
    check(catalog.entries.empty() && catalog.errors.size() == 1);
    fs::remove(target);
    catalog.scan(folder);
    check(catalog.entries.empty() && catalog.errors.empty());
    checkLessonPlan(folder);
    fs::remove(folder);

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
    std::cout << "Core checks passed\n";
}
