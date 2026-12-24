#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 123, 122}, Coral{199, 66, 48}, Mist{199, 216, 228}, Violet{111, 73, 180};
constexpr double Tau = 2 * std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Orbit, {}, 8};

    int orbital = 1;
    double cut = 1, rotation = .2;
    bool spin = false, plane = true;
    using Cloud = std::array<Vec3, 1400>;

    static Cloud sample(int orbital) {
        Cloud cloud{};
        unsigned seed = 4371;
        auto uniform = [&]() {
            seed = 1664525u * seed + 1013904223u;
            return (double(seed) + .5) / 4294967296.;
        };
        for (auto& p : cloud) {
            double r = 0;
            for (int j = 0; j < (orbital ? 5 : 3); j++)
                r -= std::log(uniform());
            double c = 2 * uniform() - 1, phi = Tau * uniform();
            if (orbital)
                c = std::cbrt(c);
            double s = std::sqrt(1 - c * c);
            Vec3 q{c, s * cos(phi), s * sin(phi)};
            if (orbital == 2)
                std::swap(q.x, q.y);
            if (orbital == 3)
                std::swap(q.x, q.z);
            p = q * (r * (orbital ? .194 : .252));
        }
        return cloud;
    }

    void Controls(UI& u) override {
        constexpr std::array names{Tr("S", "1s"), Tr("X", "2px"), Tr("Y", "2py"), Tr("Z", "2pz")};
        u.Choice(Tr("Type", "AO"), orbital, names);
        u.Slider(Tr("Slice", "Mặt cắt z"), cut, -1, 1, .05);
        u.Toggle(Tr("Plane", "Mặt nút"), plane);
        u.Toggle(Tr("Spin", "Xoay mô hình"), spin);
    }
    void Update(double dt) override {
        if (spin)
            rotation = std::remainder(rotation + .42 * dt, Tau);
    }

    void Draw(Graphics& g) const override {
        auto turn = [&](Vec3 p) {
            return Vec3{p.x * cos(rotation) + p.z * sin(rotation), p.y,
                        p.z * cos(rotation) - p.x * sin(rotation)};
        };
        if (plane && orbital) {
            auto node = [&](double a, double b) {
                return turn(orbital == 1 ? Vec3{0, a, b} : orbital == 2 ? Vec3{a, 0, b} : Vec3{a, b, 0});
            };
            for (int i = -5; i <= 5; i++) {
                g.Line(node(i * .3, -1.5), node(i * .3, 1.5), Mist, 1);
                g.Line(node(-1.5, i * .3), node(1.5, i * .3), Mist, 1);
            }
        }
        static const std::array<Cloud, 4> clouds{sample(0), sample(1), sample(2), sample(3)};
        for (auto p : clouds[orbital]) {
            if (p.z > 2 * cut || p.x * p.x + p.y * p.y + p.z * p.z > 4)
                continue;
            double phase = orbital == 1 ? p.x : orbital == 2 ? p.y : p.z;
            g.Sphere(turn(p), .019, !orbital || phase > 0 ? Blue : Coral);
        }
        g.Sphere({}, .065, Gold);
        g.Caption({0, 2.27},
                  orbital ? Tr("Sign", "Hai màu • hai dấu của hàm sóng") : Tr("One", "1s • đối xứng cầu"));
        g.Caption({0, -2.24}, Tr("Sample", "Mẫu xác suất • tự đổi tỉ lệ theo AO"));
    }
};
}
namespace {
struct AtomicOrbitals final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Quan sát hai thùy ở orbital p.",
                                           "Mặt phẳng giữa hai thùy biểu diễn điều gì?",
                                           {"Quỹ đạo electron", "Nút xác suất", "Bề mặt hạt nhân"},
                                           1,
                                           "Ở mặt nút, mật độ xác suất bằng 0 trong mô hình orbital p."};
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

    AtomicOrbitals() {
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
RegisterSimulation(AtomicOrbitals, Chemistry, 10, "Orbital của hydrogen");
