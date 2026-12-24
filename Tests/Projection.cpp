#include "Projection.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <span>
#include <string_view>
#include <vector>

namespace {
// Same family of orthographic cameras as Player::camera; the target need not be the world origin.
Camera3D camera(Vector3 target, float height, float yaw, float pitch) {
    const auto cp = std::cos(pitch);
    return {{target.x + height * std::sin(yaw) * cp, target.y + height * std::sin(pitch),
             target.z + height * std::cos(yaw) * cp},
            target, {0, 1, 0}, height, CAMERA_ORTHOGRAPHIC};
}

// The 160-segment parabola in FreeFall's graph (no comparison series, axes or captions).
// Line projects both endpoints; sampling and all lesson physics are outside the timing.
auto graph() {
    std::array<Vector3, 320> points{};
    auto point = [](int i) {
        const double u = i / 160.;
        return Vector3{float(-.51 + 4.45 * u), float(-1.04 + 2.14 * u * u), 0};
    };
    for (int i = 0; i < 160; ++i) {
        points[2 * i] = point(i);
        points[2 * i + 1] = point(i + 1);
    }
    return points;
}

bool check() {
    constexpr int viewports[][2] = {{1024, 768}, {1280, 720}, {853, 479}, {720, 1280}, {1920, 1080}};
    const Camera3D cameras[] = {camera({}, 9.2f, 0, 0), camera({2, -4, 7}, 9.2f * .3f, 0, 0),
                                camera({-3, .25f, 2}, 9.2f * 3, 2.2f, 1.45f),
                                camera({2, 3, -1}, 6, -.7f, -1.45f),
                                camera({10000, -6000, 8000}, 8, .9f, .7f)};
    const auto chart = graph();
    ScreenProjection cached; // Reuse across every reset to catch stale view or viewport state.
    unsigned comparisons = 0;
    float worst = 0;
    for (const auto& [w, h] : viewports) {
        for (const auto& cam : cameras) {
            cached.reset(cam, w, h);
            auto compare = [&](Vector3 world) {
                const Vector2 expected = GetWorldToScreenEx(world, cam, w, h);
                const Vector2 got = cached.project(world);
                const float dx = std::abs(got.x - expected.x), dy = std::abs(got.y - expected.y);
                // The exact raylib 5.5 binary is the oracle. NaN must fail, not compare equal.
                if (!(dx <= .005f && dy <= .005f)) {
                    std::cerr << w << 'x' << h << " world=(" << world.x << ',' << world.y << ',' << world.z
                              << ") expected=(" << expected.x << ',' << expected.y << ") got=(" << got.x
                              << ',' << got.y << ")\n";
                    return false;
                }
                ++comparisons;
                worst = std::max({worst, dx, dy});
                return true;
            };
            if (!compare(cam.target) || !compare(cam.position))
                return false;
            for (const auto& p : chart)
                if (!compare(p))
                    return false;
            // Off-screen points and different depths matter for unclipped primitive endpoints and captions.
            for (float x : {-10.f, 0.f, 4.f, 12.f})
                for (float y : {-8.f, -.25f, 0.f, 9.f})
                    for (float z : {-20.f, 0.f, 3.f, 15.f})
                        if (!compare({cam.target.x + x, cam.target.y + y, cam.target.z + z}))
                            return false;
        }
    }
    // Keep the fallback honest if a future host camera uses perspective; no raylib graphics context.
    Camera3D perspective = camera({1, 2, -1}, 8, .5f, -.4f);
    perspective.projection = CAMERA_PERSPECTIVE;
    perspective.fovy = 45;
    cached.reset(perspective, 1280, 720);
    for (const auto p : chart) {
        const auto a = GetWorldToScreenEx(p, perspective, 1280, 720), b = cached.project(p);
        if (!(std::abs(a.x - b.x) <= .005f && std::abs(a.y - b.y) <= .005f)) {
            std::cerr << "Perspective fallback differs from raylib\n";
            return false;
        }
        ++comparisons;
        worst = std::max({worst, std::abs(a.x - b.x), std::abs(a.y - b.y)});
    }
    std::cout << comparisons << " projection comparisons passed; max error " << worst << " px\n";
    return true;
}

struct Sample {
    double ms, checksum;
};

template <bool Cached>
Sample timeProjection(const std::vector<Camera3D>& frames, std::span<const Vector3> points) {
    using Clock = std::chrono::steady_clock;
    double sum = 0;
    const auto start = Clock::now();
    ScreenProjection projection;
    for (const auto& cam : frames) {
        if constexpr (Cached)
            projection.reset(cam, 1280, 720); // Include preparation, even in the sparse workload.
        for (auto point : points) {
            Vector2 screen;
            if constexpr (Cached)
                screen = projection.project(point);
            else
                screen = GetWorldToScreenEx(point, cam, 1280, 720);
            sum += double(screen.x) + .5 * screen.y;
        }
    }
    const auto end = Clock::now();
    return {std::chrono::duration<double, std::milli>(end - start).count(), sum};
}

void bench(const char* name, const std::vector<Camera3D>& frames, std::span<const Vector3> points) {
    constexpr int rounds = 9;
    std::array<double, rounds> before{}, after{};
    double sum = 0;
    for (int i = -1; i < rounds; ++i) { // Discard one warmup; alternate the order of each timed pair.
        Sample a{}, b{};
        if (i % 2 == 0) {
            a = timeProjection<false>(frames, points);
            b = timeProjection<true>(frames, points);
        } else {
            b = timeProjection<true>(frames, points);
            a = timeProjection<false>(frames, points);
        }
        sum += a.checksum + b.checksum; // Consume both paths' output even for warmup.
        if (i >= 0) {
            before[i] = a.ms;
            after[i] = b.ms;
        }
    }
    std::sort(before.begin(), before.end());
    std::sort(after.begin(), after.end());
    std::cout << std::fixed << std::setprecision(3) << name << ": " << frames.size() << " frames x "
              << points.size() << " vertices, median of " << rounds << ": raylib " << before[rounds / 2]
              << " ms; cached " << after[rounds / 2] << " ms; checksum " << sum << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (!check())
        return 1;
    if (argc == 1)
        return 0;
    if (argc != 2 || std::string_view(argv[1]) != "--benchmark") {
        std::cerr << "Usage: ProjectionTests [--benchmark]\n";
        return 2;
    }
    const auto chart = graph();
    std::vector<Camera3D> flat, orbit;
    for (int i = 0; i < 2048; ++i) {
        const float t = float(i % 360) * .0174532925f;
        flat.push_back(camera({}, 9.2f * (1.f + .25f * std::cos(t)), 0, 0));
        orbit.push_back(camera({1, -2, 3}, 6, t, .8f * std::sin(t)));
    }
    bench("FreeFall graph (flat)", flat, chart);
    const std::array<Vector3, 8> anchors = {{{-3, 0, 1}, {3, 0, 1}, {0, -2, 0}, {0, 2, 0},
                                              {0, 0, -2}, {0, 0, 3}, {-1, 2, 2}, {2, -1, -1}}};
    bench("Sparse annotations (orbit)", orbit, anchors);
}
