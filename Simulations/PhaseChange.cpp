#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    double heat = 470, mass = 1;
    bool running = false;
    double Temperature(double q) const {
        if (q < 42)
            return -20 + q / 2.1;
        if (q <= 376)
            return 0;
        if (q <= 794)
            return (q - 376) / 4.18;
        if (q <= 3054)
            return 100;
        return 100 + (q - 3054) / 2.;
    }
    void Controls(UI& ui) override {
        if (ui.Slider(Tr("Q", "Cấp nhiệt (kJ)"), heat, 0, 3154 * mass, 1))
            running = false;
        if (ui.Slider(Tr("M", "Nước (kg)"), mass, 1, 2, .1))
            heat = 0;
        heat = std::min(3154. * mass, heat);
        ui.Toggle(Tr("Heat", "Đun"), running);
        if (ui.Button(Tr("Fusion", "Đang nóng chảy"))) {
            heat = mass * 209;
            running = false;
        }
        if (ui.Button(Tr("Boiling", "Đang sôi"))) {
            heat = mass * 1924;
            running = false;
        }
        if (ui.Button(Tr("Restart", "Đun lại"))) {
            heat = 0;
            running = true;
        }
    }
    void Update(double dt) override {
        if (running)
            heat = std::min(3154. * mass, heat + dt * 260);
        if (heat >= 3154 * mass)
            running = false;
    }
    void Draw(Graphics& g) const override {
        double q = std::min(3154., heat / mass);
        auto at = [&](double h) { return Vec3{-1.05 + 4.82 * h / 3154., -.98 + .014 * Temperature(h)}; };
        constexpr double edges[] = {0, 42, 376, 794, 3054, 3154};
        for (int i = 0; i < 5; i++)
            g.Line(at(edges[i]), at(edges[i + 1]), i % 2 ? Rust : Teal, 4);
        g.Line({-1.05, -1.43}, {3.9, -1.43}, Ink);
        g.Line({-1.05, -1.43}, {-1.05, 1.4}, Ink);
        g.Sphere(at(q), .094, Gold);
        g.Number({1.36, -1.78}, q * mass, "kJ", 1);
        g.Number({-2.76, 1.45}, Temperature(q), "°C", 1);
        g.Caption({0, 2.02}, Tr("Curve", "Nước ở 1 atm • nhiệt độ theo nhiệt lượng"));
        double liquid = std::clamp((q - 42) / 334., 0., 1.);
        double gas = std::clamp((q - 794) / 2260., 0., 1.);
        for (int j = 0; j < 50; j++) {
            Vec3 p{-3.85 + .24 * (j % 10), -1.09 + .29 * (j / 10)};
            if (j + .5 < gas * 50)
                p.y += .95;
            g.Sphere(p, .093, j + .5 < gas * 50 ? Rust : j + .5 < liquid * 50 ? Blue : Purple);
        }
        g.Caption({-2.89, -1.64}, Tr("Count", "Tím rắn • lam lỏng • đỏ hơi"));
        g.Caption({0, -2.23}, Tr("Note", "Đoạn nằm ngang • hai pha cùng tồn tại"));
    }
};
}

namespace {
struct PhaseChange final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {
        "Nước đá tinh khiết đang tan ở 1 atm.",
        "Tiếp tục cấp nhiệt khi vẫn còn cả hai pha, điều gì tăng?",
        {"Khối lượng toàn hệ kín", "Khối lượng nước lỏng", "Nhiệt độ hỗn hợp"},
        1,
        "Nhiệt nhận được dùng cho quá trình chuyển pha."};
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

    PhaseChange() {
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
RegisterSimulation(PhaseChange, Chemistry, 6, "Chuyển thể của nước");
