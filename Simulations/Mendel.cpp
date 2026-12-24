#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    int mother = 1, father = 1;
    bool reveal = true;
    unsigned seed = 2537;
    std::array<int, 3> count{};
    void Controls(UI& ui) override {
        constexpr std::array genes{Tr("Dom", "AA"), Tr("Het", "Aa"), Tr("Rec", "aa")};
        bool changed = ui.Choice(Tr("P1", "Cây thứ nhất"), mother, genes);
        changed |= ui.Choice(Tr("P2", "Cây thứ hai"), father, genes);
        if (changed)
            count = {};
        auto draw = [&](int parent) {
            seed = seed * 1664525u + 1013904223u;
            return parent == 1 ? int(seed >> 31) : parent / 2;
        };
        auto sample = [&](int n) {
            if (count[0] + count[1] + count[2] > 1000000 - n)
                count = {};
            for (int j = 0; j < n; j++) {
                int a = draw(mother);
                int b = draw(father);
                count[a + b]++;
            }
        };
        if (ui.Button(Tr("Try", "Gieo thêm 16 hạt")))
            sample(16);
        if (ui.Button(Tr("Large", "Gieo thêm 160 hạt")))
            sample(160);
        ui.Toggle(Tr("Show", "Hiện kỳ vọng"), reveal);
        if (ui.Button(Tr("Again", "Xóa mẫu")))
            count = {};
        ui.Readout(Tr("N", "Số hạt"), count[0] + count[1] + count[2], "", 0);
    }
    void Draw(Graphics& g) const override {
        using namespace Desk;
        label(g, {0, 2.12}, "Màu hạt đậu • A vàng trội hoàn toàn so với a xanh", Navy);
        constexpr Text genes[] = {"AA", "Aa", "aa"};
        auto allele = [](int parent, int side) { return parent == 2 || (parent == 1 && side == 1); };
        std::array<int, 3> expected{};
        for (int i = 0; i < 2; i++) {
            label(g, {-2.98 + 1.55 * i, 1.49}, allele(mother, i) ? "a" : "A", Plum);
            label(g, {-4.19, .67 - 1.21 * i}, allele(father, i) ? "a" : "A", Sky);
            for (int j = 0; j < 2; j++) {
                int index = int(allele(mother, j)) + int(allele(father, i));
                expected[index]++;
                Point p{-2.98 + j * 1.55, .67 - i * 1.21};
                panel(g, p, 1.41, 1.04, .11, reveal && index == 2 ? Color{212, 239, 225} : Mist);
                if (reveal) {
                    g.Sphere(p - Point{.32, 0}, .203, index == 2 ? Leaf : Sun);
                    label(g, p + Point{.23, 0}, genes[index], Navy);
                } else
                    label(g, p, "?", Slate);
            }
        }
        label(g, {-2.44, -1.62}, "Bốn tổ hợp giao tử đồng khả năng", Slate);
        int total = count[0] + count[1] + count[2];
        label(g, {2.43, 1.49}, "Kỳ vọng và số hạt đã gieo", Navy);
        for (int k = 0; k < 3; k++) {
            double y = .91 - .72 * k;
            label(g, {.42, y}, genes[k], Navy);
            box(g, {2.19, y}, 2.72, .29, Grid);
            if (total) {
                double f = double(count[k]) / total;
                box(g, {.83 + 1.36 * f, y}, 2.72 * f, .29, k == 2 ? Leaf : Sun);
            }
            if (reveal) {
                double x = .83 + .68 * expected[k];
                g.Line({x, y - .25}, {x, y + .25}, Navy, 4);
                label(g, {4.18, y + .11}, number(25 * expected[k], 0) + "%", Slate);
            }
            if (total)
                label(g, {4.18, y - .18}, number(count[k], 0) + " hạt", Sea);
        }
        if (total)
            label(g, {2.49, -1.25}, "Hạt xanh    " + number(100. * count[2] / total, 1) + "%", Sea);
        else
            label(g, {2.49, -1.25}, "Gieo thử, rồi tăng cỡ mẫu", Sea);
        label(g, {2.49, -1.81}, "Vạch đen là tỉ lệ lý thuyết", Slate);
    }
};
}
namespace {
struct Mendel final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Lai hai cây dị hợp Aa với tính trội hoàn toàn.",
                                           "Kiểu hình lặn chiếm tỉ lệ kỳ vọng bao nhiêu?",
                                           {"50%", "25%", "75%"},
                                           1,
                                           "Chỉ kết hợp a với a cho kiểu hình lặn."};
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

    Mendel() {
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
RegisterSimulation(Mendel, Biology, 9, "Lai một cặp tính trạng");
