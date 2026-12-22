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
inline Font regular, bold;
inline Texture2D atlas;
inline float W, H, k;
inline Vector2 mouse;
inline bool press, hover;
inline void screen(int w, int h) {
    k = std::min(w / 1152.f, h / 810.f);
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
    Rectangle a{x * k, y * k, w * k, h * k};
    if (r)
        DrawRectangleRounded(a, 2 * r / std::min(w, h), 10, c);
    else
        DrawRectangleRec(a, c);
}
inline void text(string s, float x, float y, float size, Color c, bool heavy = true, float align = 0) {
    Font f = heavy ? bold : regular;
    float z = size * k;
    float left = x * k - align * MeasureTextEx(f, s.c_str(), z, 0).x;
    DrawTextEx(f, s.c_str(), {roundf(left), roundf(y * k - z * .51f)}, z, 0, c);
}
inline void icon(Icon id, float x, float y, float sz, Color c) {
    DrawIcon(atlas, id, pt(x, y), sz * k, c);
}
inline bool hit(float x, float y, float w, float h) {
    return CheckCollisionPointRec(mouse, {x, y, w, h});
}
inline bool button(float x, float y, float w, Icon id, string label, int style = 0) {
    bool on = hit(x, y, w, 54);
    hover |= on;
    Color fg = style == 1 ? WHITE : style == 2 ? navy : style == 3 ? WHITE : ink;
    Color bg = style == 1 ? blue : style == 2 ? mint : style == 3 ? C(0x25435e) : WHITE;
    if (style == 0)
        rect(x - 1, y - 1, w + 2, 56, border, 10);
    rect(x, y, w, 54, on ? ColorBrightness(bg, style == 3 ? .12f : -.08f) : bg, 9);
    icon(id, x + 14, y + 14, 26, fg);
    text(label, x + 50, y + 27, 21, fg);
    return on && press;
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
inline void fit(string s, float x, float y, float z, float w, Color col) {
    text(s, x, y, std::min(z, z * w / MeasureTextEx(bold, s.c_str(), z, 0).x), col);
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
        if (MeasureTextEx(regular, (part + next).c_str(), size, 0).x > w) {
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
