#pragma once
#include "Player.hpp"
struct Library {
    int grade = 0, subject = 0, page = 0;
    string query;
    std::vector<string> recent;
    std::vector<const Lumora::Entry*> entries;
    Library() {
        Lumora::Validate(Lumora::Catalog());
        for (auto& e : Lumora::Catalog())
            entries.push_back(&e);
        std::sort(entries.begin(), entries.end(),
                  [](auto a, auto b) { return std::pair(a->grade, a->id) < std::pair(b->grade, b->id); });
        try {
            std::istringstream file(Lumora::Read("User/Recent.txt", 2048));
            string id;
            while (recent.size() < 4 && file >> id)
                recent.push_back(id);
        } catch (const std::exception&) {
        }
    }
    string title(const Lumora::Entry& e) const {
        return language.Get(e.id, e.title.key, e.title.fallback);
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
    const Lumora::Entry* draw() {
        const Lumora::Entry* chosen = nullptr;
        const string subjects[] = {tr("All", "Tất cả"), tr("Physics", "Vật lí"), tr("Chemistry", "Hóa học"),
                                   tr("Biology", "Sinh học")};
        float x = 288, width = W - x - 30;
        if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
            if (!query.empty()) {
                int n;
                GetCodepointPrevious(query.c_str() + query.size(), &n);
                query.erase(query.size() - n);
                page = 0;
            }
        }
        for (int ch = GetCharPressed(); ch; ch = GetCharPressed())
            if (ch >= 32 && query.size() < 72) {
                int n;
                auto p = CodepointToUTF8(ch, &n);
                query.append(p, n);
                page = 0;
            }
        float sw = W - 931;
        rect(x, 16, sw, 54, WHITE, 9);
        icon(Icon::Search, x + 13, 30, 25, muted);
        fit(query.empty() ? tr("Search", "Tìm bài…") : query, x + 48, 43, 21, sw - 96,
            query.empty() ? muted : ink);
        if (!query.empty()) {
            icon(Icon::X, x + sw - 36, 31, 24, ink);
            if (hit(x + sw - 52, 16, 52, 54) && press) {
                query.clear();
                page = 0;
            }
        }
        rect(0, 86, 258, H - 86, WHITE);
        line(258, 86, 258, H, 1, border);
        text(tr("GradeHeader", "CHỌN LỚP"), 30, 126, 18, muted);
        for (int i = 0; i <= 5; i++) {
            float y = 151 + i * 55;
            int g = i ? i + 5 : 0;
            bool on = hit(15, y, 228, 50);
            hover |= on;
            if (on && press) {
                grade = g;
                page = 0;
            }
            bool active = grade == g;
            if (active || on)
                rect(15, y, 228, 50, active ? C(0xdfeeff) : paper, 8);
            Color col = active ? blue : ink;
            icon(i ? Icon::BookOpen : Icon::Grid2x2, 31, y + 14, 22, col);
            text(i ? tr("Grade", "Lớp") + " " + std::to_string(g) : tr("AllGrades", "Tất cả lớp"), 69, y + 25,
                 22, col, active);
            if (active)
                icon(Icon::Check, 204, y + 14, 22, col);
        }
        line(26, 503, 232, 503, 1.2, border);
        text(tr("Recent", "VỪA MỞ"), 30, 538, 18, muted);
        int shown = 0;
        for (auto& id : recent) {
            auto it = std::find_if(entries.begin(), entries.end(), [&](auto a) { return a->id == id; });
            if (it == entries.end())
                continue;
            auto e = *it;
            float y = 564 + 55 * shown++;
            int sub = int(e->subject) + 1;
            bool on = hit(14, y, 229, 51);
            hover |= on;
            if (on)
                rect(14, y, 229, 51, paper, 7);
            if (on && press)
                chosen = e;
            icon(icons[sub], 27, y + 14, 22, colors[sub]);
            fit(title(*e), 60, y + 25, 19, 177, ink);
        }
        if (!shown)
            text(tr("NoRecent", "Chưa có bài gần đây"), 30, 588, 19, muted, false);
        line(x, 164, W - 30, 164, 1.2, border);
        for (int j = 0; j < 4; j++) {
            float a = x + j * 185;
            bool on = hit(a, 92, 182, 72);
            hover |= on;
            if (on && press) {
                subject = j;
                page = 0;
            }
            icon(icons[j], a + 8, 114, 25, colors[j]);
            text(subjects[j], a + 44, 127, 23, subject == j || on ? blue : muted);
            if (subject == j)
                rect(a, 161, 162, 4, blue, 2);
        }
        std::vector<const Lumora::Entry*> matches;
        string q = fold(query);
        for (auto e : entries)
            if ((!grade || e->grade == grade) && (!subject || int(e->subject) + 1 == subject) &&
                (q.empty() || fold(title(*e) + " " + string(e->id)).find(q) != string::npos))
                matches.push_back(e);
        int pages = std::max(1, (int(matches.size()) + 5) / 6);
        page = std::clamp(page + int(IsKeyPressed(KEY_RIGHT)) - int(IsKeyPressed(KEY_LEFT)) -
                              int(GetMouseWheelMove()),
                          0, pages - 1);
        if (IsKeyPressed(KEY_ENTER) && !matches.empty())
            chosen = matches[page * 6];
        text(grade ? tr("Grade", "Lớp") + " " + std::to_string(grade) : tr("Library", "Thư viện mô phỏng"), x,
             211, 32, ink);
        if (matches.empty()) {
            float cx = x + width / 2, cy = H / 2 + 45;
            disk(cx, cy - 49, 59, C(0xe1edff));
            icon(Icon::BookOpen, cx - 29, cy - 78, 58, blue);
            text(entries.empty() ? tr("Empty", "Chưa có bài mô phỏng")
                                 : tr("NoResults", "Không tìm thấy bài"),
                 cx, cy + 52, 31, ink, true, .5);
            if (entries.empty())
                text(tr("Hint", "Xem tin mới trong News hoặc kiểm tra phiên bản ở Update."), cx, cy + 101, 21,
                     muted, false, .5);
            else if (button(cx - 100, cy + 88, 200, Icon::RotateCcw, tr("Clear", "Bỏ bộ lọc"))) {
                subject = grade = page = 0;
                query.clear();
            }
        }
        float bw = (width - 36) / 3, bh = (H - 321) / 2;
        for (int i = 0; i < 6 && page * 6 + i < int(matches.size()); i++) {
            auto e = matches[page * 6 + i];
            int sub = int(e->subject) + 1;
            float a = x + (i % 3) * (bw + 18), b = 240 + (i / 3) * (bh + 18);
            bool on = hit(a, b, bw, bh);
            hover |= on;
            if (on && press)
                chosen = e;
            rect(a - 1, b - 1, bw + 2, bh + 2, on ? blue : border, 12);
            rect(a, b, bw, bh, WHITE, 12);
            icon(icons[sub], a + 20, b + 23, 52, colors[sub]);
            fit(title(*e), a + 18, b + bh - 76, 24, bw - 35, ink);
            fit(tr("Grade", "Lớp") + " " + std::to_string(e->grade) + "  •  " + subjects[sub], a + 18,
                b + bh - 34, 19, bw - 35, colors[sub]);
        }
        if (pages > 1) {
            if (button(x, H - 61, 160, Icon::ArrowLeft, tr("Previous", "Trước")))
                page = std::max(0, page - 1);
            text(std::to_string(page + 1) + " / " + std::to_string(pages), x + width / 2, H - 35, 21, ink,
                 true, .5);
            if (button(W - 190, H - 61, 160, Icon::StepForward, tr("Next", "Tiếp")))
                page = std::min(pages - 1, page + 1);
        }
        return chosen;
    }
};
