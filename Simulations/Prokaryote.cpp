#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};
    double feature = 2;
    double zoom = 1;

    double time = 0;
    bool explain = true;
    void Controls(UI& ui) override {
        ui.Slider(Tr("feature", "Bộ phận"), feature, 1, 4, 1);
        ui.Slider(Tr("zoom", "Phóng đại"), zoom, 0.7, 1.1, 0.05);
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
        g.Caption({0, 2.12}, explain ? Tr("Hint", "Tế bào nhân sơ • lát cắt giản lược")
                                     : Tr("Question", "Đường chỉ đang đánh dấu cấu trúc nào?"));
        if (explain)
            g.Caption({0, -2.12}, Tr("Answer", ""), Teal);

        Vec3 c{-1.48, 0};
        auto p = [&](double x, double y) { return c + Vec3{x, y} * zoom; };
        auto tint = [&](int part, Color normal) { return int(feature) == part ? Rust : normal; };
        constexpr Label names[] = {Tr("Part0", "Màng sinh chất"), Tr("Part1", "Vùng nhân"),
                                   Tr("Part2", "Ribosome"), Tr("Part3", "Tế bào chất")};
        constexpr Label functions[] = {
            Tr("Note0", "Ngăn cách với môi trường"), Tr("Note1", "DNA không có màng nhân bao quanh"),
            Tr("Note2", "Tổng hợp protein"), Tr("Note3", "Không có bào quan có màng điển hình")};
        Vec3 targets[] = {p(-2, 0), p(-1, 0), p(.7, .94), p(.55, 0)};

        Ring(g, c, 2 * zoom, tint(1, Teal), .72);
        Ring(g, c, 1.95 * zoom, tint(1, Teal), .72);

        for (int i = 0; i < 150; i++) {
            auto dna = [&](double a) { return p(-.69 + .69 * sin(a), .55 * sin(3 * a + .2)); };
            g.Line(dna(i * .043), dna((i + 1) * .043), tint(2, Purple), 3);
        }
        for (int i = 0; i < 34; i++)
            g.Sphere(p(1.6 * sin(i * 6.84) * cos(i), 1.12 * sin(i)), .045, tint(3, Blue));
        targets[2] = p(1.6 * sin(6.84) * cos(1.), 1.12 * sin(1.));

        g.Line(targets[int(feature) - 1], {1.1, .49}, Ink);
        if (explain) {
            g.Caption({2.53, .49}, names[int(feature) - 1], Rust);
            g.Caption({0, -1.78}, functions[int(feature) - 1], Teal);
        }
    }
};
}

namespace {
struct Prokaryote final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {
        "Xem sơ đồ một vi khuẩn điển hình.",
        "DNA chính nằm ở đâu?",
        {"Vùng nhân không có màng bao", "Trong lục lạp", "Trong nhân có màng kép"},
        0,
        "Tế bào nhân sơ không có màng nhân."};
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

    Prokaryote() {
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
RegisterSimulation(Prokaryote, Biology, 10, "Tế bào nhân sơ");
