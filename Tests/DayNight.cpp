#include "Modules.hpp"
#include <cmath>
#include <iostream>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>

using namespace Lumora;
namespace {
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
bool near(double a, double b) {
    return std::isfinite(a) && std::abs(a - b) < 1.e-8;
}

struct SolarUI final : UI {
    std::optional<double> setHour, setSpeed, readHour, readSpeed;
    bool Slider(Label key, double& value, double low, double high, double) override {
        bool isHour = key.key == "hour";
        if (!isHour && key.key != "speed")
            return false;
        (isHour ? readHour : readSpeed) = value;
        auto wanted = isHour ? setHour : setSpeed;
        if (!wanted)
            return false;
        if (*wanted < low || *wanted > high)
            throw std::runtime_error("test requested slider value outside range");
        value = *wanted;
        return true;
    }
    bool Toggle(Label, bool&) override { return false; }
    bool Button(Label) override { return false; }
    bool Choice(Label, int&, std::span<const Label>) override { return false; }
    bool DragXY(Text, Vec3&, Vec3, Vec3) override { return false; }
    void Readout(Label, double, Text, int) override {}
};

// Capture the red equatorial marker that the user sees, not merely the
// internal slider state. The marker's radius is too small for Desk shading.
struct SolarFrame final : Graphics {
    std::optional<Vec3> point;
    void Sphere(Vec3 p, double r, Color color) override {
        if (near(r, .115) && color.r == 190 && color.g == 65 && color.b == 31) {
            if (point)
                throw std::runtime_error("ambiguous equatorial marker");
            point = p;
        }
    }
    void Line(Vec3, Vec3, Color, double) override {}
    void Arrow(Vec3, Vec3, Color) override {}
    void Box(Vec3, Vec3, Color) override {}
    void Cylinder(Vec3, Vec3, double, Color) override {}
    void Triangle(Vec3, Vec3, Vec3, Color) override {}
    void Polyline(std::span<const Vec3>, Color, double) override {}
    void Caption(Vec3, Label, Color) override {}
    void Number(Vec3, double, Text, int) override {}
};

Vec3 marker(Simulation& sim) {
    SolarFrame frame;
    sim.Draw(frame);
    require(frame.point.has_value(), "equatorial marker not drawn");
    const auto p = *frame.point;
    require(std::isfinite(p.x) && std::isfinite(p.y) && near(p.z, 0), "invalid marker coordinates");
    return p;
}
void same(Vec3 a, Vec3 b, const char* message) {
    require(near(a.x, b.x) && near(a.y, b.y) && near(a.z, b.z), message);
}
void controls(Simulation& sim, std::optional<double> hour, std::optional<double> speed) {
    SolarUI ui;
    ui.setHour = hour;
    ui.setSpeed = speed;
    sim.Controls(ui);
    require(ui.readHour.has_value() && ui.readSpeed.has_value(), "time/speed controls missing");
}
void readHour(Simulation& sim, double expected) {
    SolarUI ui;
    sim.Controls(ui);
    require(ui.readHour && near(*ui.readHour, expected), "solar clock differs from visual phase");
}
void advance(Simulation& sim, int frames) {
    // 1/16 second < the public Update step clamp of .1 seconds.
    for (int i = 0; i < frames; ++i)
        sim.Update(1. / 16);
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "usage: DayNightTests MODULE_FILE");
        Entry entry{};
        entry.path = std::filesystem::absolute(argv[1]);
        require(entry.path.stem() == "DayNight", "wrong module for this test");
        auto sim = entry.create();

        same(marker(*sim), {-.5, 0, 0}, "initial hour is not noon");
        advance(*sim, 48); // 3 seconds at 1 solar hour/second: 15:00.
        const Vec3 at15 = marker(*sim);
        const auto diag = 1.5 / std::sqrt(2.);
        same(at15, {1 - diag, -diag, 0}, "time did not advance from noon to 15:00");
        controls(*sim, {}, 0);
        same(marker(*sim), at15, "setting speed to zero rewound the visible phase");
        advance(*sim, 32);
        same(marker(*sim), at15, "phase advanced while speed was zero");
        readHour(*sim, 15);

        controls(*sim, {}, 2);
        same(marker(*sim), at15, "changing speed retroactively changed the phase");
        advance(*sim, 24); // 1.5 seconds at 2 hours/second: 18:00.
        same(marker(*sim), {1, -1.5, 0}, "clock did not resume from the held phase");
        readHour(*sim, 18);

        controls(*sim, 23.5, 4);
        advance(*sim, 4); // +1 solar hour: 00:30 next day.
        readHour(*sim, .5);
        const auto a = (.5 - 12) * std::numbers::pi / 12;
        same(marker(*sim), {1 - 1.5 * std::cos(a), -1.5 * std::sin(a), 0},
             "visible phase inconsistent with midnight wrap");

        std::cout << "DayNight speed, pause, resume and midnight wrap passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "DayNight: " << error.what() << '\n';
        return 1;
    }
}
