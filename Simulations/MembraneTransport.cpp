#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct MembraneTransport final : Simulation {

    int mode = 0;
    double left = 80, right = 20, rate = 1, t = 0;
    bool play = true;
    void Controls(UI& u) override {
        constexpr std::array opts{Tr("Diffusion", "Khuếch tán"), Tr("Osmosis", "Thẩm thấu"),
                                  Tr("Active", "Vận chuyển chủ động")};
        if (u.Choice(Tr("Mode", "Cơ chế"), mode, opts)) {
            left = 80;
            right = 20;
        }
        u.Slider(Tr("Rate", "Tốc độ tương đối"), rate, .1, 3, .1);
        u.Toggle(Tr("Play", "Chạy"), play);
        if (u.Button(Tr("Reset", "Đặt lại"))) {
            left = 80;
            right = 20;
            t = 0;
        }
        u.Readout(Tr("Left", "Số hạt trái"), left, "", 0);
        u.Readout(Tr("Right", "Số hạt phải"), right, "", 0);
    }
    void Update(double dt) override {
        if (!play)
            return;
        t += dt;
        double flow = mode == 2 ? -rate * std::min(right, 5.) : rate * (left - right) * .1;
        double d = std::clamp(flow * dt, -right, left);
        left -= d;
        right += d;
    }
    void Draw(Graphics& g) const override {
        for (int i = 0; i < 14; i++) {
            double y = -1.65 + i * .25;
            for (int side : {-1, 1}) {
                g.Sphere({side * .23, y, 0}, .085, Gold);
                g.Line({side * .16, y, 0}, {side * .025, y, 0}, Ink);
            }
        }
        g.Box({0, 0, 0}, {.55, .38, .2}, Green);
        for (int side : {-1, 1}) {
            int n = int(std::round(side < 0 ? left : right));
            for (int i = 0; i < n; i++) {
                double x = side * (.5 + 2.3 * fmod(i * .618 + t * .025, 1.)),
                       y = -1.65 + 3.3 * fmod(i * .414 + t * .04, 1.);
                g.Sphere({x, y, 0}, .045, Blue);
            }
        }
        g.Arrow({mode == 2 ? .8 : -.8, 0, .2}, {mode == 2 ? -.8 : .8, 0, .2}, Red);
        g.Caption({-2.8, 2, 0}, mode == 2 ? Tr("ATP", "Bơm sử dụng năng lượng ATP")
                                : mode == 1
                                    ? Tr("Water", "Nước qua màng bán thấm; mô hình chênh lệch thế nước")
                                    : Tr("Gradient", "Theo gradient nồng độ"));
    }
};
}
RegisterSimulation(MembraneTransport, Biology, 10, "Vận chuyển qua màng sinh chất");
