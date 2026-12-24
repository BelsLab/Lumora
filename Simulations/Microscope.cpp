#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    int lens = 1, eyepiece = 0;
    double focus = 0, x = 0, y = 0;
    bool names = true;
    int power() const {
        return std::array{4, 10, 40}[lens] * (eyepiece ? 15 : 10);
    }
    void Controls(UI& ui) override {
        constexpr std::array objectives{Tr("Obj4", "4×"), Tr("Obj10", "10×"), Tr("Obj40", "40×")};
        constexpr std::array ocular{Tr("Eye10", "10×"), Tr("Eye15", "15×")};
        ui.Choice(Tr("Objective", "Vật kính"), lens, objectives);
        ui.Choice(Tr("Ocular", "Thị kính"), eyepiece, ocular);
        ui.Slider(Tr("Sharpness", "Chỉnh nét"), focus, -1, 1, .02);
        ui.Slider(Tr("X", "Dịch tiêu bản ngang"), x, -1, 1, .01);
        ui.Slider(Tr("Y", "Dịch tiêu bản dọc"), y, -1, 1, .01);
        ui.Toggle(Tr("Text", "Chú thích"), names);
        if (ui.Button(Tr("Reset", "Về tâm và lấy nét"))) {
            x = 0;
            y = 0;
            focus = 0;
        }
        ui.Readout(Tr("Power", "Độ phóng đại"), power(), "×", 0);
    }
    void Draw(Graphics& g) const override {
        using namespace Desk;
        Point center{-1.91, .05};
        g.Sphere(center, 1.99, Navy);
        g.Sphere(center, 1.87, Color{222, 235, 204});
        double unit = .49 * power() / 100.;
        double blur = std::abs(focus);
        Color wall = blend(Sea, {222, 235, 204}, std::min(1., blur * 1.1));
        auto clipped = [&](Point a, Point b) {
            Point delta = b - a;
            Point t = a - center;
            double aa = dot(delta, delta), bb = dot(t, delta);
            double discriminant = bb * bb - aa * (dot(t, t) - 3.32);
            if (discriminant <= 0)
                return;
            double t0 = std::max(0., (-bb - std::sqrt(discriminant)) / aa);
            double t1 = std::min(1., (-bb + std::sqrt(discriminant)) / aa);
            if (t0 < t1)
                g.Line(a + delta * t0, a + delta * t1, wall, 1.6 + 2 * blur);
        };
        for (int i = -16; i <= 16; i++)
            for (int j = -8; j <= 8; j++) {
                Point site = center + Point{2 * j + (i % 2) * .77 - x, i * .78 - y} * unit;
                Point d{unit, .39 * unit};
                if (length(site - center) > 1.88 + length(d))
                    continue;
                clipped(site - d, site + Point{d.x, -d.y});
                clipped(site - d, site + Point{-d.x, d.y});
                Point nucleus = site + Point{.33 * unit, .07 * unit};
                if (length(nucleus - center) + unit * .105 < 1.81)
                    g.Sphere(nucleus, unit * .105, blend(Plum, {222, 235, 204}, blur));
            }
        label(g, {2.27, 1.54}, "Biểu bì vảy hành • mô hình", Navy);
        if (names) {
            label(g, {2.27, .92}, "Độ phóng đại    " + number(power(), 0) + "×", Sea);
            label(g, {2.27, .29}, blur > .19 ? "Đang lệch nét" : "Gần mặt phẳng nét",
                  blur > .19 ? Fire : Sea);
            label(g, {2.27, -.39}, "Tím • nhân tế bào", Plum);
            label(g, {2.27, -.94}, "Lục • thành tế bào", Sea);
        }
        label(g, {2.27, -1.68}, "Tăng độ phóng đại, trường nhìn hẹp lại", Slate);
    }
};
}
namespace {
struct Microscope final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Thị kính 10 lần, chuyển vật kính từ 10 sang 40 lần.",
                                           "Độ phóng đại toàn phần mới là bao nhiêu?",
                                           {"50 lần", "400 lần", "40 lần"},
                                           1,
                                           "Nhân độ phóng đại của thị kính với độ phóng đại vật kính."};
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

    Microscope() {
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
RegisterSimulation(Microscope, Biology, 6, "Kính hiển vi");
