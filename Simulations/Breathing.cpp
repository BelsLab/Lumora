#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    double cycles = 15, tidal = 500, phase = .17;
    bool autoRun = true, details = true;
    int scenario = 0;
    void Controls(UI& ui) override {
        constexpr std::array scenes{Tr("Rest", "Nghỉ"), Tr("Active", "Vận động"), Tr("Shallow", "Thở nông")};
        if (ui.Choice(Tr("Activity", "Hoạt động"), scenario, scenes)) {
            cycles = std::array{15., 24., 30.}[scenario];
            tidal = std::array{500., 1100., 250.}[scenario];
            phase = 0;
        }
        ui.Slider(Tr("Breaths", "Nhịp / phút"), cycles, 6, 36, 1);
        ui.Slider(Tr("Volume", "Mỗi nhịp (mL)"), tidal, 200, 1500, 50);
        ui.Toggle(Tr("Advance", "Tự chạy"), autoRun);
        if (ui.Slider(Tr("Moment", "Pha hô hấp"), phase, 0, 1, .01))
            autoRun = false;
        ui.Toggle(Tr("Legend", "Giải thích"), details);
        ui.Readout(Tr("Minute", "Thông khí phút"), cycles * tidal / 1000, "L/min", 2);
        ui.Readout(Tr("Alveolar", "Thông khí phế nang"), cycles * (tidal - 150) / 1000, "L/min", 2);
    }
    void Update(double dt) override {
        if (autoRun)
            phase = std::fmod(phase + dt * cycles / 60., 1.);
    }
    void Draw(Graphics& g) const override {
        using namespace Desk;
        bool inhale = phase < .4;
        double progress = inhale ? phase / .4 : (1 - phase) / .6;
        double fill = (1 - std::cos(pi * progress)) * .5;
        double expansion = fill * std::sqrt(tidal / 1500.);
        double middle = -2.18;
        double floor = -.85 - .52 * expansion;
        label(g, {0, 2.16},
              inhale ? "Hít vào  •  cơ hoành co, hạ xuống" : "Thở ra  •  cơ hoành giãn, nâng lên", Navy);
        for (double d : {-1., 1.}) {
            auto contour = [&](double f) {
                double y = 1.35 + (floor - 1.35) * f;
                double w = (1.16 + .29 * expansion) * std::pow(std::sin(f * pi * .63), .52);
                double inner = .13 + .27 * std::pow(1 - f, 2) + .15 * std::sin(f * pi);
                return std::pair{Point{middle + d * inner, y}, Point{middle + d * (inner + w), y}};
            };
            auto previous = contour(0);
            for (int j = 1; j <= 70; j++) {
                auto next = contour(j / 70.);
                auto c = blend({226, 122, 116}, {254, 197, 184}, .86 * std::sin(pi * j / 70));
                g.Triangle(previous.first, previous.second, next.first, c);
                g.Triangle(previous.second, next.second, next.first, c);
                g.Line(previous.first, next.first, Fire, 2);
                g.Line(previous.second, next.second, Fire, 2);
                previous = next;
            }
            for (int j = 1; j <= 5; j++) {
                auto edge = contour(.15 * j).second;
                g.Line(edge + Point{.08 * d, .12}, edge + Point{.25 * d, -.09}, Grid, 6);
            }
            Point split{middle, .51}, bronchus{middle + .79 * d, .09};
            capsule(g, split, bronchus, .071, Slate);
            for (int j = 0; j < 4; j++) {
                Point end{middle + d * (.67 + .38 * std::sin(.88 * j)),
                          .75 - (1.39 + .51 * expansion) * j / 3};
                g.Line(bronchus, end, Slate, 5);
                for (double sign : {-1., 1.}) {
                    Point tip = end + Point{d * .225, sign * .14};
                    g.Line(end, tip, Slate, 3);
                    for (int k = 0; k < 3; k++)
                        g.Sphere(tip + polar(.063, k * 2 * pi / 3), .054 + .025 * expansion, White);
                }
            }
            if (std::sin(progress * pi) > .09) {
                double u = std::fmod(phase * 5, 1.);
                g.Sphere(split + (bronchus - split) * (inhale ? u : 1 - u), .075, inhale ? Sky : Fire);
            }
        }
        capsule(g, {middle, 1.56}, {middle, .5}, .103, Slate);
        for (int j = 0; j < 8; j++)
            g.Line({middle - .11, 1.54 - .12 * j}, {middle + .11, 1.54 - .12 * j}, Grid, 3);
        Point high{middle + .22, 1.61}, low{middle + .22, .66};
        if (inhale)
            g.Arrow(high, low, Sky);
        else
            g.Arrow(low, high, Fire);
        auto muscle = [&](double x) {
            return Point{middle + x, floor - .13 - (.19 - .14 * expansion) * x * x / 3};
        };
        for (int i = -32; i < 32; i++)
            g.Line(muscle(.061 * i), muscle(.061 * (i + 1)), Sea, 9);
        label(g, {middle, -1.99}, "Cơ hoành", Sea);
        label(g, {2.49, 1.52}, "Thể tích trên mức cuối thì thở ra", Slate);
        auto trace = [&](double u) {
            double f = u < .4 ? u / .4 : (1 - u) / .6;
            return Point{.39 + 4.22 * u, .11 + tidal / 1500 * .54 * (1 - std::cos(pi * f))};
        };
        for (int j = 0; j < 150; j++)
            g.Line(trace(j / 150.), trace((j + 1) / 150.), j < 60 ? Sky : Fire, 4);
        g.Line({.38, .1}, {4.63, .1}, Grid, 2);
        g.Sphere(trace(phase), .096, Navy);
        label(g, {2.49, -.24},
              number(fill * tidal, 0) + " mL   /   " + number(60. / cycles, 2) + " s mỗi nhịp", Navy);
        if (details) {
            label(g, {2.49, -.85}, "Thông khí phút    " + number(cycles * tidal * .001) + " L/min", Sky);
            label(g, {2.49, -1.32}, "Đến phế nang    " + number(cycles * (tidal - 150) * .001) + " L/min",
                  Sea);
            label(g, {2.49, -1.92}, "Giả định khoảng chết 150 mL", Slate);
        } else
            label(g, {2.49, -1.35}, "Thở nông và nhanh có lợi hơn không?", Navy);
    }
};
}
namespace {
struct Breathing final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Quan sát lồng ngực trong một lần hít vào bình thường.",
                                           "Cơ hoành thay đổi thế nào?",
                                           {"Giãn và nâng lên", "Không di chuyển", "Co và hạ xuống"},
                                           2,
                                           "Thể tích lồng ngực tăng khiến áp suất phế nang giảm tạm thời."};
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

    Breathing() {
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
RegisterSimulation(Breathing, Biology, 8, "Hệ hô hấp");
