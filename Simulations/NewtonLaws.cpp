#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 123, 122}, Coral{199, 66, 48}, Mist{199, 216, 228}, Violet{111, 73, 180};
constexpr double Tau = 2 * std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    int law = 1;
    double mass = 2, force = 10, mu = .35, time = 0;
    double acceleration() const {
        if (law == 0 || force <= mu * mass * 9.81)
            return 0;
        return force / mass - .75 * mu * 9.81;
    }

    void Controls(UI& u) override {
        constexpr std::array laws{Tr("I", "I • Quán tính"), Tr("II", "II • Hợp lực"),
                                  Tr("III", "III • Tương tác")};
        bool reset = u.Choice(Tr("Law", "Luật"), law, laws);
        reset |= u.Slider(Tr("Mass", "Khối lượng (kg)"), mass, 1, 6, .1);
        reset |= u.Slider(Tr("Pull", "Lực (N)"), force, 0, 30, .5);
        reset |= u.Slider(Tr("Static", "Ma sát nghỉ"), mu, 0, .8, .01);
        if (reset || u.Button(Tr("Again", "Làm lại")))
            time = 0;
        if (law == 1) {
            u.Readout(Tr("Limit", "Ma sát nghỉ cực đại"), mu * mass * 9.81, "N");
            u.Readout(Tr("Sliding", "Hệ số trượt"), .75 * mu);
            u.Readout(Tr("Acceleration", "Gia tốc"), acceleration(), "m/s²");
            u.Readout(Tr("Velocity", "Tốc độ"), time * acceleration(), "m/s");
        }
    }

    void Update(double dt) override {
        time += dt;
    }

    void Draw(Graphics& g) const override {
        if (law == 2) {
            double d = .72 + std::min(1.45, .5 * force / mass * time * time);
            for (double s : {-1., 1.}) {
                Vec3 p{s * d, 0};
                g.Box(p, {1, .8, .4}, s < 0 ? Blue : Coral);
                g.Sphere(p + Vec3{0, -.51}, .14, Ink);
                if (force > 0)
                    g.Arrow(p, p + Vec3{s * force * .055, 0}, Ink);
                g.Number({s * 2, 1}, s * force, "N", 1);
            }
            g.Caption({0, 1.92}, d >= 2.17 ? Tr("Hold", "Dừng hình • hai lực đối nhau")
                                           : Tr("Pair", "Lực tương tác giữa hai xe"));
            g.Caption({0, -1.65}, Tr("Opposite", "Hai lực tác dụng lên hai xe khác nhau"), Teal);
            return;
        }
        double a = acceleration(), distance = law == 0 ? 2 * time : .5 * a * time * time;
        double pull = law == 0 ? 0 : force, friction = pull - mass * a;
        for (int i = -9; i <= 10; i++) {
            double x = .42 * (i - fmod(distance, 1.));
            g.Line({x, -.48}, {x - .14, -.69}, Mist, 3);
        }
        g.Line({-4.3, -.45}, {4.3, -.45}, Ink, 3);
        g.Box({}, {1.32, .89, .45}, Mist);
        g.Box({0, .33}, {1.32, .14, .46}, Blue);
        double unit = 1.5 / std::max(mass * 9.81, pull);
        for (double s : {-1., 1.})
            g.Arrow({}, {0, s * mass * 9.81 * unit}, Violet);
        if (pull > 0)
            g.Arrow({}, {pull * unit, 0}, Teal);
        if (friction > .001)
            g.Arrow({}, {-friction * unit, 0}, Coral);
        g.Caption({0, 1.99}, law == 0 ? Tr("Free", "Không lực cản • v = 2 m/s")
                             : a > 0  ? Tr("Slip", "Trượt • lực kéo thắng ma sát")
                                      : Tr("Rest", "Đứng yên • hợp lực bằng 0"));
        g.Number({-2.7, .5}, friction, "N", 1);
        g.Number({2.7, .5}, pull, "N", 1);
        g.Caption({-2.7, 0}, Tr("Drag", "Ma sát"), Coral);
        g.Caption({2.7, 0}, Tr("Force", "Lực kéo"), Teal);
        g.Caption({0, -1.94}, Tr("Frame", "Quãng đường (theo vật)"));
        g.Number({3.25, -1.94}, distance, "m", 1);
    }
};
}
namespace {
struct NewtonLaws final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Xe đang chạy thẳng trên mặt phẳng ngang.",
                                           "Khi hợp lực bằng 0, xe chuyển động thế nào?",
                                           {"Dừng ngay", "Giữ nguyên vận tốc", "Nhanh dần"},
                                           1,
                                           "Không có gia tốc vẫn có thể có vận tốc khác 0."};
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

    NewtonLaws() {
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
RegisterSimulation(NewtonLaws, Physics, 10, "Ba định luật Newton");
