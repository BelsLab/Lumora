#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct ReactionKinetics final : Simulation {

    double temp = 298, ea = 40, c = 1, t = 0;
    bool play = true;
    double k() const {
        return .15 * exp(ea * 1000 / 8.314 * (1 / 298. - 1 / temp));
    }
    void Controls(UI& u) override {
        bool b = u.Slider(Tr("Temperature", "Nhiệt độ"), temp, 280, 360, 1);
        b |= u.Slider(Tr("Activation", "Năng lượng hoạt hóa"), ea, 20, 70, 1);
        b |= u.Slider(Tr("Initial", "Nồng độ ban đầu"), c, .2, 2, .1);
        if (b)
            t = 0;
        u.Toggle(Tr("Play", "Chạy"), play);
        if (u.Button(Tr("Reset", "Đặt lại")))
            t = 0;
        u.Readout(Tr("RateConstant", "Hằng số tốc độ"), k(), "1/s");
        u.Readout(Tr("Rate", "Tốc độ"), k() * c * exp(-k() * t), "mol/L/s");
    }
    void Update(double dt) override {
        if (play)
            t = std::min(20., t + dt);
    }
    void Draw(Graphics& g) const override {
        g.Arrow({-3, -1.8, 0}, {3, -1.8, 0}, Ink);
        g.Arrow({-3, -1.8, 0}, {-3, 1.8, 0}, Ink);
        std::array<Vec3, 101> a, b;
        for (int i = 0; i <= 100; i++) {
            double q = i * .2, x = -3 + 6 * i / 100.;
            a[i] = {x, -1.8 + 3 * exp(-k() * q), 0};
            b[i] = {x, -1.8 + 3 * (1 - exp(-k() * q)), 0};
        }
        g.Polyline(a, Blue);
        g.Polyline(b, Red);
        double x = -3 + .3 * t;
        g.Line({x, -1.8, 0}, {x, 1.5, 0}, Gold);
        g.Caption({-2.5, 2.1, 0}, Tr("Model", "$A \\to B$; phản ứng bậc nhất"));
        g.Caption({2, -1.95, 0}, Tr("Time", "Thời gian (s)"));
        g.Caption({-2, 1.35, 0}, Tr("Blue", "Xanh: A; đỏ: B"));
    }
};
}
RegisterSimulation(ReactionKinetics, Chemistry, 10, "Tốc độ phản ứng");
