#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {0, 0, 0}, 8};
    double length = 2, mass = 1, angle = 35, time = 0, rate = 1;
    bool play = true;
    double theta = .6, omega = 0;
    double initial() const {
        return angle * std::numbers::pi / 180;
    }
    void reset() {
        theta = initial();
        omega = 0;
        time = 0;
    }
    double potential() const {
        return mass * 9.81 * length * (1 - cos(theta));
    }
    double kinetic() const {
        return .5 * mass * length * length * omega * omega;
    }
    double total() const {
        return mass * 9.81 * length * (1 - cos(initial()));
    }
    void Controls(UI& u) override {
        bool c = u.Slider(Tr("Energy.Length", "Chiều dài (m)"), length, .5, 3, .1);
        c |= u.Slider(Tr("Energy.Angle", "Góc thả"), angle, 10, 75, 1);
        if (c)
            reset();
        u.Slider(Tr("Energy.Mass", "Khối lượng (kg)"), mass, .5, 5, .1);
        u.Slider(Tr("Energy.Rate", "Tốc độ mô phỏng"), rate, .1, 2, .1);
        u.Toggle(Tr("Energy.Play", "Chạy"), play);
        if (u.Button(Tr("Energy.Reset", "Thả lại")))
            reset();
        u.Readout(Tr("Energy.Height", "Độ cao so với vị trí thấp nhất"), length * (1 - cos(theta)), "m");
        u.Readout(Tr("Energy.Speed", "Tốc độ"), std::abs(length * omega), "m/s");
        u.Readout(Tr("Energy.Potential", "Thế năng"), potential(), "J");
        u.Readout(Tr("Energy.Kinetic", "Động năng"), kinetic(), "J");
        u.Readout(Tr("Energy.Total", "Cơ năng"), potential() + kinetic(), "J");
    }
    Experiment() {
        reset();
    }
    void Update(double dt) override {
        if (!play)
            return;
        double remaining = std::clamp(dt * rate, 0., .25);
        while (remaining > 0) {
            double h = std::min(remaining, .002);
            omega -= .5 * h * 9.81 / length * sin(theta);
            theta += h * omega;
            omega -= .5 * h * 9.81 / length * sin(theta);
            remaining -= h;
            time += h;
        }
    }
    void Draw(Graphics& g) const override {
        constexpr Color muted{160, 180, 195}, grid{215, 225, 235};
        Vec3 pivot{-2.32, 1.45, 0};
        double R = 1.74 + .66 * length / 3;
        auto p = [&](double a) { return pivot + Vec3{R * sin(a), -R * cos(a), 0}; };
        std::array<Vec3, 121> arc;
        for (int i = 0; i <= 120; ++i)
            arc[i] = p(initial() * (i / 60. - 1));
        g.Polyline(arc, muted, 2);
        g.Line({-4.5, 1.45 - R, 0}, {.5, 1.45 - R, 0}, grid);
        g.Box(pivot + Vec3{0, .12, 0}, {1.2, .18, .2}, Ink);
        g.Sphere(pivot, .09, Gold);
        auto bob = p(theta);
        g.Cylinder(pivot, bob, .025, Ink);
        g.Sphere(p(-initial()), .075, muted);
        g.Sphere(p(initial()), .075, muted);
        g.Sphere(bob, .21, Blue);
        g.Sphere(bob + Vec3{-.06, .07, .12}, .06, White);
        if (std::abs(theta) > .01)
            g.Line(bob, {bob.x, 1.45 - R, 0}, muted, 1);
        g.Arrow(bob, bob + Vec3{0, -.65, 0}, Red);
        if (std::abs(omega) > .03)
            g.Arrow(bob, bob + Vec3{cos(theta), sin(theta), 0} * (length * omega * .14), Green);
        double vals[] = {potential(), kinetic(), potential() + kinetic()};
        Color colors[] = {Blue, Gold, Green};
        Label names[] = {Tr("Energy.P", "Thế năng"), Tr("Energy.K", "Động năng"), Tr("Energy.E", "Cơ năng")};
        for (int i = 0; i < 3; ++i) {
            double x = .65 + i * 1.55, h = 2.8 * std::clamp(vals[i] / total(), 0., 1.02);
            g.Box({x, .1, -.05}, {.65, 2.8, .08}, grid);
            if (h > .001)
                g.Box({x, -1.3 + h / 2, .05}, {.65, h, .12}, colors[i]);
            g.Caption({x, -1.65, 0}, names[i], colors[i]);
            g.Number({x, 1.75, 0}, vals[i], "J", 1);
        }
        g.Caption({0, 2.31, 0}, Tr("Energy.Title", "CON LẮC: CHUYỂN HÓA CƠ NĂNG"));
        g.Caption({-2, 1.95, 0}, Tr("Energy.Formula", "E = mgh + mv²/2 = hằng số"));
        g.Caption({0, -2.26, 0}, Tr("Energy.Note", "Bỏ qua ma sát và lực cản không khí."));
    }
};
}
namespace {
struct MechanicalEnergy final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Con lắc không ma sát được thả từ biên.",
                                           "Ở đâu tốc độ lớn nhất?",
                                           {"Điểm thấp nhất", "Biên bên phải", "Biên bên trái"},
                                           0,
                                           "Thế năng giảm bao nhiêu thì động năng tăng bấy nhiêu."};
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

    MechanicalEnergy() {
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
RegisterSimulation(MechanicalEnergy, Physics, 10, "Bảo toàn cơ năng");
