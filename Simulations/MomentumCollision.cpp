#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 123, 122}, Coral{199, 66, 48}, Mist{199, 216, 228}, Violet{111, 73, 180};
constexpr double Tau = 2 * std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    double m = 2, n = 3, u = 3, v = -1, e = .8, phase = -1;
    bool automatic = true;

    void Controls(UI& ui) override {
        ui.Slider(Tr("Restitution", "Độ đàn hồi"), e, 0, 1, .05);
        if (ui.Slider(Tr("Phase", "Trước / sau"), phase, -1, 1, .01))
            automatic = false;
        if (ui.Button(Tr("Replay", "Va chạm lại"))) {
            phase = -1;
            automatic = true;
        }
        ui.Slider(Tr("M", "Xe xanh (kg)"), m, 1, 5, .5);
        ui.Slider(Tr("N", "Xe đỏ (kg)"), n, 1, 5, .5);
        ui.Slider(Tr("U", "Xe xanh (m/s)"), u, 1, 5, .1);
        ui.Slider(Tr("V", "Xe đỏ (m/s)"), v, -5, 0, .1);
        ui.Readout(Tr("Loss", "Động năng mất"), .5 * m * n / (m + n) * (1 - e * e) * (u - v) * (u - v), "J");
    }

    void Update(double dt) override {
        if (automatic)
            phase = std::min(1., phase + dt * .33);
    }

    void Draw(Graphics& g) const override {
        double impulse = (1 + e) * (u - v) * m * n / (m + n);
        double a = u - impulse / m, b = v + impulse / n;
        double left = phase < 0 ? u : a, right = phase < 0 ? v : b;
        double t = phase * 2.72 / std::max({u, -v, std::abs(a), std::abs(b)});
        auto cart = [&](double x, double speed, Color c) {
            g.Box({x, 0}, {.94, .49, .3}, c);
            g.Box({x, .29}, {.72, .09, .25}, Ink);
            for (double dx : {-.29, .29}) {
                Vec3 wheel{x + dx, -.31};
                g.Sphere(wheel, .143, Ink);
                g.Sphere(wheel, .078, Mist);
                g.Line(wheel, wheel + Vec3{cos(x * 7), -sin(x * 7)} * .115, White);
            }
            if (std::abs(speed) > .05)
                g.Arrow({x, .54}, {x + .18 * speed, .54}, c);
            g.Number({x + (x < 0 ? -.54 : .54), .99}, speed, "m/s", 1);
        };
        g.Line({-4, -.46}, {4, -.46}, Ink, 3);
        cart(-.47 + left * t, left, Blue);
        cart(.47 + right * t, right, Coral);
        if (std::abs(phase) < .075)
            for (int i = 0; i < 9; i++) {
                Vec3 d{cos(i * Tau / 9), sin(i * Tau / 9)};
                g.Line(d * .1, d * (.45 - 4 * std::abs(phase)), Gold, 3);
            }
        g.Caption({0, 1.88}, phase < 0 ? Tr("Before", "Trước va chạm") : Tr("After", "Sau va chạm"));
        g.Caption({-2, -1.05}, Tr("P", "Tổng động lượng"), Teal);
        g.Caption({2, -1.05}, Tr("K", "Động năng"), Violet);
        g.Number({-2, -1.65}, m * left + n * right, "kg m/s", 2);
        g.Number({2, -1.65}, .5 * (m * left * left + n * right * right), "J", 2);
    }
};
}
namespace {
struct MomentumCollision final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Hai xe cùng khối lượng dính vào nhau sau va chạm.",
                                           "Một xe đứng yên, xe kia chạy 4 m/s. Vận tốc chung là gì?",
                                           {"2 m/s", "0 m/s", "4 m/s"},
                                           0,
                                           "Bỏ qua xung lực ngoài, tổng động lượng chia tổng khối lượng."};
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

    MomentumCollision() {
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
RegisterSimulation(MomentumCollision, Physics, 10, "Va chạm một chiều");
