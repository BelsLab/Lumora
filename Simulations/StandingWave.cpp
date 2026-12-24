#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};
    double n = 3;
    double f = 0.6;

    double probe = .25;
    double time = 0;
    bool explain = true;
    void Controls(UI& ui) override {
        ui.Slider(Tr("n", "Số bó"), n, 1, 6, 1);
        ui.Slider(Tr("f", "Tần số (Hz)"), f, 0.2, 2, 0.1);
        ui.Slider(Tr("Position", "Đầu đo dọc dây (m)"), probe, 0, 1, .01);
        ui.Toggle(Tr("Explain", "Giải thích"), explain);
        ui.Readout(Tr("WaveLength", "Bước sóng"), 2. / n, "m", 3);
        ui.Readout(Tr("WaveSpeed", "Tốc độ truyền"), 2. * f / n, "m/s", 3);
        if (ui.Button(Tr("Reset", "Làm lại")))
            *this = {};
    }
    void Update(double dt) override {
        time += dt;
    }

    void Draw(Graphics& g) const override {
        g.Caption({0, 2.12}, explain ? Tr("Hint", "Hai đầu cố định • chấm đỏ là nút")
                                     : Tr("Question", "Có bao nhiêu nút?"));
        if (explain)
            g.Caption({0, -2.12}, Tr("Answer", "Số nút bằng số bó cộng một"), Teal);

        auto point = [&](double x, double phase) {
            return Vec3{8.34 * x - 4.17, 1.19 * sin(Pi * n * x) * phase};
        };
        double ratio = cos(2 * Pi * f * time);
        for (int side : {-1, 1}) {
            Desk::panel(g, {side * 4.27, 0}, .2, 1.17, .06, Ink);
            for (int i = 0; i < 192; i += 2)
                g.Line(point(i / 192., side), point((i + 1) / 192., side), Fog, 3);
        }
        g.Line({-4.17, 0}, {4.17, 0}, Fog);
        for (int i = 0; i < 192; i++)
            g.Line(point(i / 192., ratio), point((i + 1) / 192., ratio), Teal, 5);
        for (int j = 0; j <= int(n); j++)
            g.Sphere(point(j / n, 0), .087, Rust);
        auto marker = point(probe, ratio);
        Desk::dash(g, {marker.x, -1.31}, {marker.x, 1.32}, Ink);
        g.Sphere(marker, .115, Gold);
        if (explain) {
            Desk::label(g, {0, 1.64},
                        "Dây 1 m     •     Bước sóng " + Desk::number(2. / n, 3) + " m     •     " +
                            Desk::number(n + 1, 0) + " nút",
                        Teal);
            Desk::label(g, {0, -1.63},
                        "Biên độ tại đầu đo   " + Desk::number(100 * std::abs(sin(Pi * n * probe)), 1) +
                            "% biên độ bụng",
                        Ink);
        }
    }
};
}

namespace {
struct StandingWave final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Một sợi dây cố định hai đầu có ba bụng sóng.",
                                           "Kể cả hai đầu, có bao nhiêu nút?",
                                           {"4", "3", "6"},
                                           0,
                                           "Mỗi bụng nằm giữa hai nút, các bụng liền nhau có chung một nút."};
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

    StandingWave() {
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
RegisterSimulation(StandingWave, Physics, 11, "Sóng dừng hai đầu cố định");
