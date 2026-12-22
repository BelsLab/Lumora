#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct MechanicalEnergy final : Simulation {
    static constexpr Camera camera{View::Flat, {0, 0, 0}, 7};
    double length = 2, mass = 1, angle = 35, time = 0, rate = 1;
    bool play = true;
    int mode = 0;
    double theta = .6, omega = 0;
    double initial() const {
        return angle * std::numbers::pi / 180;
    }
    void reset() {
        theta = initial();
        omega = 0;
        time = 0;
    }
    double potential() const {
        return mass * 9.81 * length * (1 - cos(theta));
    }
    double kinetic() const {
        return .5 * mass * length * length * omega * omega;
    }
    double total() const {
        return mass * 9.81 * length * (1 - cos(initial()));
    }
    void Controls(UI& u) override {
        bool c = u.Slider(Tr("Energy.Length", "Chiều dài dây"), length, .5, 3, .1);
        c |= u.Slider(Tr("Energy.Angle", "Góc thả"), angle, 10, 75, 1);
        if (c)
            reset();
        u.Slider(Tr("Energy.Mass", "Khối lượng"), mass, .5, 5, .1);
        u.Slider(Tr("Energy.Rate", "Tốc độ mô phỏng"), rate, .1, 2, .1);
        u.Toggle(Tr("Energy.Play", "Chạy"), play);
        if (u.Button(Tr("Energy.Reset", "Thả lại")))
            reset();
        u.Readout(Tr("Energy.Height", "Độ cao so với vị trí thấp nhất"), length * (1 - cos(theta)), "m");
        u.Readout(Tr("Energy.Speed", "Tốc độ"), std::abs(length * omega), "m/s");
        u.Readout(Tr("Energy.Potential", "Thế năng"), potential(), "J");
        u.Readout(Tr("Energy.Kinetic", "Động năng"), kinetic(), "J");
        u.Readout(Tr("Energy.Total", "Cơ năng"), potential() + kinetic(), "J");
    }
    MechanicalEnergy() {
        reset();
    }
    void Update(double dt) override {
        if (!play)
            return;
        double remaining = std::clamp(dt * rate, 0., .25);
        while (remaining > 0) {
            double h = std::min(remaining, .002);
            omega -= .5 * h * 9.81 / length * sin(theta);
            theta += h * omega;
            omega -= .5 * h * 9.81 / length * sin(theta);
            remaining -= h;
            time += h;
        }
    }
    void Draw(Graphics& g) const override {
        constexpr Color muted{160, 180, 195}, grid{215, 225, 235};
        Vec3 pivot{-2, 1.55, 0};
        double R = 2.65;
        auto p = [&](double a) { return pivot + Vec3{R * sin(a), -R * cos(a), 0}; };
        std::array<Vec3, 121> arc;
        for (int i = 0; i <= 120; ++i)
            arc[i] = p(initial() * (i / 60. - 1));
        g.Polyline(arc, muted, 2);
        g.Line({-4.5, -1.1, 0}, {.5, -1.1, 0}, grid);
        g.Box(pivot + Vec3{0, .12, 0}, {1.2, .18, .2}, Ink);
        g.Sphere(pivot, .09, Gold);
        auto bob = p(theta);
        g.Cylinder(pivot, bob, .025, Ink);
        g.Sphere(p(-initial()), .075, muted);
        g.Sphere(p(initial()), .075, muted);
        g.Sphere(bob, .21, Blue);
        g.Sphere(bob + Vec3{-.06, .07, .12}, .06, White);
        g.Line(bob, {bob.x, -1.1, 0}, muted, 1);
        g.Arrow(bob, bob + Vec3{0, -.65, 0}, Red);
        if (std::abs(omega) > .03)
            g.Arrow(bob, bob + Vec3{cos(theta), sin(theta), 0} * (omega * .25), Green);
        double vals[] = {potential(), kinetic(), potential() + kinetic()};
        Color colors[] = {Blue, Gold, Green};
        Label names[] = {Tr("Energy.P", "Thế năng"), Tr("Energy.K", "Động năng"), Tr("Energy.E", "Cơ năng")};
        for (int i = 0; i < 3; ++i) {
            double x = .9 + i * 1.1, h = 2.8 * std::clamp(vals[i] / total(), 0., 1.02);
            g.Box({x, .1, -.05}, {.65, 2.8, .08}, grid);
            if (h > .001)
                g.Box({x, -1.3 + h / 2, .05}, {.65, h, .12}, colors[i]);
            g.Caption({x, -1.65, 0}, names[i], colors[i]);
            g.Number({x, 1.75, 0}, vals[i], "J", 1);
        }
        g.Caption({-3.8, 2.45, 0}, Tr("Energy.Title", "CON LẮC: CHUYỂN HÓA CƠ NĂNG"));
        g.Caption({-3.8, 2.05, 0}, Tr("Energy.Formula", "$E = mgh + \\frac{1}{2}mv^2 = \\text{hằng số}$"));
        g.Caption({-3.8, -2.1, 0}, Tr("Energy.Note", "Bỏ qua ma sát và lực cản không khí."));
    }
};
}
RegisterSimulation(MechanicalEnergy, Physics, 10, "Bảo toàn cơ năng");
