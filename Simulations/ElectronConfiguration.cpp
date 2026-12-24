#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};
    double z = 11;

    double time = 0;
    bool explain = true;
    void Controls(UI& ui) override {
        ui.Slider(Tr("z", "Số hiệu Z"), z, 1, 18, 1);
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
        g.Caption({0, 2.12}, explain ? Tr("Hint", "Nguyên tử trung hòa • sơ đồ lớp, không phải quỹ đạo")
                                     : Tr("Question", "Z quyết định số electron thế nào?"));
        if (explain)
            g.Caption({0, -2.12}, Tr("Answer", "Xuống chu kỳ mới, electron bắt đầu vào lớp mới"), Teal);

        constexpr const char* symbols[] = {"",   "H",  "He", "Li", "Be", "B", "C", "N",  "O", "F",
                                           "Ne", "Na", "Mg", "Al", "Si", "P", "S", "Cl", "Ar"};
        int count = int(z), period = count <= 2 ? 1 : count <= 10 ? 2 : 3, last = 0;
        Vec3 center{-1.97, 0};
        g.Sphere(center, .285, Rust);
        g.Caption(center, Tr(symbols[count], symbols[count]), White);
        for (int i = 0; i < period; i++) {
            int total = std::min(i == 0 ? 2 : 8, count);
            count -= total;
            last = total;
            double radius = .55 + i * .54;
            Ring(g, center, radius, Fog);
            for (int j = 0; j < total; j++) {
                double a = 2 * Pi * j / total + .3 * i;
                g.Sphere(center + Vec3{cos(a), sin(a)} * radius, .092, i == period - 1 ? Teal : Blue);
            }
        }
        for (int i = 1; i <= 18; i++) {
            int row = i <= 2 ? 0 : i <= 10 ? 1 : 2, column = i <= 2 ? (i - 1) * 7 : (i - 3) % 8;
            Vec3 p{.48 + .445 * column, 1.24 - row * .44};
            g.Box(p, {.4, .39, .08}, i == int(z) ? Teal : Fog);
            g.Caption(p, Tr(symbols[i], symbols[i]), i == int(z) ? White : Ink);
        }
        if (explain) {
            g.Caption({2, -.39}, Tr("Shells", "Số lớp • electron lớp ngoài"));
            g.Number({1.38, -.86}, period, "", 0);
            g.Number({2.55, -.86}, last, "", 0);
            std::string config;
            int available = int(z);
            for (auto sub : {"1s", "2s", "2p", "3s", "3p"}) {
                if (available <= 0)
                    break;
                int amount = std::min(available, sub[1] == 's' ? 2 : 6);
                config += std::string(sub) + std::to_string(amount) + " ";
                available -= amount;
            }
            g.Caption({2, -1.46}, Tr(config, config), Purple);
        }
    }
};
}

namespace {
struct ElectronConfiguration final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Nguyên tử Na trung hòa có 11 electron.",
                                           "Electron cuối cùng điền vào phân lớp nào ở trạng thái cơ bản?",
                                           {"3p", "2p", "3s"},
                                           2,
                                           "Phân lớp 2p đã đủ sáu electron khi tổng số electron là mười."};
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

    ElectronConfiguration() {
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
RegisterSimulation(ElectronConfiguration, Chemistry, 10, "Cấu hình electron");
