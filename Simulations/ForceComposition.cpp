#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    static constexpr double low = 0, high = 180;
    double input = 90, parameter = 10, previous = 10, elapsed = 0;
    int page = 3;
    bool compare = false, visible = true, showQuestion = false, sweep = false;

    static double Evaluate(double x, double y) {
        return sqrt(100 + y * y + 20 * y * cos(x * Pi / 180));
    }
    void Controls(UI& ui) override {
        if (ui.Slider(Tr("Input", "Góc (°)"), input, low, high, 1))
            sweep = false;
        ui.Slider(Tr("Parameter", "Lực thứ hai (N)"), parameter, 0, 20, 1);
        constexpr std::array views{Tr("Curve", "Đồ thị"), Tr("Table", "Bảng"), Tr("Predict", "Dự đoán"),
                                   Tr("Apparatus", "Dụng cụ")};
        if (ui.Choice(Tr("Page", "Xem"), page, views)) {
            if (page == 2) {
                visible = false;
                sweep = false;
            }
        }
        ui.Toggle(Tr("Reveal", "Kết quả"), visible);
        if (ui.Button(Tr("Capture", "Giữ đường chuẩn"))) {
            previous = parameter;
            compare = true;
        }
        ui.Toggle(Tr("Compare", "So sánh"), compare);
        ui.Toggle(Tr("Question", "Câu hỏi"), showQuestion);
        ui.Toggle(Tr("Scan", "Quét trục ngang"), sweep);
        if (ui.Button(Tr("Reset", "Mặc định")))
            *this = {};
        if (visible)
            ui.Readout(Tr("Result", "Hợp lực"), Evaluate(input, parameter), "N", 3);
    }
    void Update(double dt) override {
        elapsed = std::fmod(elapsed + dt, 120.);
        if (sweep)
            input = low + (high - low) * (.5 - .5 * std::cos(Pi * elapsed / 4));
    }
    void Draw(Graphics& g) const override {
        if (page == 3) {
            using namespace Desk;
            const double result = Evaluate(input, parameter);
            [[maybe_unused]] double u = (input - low) / (high - low);
            g.Caption({0, 2.15},
                      showQuestion ? Tr("Inquiry", "Khi nào hai lực triệt tiêu?")
                                   : Tr("Condition", "Lực thứ nhất 10 N • quy tắc hình bình hành"),
                      Navy);
            Vec3 origin{-1.86, 0};
            double angle = input * pi / 180;
            Point arm = polar(1.38, angle);
            for (int i = 0; i < 36; i++)
                g.Line(origin + polar(1.51, pi * i / 18), origin + polar(i % 3 ? 1.56 : 1.66, pi * i / 18),
                       Slate, 2);
            g.Line(origin - Point{1.44, 0}, origin + Point{1.44, 0}, Grid, 2);
            g.Line(origin - Point{0, 1.44}, origin + Point{0, 1.44}, Grid, 2);
            if (std::abs(angle) > .001)
                ellipse(g, origin, .47, .47, Sun, 0, std::fmod(angle, 2 * pi));
            Point a{.79, 0}, b = arm * (parameter / 20.);
            g.Arrow(origin, origin + a, Sky);
            g.Arrow(origin, origin + b, Fire);
            dash(g, origin + a, origin + a + b, Slate);
            dash(g, origin + b, origin + a + b, Slate);
            if (visible)
                g.Arrow(origin, origin + a + b, Sea);
            g.Sphere(origin, .086, Navy);
            label(g, {2.33, 1.23}, "Đỏ • lực thứ hai", Fire);
            label(g, {2.33, .64}, "Lam • lực 10 N", Sky);
            label(g, {2.33, -.31}, "Góc   " + number(std::fmod(angle * 180 / pi, 360.), 1) + "°", Slate);
            if (visible)
                label(g, {2.33, -1.07}, "Lục • hợp lực", Sea);
            if (visible)
                label(g, {0, -2.11}, "Hợp lực    " + number(result, 3) + " N", Sea);
            else
                g.Caption({0, -2.11}, Tr("Inquiry", "Khi nào hai lực triệt tiêu?"), Slate);
            return;
        }
        constexpr int samples = 160;
        std::array<double, samples + 1> values{}, reference{};
        double minimum = 0, maximum = 0;
        for (int i = 0; i <= samples; ++i) {
            double x = low + (high - low) * i / samples;
            values[i] = Evaluate(x, parameter);
            reference[i] = Evaluate(x, previous);
            minimum = std::min({minimum, values[i], compare ? reference[i] : 0.});
            maximum = std::max({maximum, values[i], compare ? reference[i] : 0.});
        }
        const double result = Evaluate(input, parameter);
        const double y = std::abs(result) < 1e-12 ? 0 : result;
        if (page == 1) {
            g.Caption({0, 2.05}, Tr("Data", "Đọc bảng • Góc (°)"));
            g.Caption({-2.99, 1.47}, Tr("Argument", "Đầu vào"));
            g.Caption({-.97, 1.47}, Tr("Active", "Hiện tại"), Teal);
            g.Caption({1.07, 1.47}, Tr("Default", "Chuẩn"), Purple);
            g.Caption({3.08, 1.47}, Tr("Diff", "Chênh lệch"), Rust);
            for (int i = 0; i < 6; i++) {
                double a = low + std::round((high - low) * i / (5. * 1)) * 1;
                a = std::clamp(a, low, high);
                double row = 1. - .47 * i;
                if (i % 2 == 0)
                    g.Box({0, row}, {8., .43, .04}, {228, 239, 245});
                g.Number({-2.99, row}, a, "", 2);
                if (!visible)
                    continue;
                double b = Evaluate(a, parameter), c = Evaluate(a, previous);
                g.Number({-.97, row}, b, "", 3);
                g.Number({1.07, row}, c, "", 3);
                g.Number({3.08, row}, b - c, "", 3);
            }
            g.Caption({0, -1.99}, Tr("Units", "Kết quả • N   /   Chênh lệch = hiện tại trừ chuẩn"));
            return;
        }
        if (page == 2) {
            double other = std::clamp(input + (input < .5 * (low + high) ? 1 : -1) *
                                                  std::max(1 * 1., std::round((high - low) / (1 * 4.)) * 1),
                                      low, high);
            double z = Evaluate(other, parameter);
            g.Caption({0, 2.02}, Tr("Prediction", "B lớn hơn, nhỏ hơn hay bằng A?"));
            g.Caption({0, 1.44}, Tr("Measure", "Góc (°)"));
            g.Number({-2, .93}, input, "", 2);
            g.Number({2, .93}, other, "", 2);
            g.Caption({-2, .29}, Tr("CaseA", "A"), Teal);
            g.Caption({2, .29}, Tr("CaseB", "B"), Purple);
            if (visible) {
                g.Number({-2, -.35}, y, "N", 4);
                g.Number({2, -.35}, z, "N", 4);
                double scale = 1.4 / std::max({1.e-10, std::abs(y), std::abs(z)});
                for (double j : {-1., 1.}) {
                    Vec3 p{2 * j, -1.09};
                    double amount = j < 0 ? y : z;
                    g.Line(p - Vec3{1.48, 0}, p + Vec3{1.48, 0}, Fog, 4);
                    if (std::abs(amount) > 1.e-12)
                        g.Arrow(p, p + Vec3{amount * scale, 0}, j < 0 ? Teal : Purple);
                    g.Sphere(p, .052, Ink);
                }
                g.Caption({0, -1.95}, Tr("Relation", "Lực thứ nhất 10 N • quy tắc hình bình hành"));
            } else
                g.Caption({0, -1.42}, Tr("Guess", "Bật Kết quả để kiểm tra"));
            return;
        }
        minimum = std::min(minimum, y);
        maximum = std::max(maximum, y);
        const double width = std::max(1e-14, maximum - minimum);
        const double u = (input - low) / (high - low);
        [[maybe_unused]] const double v = (parameter - (0)) / double((20) - (0));
        [[maybe_unused]] const double phase = elapsed * 2 * Pi;
        auto point = [&](double a, double b) {
            return Vec3{-.51 + 4.45 * a, -1.04 + 2.14 * (b - minimum) / width};
        };
        g.Caption({0, 2.12}, showQuestion ? Tr("Prompt", "Khi nào hai lực triệt tiêu?")
                                          : Tr("Law", "Lực thứ nhất 10 N • quy tắc hình bình hành"));
        g.Caption({1.68, 1.53}, Tr("Output", "Hợp lực (N)"), Teal);
        g.Caption({1.68, -1.68}, Tr("Axis", "Góc (°)"));
        g.Caption({-2.75, 1.53}, Tr("Variable", "Lực thứ hai (N)"), Purple);
        g.Number({-2.75, 1.04}, parameter, "", 2);
        for (int i = 0; i <= 4; ++i) {
            double f = i * .25;
            g.Line(point(f, minimum), point(f, maximum), Fog, 1);
            g.Line(point(0, minimum + width * f), point(1, minimum + width * f), Fog, 1);
        }
        g.Line(point(0, 0), point(1, 0), Ink);
        g.Number({-.51, -1.34}, low, "", 2);
        g.Number({3.94, -1.34}, high, "", 2);
        g.Line(point(u, minimum), point(u, maximum), Gold, 2);
        if (visible) {
            g.Number({-.94, 1.13}, maximum, "", 2);
            g.Number({-.94, -1.06}, minimum, "", 2);
            for (int i = 1; i <= samples; i++) {
                double a = double(i - 1) / samples, b = double(i) / samples;
                if (compare && i % 4 < 2)
                    g.Line(point(a, reference[i - 1]), point(b, reference[i]), Purple, 3);
                g.Line(point(a, values[i - 1]), point(b, values[i]), Teal, 3);
            }
            g.Sphere(point(u, y), .105, Rust);
            g.Number({-2.75, -1.39}, y, "N", 3);
            g.Caption({0, -2.16},
                      compare ? Tr("Guide", "Tím đứt nét • đường chuẩn")
                              : Tr("Answer", "Cùng độ lớn và ngược hướng"),
                      Teal);
        } else {
            g.Caption({-2.75, -1.39}, Tr("GuessChart", "Dự đoán?"), Rust);
            g.Caption({0, -2.16}, Tr("Ask", "Bật Kết quả để kiểm tra"), Teal);
        }
        Vec3 tail{-3., -.48};
        double radians = input * Pi / 180;
        Vec3 d{cos(radians), sin(radians)}, base{.69, 0};
        g.Arrow(tail, tail + base, Teal);
        Vec3 other = d * (parameter * .069);
        if (parameter > 0)
            g.Arrow(tail, tail + other, Rust);

        g.Line(tail + other, tail + other + base, Fog);
        g.Line(tail + base, tail + other + base, Fog);
        if (visible && std::abs(y) > .001)
            g.Arrow(tail, tail + base + other, Purple);
    }
};
}

namespace {
struct ForceComposition final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Hai người kéo một vòng bằng hai lực 10 N.",
                                           "Để hợp lực bằng 0, hai lực hợp góc bao nhiêu?",
                                           {"90°", "0°", "180°"},
                                           2,
                                           "Hai lực cùng độ lớn và ngược chiều triệt tiêu nhau."};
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

    ForceComposition() {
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
RegisterSimulation(ForceComposition, Physics, 10, "Tổng hợp hai lực");
