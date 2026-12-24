#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {0, 0, 0}, 8.6};
    static constexpr double gravity = 9.81;
    double speed = 16, angle = 40, height = 2, time = 0, rate = .6;
    bool play = true, components = true, trail = true, graph = false;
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
        return std::min(7.2 / std::max(1., vx() * duration()), 2.85 / std::max(1., peak()));
    }
    Vec3 point(double t) const {
        return {-3.6 + scale() * vx() * t,
                -1.56 + scale() * std::max(0., height + vy() * t - gravity * t * t / 2), 0};
    }
    void Controls(UI& u) override {
        static constexpr std::array modes{Tr("Projectile.Oblique", "Ném xiên"),
                                          Tr("Projectile.Horizontal", "Ném ngang")};
        bool changed = u.Choice(Tr("Projectile.Mode", "Kiểu ném"), mode, modes);
        changed |= u.Slider(Tr("Projectile.Speed", "Vận tốc đầu (m/s)"), speed, 5, 30, .5);
        if (mode == 0)
            changed |= u.Slider(Tr("Projectile.Angle", "Góc ném (°)"), angle, 5, 80, 1);
        else
            u.Readout(Tr("Angle0", "Góc ném"), 0, "°", 0);
        changed |= u.Slider(Tr("Projectile.Height", "Độ cao đầu (m)"), height, .5, 15, .5);
        if (changed)
            time = 0;
        u.Slider(Tr("Projectile.Rate", "Tốc độ mô phỏng"), rate, .1, 2, .1);
        u.Toggle(Tr("Graph", "Đồ thị v(t)"), graph);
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
        if (graph) {
            double limit = std::max(speed, gravity * duration() - vy());
            auto plot = [&](double t, double v) {
                return Vec3{-3.45 + 6.9 * t / duration(), 1.46 * v / limit};
            };
            for (int i = -2; i <= 2; i++) {
                double value = limit * i / 2;
                g.Line(plot(0, value), plot(duration(), value), i ? grid : Ink);
                g.Number({-4, plot(0, value).y}, value, "", 1);
            }
            g.Line(plot(0, vx()), plot(duration(), vx()), Blue, 3);
            g.Line(plot(0, vy()), plot(duration(), vy() - gravity * duration()), Red, 3);
            g.Line(plot(time, -limit), plot(time, limit), Ink);
            g.Sphere(plot(time, vx()), .08, Blue);
            g.Sphere(plot(time, vy() - gravity * time), .08, Red);
            g.Caption({-2, 2}, Tr("HorizontalV", "vx (m/s)"), Blue);
            g.Caption({2, 2}, Tr("VerticalV", "vy (m/s)"), Red);
            g.Number({0, -2}, time, "s", 2);
            return;
        }
        double s = scale(), step = 1;
        while (step * s < .9)
            step *= 2;
        for (double x = 0; x * s <= 7.2; x += step) {
            double X = -3.6 + x * s;
            g.Line({X, -1.56, 0}, {X, 1.65, 0}, grid, 1);
            g.Number({X, -1.86, 0}, x, "", 0);
        }
        for (double y = step; y * s <= 3.1; y += step) {
            double Y = -1.56 + y * s;
            g.Line({-3.6, Y, 0}, {3.6, Y, 0}, grid, 1);
            g.Number({-3.95, Y, 0}, y, "", 0);
        }
        g.Box({0, -1.63, -.05}, {7.4, .08, .12}, ground);
        g.Arrow({-3.6, -1.56, 0}, {3.85, -1.56, 0}, Ink);
        g.Arrow({-3.6, -1.56, 0}, {-3.6, 1.68, 0}, Ink);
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
        g.Line(top, {top.x, -1.56, 0}, muted, 1);
        g.Sphere(top, .065, Gold);
        auto p = point(time);
        g.Sphere(p, .13, Blue);
        g.Sphere(p + Vec3{-.035, .04, .08}, .04, White);
        double k = 1.23 / std::max(speed, std::hypot(vx(), vy() - gravity * duration()));
        Vec3 horizontal{vx() * k, 0, 0}, vertical{0, (vy() - gravity * time) * k, 0};
        if (components) {
            g.Arrow(p, p + horizontal, cyan);
            if (std::abs(vertical.y) > .015)
                g.Arrow(p + horizontal, p + horizontal + vertical, Gold);
        }
        g.Arrow(p, p + horizontal + vertical, Green);
        if (time < duration())
            g.Arrow(p, p + Vec3{0, -.74, 0}, Red);
        g.Caption({4.15, -1.56}, Tr("Axis", "m"));
        g.Caption({0, 2.37, 0}, Tr("Projectile.Title", "Chuyển động ném • bỏ qua sức cản"), Ink);
        g.Caption({0, 1.92, 0}, Tr("Projectile.Equation", "x = vx·t; y = h + vy0·t − gt²/2"));
        g.Caption({-2, -2.16, 0}, Tr("Projectile.LegendV", "Xanh lá: vận tốc"), Green);
        g.Caption({2, -2.16, 0}, Tr("Projectile.LegendG", "Đỏ: gia tốc trọng trường"), Red);
    }
};
}
namespace {
struct ProjectileMotion final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Hai quả bóng rời cùng mép bàn theo phương ngang.",
                                           "Bóng thứ hai nhanh gấp đôi, tầm xa thay đổi thế nào?",
                                           {"Gấp bốn", "Không đổi", "Gấp đôi"},
                                           2,
                                           "Cùng thời gian rơi nên tầm xa tỉ lệ với vận tốc ngang."};
    Experiment live{};
    Desk::Navigation tabs;
    Desk::Playback<Experiment> replay;
    Desk::Notebook<Experiment> notebook;
    Desk::Tools tools;
    Desk::Challenge exercise;
    double elapsed = 0;
    double rate = 1;
    bool lighting = true;
    bool compact = false;
    bool running = true;
    bool showLabels = true;
    bool hold = false;
    int speedOption = 1;
    double checkpoint = 0;
    bool stopwatch = false;

    ProjectileMotion() {
        replay.tape.insert(live, 0);
        notebook.save(live, 0);
    }

    void select(Desk::Navigation::Mode page) {
        tabs.mode = page;
        if (page == Desk::Navigation::Replay)
            replay.open(live, elapsed);
        if (page == Desk::Navigation::Measure)
            tools.active = false;
        if (page == Desk::Navigation::Compare)
            notebook.restore = false;
    }

    void singleStep(double seconds) {
        int ticks = std::max(1, int(std::round(seconds * 120)));
        for (int i = 0; i < ticks; i++) {
            live.Update(1. / 120);
            elapsed += 1. / 120;
            replay.record(live, elapsed);
        }
    }

    void displayControls(UI& ui) {
        constexpr std::array names{Tr("Display.Slow", "Chậm"), Tr("Display.Normal", "Chuẩn"),
                                   Tr("Display.Fast", "Nhanh")};
        if (ui.Choice(Tr("Display.Speed", "Tốc độ"), speedOption, names))
            rate = std::array{.25, 1., 2.}[speedOption];
        ui.Toggle(Tr("Display.Labels", "Hiện chữ trên hình"), showLabels);
        ui.Toggle(Tr("Display.Lighting", "Tạo khối"), lighting);
        if (ui.Button(Tr("Display.Tick", "Tiến 0,1 s"))) {
            running = false;
            singleStep(.1);
        }
        ui.Toggle(Tr("Display.Play", "Chạy thời gian"), running);
        if (ui.Button(Tr("Display.Save", "Ghi mốc đối chiếu")))
            notebook.save(live, elapsed);
        if (ui.Button(Tr("Display.StartWatch", "Bắt đầu bấm giờ"))) {
            checkpoint = elapsed;
            stopwatch = true;
            hold = false;
        }
        if (ui.Button(Tr("Display.StopWatch", "Dừng bấm giờ")) && stopwatch && !hold) {
            checkpoint = elapsed - checkpoint;
            hold = true;
        }
        if (ui.Button(Tr("Display.ClearWatch", "Ẩn đồng hồ")))
            stopwatch = false;
    }

    void Controls(UI& ui) override {
        using Page = Desk::Navigation;
        if (tabs.update(ui))
            select(tabs.mode);
        switch (tabs.mode) {
        case Page::Lab: {
            Desk::PanelUI panel(ui, compact);
            live.Controls(panel);
        }
            ui.Toggle(Tr("Desk.Essentials", "Chỉ ba nút chính"), compact);
            if (!compact)
                displayControls(ui);
            break;
        case Page::Compare:
            notebook.controls(ui, live, elapsed);
            if (notebook.restore) {
                live = notebook.records.at(notebook.chosen()).state;
                notebook.restore = false;
                replay.tape.insert(live, elapsed);
                select(Page::Lab);
            }
            break;
        case Page::Replay:
            replay.controls(ui);
            if (replay.resume) {
                replay.restore(live, elapsed);
                running = true;
                stopwatch = false;
                select(Page::Lab);
            }
            break;
        case Page::Measure:
            tools.controls(ui);
            break;
        case Page::Question:
            exercise.controls(ui, task);
            break;
        }
    }

    void Update(double dt) override {
        using Page = Desk::Navigation;
        if (!std::isfinite(dt) || dt <= 0)
            return;
        if (tabs.mode == Page::Replay) {
            replay.advance(dt);
            return;
        }
        if (tabs.mode == Page::Compare && notebook.freeze)
            return;
        if (tabs.mode != Page::Lab && tabs.mode != Page::Compare)
            return;
        if (!running)
            return;
        double left = rate * std::min(dt, .1);
        while (left > 1.e-10) {
            double step = std::min(left, 1. / 120);
            live.Update(step);
            elapsed += step;
            replay.record(live, elapsed);
            left -= step;
        }
    }

    void drawLive(Graphics& g) const {
        bool orbit = Experiment::camera.view == View::Orbit;
        Desk::Projection view(g, 1, {}, showLabels, orbit, lighting);
        live.Draw(view);
        if (stopwatch) {
            double value = hold ? checkpoint : elapsed - checkpoint;
            Desk::panel(g, {4.38, 2.15}, 1.69, .49, .1, Desk::Navy);
            Desk::label(g, {4.38, 2.15}, Desk::number(value, 2) + " s", White);
        }
    }

    void Draw(Graphics& g) const override {
        using Page = Desk::Navigation;
        switch (tabs.mode) {
        case Page::Lab:
            drawLive(g);
            break;
        case Page::Compare:
            notebook.draw(g, live);
            break;
        case Page::Replay:
            replay.draw(g);
            break;
        case Page::Measure:
            tools.draw(g, live);
            break;
        case Page::Question:
            exercise.draw(g, task);
            break;
        }
        tabs.draw(g);
    }
};
}
RegisterSimulation(ProjectileMotion, Physics, 10, "Chuyển động ném");
