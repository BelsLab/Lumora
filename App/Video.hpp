#pragma once
#include "Player.hpp"
struct Video {
    FILE* pipe = nullptr;
    RenderTexture2D surface{};
    int frames = 0;
    string file, message;
    double until = 0;
    Video() = default;
    Video(const Video&) = delete;
    Video& operator=(const Video&) = delete;
    ~Video() {
        if (pipe)
            finish(false);
    }
    void report(bool ok) {
        message = ok ? tr("Saved", "Đã lưu") + " " + file : tr("VideoError", "Xuất lỗi • Kiểm tra FFmpeg");
        until = GetTime() + 4;
    }
    void finish(bool ok) {
        if (!pipe)
            return;
        int status = pclose(pipe);
        pipe = nullptr;
        UnloadRenderTexture(surface);
        surface = {};
        report(ok && status == 0 && frames == 240);
    }
    void begin() {
        if (pipe)
            return;
        int n = 1;
        do {
            file = "User/Lumora" + std::to_string(n++) + ".mp4";
        } while (FileExists(file.c_str()));
        surface = LoadRenderTexture(1280, 720);
        if (!surface.id) {
            report(false);
            return;
        }
#ifdef _WIN32
        const char* mode = "wb";
#else
        const char* mode = "w";
#endif
        string command = "ffmpeg -nostdin -loglevel error -n -f rawvideo -pixel_format rgba -video_size "
                         "1280x720 -framerate 30 -i pipe:0 -vf vflip -an -c:v libx264 -threads 3 -preset "
                         "veryfast -crf 16 -pix_fmt yuv420p -movflags +faststart " +
                         file;
        pipe = popen(command.c_str(), mode);
        if (!pipe) {
            UnloadRenderTexture(surface);
            report(false);
        }
        frames = 0;
    }
    void step(Player& p) {
        screen(1280, 720, true);
        BeginTextureMode(surface);
        ClearBackground(paper);
        try {
            p.render();
        } catch (...) {
            EndTextureMode();
            finish(false);
            return;
        }
        EndTextureMode();
        Image image = LoadImageFromTexture(surface.texture);
        bool ok = image.data && fwrite(image.data, 4, 1280 * 720, pipe) == 1280 * 720;
        UnloadImage(image);
        if (!ok || ++frames == 240) {
            finish(ok);
            return;
        }
        try {
            for (int i = 0; i < 4; i++)
                p.sim->Update(1. / 120);
        } catch (...) {
            finish(false);
        }
    }
};
