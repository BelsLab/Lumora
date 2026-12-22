#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct AtomicOrbitals final : Simulation {

    static constexpr Camera camera{View::Orbit, {}, 7};
    int orbital = 0;
    double scale = 1;
    bool nodes = true;
    void Controls(UI& u) override {
        constexpr std::array opts{Tr("S", "1s"), Tr("PX", "2px"), Tr("PY", "2py"), Tr("PZ", "2pz")};
        u.Choice(Tr("Orbital", "Orbital"), orbital, opts);
        u.Slider(Tr("Scale", "Tỉ lệ"), scale, .5, 1.5, .05);
        u.Toggle(Tr("Axes", "Trục tọa độ"), nodes);
    }
    void Draw(Graphics& g) const override {
        g.Sphere({}, .09, Gold);
        if (nodes) {
            g.Line({-2, 0, 0}, {2, 0, 0}, Ink);
            g.Line({0, -2, 0}, {0, 2, 0}, Ink);
            g.Line({0, 0, -2}, {0, 0, 2}, Ink);
        }
        unsigned seed = 12345;
        auto rand = [&]() {
            seed = 1664525u * seed + 1013904223u;
            return (seed >> 8) / 16777216.;
        };
        int count = 0;
        for (int i = 0; i < 16000 && count < 900; i++) {
            Vec3 q{4 * rand() - 2, 4 * rand() - 2, 4 * rand() - 2};
            double r = sqrt(q.x * q.x + q.y * q.y + q.z * q.z), a = orbital == 1   ? q.x
                                                                    : orbital == 2 ? q.y
                                                                                   : q.z;
            double prob = orbital == 0 ? exp(-4 * r) : a * a * exp(-2 * r);
            if (rand() < prob) {
                g.Sphere(q * scale, .026, orbital == 0 || a >= 0 ? Blue : Red);
                count++;
            }
        }
        g.Caption({0, 2.3, 0}, Tr("Density", "Mật độ xác suất minh họa; màu biểu thị dấu hàm sóng"));
    }
};
}
RegisterSimulation(AtomicOrbitals, Chemistry, 10, "Orbital nguyên tử");
