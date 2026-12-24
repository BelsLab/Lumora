#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 123, 122}, Coral{199, 66, 48}, Mist{199, 216, 228}, Violet{111, 73, 180};
constexpr double Tau = 2 * std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    int mode = 1;
    double progress = 0;
    bool show = true, autoPlay = true;

    void Controls(UI& u) override {
        constexpr std::array modes{Tr("H", "H2"), Tr("O", "O2"), Tr("N", "N2"), Tr("Salt", "NaCl")};
        bool restart = u.Choice(Tr("Compound", "Chất"), mode, modes);
        if (u.Slider(Tr("Position", "Tiến trình"), progress, 0, 1, .01))
            autoPlay = false;
        if (u.Button(Tr("Replay", "Diễn lại")) || restart) {
            progress = 0;
            autoPlay = true;
        }
        u.Toggle(Tr("Valence", "Electron hóa trị"), show);
    }
    void Update(double dt) override {
        if (autoPlay)
            progress = std::min(1., progress + .22 * dt);
    }

    void Draw(Graphics& g) const override {
        double f = progress * progress * (3 - 2 * progress);
        bool ionic = mode == 3;
        double x = 2.25 - (ionic ? .94 : 1.39) * f;
        Color atom = mode == 0 ? Teal : mode == 1 ? Coral : mode == 2 ? Blue : Violet;
        for (double side : {-1., 1.}) {
            Vec3 center{side * x, 0};
            g.Sphere(center, .48, ionic && side > 0 ? Teal : atom);
            if (!show)
                continue;
            int pairs = mode == 1 ? 2 : mode == 2 ? 1 : ionic && side > 0 ? 3 : 0;
            for (int i = 0; i < pairs; i++) {
                double angle = (i - (pairs - 1) * .5) * 1.36;
                Vec3 d{side * cos(angle), sin(angle)};
                for (double k : {-.1, .1})
                    g.Sphere(center + d * .77 + Vec3{-d.y, d.x} * k, .073, Ink);
            }
        }
        if (ionic) {
            if (show) {
                g.Sphere({x - .75, -.1}, .075, Ink);
                g.Sphere({(x - .75) * (2 * f - 1), .1 + .7 * sin(f * Tau / 2)}, .085, Gold);
            }
            g.Caption({-x, 1.23}, f > .99 ? Tr("IonA", "Na+") : Tr("A", "Na"));
            g.Caption({x, 1.23}, f > .99 ? Tr("IonB", "Cl-") : Tr("B", "Cl"));
            g.Caption({0, -1.85}, Tr("Crystal", "NaCl • một cặp ion trong mạng tinh thể"));
        } else {
            for (int i = 0; i <= mode; i++) {
                double y = (i - .5 * mode) * .31;
                if (f > .72)
                    g.Cylinder({-x, y, 0}, {x, y, 0}, .044, Mist);
                if (show)
                    for (double s : {-1., 1.})
                        g.Sphere({s * ((x - .67) * (1 - f) + .105 * f), y, .14}, .074, s < 0 ? Gold : Ink);
            }
            constexpr std::array captions{Tr("Single", "H2 • một cặp chung"),
                                          Tr("Double", "O2 • hai cặp chung"),
                                          Tr("Triple", "N2 • ba cặp chung")};
            g.Caption({0, -1.85}, captions[mode]);
        }
        g.Caption({0, 1.97}, ionic ? Tr("Transfer", "Chuyển electron") : Tr("Share", "Góp chung electron"));
    }
};
}
namespace {
struct ChemicalBonding final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Nguyên tử Na nhường một electron.",
                                           "Hạt thu được có điện tích nào?",
                                           {"−1", "0", "+1"},
                                           2,
                                           "Hạt nhân không đổi, số proton nhiều hơn electron một đơn vị."};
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

    ChemicalBonding() {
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
RegisterSimulation(ChemicalBonding, Chemistry, 10, "Liên kết và electron hóa trị");
