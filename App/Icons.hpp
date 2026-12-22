#pragma once
#include <raylib.h>
namespace Lumora {
enum class Icon {
    ArrowLeft,
    Atom,
    BookOpen,
    Box,
    Check,
    ChevronDown,
    Crosshair,
    Expand,
    EyeOff,
    Eye,
    FlaskConical,
    Grid2x2,
    Hand,
    Languages,
    Leaf,
    Lightbulb,
    Magnet,
    Maximize,
    Microscope,
    Minimize,
    Moon,
    MousePointer2,
    Move3d,
    Orbit,
    PanelRight,
    Pause,
    Play,
    RotateCcw,
    Ruler,
    Search,
    Settings,
    SlidersHorizontal,
    Square,
    StepForward,
    Sun,
    Tags,
    X,
    ZoomIn,
    ZoomOut
};
inline void DrawIcon(Texture2D atlas, Icon id, Vector2 position, float size, ::Color tint) {
    int i = static_cast<int>(id);
    Rectangle source{float(i % 8 * 64 + 8), float(i / 8 * 64 + 8), 48, 48};
    DrawTexturePro(atlas, source, {position.x, position.y, size, size}, {0, 0}, 0, tint);
}
}
