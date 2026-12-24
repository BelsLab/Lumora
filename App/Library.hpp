#pragma once
#include "Player.hpp"
#include "TextInput.hpp"

inline constexpr Color Teal = C(0x086760), Slate = C(0x132c39), Light = C(0xf5f8fa);
inline void shape(std::initializer_list<Vector2> points, Color color) {
    auto a = points.begin();
    for (size_t i = 1; i + 1 < points.size(); i++) {
        auto b = a[i], c = a[i + 1];
        if ((b.x - a->x) * (c.y - a->y) > (b.y - a->y) * (c.x - a->x))
            std::swap(b, c);
        DrawTriangle(pt(a->x, a->y), pt(b.x, b.y), pt(c.x, c.y), color);
    }
}
inline void illustration(float x, float y, float s) {
    auto v = [&](float a, float b) { return Vector2{x + a * s, y + b * s}; };
    float phase = reduceMotion ? 0.f : float(fmod(GetTime(), 8.0)) * PI / 4;
    for (int i : {-1, 1}) {
        auto at = [&](float a) {
            return v(i * (cosf(a) * 56 - sinf(a) * 12), -26 + cosf(a) * 20 + sinf(a) * 26);
        };
        for (int j = 0; j < 120; j++) {
            auto a = at(j * PI / 60), b = at((j + 1) * PI / 60);
            line(a.x, a.y, b.x, b.y, 1.8 * s, C(0x73b8bf));
        }
        auto p = at(phase + i * 1.07f);
        disk(p.x, p.y, 5.5 * s, i == 1 ? C(0xf39843) : C(0x147c89));
        shape({v(0, 41), v(79 * i, 22), v(79 * i, 33), v(0, 56)}, C(0x124e5d));
        shape({v(0, 38), v(72 * i, 16), v(72 * i, 29), v(0, 51)}, C(0x75c7be));
        shape({v(0, 31), v(66 * i, 7), v(66 * i, 23), v(0, 44)}, i == 1 ? C(0xc3eee5) : C(0x99d8ce));
        shape({v(0, 30), v(52 * i, -2), v(64 * i, 16), v(0, 41)}, i == 1 ? C(0x58bea8) : C(0x249882));
        for (int j = 0; j < 3; j++) {
            auto a = v(i * (99 + j * 13), -21 + j * 9);
            disk(a.x, a.y, (3 - j * .6f) * s, C(0x80b7bd));
        }
    }
    disk(x, y - 26 * s, 14 * s, C(0x0d786d));
    disk(x - 3 * s, y - 30 * s, 5 * s, C(0x8aecce));
}
struct Library {
    Lumora::Modules modules;
    Lumora::LessonPlan plan{"User/LessonPlan.txt"};
    int grade = 0, subject = 0, page = 0;
    int planPage = 0;
    string query;
    std::vector<string> recent;
    double checked = -10;
    double planErrorUntil = 0;
    bool typing = false;
    Library() {
        modules.scan("Modules");
        try {
            std::istringstream file(Lumora::Read("User/Recent.txt", 2048));
            string id;
            while (recent.size() < 4 && file >> id)
                recent.push_back(id);
        } catch (const std::exception&) {
        }
    }
    void reload() {
        modules.scan("Modules");
        page = 0;
        checked = GetTime();
        ui.reset();
        for (auto& e : modules.errors)
            TraceLog(LOG_WARNING, "%s", e.c_str());
    }
    string title(const Lumora::Entry& e) const {
        return language.Get(e.id, "Name", e.title);
    }
    const Lumora::Entry* find(Lumora::Text id) const {
        auto match = std::find_if(modules.entries.begin(), modules.entries.end(),
                                  [id](const auto& entry) { return entry.id == id; });
        return match == modules.entries.end() ? nullptr : &*match;
    }
    const Lumora::Entry* planLesson(Lumora::Text current, int direction) const {
        const auto& ids = plan.Ids();
        auto index = int(std::find(ids.begin(), ids.end(), current) - ids.begin());
        if (current.empty())
            index = -1;
        else if (index == int(ids.size()))
            return nullptr;
        for (index += direction; index >= 0 && index < int(ids.size()); index += direction)
            if (auto entry = find(ids[index]))
                return entry;
        return nullptr;
    }
    void planChanged(bool saved) {
        planErrorUntil = saved ? 0 : GetTime() + 4;
    }
    void remember(string id) {
        std::erase(recent, id);
        recent.insert(recent.begin(), id);
        if (recent.size() > 4)
            recent.resize(4);
        string data;
        for (auto& x : recent)
            data += x + "\n";
        Lumora::Write("User/Recent.txt", data);
    }
    static constexpr Icon icons[] = {Icon::Grid2x2, Icon::Magnet, Icon::FlaskConical, Icon::Leaf};
    static constexpr Color colors[] = {ink, blue, C(0x7439b4), C(0x007759)};
    static bool planArrow(float x, float y, float size, bool up, bool enabled, bool dark = false) {
        auto state = enabled ? ui.zone(x, y, size, size) : Interaction::State{};
        Color bg = dark ? C(0x24435c) : paper;
        Color fg = enabled ? (dark ? WHITE : ink) : (dark ? C(0x6c8494) : C(0x8a9ba8));
        rect(x, y, size, size, blend(bg, dark ? C(0x365e76) : C(0xdceeea), state.heat), 8);
        text(up ? "↑" : "↓", x + size / 2, y + size / 2, 22, fg, true, .5);
        return state.click;
    }
    const Lumora::Entry* drawPlan(float x, float w, float top) {
        if (IsKeyPressed(KEY_F5))
            reload();
        const auto& ids = plan.Ids();
        if (ids.empty()) {
            float y = std::max(top + 80, H * .43f);
            text(tr("PlanEmpty", "Chưa có bài trong danh sách"), x + w / 2, y, 26, ink, true, .5);
            text(tr("PlanAddHint", "Bấm + trên thẻ mô phỏng trong Thư viện để thêm bài."), x + w / 2, y + 34,
                 16, muted, false, .5);
            return nullptr;
        }

        if (auto first = planLesson({}, 1))
            if (action(x, top, 182, 42, Icon::Play, tr("PlanStart", "Mở bài đầu"), 1))
                return first;
        fit(tr("PlanShortcuts", "Page Up / Page Down để chuyển bài khi trình chiếu"), x + 198, top + 21, 15,
            w - 198, muted);
        constexpr float rowHeight = 62, gap = 8, buttonSize = 36;
        float start = top + 56;
        int rows = std::max(1, int((H - start - 60) / (rowHeight + gap)));
        int pages = (int(ids.size()) + rows - 1) / rows;
        planPage = std::clamp(planPage + int(IsKeyPressed(KEY_RIGHT)) - int(IsKeyPressed(KEY_LEFT)) -
                                  (controlKey() ? 0 : int(GetMouseWheelMove())),
                              0, pages - 1);
        size_t editIndex = ids.size();
        int moveBy = 0;
        for (int row = 0; row < rows && planPage * rows + row < int(ids.size()); row++) {
            size_t index = planPage * rows + row;
            const auto* entry = find(ids[index]);
            float y = start + row * (rowHeight + gap);
            auto state = entry ? ui.zone(x, y, w - 152, rowHeight) : Interaction::State{};
            rect(x - 1, y - 1, w + 2, rowHeight + 2, state.focused ? blue : blend(border, Teal, state.heat),
                 9);
            rect(x, y, w, rowHeight, WHITE, 8);
            text(std::to_string(index + 1), x + 24, y + rowHeight / 2, 17, muted, true, .5);
            float titleX = x + 46;
            if (entry) {
                int subjectIndex = int(entry->subject) + 1;
                icon(icons[subjectIndex], titleX, y + 20, 22, colors[subjectIndex]);
                titleX += 35;
                text(tr("Grade", "Lớp") + " " + std::to_string(entry->grade), titleX, y + 45, 14, muted);
            } else {
                text(tr("PlanMissing", "Chưa có học liệu trong thư mục Modules"), titleX, y + 45, 14, orange);
            }
            fit(entry ? title(*entry) : ids[index], titleX, y + 20, 20, x + w - 158 - titleX, ink);
            float buttons = x + w - 132, by = y + 13;
            if (planArrow(buttons, by, buttonSize, true, index > 0)) {
                editIndex = index;
                moveBy = -1;
            }
            if (planArrow(buttons + 42, by, buttonSize, false, index + 1 < ids.size())) {
                editIndex = index;
                moveBy = 1;
            }
            if (action(buttons + 84, by, buttonSize, buttonSize, Icon::X, ""))
                editIndex = index;
            if (state.click)
                return entry;
        }
        if (editIndex < ids.size()) {
            if (moveBy) {
                size_t destination = moveBy < 0 ? editIndex - 1 : editIndex + 1;
                bool moved = plan.Move(editIndex, destination);
                if (moved)
                    planPage = int(destination) / rows;
                planChanged(moved);
            } else {
                planChanged(plan.Remove(editIndex));
            }
        }
        if (pages > 1) {
            if (action(x, H - 50, 132, 40, Icon::ArrowLeft, tr("Previous", "Trước")))
                planPage = std::max(0, planPage - 1);
            text(std::to_string(planPage + 1) + " / " + std::to_string(pages), x + w / 2, H - 30, 19, ink,
                 true, .5);
            if (action(x + w - 132, H - 50, 132, 40, Icon::StepForward, tr("Next", "Tiếp")))
                planPage = std::min(pages - 1, planPage + 1);
        }
        return nullptr;
    }
    const Lumora::Entry* draw(float x, float w, float top) {
        const string subjects[] = {tr("All", "Tất cả"), tr("Physics", "Vật lí"), tr("Chemistry", "Hóa học"),
                                   tr("Biology", "Sinh học")};
        bool shortView = H < 590, small = w < 740;
        float h = shortView ? 38 : 46, gap = shortView ? 9 : 15;
        if (IsKeyPressed(KEY_F5))
            reload();
#ifdef _WIN32
        auto input = TextInput::Take();
        if (!controlKey())
            for (int ch : input) {
                if (ch < 0) {
                    if (!query.empty()) {
                        int n;
                        GetCodepointPrevious(query.c_str() + query.size(), &n);
                        query.erase(query.size() - n);
                        page = 0;
                    }
                } else if (ch >= 32 && query.size() < 72) {
                    if (ch != '/') {
                        int n;
                        auto p = CodepointToUTF8(ch, &n);
                        query.append(p, n);
                    }
                    typing = true;
                    page = 0;
                    ui.keyboard = false;
                }
            }
#else
        if (!controlKey()) {
            if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !query.empty()) {
                int n;
                GetCodepointPrevious(query.c_str() + query.size(), &n);
                query.erase(query.size() - n);
                page = 0;
            }
            for (int ch = GetCharPressed(); ch; ch = GetCharPressed())
                if (ch >= 32 && query.size() < 72) {
                    if (ch != '/') {
                        int n;
                        auto p = CodepointToUTF8(ch, &n);
                        query.append(p, n);
                    }
                    typing = true;
                    page = 0;
                    ui.keyboard = false;
                }
        }
#endif
        float sw = w - (small ? 56 : 186);
        auto search = ui.zone(x, top, sw, h);
        if (press)
            typing = search.click;
        if (search.click)
            typing = true;
        if (IsKeyPressed(KEY_TAB))
            typing = false;
        rect(x - 1, top - 1, sw + 2, h + 2, typing ? Teal : border, 10);
        rect(x, top, sw, h, WHITE, 9);
        icon(Icon::Search, x + 14, top + h / 2 - 10, 20, muted);
        float cy = top + h / 2;
        if (query.empty()) {
            if (!typing)
                fit(tr("Search", "Tìm theo tên bài hoặc từ khóa"), x + 46, cy, 18, sw - 102, muted);
            rect(x + sw - 40, cy - 13, 26, 26, C(0xeaf0f4), 5);
            text("/", x + sw - 27, cy, 17, muted, true, .5);
        } else {
            fit(query, x + 46, cy, 19, sw - 100, ink);
            icon(Icon::X, x + sw - 32, cy - 10, 20, ink);
            if (press && hit(x + sw - 48, top, 48, h)) {
                query.clear();
                page = 0;
            }
        }
        if (typing && (reduceMotion || fmod(GetTime(), 1) < .6))
            rect(x + 46 + std::min(sw - 95, measure(query, 19)), cy - 11, 2, 22, Teal);
        if (action(x + sw + 12, top, w - sw - 12, h, Icon::RotateCcw,
                   small ? "" : tr("Reload", "Nạp lại   F5")))
            reload();
        float y = top + h + gap;
        bool split = w < 1040;
        float gw = split ? w : w * .48f;
        auto group = [&](float start, float width, float row, int count, int& selected, bool grades) {
            float unit = (width - 8) / count;
            rect(start, row, width, h, C(0xe4ebf0), 10);
            for (int i = 0; i < count; i++) {
                float a = start + 4 + i * unit;
                auto state = ui.zone(a, row + 4, unit, h - 8);
                int val = grades && i ? i + Lumora::MinGrade - 1 : i;
                if (state.click) {
                    selected = val;
                    page = 0;
                }
                bool active = selected == val;
                rect(a, row + 4, unit, h - 8, active ? Teal : blend(C(0xe4ebf0), WHITE, state.heat), 7);
                string label = grades
                                   ? (i ? (unit >= 79 ? tr("Grade", "Lớp") + " " : "") + std::to_string(val)
                                        : tr("All", "Tất cả"))
                                   : subjects[i];
                bool symbol = !grades && unit >= 116;
                float z = unit < 84 ? 16 : 18;
                float center = a + unit / 2;
                if (symbol)
                    icon(icons[i], center - measure(label, z) / 2 - 16, row + h / 2 - 9, 18,
                         active ? WHITE : colors[i]);
                text(label, center + (symbol ? 11 : 0), row + h / 2, z, active ? WHITE : ink, true, .5);
            }
        };
        group(x, gw, y, Lumora::MaxGrade - Lumora::MinGrade + 2, grade, true);
        group(split ? x : x + gw + 18, split ? w : w - gw - 18, split ? y + h + gap : y, 4, subject, false);
        float start = y + h + (split ? h + gap : 0) + gap;
        bool bad = !modules.errors.empty();
        if (bad || GetTime() - checked < 2) {
            fit(bad ? tr("Bad", "Không nạp được") + " " + std::to_string(modules.errors.size()) + " • " +
                          modules.errors.front()
                    : tr("Found", "Đã nạp") + " " + std::to_string(modules.entries.size()) + " " +
                          tr("Items", "học liệu"),
                x, start + 12, 17, w, bad ? orange : Teal);
            start += 29;
        }
        std::vector<const Lumora::Entry*> matches;
        string q = fold(query);
        for (auto& e : modules.entries)
            if ((!grade || e.grade == grade) && (!subject || int(e.subject) + 1 == subject) &&
                (q.empty() || fold(title(e) + " " + e.id).find(q) != string::npos))
                matches.push_back(&e);
        if (matches.empty()) {
            float space = H - start - 15, center = x + w / 2;
            bool empty = modules.entries.empty();
            float art = std::clamp((space - 163) / 146, 0.f, 1.22f);
            float base = start + space * .48f + art * 65;
            if (art > .28)
                illustration(center, base - 88 * art - 12, art);
            text(empty ? tr("Empty", "Thư viện đang trống") : tr("NoResults", "Không tìm thấy bài"), center,
                 base - 7, space < 205 ? 23 : 28, ink, true, .5);
            if (space > 196)
                text(empty ? tr("Install", "Chép học liệu vào thư mục Modules, sau đó nhấn F5.")
                           : tr("Retry", "Thử từ khóa khác hoặc bỏ bộ lọc."),
                     center, base + 30, 18, muted, false, .5);
            if (action(center - 110, base + (space > 196 ? 55 : 20), 220, 42,
                       empty ? Icon::Box : Icon::RotateCcw,
                       empty ? tr("Folder", "Mở thư mục bài") : tr("Clear", "Bỏ bộ lọc"), 1)) {
                if (empty)
                    Lumora::ShowFolder();
                else {
                    subject = grade = page = 0;
                    query.clear();
                }
            }
            return nullptr;
        }
        int cols = std::clamp(int(w / 275), 1, 5), rows = std::max(1, int((H - start - 55) / 115));
        int per = cols * rows, n = int(matches.size()), pages = (n + per - 1) / per;
        page = std::clamp(page + int(IsKeyPressed(KEY_RIGHT)) - int(IsKeyPressed(KEY_LEFT)) -
                              (controlKey() ? 0 : int(GetMouseWheelMove())),
                          0, pages - 1);
        float bw = (w - 14 * (cols - 1)) / cols, bh = std::min(150.f, (H - start - 55) / rows - 10);
        for (int i = 0; i < per && page * per + i < n; i++) {
            auto e = matches[page * per + i];
            int sub = int(e->subject) + 1;
            float a = x + (i % cols) * (bw + 14), b = start + (i / cols) * (bh + 10);
            float markX = a + bw - 44, markY = b + 9;
            auto mark = ui.zone(markX, markY, 34, 34);
            auto state = ui.zone(a, b, bw, bh);
            if (mark.click)
                planChanged(plan.Toggle(e->id));
            bool planned = plan.Contains(e->id);
            rect(a - 1, b - 1, bw + 2, bh + 2, blend(border, Teal, state.heat), 11);
            rect(a, b, bw, bh, WHITE, 10);
            icon(icons[sub], a + 16, b + 14, 24, colors[sub]);
            fit(tr("Grade", "Lớp") + " " + std::to_string(e->grade) + "  •  " + subjects[sub], a + 50, b + 27,
                17, bw - 101, colors[sub]);
            if (mark.focused)
                rect(markX - 2, markY - 2, 38, 38, blue, 9);
            Color markBg = planned ? C(0xd7e8e7) : paper;
            rect(markX, markY, 34, 34, blend(markBg, C(0xbde4df), mark.heat), 8);
            if (planned)
                icon(Icon::Check, markX + 8, markY + 8, 18, Teal);
            else
                text("+", markX + 17, markY + 16, 24, Teal, true, .5);
            fit(title(*e), a + 16, b + bh - 30, 22, bw - 30, ink);
            if (state.click || (!mark.click && !ui.keyboard && IsKeyPressed(KEY_ENTER) && i == 0))
                return e;
        }
        if (pages > 1) {
            if (action(x, H - 50, 146, 40, Icon::ArrowLeft, tr("Previous", "Trước")))
                page = std::max(0, page - 1);
            text(std::to_string(page + 1) + " / " + std::to_string(pages), x + w / 2, H - 30, 19, ink, true,
                 .5);
            if (action(x + w - 146, H - 50, 146, 40, Icon::StepForward, tr("Next", "Tiếp")))
                page = std::min(pages - 1, page + 1);
        }
        return nullptr;
    }
};
