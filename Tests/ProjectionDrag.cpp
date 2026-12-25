#include <raylib.h>

static bool leftHeld = false;
static bool mouseButtonDown(int button) {
    return button == MOUSE_BUTTON_LEFT && leftHeld;
}

#ifndef LUMORA_TEST_DESKTOP_DRAG
// Supply window metrics and suppress GPU commands in the default CTest run.
// Player::frame, the cached projection, raylib's hit test, and ray math still run.
static int viewportWidth, viewportHeight;
static Vector2 testDpi() {
    return {1, 1};
}
static Ray rayForViewport(Vector2 cursor, Camera3D camera) {
    return GetScreenToWorldRayEx(cursor, camera, viewportWidth, viewportHeight);
}
static void ignoreRectangle(Rectangle, Color) {}
static void ignoreScissor(int, int, int, int) {}
static void ignoreCamera(Camera3D) {}
static void ignoreEnd() {}
#define GetWindowScaleDPI testDpi
#define GetScreenToWorldRay rayForViewport
#define DrawRectangleRec ignoreRectangle
#define BeginScissorMode ignoreScissor
#define EndScissorMode ignoreEnd
#define BeginMode3D ignoreCamera
#define EndMode3D ignoreEnd
#endif
#define IsMouseButtonDown mouseButtonDown
#include "Player.hpp"
#undef IsMouseButtonDown
#ifndef LUMORA_TEST_DESKTOP_DRAG
#undef GetWindowScaleDPI
#undef GetScreenToWorldRay
#undef DrawRectangleRec
#undef BeginScissorMode
#undef EndScissorMode
#undef BeginMode3D
#undef EndMode3D
#endif

#include <iostream>

