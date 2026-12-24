#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    int selected = 0, target = 0, attempts = 0, correct = 0;
    bool quiz = false, answered = false;
    static constexpr std::array<Label, 4> labels{Tr("Item0", "Miệng"), Tr("Item1", "Dạ dày"),
                                                 Tr("Item2", "Ruột non"), Tr("Item3", "Ruột già")};
    double time = 0;
    bool automatic = false, visible = true;

    void Controls(UI& ui) override {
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
        constexpr std::array notes{Tr("Note0", "Nhai và bắt đầu phân giải tinh bột"),
                                   Tr("Note1", "Co bóp và bắt đầu tiêu hóa protein"),
                                   Tr("Note2", "Hoàn tất phần lớn tiêu hóa và hấp thụ"),
                                   Tr("Note3", "Hấp thụ thêm nước và tạo phân")};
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
        g.Caption({0, 2.08}, Tr("Question", "Chất dinh dưỡng được hấp thụ chủ yếu ở đâu?"));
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
        auto accent = [&](int i) { return i == stage ? palette[i] : Ink; };
        Vec3 start{-3.53, 1.38}, stomach{-1.85, .73};
        g.Line(start, stomach, accent(0), 6);
        ring(stomach, .59, .64, accent(1));
        Vec3 prev = stomach;
        for (int i = 0; i <= 96; i++) {
            Vec3 p{-1.25 + i * .038, .7 + .486 * std::sin(Pi * i / 8.)};
            g.Line(prev, p, accent(2), 5);
            if (stage == 2 && i == int(t * 96))
                g.Sphere(p, .112, Gold);
            prev = p;
        }
        g.Line(prev, {3.14, .7}, accent(3), 8);
        g.Line({3.14, .7}, {3.14, -.04}, accent(3), 8);
        if (stage == 0)
            g.Sphere(start + (stomach - start) * t, .098, Gold);
        if (visible) {
            g.Caption({0, -1.36}, notes[selected], palette[selected]);
            g.Caption({0, -2.05}, Tr("Summary", "Ruột non có bề mặt hấp thụ lớn"));
        }
    }
};
}

namespace {
struct Digestion final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Chất dinh dưỡng cần đi từ ống tiêu hóa vào cơ thể.",
                                           "Nơi hấp thu phần lớn chất dinh dưỡng là đâu?",
                                           {"Thực quản", "Ruột non", "Miệng"},
                                           1,
                                           "Nếp gấp và lông ruột làm tăng mạnh diện tích hấp thu."};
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

    Digestion() {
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
RegisterSimulation(Digestion, Biology, 8, "Hệ tiêu hóa");
