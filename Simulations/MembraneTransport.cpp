#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 123, 122}, Coral{199, 66, 48}, Mist{199, 216, 228}, Violet{111, 73, 180};
constexpr double Tau = 2 * std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    int mode = 0;
    double elapsed = 0, rate = 1;
    bool atp = true;

    void Controls(UI& u) override {
        constexpr std::array options{Tr("Passive", "Khuếch tán"), Tr("Water", "Thẩm thấu"),
                                     Tr("Pump", "Bơm chủ động")};
        if (u.Choice(Tr("Mode", "Kiểu"), mode, options))
            elapsed = 0;
        u.Slider(Tr("Rate", "Tốc độ xem"), rate, .25, 2, .25);
        if (u.Button(Tr("Again", "Làm lại")))
            elapsed = 0;
        if (mode == 2)
            u.Toggle(Tr("Fuel", "Có ATP"), atp);
    }

    void Update(double dt) override {
        if (mode != 2 || atp)
            elapsed += rate * dt;
    }

    void Draw(Graphics& g) const override {
        bool water = mode == 1, pump = mode == 2;
        int transfers = pump ? 8 : 12;
        double clock = std::min(double(transfers), elapsed * 1.4);
        int moved = std::min(transfers, int(clock + .5));
        int start = water ? 24 : 36;
        int left = start + (pump ? moved : -moved);
        double delta = water ? .035 * clock : 0;
        for (double s : {-1., 1.}) {
            double h = 2.62 + s * delta;
            g.Box({s * 1.88, -1.31 + h / 2}, {3.72, h, .03}, {224, 243, 252});
            g.Line({s * .16, -1.31 + h}, {s * 3.74, -1.31 + h}, Blue);
            g.Number({s * 2.2, -1.72}, s < 0 ? left : 48 - left, water ? "H2O" : "", 0);
        }
        for (int j = -8; j <= 8; j++) {
            if (std::abs(j) < 2)
                continue;
            double y = j * .2;
            for (double s : {-1., 1.}) {
                for (double h : {-.035, .035})
                    g.Line({s * .24, y + h}, {s * .03, y + h + .025}, Gold, 3);
                g.Sphere({s * .29, y}, .088, Teal);
            }
        }
        for (double s : {-1., 1.}) {
            g.Box({0, s * .264}, {.92, .25, .24}, Violet);
            for (double end : {-1., 1.})
                g.Sphere({end * .45, s * .264}, .123, Violet);
        }
        auto site = [&](int index, double side) {
            double x = .68 + .395 * (index % 8) + .06 * cos(elapsed + index);
            double y = -1.31 + (2.62 + delta * side) * (.11 + .78 * std::fmod(index * .3198, 1.) +
                                                        .068 * sin(2 * elapsed + index * 3));
            return Vec3{side * x, y};
        };
        for (int i = 0; i < 48; i++) {
            double side = i < start ? -1 : 1;
            Vec3 p = site(i < start ? i : i - start, side);
            int order = pump ? i - start : start - 1 - i;
            if (order >= 0 && order < transfers) {
                double t = std::clamp(clock - order, 0., 1.);
                Vec3 a{side * .61, 0}, b{-side * .61, 0},
                    dest = site((pump ? start : 48 - start) + order, -side);
                if (t < .25)
                    p = p + (a - p) * (4 * t);
                else if (t < .75)
                    p = a + (b - a) * (2 * t - .5);
                else
                    p = b + (dest - b) * (4 * t - 3);
            }
            g.Sphere(p, .073, water ? Blue : Teal);
        }
        if (water)
            for (int i = 0; i < 16; i++)
                g.Box({.9 + .72 * (i % 4), -.88 + .48 * (i / 4)}, {.155, .155, .15}, Coral);
        g.Caption({0, 2.08}, water  ? Tr("Osmosis", "Nước đi về phía có nhiều chất tan hơn")
                             : pump ? (atp ? Tr("Active", "ATP • bơm ngược chiều nồng độ")
                                           : Tr("Stop", "Thiếu ATP • bơm dừng"))
                                    : Tr("Net", "Khuếch tán qua kênh • dòng thuần"));
        g.Caption({0, -2.24},
                  water ? Tr("Solute", "Đỏ • chất tan bị giữ lại") : Tr("Count", "Số hạt hai bên màng"));
    }
};
}
namespace {
struct MembraneTransport final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Phân tử đi qua protein từ nơi đậm đặc sang nơi loãng.",
                                           "Không tiêu ATP trực tiếp, đây có thể là cơ chế nào?",
                                           {"Nhập bào", "Bơm chủ động sơ cấp", "Khuếch tán được hỗ trợ"},
                                           2,
                                           "Chất đi xuôi gradient nhờ protein màng."};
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

    MembraneTransport() {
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
RegisterSimulation(MembraneTransport, Biology, 10, "Vận chuyển qua màng sinh chất");
