#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct NewtonLaws final : Simulation {

    double m = 2, f = 8, mu = .2, t = 0;
    bool play = true;
    double acc() const {
        return std::max(0., f / m - mu * 9.81);
    }
    void Controls(UI& u) override {
        if (u.Slider(Tr("Mass", "Khối lượng"), m, 1, 10, .1))
            t = 0;
        if (u.Slider(Tr("Force", "Lực kéo"), f, 0, 30, .5))
            t = 0;
        if (u.Slider(Tr("Friction", "Hệ số ma sát"), mu, 0, .8, .01))
            t = 0;
        u.Toggle(Tr("Play", "Chạy"), play);
        if (u.Button(Tr("Reset", "Đặt lại")))
            t = 0;
        u.Readout(Tr("Acceleration", "Gia tốc"), acc(), "m/s²");
        u.Readout(Tr("Velocity", "Vận tốc"), acc() * t, "m/s");
    }
    void Update(double dt) override {
        if (play)
            t = std::min(t + dt, sqrt(10 / std::max(acc(), .001)));
    }
    void Draw(Graphics& g) const override {
        double x = -2.5 + .5 * acc() * t * t;
        Vec3 q{x, -.7, 0};
        g.Line({-4, -1.2, 0}, {4, -1.2, 0}, Ink);
        g.Box(q, {.9, 1, .5}, Blue);
        g.Arrow(q, q + Vec3{f / 20, 0, 0}, Green);
        g.Arrow(q, q - Vec3{std::min(f, mu * m * 9.81) / 20, 0, 0}, Red);
        g.Arrow(q, q + Vec3{0, m * .13, 0}, Gold);
        g.Arrow(q, q - Vec3{0, m * .13, 0}, Ink);
        g.Caption({-3, 1.8, 0}, Tr("Formula", "$\\vec{F}_{\\text{hợp}} = m\\vec{a};\\; N = mg$"));
        g.Caption({-3, 1.4, 0}, Tr("Model", "Mô hình ma sát Coulomb, cùng hệ số tĩnh và trượt"));
    }
};
}
RegisterSimulation(NewtonLaws, Physics, 10, "Các định luật Newton");
