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
struct Entry {
    Text id;
    Subject subject;
    int grade;
    Label title;
    Camera camera;
    bool animated;
    std::unique_ptr<Simulation> (*create)();
};
namespace Detail {
inline auto& Entries() {
    static std::vector<Entry> list;
    return list;
}
template <class T, int Grade> bool Add(Text id, Subject subject, Text title) {
    static_assert(Grade >= 6 && Grade <= 10);
    static_assert(std::derived_from<T, Simulation> && std::default_initializable<T>);
    static_assert(sizeof(T) <= 1024 * 1024, "State exceeds 1 MiB");
    Camera camera{};
    if constexpr (requires { T::camera; })
        camera = T::camera;
    constexpr bool animated = !std::is_same_v<decltype(&T::Update), decltype(&Simulation::Update)>;
    Entries().push_back({id, subject, Grade, Tr("Name", title), camera, animated,
                         []() -> std::unique_ptr<Simulation> { return std::make_unique<T>(); }});
    return true;
}
}
inline std::span<const Entry> Catalog() {
    return Detail::Entries();
}
}
#define RegisterSimulation(Type, SubjectName, Grade, Title)                                                  \
    namespace {                                                                                              \
    [[maybe_unused]] const bool registered =                                                                 \
        ::Lumora::Detail::Add<Type, Grade>(#Type, ::Lumora::Subject::SubjectName, Title);                    \
    }
