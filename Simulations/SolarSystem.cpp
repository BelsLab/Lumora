#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};
    double days = 25;
    double planet = 3;

    double time = 0;
    bool explain = true;
    void Controls(UI& ui) override {
        ui.Slider(Tr("days", "Ngày mỗi giây"), days, 0, 800, 5);
        ui.Slider(Tr("planet", "Hành tinh thứ"), planet, 1, 8, 1);
        ui.Toggle(Tr("Explain", "Giải thích"), explain);
        if (ui.Button(Tr("Reset", "Làm lại")))
            *this = {};
    }
    void Update(double dt) override {
        time += dt;
    }

    static void Ring(Graphics& g, Vec3 c, double r, Color tint, double ellipse = 1) {
        std::array<Vec3, 97> points{};
        for (int i = 0; i <= 96; i++) {
            double a = Pi * i / 48;
            points[i] = c + Vec3{r * cos(a), r * ellipse * sin(a)};
        }
        g.Polyline(points, tint, 2);
    }

    void Draw(Graphics& g) const override {
        g.Caption({0, 2.12}, explain ? Tr("Hint", "Chu kỳ quỹ đạo • khoảng cách không theo tỉ lệ")
                                     : Tr("Question", "Hành tinh nào quay một vòng nhanh nhất?"));
        if (explain)
            g.Caption({0, -2.12}, Tr("Answer", "Sao Thủy có chu kỳ ngắn nhất"), Teal);

        constexpr double year[] = {88, 224.7, 365.26, 687, 4333, 10759, 30687, 60190};
        constexpr Label names[] = {Tr("Me", "Thủy"),        Tr("Ve", "Kim"),      Tr("Ea", "Trái Đất"),
                                   Tr("Ma", "Hỏa"),         Tr("Ju", "Mộc"),      Tr("Sa", "Thổ"),
                                   Tr("Ur", "Thiên Vương"), Tr("Ne", "Hải Vương")};
        Vec3 sun{-1.6, 0};
        g.Sphere(sun, .205, Gold);
        for (int i = 0; i < 8; i++) {
            double r = .39 + i * .19, angle = 2 * Pi * time * days / year[i] + i;
            Ring(g, sun, r, Fog);
            Vec3 p = sun + Vec3{r * cos(angle), r * sin(angle)};
            g.Sphere(p, i == 4 ? .119 : .077, i == int(planet) - 1 ? Rust : Blue);
            if (i == int(planet) - 1) {
                Ring(g, p, .16, Teal);
                g.Caption({2, .52}, names[i]);
                if (explain)
                    g.Number({2, -.25}, year[i], "ngày", 2);
            }
        }
    }
};
}

namespace {
struct SolarSystem final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"So sánh một năm trên Sao Thủy và Trái Đất.",
                                           "Hành tinh nào hoàn thành quỹ đạo sớm hơn?",
                                           {"Cùng lúc", "Trái Đất", "Sao Thủy"},
                                           2,
                                           "Quỹ đạo gần Mặt Trời hơn có chu kỳ ngắn hơn."};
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

    SolarSystem() {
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
RegisterSimulation(SolarSystem, Physics, 6, "Hệ Mặt Trời");
