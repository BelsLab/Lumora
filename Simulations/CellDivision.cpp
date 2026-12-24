#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 123, 122}, Coral{199, 66, 48}, Mist{199, 216, 228}, Violet{111, 73, 180};
constexpr double Tau = 2 * std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    int mode = 1;
    double stage = 0;
    bool run = true, exchange = true;

    void Controls(UI& u) override {
        constexpr std::array types{Tr("M", "Nguyên phân"), Tr("G", "Giảm phân")};
        if (u.Choice(Tr("Mode", "Kiểu"), mode, types)) {
            stage = 0;
            run = true;
        }
        if (u.Slider(Tr("Time", "Diễn tiến"), stage, 0, mode ? 8 : 4, .01))
            run = false;
        u.Toggle(Tr("Auto", "Tự chạy"), run);
        if (u.Button(Tr("Reset", "Từ kỳ đầu"))) {
            stage = 0;
            run = true;
        }
        if (u.Button(Tr("Next", "Kỳ tiếp theo"))) {
            stage = std::min(mode ? 8. : 4., std::floor(stage) + 1);
            run = false;
        }
        if (mode)
            u.Toggle(Tr("Exchange", "Trao đổi chéo"), exchange);
    }
    void Update(double dt) override {
        if (run)
            stage = std::min(mode ? 8. : 4., stage + dt * .54);
    }

    void Draw(Graphics& g) const override {
        bool second = mode && stage >= 4, paired = mode && !second;
        double t = stage - (second ? 4 : 0);
        auto smooth = [](double x) {
            x = std::clamp(x, 0., 1.);
            return x * x * (3 - 2 * x);
        };
        double align = smooth(t), split = smooth(t - 2), cut = smooth(t - 3);
        constexpr std::array phase{Tr("Early", "Kỳ đầu"), Tr("Middle", "Kỳ giữa"), Tr("Late", "Kỳ sau"),
                                   Tr("End", "Kỳ cuối"), Tr("Done", "Hoàn tất")};
        g.Caption({0, 2.04}, phase[int(t)]);
        g.Caption({0, -2.03}, !mode    ? Tr("Diploid", "Nguyên phân • 2n = 4")
                              : second ? Tr("Sisters", "II • tách chromatid chị em")
                                       : Tr("Homologs", "I • tách nhiễm sắc thể tương đồng"));
        for (int cell = 0; cell < (second ? 2 : 1); cell++) {
            double scale = second ? .67 : 1;
            Vec3 center{second ? (cell ? 2.12 : -2.12) : 0, 0};
            auto pos = [&](double x, double y) { return center + Vec3{x * scale, y * scale}; };
            auto edge = [&](double a) {
                double x = cos(a), y = sin(a);
                double side = x >= 0 ? 1 : -1;
                double gap = std::max(0., cut - .8);
                return pos(2.72 * x + side * gap, 1.52 * y * (1 - cut * std::exp(-7 * x * x)));
            };
            for (int j = 0; j < 128; j++) {
                Vec3 a = edge(j * Tau / 128), b = edge((j + 1) * Tau / 128);
                if (cut > .8 && (j == 32 || j == 96)) {
                    g.Line(a, pos(j == 32 ? cut - .8 : .8 - cut, 0), Teal, 3);
                    g.Line(b, pos(j == 32 ? .8 - cut : cut - .8, 0), Teal, 3);
                } else
                    g.Line(a, b, Teal, 3);
            }
            if (cut > .98)
                g.Line(pos(0, 0), pos(0, .06), White, 6);
            for (double s : {-1., 1.}) {
                auto pole = pos(s * 2.24, 0);
                if (t < 3.2)
                    g.Sphere(pole, .08 * scale, Gold);
                for (int i = 0; i < (mode ? 2 : 4); i++) {
                    double y = (i - (mode ? .5 : 1.5)) * (mode ? .93 : .5);
                    double x = s * ((paired ? .32 : .012) + split * (paired ? 1.05 : 1.36));
                    x += (1 - align) * .53 * sin(2 * i + 1);
                    auto base = pos(x, y);
                    if (t > .42 && t < 3.2)
                        g.Line(pole, base, Mist, 2);
                    bool red = paired ? s > 0 : second ? cell == 1 : i % 2 == 1;
                    Color color = red ? Coral : Blue;
                    double len = (mode ? i : i / 2) ? .155 : .217;
                    for (double arm : {-1., 1.}) {
                        if (!paired && arm != s)
                            continue;
                        double dx = .135 * arm;
                        auto top = pos(x + dx, y + len), low = pos(x - dx, y - len);
                        g.Line(top, base, color, 5 * scale);
                        g.Line(base, low, color, 5 * scale);
                        bool recombinant = mode && exchange && stage > .68 && i == 0 && arm == (red ? -1 : 1);
                        if (recombinant)
                            g.Line(top, top + (base - top) * .55, red ? Blue : Coral, 5 * scale);
                    }
                    g.Sphere(base, .045 * scale, Ink);
                }
            }
        }
    }
};
}
namespace {
struct CellDivision final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Từ một tế bào lưỡng bội ban đầu.",
                                           "Quá trình nào thường tạo bốn tế bào đơn bội?",
                                           {"Nguyên phân", "Nhân đôi DNA", "Giảm phân"},
                                           2,
                                           "Hai lần phân bào sau một lần nhân đôi làm giảm số bộ NST."};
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

    CellDivision() {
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
RegisterSimulation(CellDivision, Biology, 10, "Nguyên phân và giảm phân");
