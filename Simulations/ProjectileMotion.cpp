#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct ProjectileMotion final : Simulation {
    static constexpr Camera camera{View::Flat, {0, 0, 0}, 7};
    static constexpr double gravity = 9.81;
    double speed = 16, angle = 40, height = 2, time = 0, rate = .6;
    bool play = true, components = true, trail = true;
    int mode = 0;
    double vx() const {
        return speed * cos((mode == 1 ? 0 : angle) * std::numbers::pi / 180);
    }
    double vy() const {
        return speed * sin((mode == 1 ? 0 : angle) * std::numbers::pi / 180);
    }
    double duration() const {
        return (vy() + sqrt(vy() * vy() + 2 * gravity * height)) / gravity;
    }
    double peak() const {
        return height + vy() * vy() / (2 * gravity);
    }
    double scale() const {
        return std::min(7.2 / std::max(1., vx() * duration()), 3.4 / std::max(1., peak()));
    }
    Vec3 point(double t) const {
        return {-3.6 + scale() * vx() * t,
                -1.9 + scale() * std::max(0., height + vy() * t - gravity * t * t / 2), 0};
    }
    void Controls(UI& u) override {
        static constexpr std::array modes{Tr("Projectile.Oblique", "Ném xiên"),
                                          Tr("Projectile.Horizontal", "Ném ngang")};
        bool changed = u.Choice(Tr("Projectile.Mode", "Kiểu ném"), mode, modes);
        changed |= u.Slider(Tr("Projectile.Speed", "Vận tốc đầu"), speed, 5, 30, .5);
        if (mode == 0)
            changed |= u.Slider(Tr("Projectile.Angle", "Góc ném"), angle, 5, 80, 1);
        changed |= u.Slider(Tr("Projectile.Height", "Độ cao ban đầu"), height, .5, 15, .5);
        if (changed)
            time = 0;
        u.Slider(Tr("Projectile.Rate", "Tốc độ mô phỏng"), rate, .1, 2, .1);
        u.Toggle(Tr("Projectile.Play", "Chạy"), play);
        u.Toggle(Tr("Projectile.Components", "Thành phần vận tốc"), components);
        u.Toggle(Tr("Projectile.Trail", "Dấu vết theo thời gian"), trail);
        if (u.Button(Tr("Projectile.Reset", "Ném lại"))) {
            time = 0;
            play = true;
        }
        if (u.Button(Tr("Projectile.Step", "Tiến 0,1 giây"))) {
            play = false;
            time = std::min(duration(), time + .1);
        }
        u.Readout(Tr("Projectile.Time", "Thời điểm"), time, "s");
        u.Readout(Tr("Projectile.Vx", "Vận tốc ngang"), vx(), "m/s");
        u.Readout(Tr("Projectile.Vy", "Vận tốc đứng"), vy() - gravity * time, "m/s");
        u.Readout(Tr("Projectile.Peak", "Độ cao cực đại"), peak(), "m");
        u.Readout(Tr("Projectile.Range", "Tầm xa"), vx() * duration(), "m");
        u.Readout(Tr("Projectile.Duration", "Thời gian bay"), duration(), "s");
    }
    void Update(double dt) override {
        if (play)
            time = std::min(duration(), time + std::max(0., dt) * rate);
    }
    void Draw(Graphics& g) const override {
        constexpr Color grid{210, 221, 232}, muted{116, 139, 162}, ground{185, 203, 192}, cyan{0, 155, 180};
        double s = scale(), step = 1;
        while (step * s < .65)
            step *= 2;
        for (double x = 0; x * s <= 7.2; x += step) {
            double X = -3.6 + x * s;
            g.Line({X, -1.9, 0}, {X, 1.65, 0}, grid, 1);
            g.Number({X, -2.18, 0}, x, "m", 0);
        }
        for (double y = step; y * s <= 3.55; y += step) {
            double Y = -1.9 + y * s;
            g.Line({-3.6, Y, 0}, {3.6, Y, 0}, grid, 1);
            g.Number({-3.95, Y, 0}, y, "", 0);
        }
        g.Box({0, -2.02, -.05}, {7.4, .18, .12}, ground);
        g.Arrow({-3.6, -1.9, 0}, {3.85, -1.9, 0}, Ink);
        g.Arrow({-3.6, -1.9, 0}, {-3.6, 1.9, 0}, Ink);
        std::array<Vec3, 161> path{}, done{};
        for (size_t i = 0; i < path.size(); ++i) {
            path[i] = point(duration() * i / 160);
            done[i] = point(time * i / 160);
        }
        g.Polyline(path, muted, 1);
        g.Polyline(done, Blue, 3);
        if (trail)
            for (int i = 0; i <= 12; ++i) {
                double t = duration() * i / 12;
                if (t <= time)
                    g.Sphere(point(t), .045, cyan);
            }
        auto top = point(vy() / gravity);
        g.Line(top, {top.x, -1.9, 0}, muted, 1);
        g.Sphere(top, .065, Gold);
        auto p = point(time);
        g.Sphere(p, .13, Blue);
        g.Sphere(p + Vec3{-.035, .04, .08}, .04, White);
        double k = .85 / std::max(1., speed + gravity * duration());
        Vec3 horizontal{vx() * k, 0, 0}, vertical{0, (vy() - gravity * time) * k, 0};
        if (components) {
            g.Arrow(p, p + horizontal, cyan);
            if (std::abs(vertical.y) > .015)
                g.Arrow(p + horizontal, p + horizontal + vertical, Gold);
        }
        g.Arrow(p, p + horizontal + vertical, Green);
        g.Arrow(p, p + Vec3{0, -.55, 0}, Red);
        g.Caption({-3.6, 2.45, 0}, Tr("Projectile.Title", "QUỸ ĐẠO PARABOL"), Ink);
        g.Caption({-3.6, 2.05, 0},
                  Tr("Projectile.Equation", "$x = v_x t;\\; y = h + v_y t - \\frac{1}{2}gt^2$"));
        g.Caption({1.4, 2.45, 0}, Tr("Projectile.LegendV", "Xanh lá: vận tốc"), Green);
        g.Caption({1.4, 2.05, 0}, Tr("Projectile.LegendG", "Đỏ: gia tốc trọng trường"), Red);
    }
};
}
RegisterSimulation(ProjectileMotion, Physics, 10, "Chuyển động ném");
