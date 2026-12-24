#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};
    double bpm = 75;
    double speed = 0.3;

    double time = 0;
    bool explain = true;
    void Controls(UI& ui) override {
        ui.Slider(Tr("bpm", "Nhịp mỗi phút"), bpm, 45, 120, 1);
        ui.Slider(Tr("speed", "Tốc độ xem"), speed, 0.1, 1, 0.1);
        ui.Toggle(Tr("Explain", "Giải thích"), explain);
        if (ui.Button(Tr("Reset", "Làm lại")))
            *this = {};
    }
    void Update(double dt) override {
        time += dt;
    }

    void Draw(Graphics& g) const override {
        g.Caption({0, 2.12}, explain ? Tr("Hint", "NP, TP, NT, TT • nhĩ và thất hai bên")
                                     : Tr("Question", "Máu từ phổi trở về ngăn tim nào?"));
        if (explain)
            g.Caption({0, -2.12}, Tr("Answer", "Đỏ giàu oxygen • xanh nghèo oxygen • thời gian minh họa"),
                      Teal);

        constexpr Vec3 route[] = {{-3.43, 0}, {-1.41, 0}, {-.74, -1}, {1.43, -1}, {3.44, 0},
                                  {1.43, 0},  {.74, 1},   {-1.41, 1}, {-3.43, 0}};
        double t = time * bpm * speed / 60;
        for (int j = 0; j < 8; j++) {
            Vec3 a = route[j], d = route[j + 1] - a;
            g.Arrow(a, a + d * .84, j < 4 ? Blue : Rust);
            g.Sphere(a + d * fmod(t, 1.), .089, j < 4 ? Blue : Rust);
        }
        for (int j : {1, 2, 5, 6}) {
            Vec3 p = route[j];
            g.Sphere(p, .34 + .045 * cos(2 * Pi * t + (j % 2) * Pi), j < 4 ? Blue : Rust);
            constexpr Label chambers[] = {Tr("RA", "NP"), Tr("RV", "TP"), Tr("LA", "NT"), Tr("LV", "TT")};
            if (explain)
                g.Caption(p, chambers[j < 4 ? j - 1 : j - 3], White);
        }
        g.Caption({-3.43, .61}, Tr("Body", "Cơ thể"));
        g.Caption({3.44, .61}, Tr("Lung", "Phổi"));
    }
};
}

namespace {
struct Circulation final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Máu từ tâm thất phải đi theo mạch nào trước tiên?",
                                           "Xác định đường đi tới phổi.",
                                           {"Động mạch phổi", "Động mạch chủ", "Tĩnh mạch phổi"},
                                           0,
                                           "Động mạch được gọi tên theo chiều máu đi ra khỏi tim."};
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

    Circulation() {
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
RegisterSimulation(Circulation, Biology, 8, "Tim và tuần hoàn máu");
