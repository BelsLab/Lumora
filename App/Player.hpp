#pragma once
#include "Math.hpp"
#include "Modules.hpp"
#include "SimulationLanguage.hpp"
#include "Widgets.hpp"
struct Player final : Lumora::Graphics, Lumora::UI {
    using L = Lumora::Label;
    using V = Lumora::Vec3;
    using T = Lumora::Text;
    using Tint = Lumora::Color;
    const Lumora::Entry& entry;
    std::unique_ptr<Lumora::Simulation> sim;
    bool paused = false, flat = true;
    float yaw = 0, pitch = 0, zoom = 1;
    double accumulator = 0;
    Camera3D cam{};
    string drag;
    int row = 0, first = 0, rows = 0;
    struct Note {
        Vector2 p;
        string label;
        Color color;
    };
    std::vector<Note> notes;
    explicit Player(const Lumora::Entry& e)
        : entry(e), sim(e.create()), flat(e.camera.view == Lumora::View::Flat) {}
    static Color paint(Tint c) {
        return {c.r, c.g, c.b, c.a};
    }
    static Vector3 vec(V a) {
        return {float(a.x), float(a.y), float(a.z)};
    }
    string label(L a) {
        return Lumora::SimulationLabel(language, entry.id, a);
    }
    static string number(double v, T unit, int n) {
        std::ostringstream s;
        s << std::fixed << std::setprecision(std::clamp(n, 0, 6)) << v << " " << unit;
        return s.str();
    }
    void camera() {
        auto p = vec(entry.camera.target);
        float h = entry.camera.height * zoom;
        float a = flat ? 0 : yaw, b = flat ? 0 : pitch;
        cam = {{p.x + h * sinf(a) * cosf(b), p.y + h * sinf(b), p.z + h * cosf(a) * cosf(b)},
               p,
               {0, 1, 0},
               h,
               CAMERA_ORTHOGRAPHIC};
    }
    Vector2 project(V v) const {
        return GetWorldToScreenEx(vec(v), cam, int(W * k), int(H * k));
    }
    void Line(V a, V b, Tint c, double pixels) override {
        if (flat)
            DrawLineEx(project(a), project(b), float(pixels * k), paint(c));
        else
            DrawCylinderEx(vec(a), vec(b), pixels * k * cam.fovy / (H * k) / 2,
                           pixels * k * cam.fovy / (H * k) / 2, 8, paint(c));
    }
    void Arrow(V a, V b, Tint c) override {
        auto p = project(a), q = project(b);
        if (flat) {
            float angle = atan2f(q.y - p.y, q.x - p.x);
            DrawLineEx(p, q, 3 * k, paint(c));
            DrawPoly({q.x - 9 * k * cosf(angle), q.y - 9 * k * sinf(angle)}, 3, 10 * k, angle * RAD2DEG,
                     paint(c));
        } else {
            V base = a + (b - a) * .87;
            Line(a, base, c, 3);
            DrawCylinderEx(vec(base), vec(b), cam.fovy * .015f, 0, 16, paint(c));
        }
    }
    void Sphere(V p, double r, Tint c) override {
        if (flat)
            DrawCircleV(project(p), float(r * H * k / cam.fovy), paint(c));
        else
            DrawSphereEx(vec(p), r, 18, 24, paint(c));
    }
    void Box(V p, V size, Tint c) override {
        if (!flat) {
            DrawCubeV(vec(p), vec(size), paint(c));
            return;
        }
        auto q = project(p);
        float scale = H * k / cam.fovy;
        DrawRectangleV({q.x - float(size.x) * scale / 2, q.y - float(size.y) * scale / 2},
                       {float(size.x) * scale, float(size.y) * scale}, paint(c));
    }
    void Cylinder(V a, V b, double r, Tint c) override {
        if (flat)
            Line(a, b, c, 2 * r * H / cam.fovy);
        else
            DrawCylinderEx(vec(a), vec(b), r, r, 24, paint(c));
    }
    void Triangle(V a, V b, V d, Tint c) override {
        if (flat) {
            auto p = project(a), q = project(b), r = project(d);
            if ((q.x - p.x) * (r.y - p.y) > (q.y - p.y) * (r.x - p.x))
                std::swap(p, q);
            DrawTriangle(p, q, r, paint(c));
        } else {
            DrawTriangle3D(vec(a), vec(b), vec(d), paint(c));
            DrawTriangle3D(vec(b), vec(a), vec(d), paint(c));
        }
    }
    void Polyline(std::span<const V> p, Tint c, double w) override {
        if (p.size() < 2)
            return;
        if (flat) {
            // Adjacent segments share a vertex. Project each input just once;
            // keep the same segment order, width, color and raylib primitive.
            auto previous = project(p.front());
            auto thickness = float(w * k);
            auto color = paint(c);
            for (size_t i = 1; i < p.size(); ++i) {
                auto current = project(p[i]);
                DrawLineEx(previous, current, thickness, color);
                previous = current;
            }
            return;
        }
        for (size_t i = 1; i < p.size(); ++i)
            Line(p[i - 1], p[i], c, w);
    }
    void Caption(V p, L l, Tint c) override {
        notes.push_back({project(p), label(l), paint(c)});
    }
    void Number(V p, double v, T unit, int n) override {
        notes.push_back({project(p), number(v, unit, n), ink});
    }
    float slot() {
        int pos = row++ - first;
        return pos >= 0 && pos < 3 ? 20 + pos * ((W - 90) / 3) : -1;
    }
    bool Slider(L l, double& v, double lo, double hi, double step) override {
        float x = slot();
        if (x < 0 || hi <= lo)
            return false;
        float width = (W - 150) / 3, y = H - 34;
        fit(label(l) + "  " + number(v, "", 2), x, y - 40, 21, width, ink);
        rect(x, y - 3, width, 6, border);
        string id(l.key);
        if (press && hit(x - 9, y - 22, width + 18, 44))
            drag = id;
        double old = v;
        if (!id.empty() && drag == id) {
            v = lo + (hi - lo) * std::clamp((mouse.x - x) / width, 0.f, 1.f);
            if (step > 0)
                v = lo + std::round((v - lo) / step) * step;
            v = std::clamp(v, lo, hi);
        }
        disk(x + width * std::clamp((v - lo) / (hi - lo), 0., 1.), y, 12, blue);
        return old != v;
    }
    bool action(string s, bool on) {
        float x = slot();
        if (x < 0)
            return false;
        float w = (W - 150) / 3;
        bool hot = hit(x, H - 83, w, 56);
        hover |= hot;
        rect(x, H - 83, w, 56, on ? blue : hot ? border : paper, 9);
        fit(s, x + 16, H - 55, 22, w - 32, on ? WHITE : ink);
        return hot && press;
    }
    bool Button(L l) override {
        return action(label(l), false);
    }
    bool Toggle(L l, bool& b) override {
        if (!action(label(l), b))
            return false;
        b = !b;
        return true;
    }
    bool Choice(L l, int& i, std::span<const L> options) override {
        if (options.empty())
            return false;
        i = std::clamp(i, 0, int(options.size()) - 1);
        if (!action(label(l) + " • " + label(options[i]), false))
            return false;
        i = (i + 1) % int(options.size());
        return true;
    }
    void Readout(L l, double v, T unit, int n) override {
        float x = slot();
        if (x >= 0)
            fit(label(l) + "  " + number(v, unit, n), x, H - 54, 22, (W - 150) / 3, ink);
    }
    bool DragXY(T id, V& p, V low, V high) override {
        auto q = project(p);
        if (press && mouse.y > 86 && mouse.y < H - 112 &&
            CheckCollisionPointCircle(mouse, {q.x / k, q.y / k}, 28))
            drag = id;
        if (id.empty() || low.x > high.x || low.y > high.y || drag != id)
            return false;
        auto ray = GetScreenToWorldRay(pt(mouse.x, mouse.y), cam);
        if (std::abs(ray.direction.z) < .001)
            return false;
        double dist = (p.z - ray.position.z) / ray.direction.z;
        p.x = std::clamp(ray.position.x + dist * ray.direction.x, low.x, high.x);
        p.y = std::clamp(ray.position.y + dist * ray.direction.y, low.y, high.y);
        return true;
    }
    void render() {
        camera();
        notes.clear();
        if (!flat)
            BeginMode3D(cam);
        try {
            sim->Draw(*this);
        } catch (...) {
            if (!flat)
                EndMode3D();
            throw;
        }
        if (!flat)
            EndMode3D();
        for (auto& n : notes)
            MathText::Rich(n.label, n.p.x / k, n.p.y / k, 24, n.color, .5f);
    }
    void frame() {
        if (!IsMouseButtonDown(0))
            drag.clear();
        if (mouse.y > 86 && mouse.y < H - 112) {
            if (!controlKey())
                zoom = std::clamp(zoom - GetMouseWheelMove() * .1f, .3f, 3.f);
            if (IsMouseButtonDown(1)) {
                auto m = GetMouseDelta();
                yaw -= m.x * .01f;
                pitch = std::clamp(pitch + m.y * .01f, -1.45f, 1.45f);
            }
        }
        camera();
        row = 0;
        rect(0, H - 112, W, 112, WHITE);
        sim->Controls(*this);
        rows = row;
        if (rows > 3 && button(W - 68, H - 85, 51, Icon::ChevronDown, ""))
            first = first + 3 >= rows ? 0 : first + 3;
        if (first >= rows)
            first = 0;
        if (!paused && entry.animated) {
            accumulator += std::min<double>(GetFrameTime(), 8. / 120);
            while (accumulator >= 1. / 120) {
                sim->Update(1. / 120);
                accumulator -= 1. / 120;
            }
        }
        BeginScissorMode(0, int(86 * k), GetScreenWidth(), int((H - 198) * k));
        try {
            render();
        } catch (...) {
            EndScissorMode();
            throw;
        }
        EndScissorMode();
    }
};
