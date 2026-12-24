#include <SimulationDesk.hpp>

using namespace Lumora;

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    static constexpr double sign = 1;
    double distance = 30, focus = 10, screen = 15;
    bool show = true, screenOn = false, trace = true;
    int preset = 0;
    double elapsed = 0;
    double imagePosition() const {
        return distance * sign * focus / (distance - sign * focus);
    }
    void Controls(UI& ui) override {
        ui.Slider(Tr("Object", "Vật cách kính (cm)"), distance, 2, 60, .5);
        ui.Slider(Tr("Focus", "Độ lớn tiêu cự (cm)"), focus, 5, 20, .5);
        ui.Toggle(Tr("Rays", "Hiện ảnh và tia ló"), show);
        constexpr std::array choices{Tr("Outer", "3f"), Tr("Double", "2f"), Tr("Middle", "1,5f"),
                                     Tr("At", "f"), Tr("Near", "0,5f")};
        if (ui.Choice(Tr("Place", "Đặt vật"), preset, choices))
            distance = focus * std::array{3., 2., 1.5, 1., .5}[preset];
        ui.Toggle(Tr("Screen", "Đặt màn hứng"), screenOn);
        if (ui.Slider(Tr("Slide", "Vị trí màn (cm)"), screen, 1, 80, .5))
            screenOn = true;
        ui.Toggle(Tr("Pulse", "Chỉ hướng truyền"), trace);
        if (show && distance != sign * focus) {
            double image = imagePosition();
            ui.Readout(Tr("Pos", "Vị trí ảnh"), image, "cm", 2);
            ui.Readout(Tr("Gain", "Độ phóng đại có dấu"), -image / distance, "", 2);
            if (image > 0 && image <= 80 && ui.Button(Tr("Sharp", "Đưa màn tới ảnh"))) {
                screen = image;
                screenOn = true;
            }
        }
    }
    void Update(double dt) override {
        elapsed = std::fmod(elapsed + dt, 2.);
    }
    void Draw(Graphics& g) const override {
        using namespace Desk;
        bool far = distance == sign * focus;
        double image = far ? 0 : imagePosition();
        double magnification = -image / distance;
        double scale =
            4.18 / std::max({distance, focus, screenOn ? screen : 0.,
                             show ? std::min(3 * std::max(focus, distance), std::abs(image)) : 0.});
        double h = std::min(.81, 1.22 / std::max(1., std::min(4., std::abs(magnification))));
        double x = -distance * scale, xi = image * scale, yi = h * magnification;
        bool inside = !far && std::abs(xi) <= 4.2 && std::abs(yi) <= 1.4;
        label(g, {0, 2.14},
              show ? "Tia qua quang tâm và tia tới song song trục chính" : "Dự đoán vị trí và chiều của ảnh",
              Navy);
        g.Line({-4.8, 0}, {4.8, 0}, Slate, 2);
        for (int i = 0; i < 60; i++) {
            double y = (i - 29.5) / 30.;
            double w = sign > 0 ? .039 + .19 * std::sqrt(1 - y * y) : .068 + .18 * y * y;
            box(g, {0, 1.48 * y}, 2 * w, .057, blend({105, 193, 218}, {221, 247, 251}, .5 + .5 * y));
        }
        g.Line({0, -1.49}, {0, 1.49}, Sea, 2);
        for (double d : {-1., 1.}) {
            Point p{scale * d * focus, 0};
            g.Sphere(p, .064, Navy);
            if (scale * focus > .25)
                label(g, p - Point{0, .21}, d * sign < 0 ? "F" : "F'", Navy);
        }
        if (screenOn) {
            box(g, {screen * scale, 0}, .085, 2.8, Slate);
            box(g, {screen * scale, -1.39}, .42, .085, Navy);
        }
        Point object{x, h};
        g.Arrow({x, 0}, object, Fire);
        for (int k = 0; k < 2; k++) {
            Color c = k ? Plum : Sky;
            Point incident{0, k ? 0. : h};
            g.Line(object, incident, c, 3);
            if (!show)
                continue;
            double slope = -h / (k ? distance * scale : sign * focus * scale);
            double end = std::min(4.68, (1.51 + (slope < 0 ? incident.y : -incident.y)) / std::abs(slope));
            if (screenOn)
                end = std::min(end, screen * scale);
            Point outgoing{end, incident.y + slope * end};
            g.Line(incident, outgoing, c, 3);
            if (trace)
                g.Sphere(incident + (outgoing - incident) * (elapsed / 2), .056, c);
            if (image < 0) {
                double limit =
                    std::min({-xi, 4.56, (1.51 + (slope > 0 ? incident.y : -incident.y)) / std::abs(slope)});
                dash(g, incident, incident - Point{limit, limit * slope}, c);
            }
        }
        if (!show)
            return;
        if (far) {
            label(g, {0, -1.98}, "Vật ở tiêu điểm • tia ló song song, không có ảnh hữu hạn", Fire);
            return;
        }
        bool blocked = screenOn && image > screen + 1e-7;
        if (inside && !blocked)
            g.Arrow({xi, 0}, {xi, yi}, Sea);
        string type = image < 0 ? "Ảnh ảo, cùng chiều" : "Ảnh thật, ngược chiều";
        label(g, {0, 1.72},
              type + "     •     d' = " + number(image, 2) + " cm     •     k = " + number(magnification, 2),
              Sea);
        if (screenOn) {
            string state = image < 0                          ? "Không hứng được ảnh ảo trên màn"
                           : std::abs(screen - image) < 1.e-6 ? "Màn ở đúng mặt phẳng ảnh"
                           : blocked                          ? "Màn đặt trước mặt phẳng ảnh"
                                                              : "Màn ở phía sau mặt phẳng ảnh";
            label(g, {0, -2.04}, state, Fire);
        } else
            label(g, {0, -2.04},
                  inside ? "Cam là vật, lục là ảnh • trục ngang tự đổi tỉ lệ"
                         : "Ảnh ngoài khung. Đưa vật ra xa tiêu điểm.",
                  Slate);
    }
};
}
namespace {
struct ConvergingLens final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Máy chiếu dùng thấu kính hội tụ, cần ảnh thật lớn hơn vật.",
                                           "Đặt vật ở đâu trước kính?",
                                           {"Gần hơn f", "Xa hơn 2f", "Giữa f và 2f"},
                                           2,
                                           "Trong khoảng này ảnh thật nằm ngoài 2f và ngược chiều."};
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

    ConvergingLens() {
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
RegisterSimulation(ConvergingLens, Physics, 9, "Thấu kính hội tụ");
