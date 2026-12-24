#include "Modules.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>

using namespace Lumora;
namespace {
struct Sample {
    double input, parameter, expected;
};

struct Measurement {
    Text unit;
    double value;
};
struct LessonUI final : UI {
    const Sample* sliders = nullptr;
    bool reset = false;
    bool inputSeen = false, parameterSeen = false, resetSeen = false;
    std::optional<double> result;
    std::string unit; // ABI text views are valid only for the duration of a callback.

    bool Slider(Label key, double& value, double low, double high, double) override {
        bool input = key.key == "Input";
        if (!input && key.key != "Parameter")
            return false;
        (input ? inputSeen : parameterSeen) = true;
        if (!sliders)
            return false;
        auto next = input ? sliders->input : sliders->parameter;
        if (next < low || next > high)
            throw std::runtime_error("sample outside slider range");
        value = next;
        return true;
    }
    bool Button(Label key) override {
        if (key.key != "Reset")
            return false;
        resetSeen = true;
        return reset;
    }
    void Readout(Label key, double value, Text units, int) override {
        if (key.key == "Result") {
            if (result)
                throw std::runtime_error("duplicate result");
            result = value;
            unit.assign(units);
        }
    }
    bool Toggle(Label, bool&) override { return false; }
    bool Choice(Label, int&, std::span<const Label>) override { return false; }
    bool DragXY(Text, Vec3&, Vec3, Vec3) override { return false; }
};

// A non-rendering host. A finite readout alone doesn't guarantee the drawing
// code handles the same boundary (e.g. equal concentrations or zero distance).
struct Geometry final : Graphics {
    bool finite = true;
    size_t vertices = 0;
    void point(Vec3 p) {
        finite &= std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
        ++vertices;
    }
    void scalar(double x) { finite &= std::isfinite(x); }
    void Line(Vec3 a, Vec3 b, Color, double w) override { point(a); point(b); scalar(w); }
    void Arrow(Vec3 a, Vec3 b, Color) override { point(a); point(b); }
    void Sphere(Vec3 p, double r, Color) override { point(p); scalar(r); }
    void Box(Vec3 p, Vec3 size, Color) override { point(p); point(size); }
    void Cylinder(Vec3 a, Vec3 b, double r, Color) override { point(a); point(b); scalar(r); }
    void Triangle(Vec3 a, Vec3 b, Vec3 c, Color) override { point(a); point(b); point(c); }
    void Polyline(std::span<const Vec3> path, Color, double w) override {
        scalar(w);
        for (auto p : path) point(p);
    }
    void Caption(Vec3 p, Label, Color) override { point(p); }
    void Number(Vec3 p, double x, Text, int) override { point(p); scalar(x); }
};

bool close(double a, double b) {
    // Independent reference values may round constants slightly differently.
    return std::isfinite(a) && std::abs(a - b) <= 1.e-5 * std::max(1., std::abs(b));
}
void measure(Simulation& sim, LessonUI& ui, Measurement expected) {
    sim.Controls(ui);
    if (!ui.inputSeen || !ui.parameterSeen || (ui.reset && !ui.resetSeen))
        throw std::runtime_error("missing required control");
    if (!ui.result || ui.unit != expected.unit || !close(*ui.result, expected.value))
        throw std::runtime_error("expected " + std::to_string(expected.value) + " " +
                                 std::string(expected.unit) + ", got " +
                                 (ui.result ? std::to_string(*ui.result) : "<no readout>") + " " + ui.unit);
}
void exercise(Simulation& sim, Measurement initial, std::initializer_list<Sample> samples) {
    LessonUI defaults;
    measure(sim, defaults, initial);
    for (auto& sample : samples) {
        try {
            LessonUI edit;
            edit.sliders = &sample;
            measure(sim, edit, {initial.unit, sample.expected});
            sim.Update(1. / 120.);
            LessonUI afterTick;
            measure(sim, afterTick, {initial.unit, sample.expected});
            Geometry frame;
            sim.Draw(frame);
            if (!frame.finite || !frame.vertices)
                throw std::runtime_error("empty or nonfinite draw");
        } catch (const std::exception& error) {
            throw std::runtime_error("input=" + std::to_string(sample.input) +
                                     ", parameter=" + std::to_string(sample.parameter) + ": " + error.what());
        }
    }
    LessonUI restore;
    restore.reset = true;
    measure(sim, restore, initial);
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 3)
            throw std::runtime_error("usage: ModelTests ID MODULE_FILE");
        Text id = argv[1];
        Entry entry{};
        entry.path = std::filesystem::absolute(argv[2]);
        if (entry.path.stem() != argv[1])
            throw std::runtime_error("wrong module for this test");
        // Same descriptor validation, creation, ABI bridge and teardown as the player.
        auto sim = entry.create();
        if (id == "FreeFall") {
            // Zero time; doubled time at fixed g; fixed time at changed g.
            exercise(*sim, {"m", 19.62}, {{0, 9.81, 0}, {1, 10, 5}, {2, 10, 20}, {4, 15, 120}});
        } else if (id == "IdealGas") {
            // One mole; double volume halves P, double absolute temperature restores it.
            exercise(*sim, {"kPa", 249.434}, {{10, 300, 249.434}, {20, 300, 124.717},
                                               {20, 600, 249.434}, {1, 200, 1662.89}});
        } else if (id == "Concentration") {
            // Mass percent uses the total solution mass, not just solvent mass.
            exercise(*sim, {"%", 10}, {{0, 80, 0}, {10, 90, 10}, {20, 180, 10}, {20, 80, 20}});
        } else if (id == "Osmosis") {
            // Equal concentrations give zero; swapping sides reverses pressure difference.
            exercise(*sim, {"kPa", 495.5144}, {{.3, .3, 0}, {.1, .3, 495.5144},
                                                  {.3, .1, -495.5144}, {.5, 0, -1238.786}});
        } else {
            throw std::runtime_error("unknown lesson");
        }
        std::cout << id << ": model checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << (argc > 1 ? argv[1] : "ModelTests") << ": " << error.what() << '\n';
        return 1;
    }
}
