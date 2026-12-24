#pragma once
#include <raylib.h>
#include <raymath.h>

// A camera/viewport snapshot for both UI hit tests and scene drawing. Lumora
// uses orthographic cameras for flat *and* orbit views.
class ScreenProjection {
    Camera3D camera_{};
    int width_ = 0, height_ = 0;
    Matrix view_{};
    Vector2 scale_{};

public:
    void reset(Camera3D camera, int width, int height) {
        camera_ = camera;
        width_ = width;
        height_ = height;
        if (camera.projection != CAMERA_ORTHOGRAPHIC)
            return;
        view_ = MatrixLookAt(camera.position, camera.target, camera.up);
        // Match raylib 5.5 GetWorldToScreenEx: symmetric MatrixOrtho,
        // clip.w = 1. The near/far planes only affect the unused depth.
        const double aspect = double(width) / double(height);
        const float worldWidth = float(double(camera.fovy) * aspect);
        scale_ = {2.0f / worldWidth, 2.0f / camera.fovy};
    }

    Vector2 project(Vector3 point) const {
        if (camera_.projection != CAMERA_ORTHOGRAPHIC)
            return GetWorldToScreenEx(point, camera_, width_, height_);
        // Apply the view before scaling, like raylib. Pre-multiplying matrices
        // would lose precision when the target is far from the world origin.
        const Vector3 p = Vector3Transform(point, view_);
        return {(scale_.x * p.x + 1.0f) / 2.0f * width_, (-scale_.y * p.y + 1.0f) / 2.0f * height_};
    }
};
