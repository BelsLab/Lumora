#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Orbit, {}, 8};
    double angle = 20;
    double scale = 1;

    double time = 0;
    bool explain = true;
    void Controls(UI& ui) override {
        ui.Slider(Tr("angle", "Góc xoay (°)"), angle, 0, 360, 1);
        ui.Slider(Tr("scale", "Bán kính"), scale, 0.5, 1.5, 0.05);
        ui.Toggle(Tr("Explain", "Giải thích"), explain);
        if (ui.Button(Tr("Reset", "Làm lại")))
            *this = {};
    }
    void Update(double dt) override {
        time += dt;
    }

    void Draw(Graphics& g) const override {
        g.Caption({0, 2.12}, explain ? Tr("Hint", "Experiment • mô hình quy ước")
                                     : Tr("Question", "Có thực sự ba liên kết ngắn, ba liên kết dài?"));
        if (explain)
            g.Caption({0, -2.12}, Tr("Answer", "Công thức Kekulé • sáu liên kết C–C tương đương"), Teal);

        constexpr std::array<Vec3, 12> atoms{{{1.05, 0.0, 0},
                                              {0.525, 0.9093, 0},
                                              {-0.525, 0.9093, 0},
                                              {-1.05, 0.0, 0},
                                              {-0.525, -0.9093, 0},
                                              {0.525, -0.9093, 0},
                                              {1.91, 0.0, 0},
                                              {0.955, 1.6541, 0},
                                              {-0.955, 1.6541, 0},
                                              {-1.91, 0.0, 0},
                                              {-0.955, -1.6541, 0},
                                              {0.955, -1.6541, 0}}};
        constexpr Text elements = "CCCCCCHHHHHH";
        auto world = [&](Vec3 p) {
            double a = angle * Pi / 180;
            return Vec3{p.x * cos(a) + p.z * sin(a), p.y, p.z * cos(a) - p.x * sin(a)};
        };
        auto Bond = [&](int i, int j, double shift) {
            auto edge = atoms[j] - atoms[i];
            double r = hypot(edge.x, edge.y);
            Vec3 offset = r > 0 ? Vec3{-edge.y, edge.x} * (shift / r) : Vec3{shift, 0};
            g.Cylinder(world(atoms[i] + offset), world(atoms[j] + offset), .043, Ink);
        };
        Bond(0, 1, 0.00);
        Bond(1, 2, -0.07);
        Bond(1, 2, 0.07);
        Bond(2, 3, 0.00);
        Bond(3, 4, -0.07);
        Bond(3, 4, 0.07);
        Bond(4, 5, 0.00);
        Bond(5, 0, -0.07);
        Bond(5, 0, 0.07);
        Bond(0, 6, 0.00);
        Bond(1, 7, 0.00);
        Bond(2, 8, 0.00);
        Bond(3, 9, 0.00);
        Bond(4, 10, 0.00);
        Bond(5, 11, 0.00);
        for (size_t i = 0; i < atoms.size(); i++) {
            char c = elements[i];
            Color color = c == 'C'   ? Ink
                          : c == 'H' ? Fog
                          : c == 'N' ? Blue
                          : c == 'O' ? Rust
                          : c == 'M' ? Purple
                                     : Teal;
            Vec3 p = world(atoms[i]);
            g.Sphere(p, (c == 'H' ? .156 : .287) * scale, color);
            if (explain && c != 'H') {
                auto text = elements.substr(i, 1);
                g.Caption(p, Tr(text, text), White);
            }
        }
    }
};
}

namespace {
struct Benzene final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {
        "So sánh sáu liên kết C với C trong vòng benzene.",
        "Điều gì đúng về độ dài liên kết?",
        {"Mỗi liên kết dài khác nhau", "Ba ngắn xen ba dài", "Cả sáu bằng nhau"},
        2,
        "Electron pi phân bố trên toàn vòng, các liên kết tương đương."};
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

    Benzene() {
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
RegisterSimulation(Benzene, Chemistry, 11, "Benzene");
