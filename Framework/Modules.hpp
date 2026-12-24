#pragma once
#include "Data.hpp"
namespace Lumora {
void InitDisplay();
void ShowFolder();
struct Entry {
    String id, title;
    Subject subject;
    int grade;
    Camera camera;
    bool animated;
    std::filesystem::path path;
    std::unique_ptr<Simulation> create() const;
};
struct Modules {
    std::vector<Entry> entries;
    std::vector<String> errors;
    void scan(const std::filesystem::path& folder);
    const Entry* find(Text id) const;
    const Entry* planLesson(const LessonPlan& plan, Text current, int direction) const;
};
}