namespace {
using Point = Lumora::Vec3;
constexpr Point start{1.2, .55, .4};
constexpr Point low{-2, -2, .4}, high{2, 2, .4};

struct DragProbe final : Lumora::Simulation {
    Point position = start;
    bool moved = false;
    void Controls(Lumora::UI& controls) override {
        moved = controls.DragXY("probe", position, low, high);
    }
#ifdef LUMORA_TEST_DESKTOP_DRAG
    void Draw(Lumora::Graphics& g) const override {
        g.Sphere(position, .06, Lumora::Red);
    }
#else
    void Draw(Lumora::Graphics&) const override {}
#endif
};

void check(bool condition, const char* description) {
    if (!condition)
        throw std::runtime_error(description);
}

void expect(Point actual, Point expected, const char* description) {
    constexpr double tolerance = .0001;
    if (std::abs(actual.x - expected.x) <= tolerance && std::abs(actual.y - expected.y) <= tolerance &&
        actual.z == expected.z)
        return;
    std::cerr << "expected (" << expected.x << ',' << expected.y << ',' << expected.z << "), got ("
              << actual.x << ',' << actual.y << ',' << actual.z << ")\n";
    throw std::runtime_error(description);
}

struct Layout {
    int width, height, uiZoom;
    bool flat;
    float zoom, yaw, pitch;
};

void setLayout(Player& player, Layout layout) {
#ifdef LUMORA_TEST_DESKTOP_DRAG
    SetWindowSize(layout.width, layout.height);
    PollInputEvents();
    check(GetScreenWidth() == layout.width && GetScreenHeight() == layout.height, "resize failed");
#else
    viewportWidth = layout.width;
    viewportHeight = layout.height;
#endif
    zoomPercent = layout.uiZoom;
    player.flat = layout.flat;
    player.zoom = layout.zoom;
    player.yaw = layout.yaw;
    player.pitch = layout.pitch;
    screen(layout.width, layout.height);
}

Vector2 cursorAt(const Player& player, Layout layout, Point point) {
    const float height = float(player.entry.camera.height * layout.zoom);
    const float yaw = layout.flat ? 0 : layout.yaw;
    const float pitch = layout.flat ? 0 : layout.pitch;
    const auto target = Player::vec(player.entry.camera.target);
    Camera3D camera{{target.x + height * std::sin(yaw) * std::cos(pitch), target.y + height * std::sin(pitch),
                     target.z + height * std::cos(yaw) * std::cos(pitch)},
                    target,
                    {0, 1, 0},
                    height,
                    CAMERA_ORTHOGRAPHIC};
    return GetWorldToScreenEx(Player::vec(point), camera, layout.width, layout.height);
}

void frame(Player& player, Vector2 cursor, bool down, bool pressed) {
    leftHeld = down;
    mouse = {cursor.x / k, cursor.y / k};
    ui.begin();
    press = pressed;
#ifdef LUMORA_TEST_DESKTOP_DRAG
    BeginDrawing();
#endif
    player.frame();
#ifdef LUMORA_TEST_DESKTOP_DRAG
    EndDrawing();
#endif
}

void exercise(Player& player, DragProbe& probe) {
    const Layout layouts[] = {{1280, 720, 100, true, 1.f, 0.f, 0.f},
                              {1280, 720, 100, false, 1.f, .57f, -.31f},
                              {1280, 720, 100, false, 1.45f, .57f, -.31f},
                              {1024, 768, 125, false, 1.45f, .57f, -.31f},
                              {853, 479, 100, true, .9f, 0.f, 0.f}};
    const Point next{-.68, .28, start.z};
    const Point other{.84, -.39, start.z};
    setLayout(player, layouts[0]);
    frame(player, {16, 16}, true, true);
    check(!probe.moved && player.drag.empty(), "press outside the scene captured the handle");

    // Keep the same grab across camera rotation, camera zoom, UI zoom, and resize.
    frame(player, cursorAt(player, layouts[0], start), true, true);
    check(probe.moved && player.drag == "probe", "flat view failed to capture the handle");
    for (size_t i = 1; i < std::size(layouts); ++i) {
        setLayout(player, layouts[i]);
        const auto target = i % 2 ? next : other;
        frame(player, cursorAt(player, layouts[i], target), true, false);
        check(probe.moved && player.drag == "probe", "drag lost capture after a layout change");
        expect(probe.position, target, "held drag did not follow the current ray");
    }
    frame(player, cursorAt(player, layouts[4], next), false, false);
    check(!probe.moved && player.drag.empty(), "release did not clear the drag");
    expect(probe.position, other, "release moved the handle");

    // The next interactive frame must replace the export camera's viewport.
    screen(1280, 720, true);
#ifdef LUMORA_TEST_DESKTOP_DRAG
    auto target = LoadRenderTexture(1280, 720);
    check(target.id != 0, "could not create the export framebuffer");
    BeginTextureMode(target);
#endif
    player.render();
#ifdef LUMORA_TEST_DESKTOP_DRAG
    EndTextureMode();
    UnloadRenderTexture(target);
#endif
    screen(layouts[4].width, layouts[4].height);
    frame(player, cursorAt(player, layouts[4], other), true, true);
    check(probe.moved, "export viewport left the interactive hit test stale");
    expect(probe.position, other, "handle jumped after export");
    frame(player, cursorAt(player, layouts[4], other), false, false);

    // Reacquire after each independent layout change. The old pixel position
    // differs by more than the pick radius in at least one of these transitions.
    Vector2 previous{};
    for (const auto& layout : layouts) {
        setLayout(player, layout);
        probe.position = start;
        const auto cursor = cursorAt(player, layout, start);
        if (std::hypot(cursor.x - previous.x, cursor.y - previous.y) > 35.f * k) {
            frame(player, previous, true, true);
            check(!probe.moved && player.drag.empty(), "stale pixel position captured the handle");
            frame(player, previous, false, false);
        }
        frame(player, cursor, true, true);
        check(probe.moved, "could not reacquire the handle after a layout change");
        expect(probe.position, start, "handle jumped at grab");
        frame(player, cursorAt(player, layout, next), true, false);
        expect(probe.position, next, "unprojection did not match the dragged location");
        frame(player, cursorAt(player, layout, {3.5, -3.5, start.z}), true, false);
        expect(probe.position, {high.x, low.y, start.z}, "drag exceeded its bounds");
        frame(player, cursor, false, false);
        previous = cursor;
    }
}
}

int main(int argc, char** argv) try {
    if (argc != 2)
        return 2;
#ifdef LUMORA_TEST_DESKTOP_DRAG
    Lumora::InitDisplay();
    SetConfigFlags(FLAG_WINDOW_HIDDEN | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Lumora drag test");
    check(IsWindowReady(), "desktop OpenGL context failed");
#endif
    Lumora::Entry entry{"Probe", "Probe", Lumora::Subject::Physics, 12, {Lumora::View::Flat, {}, 9.2},
                        false,   argv[1]};
    Player player(entry);
    auto probe = std::make_unique<DragProbe>();
    auto* observed = probe.get();
    player.sim = std::move(probe);
    exercise(player, *observed);
#ifdef LUMORA_TEST_DESKTOP_DRAG
    CloseWindow();
    std::cout << "Projection drag passed across five layouts with desktop OpenGL.\n";
#else
    std::cout << "Projection drag passed across five layouts without a graphics context.\n";
#endif
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
