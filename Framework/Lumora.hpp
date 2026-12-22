#pragma once
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <memory>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

namespace Lumora {
using Text = std::string_view;
struct Label {
    Text key, fallback;
};
constexpr Label Tr(Text key, Text fallback) {
    return {key, fallback};
}

struct Vec3 {
    double x{}, y{}, z{};
    constexpr Vec3 operator+(Vec3 b) const {
        return {x + b.x, y + b.y, z + b.z};
    }
    constexpr Vec3 operator-(Vec3 b) const {
        return {x - b.x, y - b.y, z - b.z};
    }
    constexpr Vec3 operator*(double k) const {
        return {x * k, y * k, z * k};
    }
};
struct Color {
    unsigned char r, g, b, a = 255;
};
inline constexpr Color Red{224, 62, 60}, Blue{35, 118, 215}, Green{36, 153, 97}, Ink{35, 42, 57},
    White{255, 255, 255}, Gold{240, 168, 32};

class Graphics {
  public:
    virtual ~Graphics() = default;
    virtual void Line(Vec3 a, Vec3 b, Color color, double pixels = 2) = 0;
    virtual void Arrow(Vec3 a, Vec3 b, Color color) = 0;
    virtual void Sphere(Vec3 center, double radius, Color color) = 0;
    virtual void Box(Vec3 center, Vec3 size, Color color) = 0;
    virtual void Cylinder(Vec3 a, Vec3 b, double radius, Color color) = 0;
    virtual void Triangle(Vec3 a, Vec3 b, Vec3 c, Color color) = 0;
    virtual void Polyline(std::span<const Vec3> points, Color color, double pixels = 2) = 0;
    virtual void Caption(Vec3 position, Label label, Color color = Ink) = 0;
    virtual void Number(Vec3 position, double value, Text unit, int decimals = 2) = 0;
};
class UI {
  public:
    virtual ~UI() = default;
    virtual bool Slider(Label label, double& value, double low, double high, double step = 0) = 0;
    virtual bool Toggle(Label label, bool& value) = 0;
    virtual bool Button(Label label) = 0;
    virtual bool Choice(Label label, int& index, std::span<const Label> options) = 0;
    virtual void Readout(Label label, double value, Text unit = {}, int decimals = 2) = 0;
    virtual bool DragXY(Text id, Vec3& point, Vec3 low, Vec3 high) = 0;
};
enum class Subject { Physics, Chemistry, Biology };
enum class View { Flat, Orbit };
inline constexpr int MinGrade = 6, MaxGrade = 12;
struct Camera {
    View view = View::Flat;
    Vec3 target{};
    double height = 6;
};
struct Simulation {
    virtual ~Simulation() = default;
    virtual void Controls(UI&) {}
    virtual void Update(double) {}
    virtual void Draw(Graphics&) const = 0;
};
namespace ABI {
inline constexpr unsigned Version = 1;
enum class Op : unsigned {
    Line,
    Arrow,
    Sphere,
    Box,
    Cylinder,
    Triangle,
    Polyline,
    Caption,
    Number,
    Slider,
    Toggle,
    Button,
    Choice,
    Readout,
    Drag
};
struct Slice {
    const char* p;
    size_t n;
};
struct Name {
    Slice key, value;
};
inline Slice slice(Text s) {
    return {s.data(), s.size()};
}
inline Name name(Label l) {
    return {slice(l.key), slice(l.fallback)};
}
struct Call {
    Op op;
    Vec3 a{}, b{}, c{};
    Color tint{};
    double x{}, y{}, z{}, step{};
    int index{};
    Name label{};
    Slice unit{};
    const Vec3* points = nullptr;
    const Name* names = nullptr;
    size_t count{};
};
using Invoke = int (*)(void*, Call*) noexcept;
struct Bridge final : Graphics, UI {
    void* host;
    Invoke invoke;
    Bridge(void* h, Invoke f) : host(h), invoke(f) {}
    bool send(Call& q) {
        int r = invoke(host, &q);
        if (r < 0)
            throw r;
        return r != 0;
    }
    void Line(Vec3 a, Vec3 b, Color t, double d) override {
        Call q{Op::Line, a, b, {}, t, d};
        send(q);
    }
    void Arrow(Vec3 a, Vec3 b, Color t) override {
        Call q{Op::Arrow, a, b, {}, t};
        send(q);
    }
    void Sphere(Vec3 a, double r, Color t) override {
        Call q{Op::Sphere, a, {}, {}, t, r};
        send(q);
    }
    void Box(Vec3 a, Vec3 b, Color t) override {
        Call q{Op::Box, a, b, {}, t};
        send(q);
    }
    void Cylinder(Vec3 a, Vec3 b, double r, Color t) override {
        Call q{Op::Cylinder, a, b, {}, t, r};
        send(q);
    }
    void Triangle(Vec3 a, Vec3 b, Vec3 c, Color t) override {
        Call q{Op::Triangle, a, b, c, t};
        send(q);
    }
    void Polyline(std::span<const Vec3> p, Color t, double d) override {
        Call q{Op::Polyline, {}, {}, {}, t, d};
        q.points = p.data();
        q.count = p.size();
        send(q);
    }
    void Caption(Vec3 p, Label l, Color t) override {
        Call q{Op::Caption, p, {}, {}, t};
        q.label = name(l);
        send(q);
    }
    void Number(Vec3 p, double x, Text u, int n) override {
        Call q{Op::Number, p};
        q.x = x;
        q.unit = slice(u);
        q.index = n;
        send(q);
    }
    bool Slider(Label l, double& x, double lo, double hi, double step) override {
        Call q{Op::Slider};
        q.label = name(l);
        q.x = x;
        q.y = lo;
        q.z = hi;
        q.step = step;
        bool r = send(q);
        x = q.x;
        return r;
    }
    bool Toggle(Label l, bool& v) override {
        Call q{Op::Toggle};
        q.label = name(l);
        q.index = v;
        bool r = send(q);
        v = q.index != 0;
        return r;
    }
    bool Button(Label l) override {
        Call q{Op::Button};
        q.label = name(l);
        return send(q);
    }
    bool Choice(Label l, int& v, std::span<const Label> opts) override {
        std::vector<Name> names;
        names.reserve(opts.size());
        for (auto a : opts)
            names.push_back(name(a));
        Call q{Op::Choice};
        q.label = name(l);
        q.index = v;
        q.names = names.data();
        q.count = names.size();
        bool r = send(q);
        v = q.index;
        return r;
    }
    void Readout(Label l, double x, Text u, int n) override {
        Call q{Op::Readout};
        q.label = name(l);
        q.x = x;
        q.unit = slice(u);
        q.index = n;
        send(q);
    }
    bool DragXY(Text id, Vec3& a, Vec3 b, Vec3 c) override {
        Call q{Op::Drag, a, b, c};
        q.unit = slice(id);
        bool r = send(q);
        a = q.a;
        return r;
    }
};
struct Descriptor {
    unsigned version, size;
    const char* id;
    const char* title;
    int subject, grade, orbit, animated;
    Vec3 target;
    double height;
    void* (*create)() noexcept;
    void (*destroy)(void*) noexcept;
    int (*run)(void*, unsigned, double, void*, Invoke) noexcept;
};
template <class S, int Grade> Descriptor describe(const char* id, Subject subject, const char* title) {
    static_assert(Grade >= MinGrade && Grade <= MaxGrade && sizeof(S) <= 1024 * 1024);
    static_assert(std::derived_from<S, Simulation> && std::default_initializable<S>);
    Camera camera{};
    if constexpr (requires { S::camera; })
        camera = S::camera;
    return {Version,
            sizeof(Descriptor),
            id,
            title,
            int(subject),
            Grade,
            camera.view == View::Orbit,
            !std::is_same_v<decltype(&S::Update), decltype(&Simulation::Update)>,
            camera.target,
            camera.height,
            []() noexcept -> void* {
                try {
                    return new S();
                } catch (...) {
                    return nullptr;
                }
            },
            [](void* p) noexcept { delete static_cast<S*>(p); },
            [](void* p, unsigned op, double dt, void* host, Invoke f) noexcept -> int {
                try {
                    auto& s = *static_cast<S*>(p);
                    Bridge b(host, f);
                    switch (op) {
                    case 0:
                        s.Controls(b);
                        break;
                    case 1:
                        s.Update(dt);
                        break;
                    case 2:
                        s.Draw(b);
                        break;
                    default:
                        return -1;
                    }
                    return 0;
                } catch (...) {
                    return -1;
                }
            }};
}
}
}
#ifdef _WIN32
#define LUMORA_EXPORT __declspec(dllexport)
#else
#define LUMORA_EXPORT __attribute__((visibility("default")))
#endif
#define RegisterSimulation(Type, SubjectName, Grade, Title)                                                  \
    extern "C" LUMORA_EXPORT const ::Lumora::ABI::Descriptor* LumoraModuleV1() noexcept {                    \
        static const auto desc =                                                                             \
            ::Lumora::ABI::describe<Type, Grade>(#Type, ::Lumora::Subject::SubjectName, Title);              \
        return &desc;                                                                                        \
    }
