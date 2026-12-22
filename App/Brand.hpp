#pragma once
#include "Widgets.hpp"
namespace Brand {
inline float ease(float t) {
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
inline Vector2 mix(Vector2 a, Vector2 b, float t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}
inline Vector2 curve(Vector2 a, Vector2 b, Vector2 c, Vector2 d, float t) {
    auto u = mix(a, b, t), v = mix(b, c, t), w = mix(c, d, t);
    return mix(mix(u, v, t), mix(v, w, t), t);
}
inline Vector2 path(int strand, float u, float t) {
    float offset = strand - 1.f;
    float wave = std::sin(u * 8.7f + strand * 1.36f - t * 6.2f);
    Vector2 a = {-385 + u * 775, -12 + wave * (57 + 26 * strand) + offset * 26};
    Vector2 b = u < .52f ? curve({-1 + offset * 18, -64 + offset * 5}, {-46 + offset * 18, -24},
                                 {-60 + offset * 20, 47 - offset * 15}, {-15, 44 - offset * 17}, u / .52f)
                         : curve({-15, 44 - offset * 17}, {17, 42 - offset * 17}, {38, 14 - offset * 15},
                                 {72, 12 - offset * 9}, (u - .52f) / .48f);
    return mix(a, b, ease(t));
}
inline void mark(float x, float y, float scale, float time) {
    Color starts[] = {C(0x2677ef), C(0x19c1ed), C(0x70f8c7)};
    Color ends[] = {C(0x8069fb), C(0x4176ff), C(0x09b8c6)};
    for (int i = 0; i < 3; i++) {
        float t = std::max(0.f, time - .065f * i);
        float p = ease((t - .25f) / .88f);
        float end = ease(t / .61f);
        auto place = [&](float u) {
            auto q = path(i, u, (t - .25f) / .88f);
            return Vector2{x + q.x * scale, y + q.y * scale};
        };
        const int steps = scale < .5 ? 48 : 176;
        std::array<Vector2, 354> points{};
        for (int j = 0; j <= steps; j++) {
            float u = end * j / steps;
            auto a = place(u - .001f), b = place(u + .001f), c = place(u);
            float d = std::max(.0001f, hypotf(b.x - a.x, b.y - a.y));
            float width = scale * (2.7f + 6.9f * p) * powf(std::max(0.f, sinf(PI * j / steps)), .48f);
            float dx = (b.y - a.y) * width / d, dy = (a.x - b.x) * width / d;
            points[2 * j] = pt(c.x - dx, c.y - dy);
            points[2 * j + 1] = pt(c.x + dx, c.y + dy);
        }
        for (int j = 0; j < steps; j++) {
            float u = float(j) / steps;
            auto color = blend(starts[i], ends[i], u);
            float streak = std::max(0.f, 1 - fabsf(u - (time - 1.02f) * 1.9f) * 6);
            color = blend(color, WHITE, .32f * streak);
            auto tri = [&](Vector2 a, Vector2 b, Vector2 c) {
                if ((b.x - a.x) * (c.y - a.y) > (b.y - a.y) * (c.x - a.x))
                    std::swap(b, c);
                DrawTriangle(a, b, c, color);
            };
            auto* q = &points[j * 2];
            tri(q[0], q[1], q[2]);
            tri(q[1], q[2], q[3]);
        }
        if (p < 1) {
            auto head = place(end);
            disk(head.x, head.y, scale * 5 * (1 - p), WHITE);
            for (int n = 0; n < 12; n++) {
                auto tail = place(std::max(0.f, end - n * .024f));
                disk(tail.x, tail.y + sinf(n * 14.f + i) * n * scale * 2, scale * (1 - p) * (2 - .1f * n),
                     starts[i]);
            }
        }
    }
}
inline void intro(float time) {
    float reveal = ease((time - .83f) / .48f);
    float center = W * .5f;
    float base = H * .5f;
    float shift = 150 * reveal;
    if (reveal > 0) {
        float half = 244 * ease((time - .72f) / .45f);
        rect(center - half, base - 79, half * 2, 158, Fade(C(0x102737), .91f * reveal), 31);
    }
    mark(center - shift, base + 3, 1.08f - .13f * reveal, time);
    if (reveal > 0) {
        text("Lumora", center - 52 + 18 * (1 - reveal), base - 17, 68,
             Fade(WHITE, ease((time - 1.05f) / .28f)));
        text("BelsLab (Le Hung Quang Minh)", center - 50, base + 35, 18,
             Fade(C(0xb8e8e5), ease((time - 1.12f) / .33f)), false);
    }
}
}
