#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct MomentumCollision final : Simulation {

    double m1 = 2, m2 = 3, v1 = 3, v2 = -1, e = 1, t = 0;
    bool play = true;
    double w1() const {
        return (m1 * v1 + m2 * v2 - m2 * e * (v1 - v2)) / (m1 + m2);
    }
    double w2() const {
        return (m1 * v1 + m2 * v2 + m1 * e * (v1 - v2)) / (m1 + m2);
    }
    void Controls(UI& u) override {
        bool c = u.Slider(Tr("M1", "Khối lượng 1"), m1, 1, 5, .1);
        c |= u.Slider(Tr("M2", "Khối lượng 2"), m2, 1, 5, .1);
        c |= u.Slider(Tr("V1", "Vận tốc 1"), v1, 1, 5, .1);
        c |= u.Slider(Tr("V2", "Vận tốc 2"), v2, -5, 0, .1);
        c |= u.Slider(Tr("E", "Hệ số đàn hồi"), e, 0, 1, .05);
        if (c)
            t = 0;
        u.Toggle(Tr("Play", "Chạy"), play);
        if (u.Button(Tr("Reset", "Đặt lại")))
            t = 0;
        u.Readout(Tr("Momentum", "Tổng động lượng"), m1 * v1 + m2 * v2, "kg m/s");
        u.Readout(Tr("Loss", "Động năng mất"),
                  .5 * m1 * (v1 * v1 - w1() * w1()) + .5 * m2 * (v2 * v2 - w2() * w2()), "J");
    }
    void Update(double dt) override {
        if (play)
            t = std::min(t + dt, 1.4);
    }
    void Draw(Graphics& g) const override {
        double hit = 4 / (v1 - v2), a = std::min(t, hit), b = std::max(0., t - hit);
        Vec3 q{-2.4 + v1 * a + w1() * b, 0, 0}, r{2.4 + v2 * a + w2() * b, 0, 0};
        g.Line({-4, -.45, 0}, {4, -.45, 0}, Ink);
        g.Sphere(q, .4, Blue);
        g.Sphere(r, .4, Red);
        g.Arrow(q, q + Vec3{(t < hit ? v1 : w1()) * .3, 0, 0}, Blue);
        g.Arrow(r, r + Vec3{(t < hit ? v2 : w2()) * .3, 0, 0}, Red);
        g.Caption({-3, 1.8, 0}, Tr("Formula", "$\\vec{p}_{\\text{trước}} = \\vec{p}_{\\text{sau}}$"));
    }
};
}
RegisterSimulation(MomentumCollision, Physics, 10, "Động lượng và va chạm");
