#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    double light = 70, carbon = 60, water = 100;
    bool lab = true;
    int selected = 0, target = 0, attempts = 0, correct = 0;
    bool quiz = false, answered = false;
    static constexpr std::array<Label, 4> labels{Tr("Item0", "Ánh sáng"), Tr("Item1", "Nước"),
                                                 Tr("Item2", "CO2"), Tr("Item3", "Sản phẩm")};
    double time = 0;
    bool automatic = false, visible = true;

    void Controls(UI& ui) override {
        if (lab) {
            ui.Slider(Tr("Sun", "Ánh sáng tương đối"), light, 0, 100, 1);
            ui.Slider(Tr("Gas", "CO2 tương đối"), carbon, 0, 100, 1);
            ui.Slider(Tr("Water", "Nước tương đối"), water, 0, 100, 1);
            if (ui.Button(Tr("Parts", "Xem các giai đoạn")))
                lab = false;
            ui.Readout(Tr("Capacity", "Chỉ số mô hình"), std::min({light, carbon, water}), "%", 0);
            return;
        }
        if (ui.Button(Tr("Lab", "Thử điều kiện")))
            lab = true;
        if (quiz) {
            if (ui.Button(Tr("Study", "Xem lại"))) {
                quiz = false;
                time = 0;
                return;
            }
            if (ui.Button(Tr("Try", "Câu tiếp"))) {
                target = (target + 3) % 4;
                answered = false;
            }
            ui.Readout(Tr("Score", "Số đúng"), correct, "", 0);
            for (int i = 0; i < 4; i++) {
                if (ui.Button(labels[i]) && !answered) {
                    attempts++;
                    selected = i;
                    correct += (selected == target);
                    answered = true;
                }
            }
            ui.Readout(Tr("Trials", "Đã trả lời"), attempts, "", 0);
            return;
        }
        if (ui.Button(Tr("Next", "Bước tiếp"))) {
            selected = (selected + 1) % 4;
            automatic = false;
            time = 0;
        }
        ui.Toggle(Tr("Answer", "Giải thích"), visible);
        ui.Toggle(Tr("Run", "Tự chuyển"), automatic);
        if (ui.Button(Tr("Back", "Bước trước"))) {
            selected = (selected + 3) % 4;
            automatic = false;
            time = 0;
        }
        if (ui.Button(Tr("Quiz", "Ghép mô tả"))) {
            quiz = true;
            automatic = false;
            answered = false;
            target = (selected + 1) % 4;
        }
        if (ui.Button(Tr("Reset", "Từ đầu")))
            *this = {};
    }
    void Update(double dt) override {
        time += dt;
        if (automatic && time >= 4) {
            selected = (selected + 1) % 4;
            time = 0;
        }
    }
    void Draw(Graphics& g) const override {
        if (lab) {
            using namespace Desk;
            double output = std::min({light, carbon, water});
            label(g, {0, 2.11}, "Yếu tố giới hạn • mô hình lấy giá trị nhỏ nhất", Navy);
            Vec3 base{-2.58, -1.15};
            box(g, base - Vec3{0, .2}, 3.12, .41, Color{151, 101, 68});
            g.Line(base, base + Vec3{0, 2.48}, Leaf, 8);
            for (int j = 0; j < 4; j++) {
                double sign = j % 2 ? 1. : -1.;
                Point root = base + Point{0, .46 + .43 * j};
                auto edge = [&](double z, double side) {
                    return root + Point{1.44 * z * sign, .48 * z + side * .28 * std::sin(pi * z)};
                };
                for (int i = 0; i < 28; i++) {
                    double a = i / 28., b = (i + 1) / 28.;
                    Color col = blend({191, 179, 67}, Leaf, .01 * water);
                    g.Triangle(edge(a, -1), edge(a, 1), edge(b, 1), col);
                    g.Triangle(edge(a, -1), edge(b, -1), edge(b, 1), col);
                }
                g.Line(root, edge(1, 0), Sea, 2);
                for (int k = 1; k < 5; k++)
                    g.Line(edge(k * .17, 0), edge(k * .17 + .12, 1), Sea, 1);
                if (output > 0) {
                    double f = std::fmod(time * .011 * output + j * .23, 1.);
                    g.Sphere(edge(.61, 1) + Point{.42 * sign * f, .55 * f}, .061, Water);
                }
            }
            for (int i = 0; i < 4; i++) {
                Point p{.94, 1.38 - i * .82};
                constexpr Text labels[] = {"Ánh sáng", "CO2", "Nước", "Chỉ số tương đối"};
                double value = std::array{light, carbon, water, output}[i];
                label(g, p, labels[i], i == 3 ? Sea : Navy);
                box(g, {3.19, p.y}, 2.12, .27, Grid);
                box(g, {2.13 + .0106 * value, p.y}, .0212 * value, .27,
                    i == 3            ? Sea
                    : value == output ? Fire
                                      : Sky);
                g.Number({4.79, p.y}, value, "", 0);
            }
            label(g, {0, -2.02}, "Dự đoán khi chỉ tăng ánh sáng • chỉ số không phải số đo thực", Slate);
            return;
        }
        constexpr std::array notes{Tr("Note0", "Diệp lục hấp thụ năng lượng ánh sáng"),
                                   Tr("Note1", "Rễ hút nước cung cấp cho lá"),
                                   Tr("Note2", "Carbon dioxide qua khí khổng vào lá"),
                                   Tr("Note3", "Tạo chất hữu cơ và giải phóng oxygen")};
        constexpr std::array<Color, 4> palette{Teal, Purple, Rust, Blue};
        if (quiz) {
            g.Caption({0, 2.02}, Tr("Select", "Chọn mục ứng với mô tả • dùng trang nút kế tiếp"), Teal);
            g.Caption({0, 1.4}, notes[target]);
            for (int i = 0; i < 4; i++) {
                Vec3 p{(i % 2 ? 1. : -1.) * 2.03, i < 2 ? .46 : -.5};
                bool key = answered && i == target;
                bool wrong = answered && i == selected && !key;
                g.Box(p, {3.72, .76, .15}, key ? Teal : wrong ? Rust : Fog);
                g.Caption(p, labels[i], key || wrong ? White : Ink);
            }
            if (answered)
                g.Caption({0, -1.66},
                          selected == target ? Tr("Yes", "Chính xác") : Tr("No", "Đáp án đúng được tô xanh"));
            return;
        }
        g.Caption({0, 2.08}, Tr("Question", "Carbon trong đường đến từ đâu?"));
        double t = std::fmod(time, 2.) * .5;
        double pulse = .5 - .5 * cos(2 * Pi * t);
        for (int j = 0; j < 4; ++j) {
            double x = -3.18 + j * 2.12;
            bool focus = j == selected;
            Color c = focus ? palette[j] : Ink;
            g.Box({x, -.9}, {1.98, .06, .05}, focus ? c : Fog);
            g.Caption({x, -.56}, labels[j], c);
            g.Sphere({x, -.9}, focus ? .085 + .026 * pulse : .056, focus ? c : Fog);
        }
        const int stage = selected;
        auto ring = [&](Vec3 center, double rx, double ry, Color color) {
            std::array<Vec3, 49> points;
            for (int i = 0; i <= 48; i++) {
                double angle = Pi * i / 24;
                points[i] = center + Vec3{rx * std::cos(angle), ry * std::sin(angle)};
            }
            g.Polyline(points, color, 3);
        };
        double height = 1.33;
        g.Line({0, .26}, {0, height}, Green, 6);
        for (int d : {-1, 1}) {
            for (int i = 0; i < 5; i++)
                g.Line({0, .32}, {(.5 + .31 * i) * d, .18 - .072 * i}, Rust, 3);
            Vec3 leaf{1.13 * d, 1.1};
            ring(leaf, 1.11, .4, Green);
            g.Line({0, 1.09}, {d * 2.18, 1.09}, Green, 2);
            for (int i = 1; i <= 6; i++) {
                Vec3 q{.28 * i * d, 1.09};
                for (int k : {-1, 1})
                    g.Line(q, q + Vec3{.32 * d, .25 * k}, Green);
            }
        }
        if (stage == 0)
            for (int i = 0; i < 4; i++)
                g.Arrow({-2.94 + .3 * i, 1.72}, {-2.12 + .3 * i, 1.26}, Gold);
        if (stage == 1)
            g.Sphere({0, .26 + .85 * t}, .11, Blue);
        if (stage >= 2) {
            g.Sphere({1.49, stage == 2 ? 1.69 - .6 * t : 1.09 + .6 * t}, .087, Teal);
            g.Caption({3.04, 1.23}, stage == 2 ? Tr("CO2", "CO2") : Tr("O2", "O2"));
        }
        if (visible) {
            g.Caption({0, -1.36}, notes[selected], palette[selected]);
            g.Caption({0, -2.05}, Tr("Summary", "Carbon đến từ CO2, oxygen giải phóng có nguồn từ nước"));
        }
    }
};
}

namespace {
struct Photosynthesis final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Một cây tăng khối lượng chất khô trong nhiều tuần.",
                                           "Carbon trong chất hữu cơ mới chủ yếu đến từ đâu?",
                                           {"Nước trong rễ", "CO2 trong không khí", "Chất khoáng trong đất"},
                                           1,
                                           "Quang hợp đưa carbon vô cơ vào các phân tử hữu cơ."};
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

    Photosynthesis() {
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
RegisterSimulation(Photosynthesis, Biology, 7, "Quang hợp");
