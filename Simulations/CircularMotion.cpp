#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 123, 122}, Coral{199, 66, 48}, Mist{199, 216, 228}, Violet{111, 73, 180};
constexpr double Tau = 2 * std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    double radius = 2, speed = 1.6, mass = 1, angle = 0;
    bool reverse = false, guides = true;

    void Controls(UI& u) override {
        u.Slider(Tr("Radius", "Bán kính (m)"), radius, .5, 3, .1);
        u.Slider(Tr("Speed", "Tốc độ góc (rad/s)"), speed, .5, 3, .1);
        u.Toggle(Tr("Reverse", "Đảo chiều"), reverse);
        u.Slider(Tr("Mass", "Khối lượng (kg)"), mass, .5, 5, .1);
        u.Toggle(Tr("Guides", "Hình chiếu"), guides);
        u.Readout(Tr("Period", "Chu kỳ"), Tau / speed, "s");
        u.Readout(Tr("V", "Tốc độ"), radius * speed, "m/s");
        u.Readout(Tr("A", "Gia tốc"), radius * speed * speed, "m/s²");
        u.Readout(Tr("F", "Lực hướng tâm"), mass * radius * speed * speed, "N");
    }

    void Update(double dt) override {
        angle = std::remainder(angle + (reverse ? -speed : speed) * dt, Tau);
    }

    void Draw(Graphics& g) const override {
        Vec3 origin{-1.65, 0};
        auto radial = [](double a) { return Vec3{cos(a), sin(a)}; };
        double r = .51 * radius, sign = reverse ? -1 : 1;
        for (int i = 0; i < 120; i++) {
            Vec3 d = radial(i * Tau / 120);
            g.Line(origin + d * r, origin + radial((i + 1) * Tau / 120) * r, Mist);
            if (i % 5 == 0)
                g.Line(origin + d * r, origin + d * (r + .085), Ink);
        }
        Vec3 n = radial(angle), p = origin + n * r;
        for (int i = 1; i < 26; i++)
            g.Sphere(origin + radial(angle - sign * i * .055) * r, .048 * (1 - i / 27.), Blue);
        if (guides) {
            g.Line({.55, 0}, {4.1, 0}, Mist);
            g.Line(p, {.65, p.y}, Mist);
            for (int i = 0; i < 90; i++) {
                auto wave = [&](double f) { return Vec3{.65 + 3.4 * f, r * sin(angle - sign * Tau * f)}; };
                g.Line(wave(i / 90.), wave((i + 1) / 90.), Violet, 3);
            }
            g.Sphere({.65, p.y}, .085, Violet);
            g.Caption({2.35, 1.98}, Tr("Wave", "Hình chiếu y • một vòng"), Violet);
        }
        g.Line(origin, p, Ink);
        g.Sphere(origin, .055, Ink);
        g.Arrow(p, p + Vec3{-n.y, n.x} * (sign * .108 * radius * speed), Teal);
        g.Arrow(p, p - n * (.047 * radius * speed * speed), Coral);
        g.Sphere(p, .105, Blue);
        g.Caption({-1.9, -1.97}, Tr("Tangent", "Vận tốc tiếp tuyến"), Teal);
        g.Caption({2, -1.97}, Tr("Center", "Gia tốc hướng tâm"), Coral);
    }
};
}
namespace {
struct CircularMotion final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Xe ôm cua tròn bán kính cố định với tốc độ gấp đôi.",
                                           "Độ lớn gia tốc hướng tâm tăng bao nhiêu lần?",
                                           {"4 lần", "2 lần", "Không đổi"},
                                           0,
                                           "Gia tốc hướng tâm bằng bình phương tốc độ chia bán kính."};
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

    CircularMotion() {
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
RegisterSimulation(CircularMotion, Physics, 10, "Chuyển động tròn đều");
