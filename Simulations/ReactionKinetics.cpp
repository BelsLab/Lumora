#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 123, 122}, Coral{199, 66, 48}, Mist{199, 216, 228}, Violet{111, 73, 180};
constexpr double Tau = 2 * std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    double temp = 298, initial = 1, time = 0;
    bool catalyst = false;

    double rate() const {
        return 1.55e6 * std::exp(-(catalyst ? 37000. : 40000.) / (8.314 * temp));
    }
    double remaining(double t) const {
        return initial * std::exp(-rate() * t);
    }

    void Controls(UI& u) override {
        bool reset = u.Slider(Tr("T", "Nhiệt độ (K)"), temp, 280, 330, 1);
        reset |= u.Slider(Tr("C", "A ban đầu (mol/L)"), initial, .2, 2, .1);
        reset |= u.Toggle(Tr("Catalyst", "Xúc tác"), catalyst);
        if (reset || u.Button(Tr("Restart", "Làm lại")))
            time = 0;
        u.Slider(Tr("Time", "Thời gian (s)"), time, 0, 20, .1);
        u.Readout(Tr("Barrier", "Năng lượng hoạt hóa"), catalyst ? 37 : 40, "kJ/mol", 0);
        u.Readout(Tr("K", "Hằng số tốc độ"), rate(), "1/s", 3);
        u.Readout(Tr("Rate", "Tốc độ"), rate() * remaining(time), "mol/L/s", 3);
        u.Readout(Tr("Half", "Bán hủy"), std::log(2.) / rate(), "s");
    }
    void Update(double dt) override {
        time = std::min(20., time + dt);
    }

    void Draw(Graphics& g) const override {
        double a = remaining(time);
        g.Box({-2.72, 0}, {2.44, 2.58, .05}, {229, 242, 246});
        int count = int(std::round(60 * initial));
        for (int i = 0; i < count; i++) {
            double t = time * std::sqrt(temp / 298.);
            Vec3 p{-2.72 + 1.08 * sin(i * 2.4 + t * (1 + i % 7 * .21)),
                   1.14 * cos(i * 1.73 + t * (1 + i % 5 * .34))};
            g.Sphere(p, .058, (i + .5) * initial < count * a ? Blue : Coral);
        }
        auto point = [](double t, double c) { return Vec3{-.65 + .222 * t, -1.32 + 1.32 * c}; };
        for (int i = 0; i <= 4; i++) {
            g.Line(point(0, i * .5), point(20, i * .5), Mist, 1);
            g.Number({-.99, point(0, i * .5).y}, i * .5, "", 1);
            g.Number({point(i * 5, 0).x, -1.68}, i * 5, "", 0);
        }
        for (int j = 0; j < 2; j++) {
            auto curve = [&](double t) { return point(t, j ? initial - remaining(t) : remaining(t)); };
            for (int i = 0; i < 160; i++)
                g.Line(curve(i * .125), curve((i + 1) * .125), j ? Coral : Blue, 3);
            g.Sphere(curve(time), .09, j ? Coral : Blue);
        }
        g.Line(point(time, 0), point(time, 2), Ink, 1);
        g.Caption({-2.72, 1.88}, Tr("Model", "A thành B • bậc 1"));
        g.Caption({1.65, 1.88}, Tr("Units", "Nồng độ (mol/L) theo t (s)"));
        g.Caption({-3.35, -1.86}, Tr("Reactant", "A"), Blue);
        g.Number({-2.65, -1.86}, a, "", 2);
        g.Caption({-2, -1.86}, Tr("Product", "B"), Coral);
        g.Number({-1.51, -1.86}, initial - a, "", 2);
    }
};
}
namespace {
struct ReactionKinetics final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {
        "Hai hệ có cùng nồng độ, một hệ dùng chất xúc tác.",
        "Vì sao tốc độ có thể tăng?",
        {"Hằng số cân bằng tăng", "Tổng khối lượng tăng", "Rào hoạt hóa thấp hơn"},
        2,
        "Xúc tác tạo đường phản ứng khác, không đổi cân bằng ở cùng nhiệt độ."};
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

    ReactionKinetics() {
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
RegisterSimulation(ReactionKinetics, Chemistry, 10, "Tốc độ phản ứng");
