#pragma once
#include "Data.hpp"
#include "Icons.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
using Lumora::DrawIcon;
using Lumora::Icon;
using std::string;
#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif
constexpr Color C(unsigned v) {
    return {(unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v, 255};
}
constexpr auto ink = C(0x132943), navy = C(0x10263c), blue = C(0x1159ce), orange = C(0xc44212),
               muted = C(0x425971), border = C(0xc5d3e0), paper = C(0xf8fbfe), mint = C(0x77ead5);
inline Texture2D atlas;
inline float W, H, k;
inline Vector2 mouse;
inline bool press, hover, reduceMotion = false;
inline int zoomPercent = 100;
inline float dpi = 1;
inline bool controlKey() {
    return IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
}
inline void screen(int w, int h, bool output = false) {
    dpi = output ? 1.f : std::max(1.f, GetWindowScaleDPI().x);
    k = output ? std::min(w / 1152.f, h / 810.f) : std::min({dpi * zoomPercent / 100, w / 612.f, h / 426.f});
    W = w / k;
    H = h / k;
    mouse = {GetMouseX() / k, GetMouseY() / k};
}
inline Vector2 pt(float x, float y) {
    return {x * k, y * k};
}
inline void line(float x, float y, float X, float Y, float d, Color c) {
    DrawLineEx(pt(x, y), pt(X, Y), d * k, c);
}
inline void disk(float x, float y, float r, Color c) {
    DrawCircleV(pt(x, y), r * k, c);
}
inline void rect(float x, float y, float w, float h, Color c, float r = 0) {
    if (w <= 0 || h <= 0)
        return;
    Rectangle a{roundf(x * k), roundf(y * k), roundf((x + w) * k) - roundf(x * k),
                roundf((y + h) * k) - roundf(y * k)};
    if (r)
        DrawRectangleRounded(a, 2 * r / std::min(w, h), 12, c);
    else
        DrawRectangleRec(a, c);
}
struct Faces {
    std::vector<int> chars;
    std::map<int, Font> fonts;
    Faces() {
        for (int i = 32; i < 127; i++)
            chars.push_back(i);
        for (int i = 160; i < 384; i++)
            chars.push_back(i);
        for (int i = 0x1ea0; i <= 0x1ef9; i++)
            chars.push_back(i);
        for (int i : {0x1a0, 0x1a1, 0x1af, 0x1b0, 0x2013, 0x2014, 0x2016, 0x2018, 0x2019,
                     0x201c, 0x201d, 0x2022, 0x2026, 0x2032, 0x2033, 0x2070, 0x2074, 0x2075,
                     0x2076, 0x2077, 0x2078, 0x2079, 0x207a, 0x207b, 0x2080, 0x2081, 0x2082,
                     0x2083, 0x2084, 0x2085, 0x2086, 0x2087, 0x2088, 0x2089, 0x2113, 0x2190,
                     0x2191, 0x2192, 0x2193, 0x2194, 0x2195, 0x21d0, 0x21d2, 0x21d4, 0x2202,
                     0x2205, 0x2206, 0x220f, 0x2211, 0x2212, 0x221a, 0x221e, 0x222b, 0x2236,
                     0x2248, 0x2260, 0x2264, 0x2265, 0x2295, 0x2296, 0x2297, 0x2298})
            chars.push_back(i);
        for (int i = 0x0391; i <= 0x03a9; i++)
            if (i != 0x03a2)
                chars.push_back(i);
        for (int i = 0x03b1; i <= 0x03c9; i++)
            chars.push_back(i);
        for (int i : {0x03d1, 0x03d5, 0x03d6, 0x03f1, 0x03f5})
            chars.push_back(i);
    }
    void clear() {
        for (auto& [_, f] : fonts)
            if (f.texture.id != GetFontDefault().texture.id)
                UnloadFont(f);
        fonts.clear();
    }
    Font get(float size, bool heavy) {
        int px = std::clamp(int(std::lround(size * k)), 12, 132);
        int key = px * 2 + heavy;
        if (!fonts.contains(key)) {
            auto f = LoadFontEx(heavy ? "Resources/Inter_700Bold.ttf" : "Resources/Inter_400Regular.ttf", px,
                                chars.data(), int(chars.size()));
            if (!f.texture.id || f.texture.id == GetFontDefault().texture.id)
                throw std::runtime_error("Missing Inter font");
            SetTextureFilter(f.texture, TEXTURE_FILTER_POINT);
            fonts.emplace(key, f);
        }
        return fonts.at(key);
    }
};
inline Faces faces;
inline float measure(const string& s, float size, bool heavy = true) {
    auto f = faces.get(size, heavy);
    return MeasureTextEx(f, s.c_str(), float(f.baseSize), 0).x / k;
}
inline void text(const string& s, float x, float y, float size, Color c, bool heavy = true, float align = 0) {
    if (s.empty())
        return;
    auto f = faces.get(size, heavy);
    float z = f.baseSize;
    float left = x * k - align * MeasureTextEx(f, s.c_str(), z, 0).x;
    DrawTextEx(f, s.c_str(), {roundf(left), roundf(y * k - z * .51f)}, z, 0, c);
}
inline void fit(string s, float x, float y, float z, float w, Color col) {
    if (s.empty() || w < 12)
        return;
    if (measure(s, z) > w) {
        while (!s.empty() && measure(s + "…", z) > w) {
            int n;
            GetCodepointPrevious(s.c_str() + s.size(), &n);
            s.resize(s.size() - n);
        }
        s += "…";
    }
    text(s, x, y, z, col);
}
inline void icon(Icon id, float x, float y, float sz, Color c) {
    DrawIcon(atlas, id, {roundf(x * k), roundf(y * k)}, roundf(sz * k), c);
}
inline bool hit(float x, float y, float w, float h) {
    return CheckCollisionPointRec(mouse, {x, y, w, h});
}
inline Color blend(Color a, Color b, float t) {
    auto channel = [&](int x, int y) {
        return static_cast<unsigned char>(std::clamp(x + (y - x) * t, 0.f, 255.f));
    };
    return {channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b), channel(a.a, b.a)};
}
struct Interaction {
    int slot = 0, previous = 0, focus = -1;
    bool keyboard = false, accepted = false;
    std::vector<float> heat;
    void reset() {
        focus = -1;
        keyboard = false;
        heat.clear();
    }
    void begin() {
        previous = slot;
        slot = 0;
        accepted = false;
        hover = false;
        press = IsMouseButtonPressed(0);
        if (press)
            keyboard = false;
        if (IsKeyPressed(KEY_TAB) && previous > 0) {
            int dir = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) ? -1 : 1;
            focus = keyboard ? (focus + dir + previous) % previous : (dir < 0 ? previous - 1 : 0);
            keyboard = true;
        }
    }
    struct State {
        float heat;
        bool click, focused, down;
    };
    State zone(float x, float y, float w, float h) {
        int i = slot++;
        if (i >= int(heat.size()))
            heat.resize(i + 1);
        bool hot = hit(x, y, w, h), focused = keyboard && i == focus;
        hover |= hot;
        float target = (hot || focused) ? 1.f : 0.f;
        heat[i] = reduceMotion ? target : target + (heat[i] - target) * expf(-GetFrameTime() * 23);
        bool clicked = !accepted && ((hot && press) || (focused && IsKeyPressed(KEY_ENTER)));
        accepted |= clicked;
        if (focused)
            rect(x - 3, y - 3, w + 6, h + 6, C(0x3892ed), 10);
        return {heat[i], clicked, focused, hot && IsMouseButtonDown(0)};
    }
};
inline Interaction ui;
inline bool action(float x, float y, float w, float h, Icon id, const string& label, int style = 0) {
    auto state = ui.zone(x, y, w, h);
    Color fg = style == 1 || style == 3 ? WHITE : ink;
    Color bg = style == 1 ? C(0x0b635d) : style == 2 ? mint : style == 3 ? C(0x24435c) : WHITE;
    if (style == 0)
        rect(x - 1, y - 1, w + 2, h + 2, border, 9);
    rect(x, y, w, h,
         blend(bg,
               style == 3   ? C(0x365e76)
               : style == 1 ? C(0x054840)
                            : C(0xdceeea),
               state.heat),
         8);
    float sz = std::min(20.f, h * .53f), cy = y + h / 2 + (state.down && !reduceMotion ? 1 : 0);
    float font = h >= 50 ? 20 : 18;
    string caption = label;
    float available = std::max(0.f, w - 24 - sz - 10);
    if (!caption.empty() && measure(caption, font) > available) {
        while (!caption.empty() && measure(caption + "…", font) > available) {
            int n;
            GetCodepointPrevious(caption.c_str() + caption.size(), &n);
            caption.resize(caption.size() - n);
        }
        caption = available >= measure("…", font) ? caption + "…" : "";
    }
    float total = sz + (caption.empty() ? 0 : 10 + measure(caption, font));
    float left = x + (w - total) / 2;
    icon(id, left, cy - sz / 2, sz, fg);
    if (!caption.empty())
        text(caption, left + sz + 10, cy, font, fg);
    return state.click;
}
inline bool button(float x, float y, float w, Icon id, string label, int style = 0) {
    return action(x, y, w, 54, id, label, style);
}
inline string fold(string str) {
    string out;
    static constexpr std::string_view groups[] = {"àáạảãâầấậẩẫăằắặẳẵÀÁẠẢÃÂẦẤẬẨẪĂẰẮẶẲẴ",
                                                  "éèẹẻẽêềếệểễÉÈẸẺẼÊỀẾỆỂỄ",
                                                  "íìịỉĩÍÌỊỈĨ",
                                                  "óòọỏõôồốộổỗơờớợởỡÓÒỌỎÕÔỒỐỘỔỖƠỜỚỢỞỠ",
                                                  "úùụủũưừứựửữÚÙỤỦŨƯỪỨỰỬỮ",
                                                  "ýỳỵỷỹÝỲỴỶỸ",
                                                  "đĐ"};
    for (size_t i = 0; i < str.size();) {
        int n;
        int ch = GetCodepointNext(str.c_str() + i, &n);
        if (ch < 128)
            out += char(std::tolower(ch));
        else
            for (int j = 0; j < 7; j++)
                if (groups[j].find(str.substr(i, n)) != string::npos)
                    out += "aeiouyd"[j];
        i += n;
    }
    return out;
}
namespace fs = std::filesystem;
inline Lumora::Ini language;
inline string tr(string key, string fallback) {
    return language.Get("General", key, fallback);
}
inline void wrap(string msg, float x, float y, float w, float size, int rows) {
    string part;
    int count = 0;
    for (size_t i = 0; i < msg.size();) {
        int bytes = 0;
        GetCodepointNext(msg.c_str() + i, &bytes);
        string next = msg.substr(i, bytes);
        i += bytes;
        if (measure(part + next, size, false) > w) {
            size_t cut = part.find_last_of(' ');
            if (cut == string::npos)
                cut = part.size();
            text(part.substr(0, cut), x, y, size, muted, false);
            if (++count >= rows)
                return;
            part = cut < part.size() ? part.substr(cut + 1) : "";
            y += size * 1.25f;
        }
        part += next;
    }
    text(part, x, y, size, muted, false);
}
