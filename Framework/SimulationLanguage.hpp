#pragma once

#include "Data.hpp"

namespace Lumora {
// Lesson overrides win. The common interface is opt-in, so existing and
// third-party lessons retain their existing lookup/fallback behavior.
inline String SimulationLabel(const Ini& language, Text lesson, Label label) {
    auto local = language.sections.find(String(lesson));
    if (local == language.sections.end())
        return String(label.fallback);
    String key(label.key);
    auto translated = local->second.find(key);
    if (translated != local->second.end() && !translated->second.empty())
        return translated->second;
    for (Text prefix : {"Desk.", "Display.", "Task.", "Tool.", "Replay.", "Book."}) {
        if (!label.key.starts_with(prefix))
            continue;
        auto enabled = local->second.find("@Common");
        if (enabled != local->second.end() && enabled->second == "1")
            return language.Get("Simulation.Common", label.key, label.fallback);
        break;
    }
    return String(label.fallback);
}
}
