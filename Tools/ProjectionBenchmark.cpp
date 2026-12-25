#include "Modules.hpp"
#include "Projection.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using V = Lumora::Vec3;
using C = Lumora::Color;
using L = Lumora::Label;
using T = Lumora::Text;
namespace fs = std::filesystem;

struct Variant {
    bool flat;
    int steps, width, height, uiZoom;
    float zoom, yaw, pitch;
};

constexpr Variant variants[] = {
    {true, 0, 1280, 720, 100, 1.f, 0.f, 0.f},
    {false, 0, 1280, 720, 100, 1.f, .75f, .28f},
    {true, 60, 1024, 768, 125, .72f, 0.f, 0.f},
    {false, 60, 1024, 768, 125, .72f, -.38f, .19f},
};

Vector3 vector(V point) {
    return {float(point.x), float(point.y), float(point.z)};
}

// Mirror the CPU projection calls of Player without issuing draw calls. The
// points themselves come from each real module through the production ABI.
struct Frame final : Lumora::Graphics, Lumora::UI {
    const bool flat;
    int width, height;
    Camera3D camera;
    size_t dragPoints = 0, unusedArrowPoints = 0;
    std::vector<Vector3> points;

    Frame(const Lumora::Entry& entry, Variant layout) : flat(layout.flat) {
        const float w = float(layout.width), h = float(layout.height);
        const float scale = std::min({float(layout.uiZoom) / 100.f, w / 612.f, h / 426.f});
        width = int((w / scale) * scale);
        height = int((h / scale) * scale);
        const auto target = vector(entry.camera.target);
        const float size = float(entry.camera.height * layout.zoom);
        const float yaw = flat ? 0 : layout.yaw, pitch = flat ? 0 : layout.pitch;
        camera = {{target.x + size * std::sin(yaw) * std::cos(pitch), target.y + size * std::sin(pitch),
                   target.z + size * std::cos(yaw) * std::cos(pitch)},
                  target,
                  {0, 1, 0},
                  size,
                  CAMERA_ORTHOGRAPHIC};
    }

    void record(V point) {
        points.push_back(vector(point));
    }
    void Line(V a, V b, C, double) override {
        if (flat) {
            record(a);
            record(b);
        }
    }
    void Arrow(V a, V b, C color) override {
        Line(a, b, color, 0);
        if (!flat)
            unusedArrowPoints += 2;
    }
    void Sphere(V center, double, C) override {
        if (flat)
            record(center);
    }
    void Box(V center, V, C color) override {
        Sphere(center, 0, color);
    }
    void Cylinder(V a, V b, double, C color) override {
        Line(a, b, color, 0);
    }
    void Triangle(V a, V b, V c, C) override {
        if (flat) {
            record(a);
            record(b);
            record(c);
        }
    }
    void Polyline(std::span<const V> vertices, C color, double lineWidth) override {
        for (size_t i = 1; i < vertices.size(); ++i)
            Line(vertices[i - 1], vertices[i], color, lineWidth);
    }
    void Caption(V position, L, C) override {
        record(position);
    }
    void Number(V position, double, T, int) override {
        record(position);
    }
    bool Slider(L, double&, double, double, double) override {
        return false;
    }
    bool Toggle(L, bool&) override {
        return false;
    }
    bool Button(L) override {
        return false;
    }
    bool Choice(L, int& index, std::span<const L> options) override {
        if (!options.empty())
            index = std::clamp(index, 0, int(options.size()) - 1);
        return false;
    }
    void Readout(L, double, T, int) override {}
    bool DragXY(T, V& point, V, V) override {
        record(point);
        ++dragPoints;
        return false;
    }
};

Frame capture(const Lumora::Entry& entry, Variant layout) {
    Frame frame(entry, layout);
    auto lesson = entry.create();
    if (!layout.steps)
        lesson->Controls(frame);
    for (int step = 0; step < layout.steps; step += 2) {
        frame.points.clear();
        frame.dragPoints = 0;
        lesson->Controls(frame);
        if (entry.animated) {
            lesson->Update(1. / 120);
            lesson->Update(1. / 120);
        }
    }
    lesson->Draw(frame);
    return frame;
}

struct Accuracy {
    size_t exact = 0;
    float maxError = 0;
};

Accuracy verify(const Frame& frame) {
    ScreenProjection projection;
    projection.reset(frame.camera, frame.width, frame.height);
    Accuracy result;
    for (const auto point : frame.points) {
        const auto old = GetWorldToScreenEx(point, frame.camera, frame.width, frame.height);
        const auto cached = projection.project(point);
        const auto dx = std::abs(old.x - cached.x), dy = std::abs(old.y - cached.y);
        if (!(dx <= .005f && dy <= .005f))
            throw std::runtime_error("projection differed from raylib by more than 0.005 pixels");
        result.exact += dx == 0 && dy == 0;
        result.maxError = std::max({result.maxError, dx, dy});
    }
    return result;
}

struct Sample {
    double nanoseconds, checksum;
};

template <bool Cached> Sample measure(const Frame& frame, size_t repetitions) {
    using Clock = std::chrono::steady_clock;
    double checksum = 0;
    ScreenProjection projection;
    const auto start = Clock::now();
    for (size_t i = 0; i < repetitions; ++i) {
        // Keep the camera setup inside the timed loop for each replayed frame.
        std::atomic_signal_fence(std::memory_order_seq_cst);
        if constexpr (Cached)
            projection.reset(frame.camera, frame.width, frame.height);
        for (const auto point : frame.points) {
            Vector2 projected;
            if constexpr (Cached)
                projected = projection.project(point);
            else
                projected = GetWorldToScreenEx(point, frame.camera, frame.width, frame.height);
            checksum += double(projected.x) + .5 * projected.y;
        }
    }
    return {std::chrono::duration<double, std::nano>(Clock::now() - start).count() / repetitions, checksum};
}

