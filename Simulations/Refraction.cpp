#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    double incidence = 48, index = 1.5;
    bool reverse = false, visible = true;
    int medium = 1;
    double phase = 0;
    void Controls(UI& ui) override {
        ui.Slider(Tr("I", "Góc tới (°)"), incidence, 0, 89, .5);
        constexpr std::array choices{Tr("Water", "Nước"), Tr("Glass", "Thủy tinh"), Tr("Gem", "Kim cương"),
                                     Tr("Other", "Tùy chỉnh")};
        if (ui.Choice(Tr("Material", "Vật liệu"), medium, choices) && medium < 3)
            index = std::array{1.333, 1.5, 2.417}[medium];
        ui.Toggle(Tr("Reverse", "Đi ra không khí"), reverse);
        if (ui.Slider(Tr("Index", "Chiết suất"), index, 1.01, 2.5, .001))
            medium = 3;
        ui.Toggle(Tr("Answer", "Hiện tia ló"), visible);
        if (ui.Button(Tr("Critical", "Đúng góc giới hạn"))) {
            reverse = true;
            incidence = std::asin(1 / index) * 180 / Pi;
        }
        if (visible) {
            double p = std::sin(incidence * Pi / 180) * (reverse ? index : 1 / index);
            if (p <= 1 + 1.e-10)
                ui.Readout(Tr("Angle", "Góc khúc xạ"), std::asin(std::min(1., p)) * 180 / Pi, "°", 2);
            if (reverse)
                ui.Readout(Tr("Limit", "Góc giới hạn"), std::asin(1 / index) * 180 / Pi, "°", 2);
        }
    }
    void Update(double dt) override {
        phase = std::fmod(phase + .53 * dt, 1.);
    }
    void Draw(Graphics& g) const override {
        using namespace Desk;
        double a = incidence * pi / 180;
        double p = std::sin(a) * (reverse ? index : 1 / index);
        bool total = p > 1 + 1e-10;
        double b = std::asin(std::min(1., p));
        box(g, {0, reverse ? .895 : -.895}, 9.6, 1.79, {207, 231, 245});
        g.Line({-4.8, 0}, {4.8, 0}, Slate, 3);
        dash(g, {0, -1.77}, {0, 1.77}, Slate);
        auto endpoint = [](double angle, int side) {
            double radius = std::min(2.61, 1.61 / std::max(.01, std::cos(angle)));
            return Point{radius * std::sin(angle), side * radius * std::cos(angle)};
        };
        Point source = endpoint(-a, 1), through = endpoint(b, -1), bounce = endpoint(a, 1);
        g.Arrow(source, {}, Fire);
        label(g, {-3.7, 1.31}, reverse ? "n = " + number(index, 3) : "Không khí", Navy);
        label(g, {-3.7, -1.31}, reverse ? "Không khí" : "n = " + number(index, 3), Navy);
        label(g, {-3.68, .68}, "i = " + number(incidence, 2) + "°", Fire);
        label(g, {0, 2.17}, "Góc đo từ pháp tuyến • mặt phân cách nằm ngang", Slate);
        if (!visible) {
            label(g, {0, -2.1}, "Tia ló có đi qua mặt phân cách không?", Navy);
            return;
        }
        if (a > .001)
            ellipse(g, {}, .75, .75, Fire, pi / 2, pi / 2 + a);
        if (total)
            g.Arrow({}, bounce, Plum);
        else {
            if (a > .01)
                g.Line({}, bounce, Plum, 2);
            g.Arrow({}, through, Sea);
            if (b > .001)
                ellipse(g, {}, .65, .65, Sea, 1.5 * pi, 1.5 * pi + b);
            label(g, {3.61, -1.22}, "r = " + number(b * 180 / pi, 2) + "°", Sea);
        }
        if (reverse)
            label(g, {3.55, 1.25}, "Giới hạn  " + number(std::asin(1 / index) * 180 / pi, 2) + "°", Plum);
        g.Sphere(phase < .5 ? source * (1 - 2 * phase) : (total ? bounce : through) * (2 * phase - 1), .059,
                 Sun);
        label(g, {0, -2.12},
              total                      ? "Phản xạ toàn phần • không có tia truyền qua"
              : std::abs(1 - p) < 1.e-10 ? "Tia khúc xạ sát mặt phân cách"
              : incidence == 0           ? "Tới vuông góc • tia đi thẳng"
              : reverse                  ? "Tia khúc xạ lệch xa pháp tuyến"
                                         : "Tia khúc xạ lệch về pháp tuyến",
              Sea);
    }
};
}
namespace {
struct Refraction final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {
        "Nhìn xiên từ không khí vào bể nước thấy đáy có vẻ nông.",
        "Tia đi từ nước ra không khí lệch thế nào khi khúc xạ?",
        {"Xa pháp tuyến hơn", "Gần pháp tuyến hơn", "Luôn trùng pháp tuyến"},
        0,
        "Khi chiết suất giảm, góc khúc xạ lớn hơn góc tới khác 0."};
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

    Refraction() {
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
RegisterSimulation(Refraction, Physics, 9, "Khúc xạ ánh sáng");
