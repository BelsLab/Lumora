#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct CircularMotion final : Simulation {

    double r = 2, w = 1, m = 1, t = 0;
    bool play = true;
    void Controls(UI& u) override {
        u.Slider(Tr("Radius", "Bán kính"), r, .5, 3, .1);
        u.Slider(Tr("Omega", "Tốc độ góc"), w, .2, 4, .1);
        u.Slider(Tr("Mass", "Khối lượng"), m, .5, 5, .1);
        u.Toggle(Tr("Play", "Chạy"), play);
        u.Readout(Tr("Speed", "Tốc độ"), r * w, "m/s");
        u.Readout(Tr("Force", "Lực hướng tâm"), m * r * w * w, "N");
        u.Readout(Tr("Period", "Chu kỳ"), 2 * std::numbers::pi / w, "s");
    }
    void Update(double dt) override {
        if (play)
            t = fmod(t + w * dt, 2 * std::numbers::pi);
    }
    void Draw(Graphics& g) const override {
        double R = r * .65;
        std::array<Vec3, 129> p;
        for (int i = 0; i <= 128; i++) {
            double a = i * 2 * std::numbers::pi / 128;
            p[i] = {R * cos(a), R * sin(a), 0};
        }
        g.Polyline(p, Ink);
        Vec3 q{R * cos(t), R * sin(t), 0};
        g.Sphere(q, .13, Blue);
        g.Line({}, q, Ink);
        g.Arrow(q, q + Vec3{-sin(t), cos(t), 0} * .65, Green);
        g.Arrow(q, q + Vec3{-cos(t), -sin(t), 0} * .65, Red);
        g.Caption({-3, 2.1, 0}, Tr("Formula", "$v = \\omega r;\\; a = \\omega^2 r$"));
    }
};
}
RegisterSimulation(CircularMotion, Physics, 10, "Chuyển động tròn đều");