template <class Values> double median(Values data) {
    std::sort(data.begin(), data.end());
    const size_t middle = data.size() / 2;
    return data.size() % 2 ? data[middle] : (data[middle - 1] + data[middle]) / 2;
}

struct Timing {
    size_t repetitions = 0;
    double old = 0, cached = 0, checksum = 0;
};

Timing benchmark(const Frame& frame) {
    if (frame.points.empty())
        return {};
    Timing result;
    result.repetitions = std::clamp(size_t(40000) / frame.points.size(), size_t(16), size_t(60000));
    constexpr int rounds = 9;
    std::array<double, rounds> old{}, cached{};
    for (int round = -1; round < rounds; ++round) {
        Sample before{}, after{};
        if (round % 2 == 0) {
            before = measure<false>(frame, result.repetitions);
            after = measure<true>(frame, result.repetitions);
        } else {
            after = measure<true>(frame, result.repetitions);
            before = measure<false>(frame, result.repetitions);
        }
        const auto tolerance = .0075 * frame.points.size() * result.repetitions;
        if (!(std::abs(before.checksum - after.checksum) <= tolerance))
            throw std::runtime_error("timed projection checksum mismatch");
        result.checksum += before.checksum + after.checksum;
        if (round >= 0) {
            old[round] = before.nanoseconds;
            cached[round] = after.nanoseconds;
        }
    }
    result.old = median(old);
    result.cached = median(cached);
    if (!(result.old > 0 && result.cached > 0))
        throw std::runtime_error("timer did not resolve the sample");
    return result;
}

Lumora::Modules load(const fs::path& modulesFolder, const fs::path& sources) {
    std::set<std::string> expected;
    for (const auto& file : fs::directory_iterator(sources))
        if (file.path().extension() == ".cpp")
            expected.insert(file.path().stem().string());
    Lumora::Modules modules;
    modules.scan(modulesFolder);
    std::set<std::string> loaded;
    for (const auto& entry : modules.entries)
        loaded.insert(entry.id);
    for (const auto& error : modules.errors)
        std::cerr << error << '\n';
    if (expected.empty() || loaded != expected || loaded.size() != modules.entries.size() ||
        !modules.errors.empty()) {
        for (const auto& id : expected)
            if (!loaded.contains(id))
                std::cerr << "Missing module: " << id << '\n';
        for (const auto& id : loaded)
            if (!expected.contains(id))
                std::cerr << "Unexpected module: " << id << '\n';
        throw std::runtime_error("module catalog differs from the source lessons");
    }
    return modules;
}
}

int main(int argc, char** argv) try {
    if (argc != 4) {
        std::cerr << "Usage: ProjectionBenchmark <module-folder> <simulation-source-folder> <output.csv>\n";
        return 2;
    }
    const auto modules = load(argv[1], argv[2]);
    std::ofstream csv(argv[3]);
    csv.exceptions(std::ios::badbit | std::ios::failbit);
    csv << "lesson,view,default_view,scheduled_steps,viewport_width,viewport_height,"
           "projected_points,drag_points,unused_3d_arrow_points,exact_points,max_error_px,"
           "repetitions,raylib_ns_per_frame,cached_ns_per_frame,speedup,checksum\n";
    csv << std::fixed << std::setprecision(6);
    size_t points = 0, exact = 0;
    float maxError = 0;
    std::vector<double> ratios;
    for (const auto& entry : modules.entries) {
        for (const auto layout : variants) {
            try {
                const auto frame = capture(entry, layout);
                const auto accuracy = verify(frame);
                const auto timing = benchmark(frame);
                points += frame.points.size();
                exact += accuracy.exact;
                maxError = std::max(maxError, accuracy.maxError);
                csv << entry.id << ',' << (layout.flat ? "flat" : "orbit") << ','
                    << (entry.camera.view == Lumora::View::Flat ? "flat" : "orbit") << ',' << layout.steps
                    << ',' << frame.width << ',' << frame.height << ',' << frame.points.size() << ','
                    << frame.dragPoints << ',' << frame.unusedArrowPoints << ',' << accuracy.exact << ','
                    << accuracy.maxError << ',' << timing.repetitions << ',';
                if (timing.repetitions) {
                    ratios.push_back(timing.old / timing.cached);
                    csv << timing.old << ',' << timing.cached << ',' << ratios.back() << ','
                        << timing.checksum;
                } else {
                    csv << "N/A,N/A,N/A,N/A";
                }
                csv << '\n';
            } catch (const std::exception& error) {
                std::cerr << entry.id << " (" << (layout.flat ? "flat" : "orbit") << ", " << layout.steps
                          << " steps): " << error.what() << '\n';
                return 1;
            }
        }
    }
    csv.close();
    std::cout << modules.entries.size() << " lessons, " << modules.entries.size() * std::size(variants)
              << " samples, " << exact << '/' << points << " points exactly match raylib; max error "
              << maxError << " px.\n";
    if (!ratios.empty())
        std::cout << std::fixed << std::setprecision(2) << "Median CPU projection speedup: " << median(ratios)
                  << "x (" << ratios.size() << " timed samples).\n";
    std::cout << "Per-sample results: " << argv[3] << '\n';
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
