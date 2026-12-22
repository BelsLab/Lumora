#include "Brand.hpp"
#include "Bulletin.hpp"
#include "Library.hpp"
#include "Video.hpp"
#include <iostream>
#include <rlgl.h>
enum class Page { Home, News, Update, About };
struct App {
    bool wantToggle = false, newStory = false;
    Video video;
    Library library;
    Bulletin bulletin;
    std::unique_ptr<Player> player;
    Page page = Page::Home;
    std::vector<string> languages;
    string lang = "vi";
    bool full = false;
    double errorUntil = 0;
    void change(string id) {
        try {
            auto cfg = Lumora::Ini::Parse(
                Lumora::Read(fs::path("Resources/Languages") / (id + ".ini"), 1024 * 1024));
            language = std::move(cfg);
            lang = id;
            if (!bulletin.data.empty())
                bulletin.feed = Lumora::Feed::Parse(bulletin.data, lang);
        } catch (...) {
            language = {};
            lang = "vi";
        }
    }
    App() {
        std::error_code ec;
        fs::create_directories("User", ec);
        for (auto& f : fs::directory_iterator("Resources/Languages", ec)) {
            string id = f.path().stem().string();
            if (f.path().extension() == ".ini" && id.size() <= 5 &&
                id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-") == string::npos)
                languages.push_back(id);
        }
        std::sort(languages.begin(), languages.end());
        for (auto file : {"User/Config.ini", "Resources/Config.ini"})
            try {
                auto id = Lumora::Ini::Parse(Lumora::Read(file)).Get("General", "Language", "vi");
                if (std::find(languages.begin(), languages.end(), id) != languages.end()) {
                    change(id);
                    break;
                }
            } catch (...) {
            }
        bulletin.load(lang);
        if (!bulletin.feed.stories.empty()) {
            newStory = true;
            try {
                newStory = Lumora::Read("User/Seen.txt", 50) != bulletin.feed.stories.front().date;
            } catch (...) {
            }
        }
    }
    void toggle() {
        ToggleBorderlessWindowed();
        full = !full;
    }
    Page previous = Page::Home;
    double entered = -1;
    float navY = 0;
    void save() {
        Lumora::Write("User/Config.ini", "[General]\nLanguage=" + lang +
                                             "\nScale=" + std::to_string(zoomPercent) +
                                             "\nReduceMotion=" + (reduceMotion ? "1" : "0") + "\n");
    }
    void adjust(int v) {
        zoomPercent = std::clamp(v, 80, 200);
        save();
    }
    void libraryFrame() {
        float side = W >= 1080 ? 232 : W >= 875 ? 192 : 72;
        bool slim = side < 100;
        float pad = W < 880 ? 18 : 34;
        float x = side + pad, w = W - x - pad;
        float head = H < 570 ? 68 : 91;
        float pitch = H < 560 ? 48 : 57;
        rect(0, 0, side, H, Slate);
        Brand::mark(slim ? 35 : 43, head / 2 + 1, .39f, 2);
        if (!slim)
            text("Lumora", 79, head / 2, 29, WHITE);
        float goal = head + pitch * int(page);
        if (reduceMotion || navY == 0)
            navY = goal;
        else
            navY = goal + (navY - goal) * expf(-GetFrameTime() * 25);
        rect(11, navY, side - 22, pitch - 6, C(0x225056), 10);
        const string names[] = {tr("Home", "Thư viện"), tr("NewsTitle", "Tin mới"),
                                tr("UpdateTitle", "Cập nhật"), tr("About", "Giới thiệu")};
        const Icon symbols[] = {Icon::Grid2x2, Icon::BookOpen, Icon::RotateCcw, Icon::Lightbulb};
        for (int i = 0; i < 4; i++) {
            float y = head + i * pitch;
            auto s = ui.zone(11, y, side - 22, pitch - 6);
            if (s.click)
                page = Page(i);
            bool active = page == Page(i);
            Color fg = active ? mint : blend(C(0xcedce4), WHITE, s.heat);
            if (!active && s.heat > .02f)
                rect(11, y, side - 22, pitch - 6, Fade(WHITE, .08f * s.heat), 9);
            icon(symbols[i], slim ? 25 : 28, y + pitch / 2 - 14, 22, fg);
            if (!slim)
                text(names[i], 66, y + pitch / 2 - 3, 19, fg);
            if ((i == 2 && bulletin.feed.Newer()) || (i == 1 && newStory))
                disk(side - 24, y + 15, 4, C(0xffbd69));
        }
        if (page == Page::News && newStory) {
            newStory = false;
            Lumora::Write("User/Seen.txt", bulletin.feed.stories.front().date);
        }
        float ry = head + 4 * pitch + 40;
        if (!slim && ry + 71 < H - 186) {
            line(24, ry - 26, side - 24, ry - 26, 1, C(0x32505e));
            text(tr("Recent", "VỪA MỞ"), 26, ry + 4, 15, C(0xa6bdcb));
            int n = 0;
            for (auto& id : library.recent) {
                auto it = std::find_if(library.modules.entries.begin(), library.modules.entries.end(),
                                       [&](auto& e) { return e.id == id; });
                if (it == library.modules.entries.end())
                    continue;
                float y = ry + 25 + n++ * 43;
                if (y + 43 > H - 172)
                    break;
                auto s = ui.zone(14, y, side - 28, 40);
                if (s.heat > .01f)
                    rect(14, y, side - 28, 40, Fade(WHITE, s.heat * .12f), 6);
                icon(Library::icons[1 + int(it->subject)], 25, y + 11, 18, mint);
                fit(library.title(*it), 51, y + 20, 17, side - 68, WHITE);
                if (s.click) {
                    open(*it);
                    return;
                }
            }
            if (!n)
                text(tr("NoRecent", "Chưa có bài gần đây"), 26, ry + 43, 16, C(0xb8cbd5), false);
        }
        for (int i = 0; i < 2; i++) {
            float y = H - 152 + 49 * i;
            auto s = ui.zone(12, y, side - 24, 44);
            if (s.heat > .02f)
                rect(12, y, side - 24, 44, Fade(WHITE, s.heat * .12f), 7);
            icon(i ? Icon::Languages : Icon::Orbit, slim ? 25 : 27, y + 12, 21,
                 !i && reduceMotion ? mint : WHITE);
            if (!slim) {
                string a = i ? (lang == "vi"   ? "Tiếng Việt"
                                : lang == "en" ? "English"
                                               : lang)
                             : tr("Motion", "Hiệu ứng");
                text(a, 60, y + 22, 17, WHITE, false);
                if (!i) {
                    rect(side - 56, y + 13, 34, 18, reduceMotion ? muted : mint, 9);
                    disk(side - (reduceMotion ? 47 : 31), y + 22, 6, reduceMotion ? WHITE : Slate);
                } else
                    icon(Icon::ChevronDown, side - 46, y + 14, 16, WHITE);
            }
            if (s.click) {
                if (i && !languages.empty()) {
                    auto it = std::find(languages.begin(), languages.end(), lang);
                    change(languages[(it - languages.begin() + 1) % languages.size()]);
                } else if (!i)
                    reduceMotion = !reduceMotion;
                save();
            }
            if (slim && s.heat > .8f)
                text(i ? lang : (reduceMotion ? "OFF" : "ON"), 36, y + 40, 13, mint, true, .5);
        }
        if (!slim)
            text("Developed by BelsLab", 27, H - 49, 13, C(0xa8bdc9), false);
        text("v" + string(Lumora::Current), slim ? 35 : 27, H - 28, 15, C(0xa8bdc9), false, slim ? .5f : 0);
        float right = x + w;
        float pw = w < 645 ? 46 : 163;
        if (action(right - pw, head / 2 - 22, pw, 44, full ? Icon::Minimize : Icon::Maximize,
                   pw < 60 ? ""
                   : full  ? tr("Small", "Thu nhỏ")
                           : tr("Present", "Trình chiếu"),
                   1))
            wantToggle = true;
        float z = right - pw - 167;
        rect(z, head / 2 - 22, 152, 44, WHITE, 9);
        for (int j = 0; j < 3; j++) {
            float a = z + (j == 0 ? 0 : j == 1 ? 43 : 109), b = j == 1 ? 66 : 43;
            auto s = ui.zone(a, head / 2 - 22, b, 44);
            if (s.heat > .01f)
                rect(a, head / 2 - 22, b, 44, blend(WHITE, C(0xd7e8e7), s.heat), 7);
            text(j == 0   ? "−"
                 : j == 1 ? std::to_string(zoomPercent) + "%"
                          : "+",
                 a + b / 2, head / 2, j == 1 ? 17 : 25, ink, true, .5);
            if (s.click)
                adjust(j == 1 ? 100 : zoomPercent + (j - 1) * 10);
        }
        if (previous != page) {
            entered = GetTime();
            previous = page;
            ui.reset();
        }
        float t = reduceMotion ? 1 : Brand::ease(float((GetTime() - entered) / .19));
        fit(names[int(page)], x, head / 2, 32, z - x - 6, ink);
        if (page == Page::Home) {
            if (auto e = library.draw(x, w, head + 8 * (1 - t)))
                open(*e);
        } else if (page == Page::About) {
            float y = head + 8;
            rect(x, y, w, H - y - 18, WHITE, 14);
            Brand::mark(x + w / 2, y + 62, .65f, 2);
            text("Lumora", x + w / 2, y + 125, 32, ink, true, .5);
            text("Science Made Visible", x + w / 2, y + 155, 18, muted, false, .5);
            text("v" + string(Lumora::Current) + "  •  MIT", x + w / 2, y + 184, 17, muted, false, .5);
            line(x + 24, y + 208, x + w - 24, y + 208, 1, border);
            text(tr("DevelopedBy", "Phát triển bởi"), x + w / 2, y + 234, 16, muted, false, .5);
            text("BelsLab", x + w / 2, y + 262, 25, ink, true, .5);
            text("Le Hung Quang Minh", x + w / 2, y + 290, 19, ink, false, .5);
            if (action(x + (w - 240) / 2, y + 315, 240, 42, Icon::Expand, tr("Source", "Mã nguồn GitHub"), 1))
                OpenURL("https://github.com/BelsLab/Lumora");
            if (H > y + 410)
                text("raylib  •  Lucide  •  Inter  •  FFmpeg", x + w / 2, y + 388, 15, muted, false, .5);
        } else
            bulletin.draw(page == Page::News, x, w, head + 8 * (1 - t));
        if (t < 1)
            rect(side, head, W - side, H - head, Fade(Light, .5f * (1 - t)));
    }
    void open(const Lumora::Entry& e) {
        player = std::make_unique<Player>(e);
        library.remember(e.id);
        ui.reset();
    }
    void lesson() {
        auto& e = player->entry;
        if (video.pipe) {
            text("MP4   " + std::to_string(video.frames * 100 / 240) + "%", 30, 43, 24, mint);
            player->render();
            return;
        }
        if (action(16, 16, 54, 54, Icon::ArrowLeft, "", 3)) {
            player.reset();
            return;
        }
        float a = W - 80;
        if (action(a - 54, 16, 54, 54, Icon::RotateCcw, "", 3) || IsKeyPressed(KEY_R)) {
            player.reset();
            player = std::make_unique<Player>(e);
        }
        a -= 65;
        if (action(a - 96, 16, 96, 54, Icon::Box, player->flat ? "3D" : "2D", 3))
            player->flat = !player->flat;
        a -= 107;
        if (e.animated) {
            if (action(a - 54, 16, 54, 54, player->paused ? Icon::Play : Icon::Pause, "", 3) ||
                (!ui.keyboard && IsKeyPressed(KEY_SPACE)))
                player->paused = !player->paused;
            a -= 65;
            if (action(a - 103, 16, 103, 54, Icon::StepForward, "MP4", 3) || IsKeyPressed(KEY_E))
                video.begin();
            a -= 114;
        }
        fit(library.title(e), 86, 43, 22, a - 92, WHITE);
        player->frame();
    }
    void run() {
        while (!WindowShouldClose()) {
            if (IsWindowMinimized()) {
                WaitTime(.04);
                continue;
            }
            if (controlKey() && !video.pipe) {
                float wheel = GetMouseWheelMove();
                if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD) || wheel > 0)
                    adjust(zoomPercent + 10);
                if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT) || wheel < 0)
                    adjust(zoomPercent - 10);
                if (IsKeyPressed(KEY_ZERO))
                    adjust(100);
            }
            screen(GetScreenWidth(), GetScreenHeight());
            ui.begin();
            bulletin.poll(lang);
            if (IsKeyPressed(KEY_ESCAPE)) {
                ui.reset();
                if (video.pipe)
                    video.finish(false);
                else if (full)
                    toggle();
                else if (player)
                    player.reset();
                else if (page != Page::Home)
                    page = Page::Home;
                else if (!library.query.empty() || library.typing) {
                    library.query.clear();
                    library.typing = false;
                } else
                    break;
            }
            if (!player && page == Page::Home && IsKeyPressed(KEY_F5))
                library.typing = false;
            BeginDrawing();
            ClearBackground(Light);
            wantToggle = IsKeyPressed(KEY_F11);
            try {
                if (player) {
                    rect(0, 0, W, 86, navy);
                    if (action(W - 65, 16, 50, 54, full ? Icon::Minimize : Icon::Maximize, "", 2))
                        wantToggle = true;
                    lesson();
                } else
                    libraryFrame();
            } catch (const std::exception& ex) {
                TraceLog(LOG_ERROR, "%s", ex.what());
                player.reset();
                errorUntil = GetTime() + 3;
            }
            if (GetTime() < errorUntil)
                text(tr("Failed", "Không mở được bài"), W / 2, 115, 22, orange, true, .5);
            if (GetTime() < video.until)
                text(video.message, W / 2, 122, 22, ink, true, .5);
            EndDrawing();
            if (video.pipe) {
                if (player)
                    video.step(*player);
                else
                    video.finish(false);
            }
            if (wantToggle)
                toggle();
            if (faces.fonts.size() > 34)
                faces.clear();
            SetMouseCursor(hover ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
        }
    }
};
static void settings() {
    for (auto path : {"User/Config.ini", "Resources/Config.ini"})
        try {
            auto cfg = Lumora::Ini::Parse(Lumora::Read(path));
            reduceMotion = cfg.Get("General", "ReduceMotion", "0") == "1";
            zoomPercent = std::clamp(std::stoi(cfg.Get("General", "Scale", "100")), 80, 200);
            break;
        } catch (...) {
        }
}
extern "C" void* glfwGetCurrentContext();
extern "C" int glfwGetWindowAttrib(void*, int);
static bool splash() {
    constexpr int TransparentFramebuffer = 0x0002000A;
    bool transparent = glfwGetWindowAttrib(glfwGetCurrentContext(), TransparentFramebuffer) != 0;
    W = 800;
    H = 360;
    k = GetScreenWidth() / W;
    faces.get(68, true);
    faces.get(18, false);
    for (double start = GetTime();;) {
        float t = float(GetTime() - start);
        if (WindowShouldClose())
            return false;
        if (t >= 3.5f)
            break;
        BeginDrawing();
        ClearBackground(transparent ? BLANK : C(0x0d1d2b));
        Brand::intro(t / 1.75f);
        EndDrawing();
    }
    return true;
}
int main(int argc, char** argv) {
    Lumora::InitDisplay();
    if (!ChangeDirectory(GetApplicationDirectory()))
        return 1;
    if (argc == 2 && string(argv[1]) == "--catalog") {
        Lumora::Modules registry;
        registry.scan("Modules");
        for (auto& e : registry.entries)
            std::cout << e.id << " " << e.grade << "\n";
        for (auto& s : registry.errors)
            std::cerr << s << "\n";
        return registry.errors.empty() ? 0 : 2;
    }
#ifndef _WIN32
    std::signal(SIGPIPE, SIG_IGN);
#endif
    settings();
    constexpr bool animate = true;
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE |
                   (animate ? (FLAG_WINDOW_TRANSPARENT | FLAG_WINDOW_UNDECORATED) : 0));
    InitWindow(animate ? 800 : 1280, animate ? 360 : 720, "Lumora");
    if (!IsWindowReady())
        return 1;
    if (animate) {
        auto display = GetCurrentMonitor();
        float scale = std::min(
            {GetWindowScaleDPI().x, GetMonitorWidth(display) / 800.f, GetMonitorHeight(display) / 360.f});
        if (scale > 1.01f) {
            int w = int(800 * scale), h = int(360 * scale);
            SetWindowSize(w, h);
            auto pos = GetMonitorPosition(display);
            SetWindowPosition(int(pos.x) + (GetMonitorWidth(display) - w) / 2,
                              int(pos.y) + (GetMonitorHeight(display) - h) / 2);
        }
    }
    Image iconImage = LoadImage("Resources/Lumora.png");
    if (iconImage.data) {
        SetWindowIcon(iconImage);
        UnloadImage(iconImage);
    }
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA,
                              RL_FUNC_ADD, RL_FUNC_ADD);
    rlSetBlendMode(RL_BLEND_CUSTOM_SEPARATE);
    int result = 0;
    try {
        if (!animate || splash()) {
            faces.clear();
            {
                if (animate)
                    ClearWindowState(FLAG_WINDOW_UNDECORATED);
                int display = GetCurrentMonitor();
                int w = std::min(1280, GetMonitorWidth(display) - 40),
                    h = std::min(720, GetMonitorHeight(display) - 90);
                int targetWidth =
                    std::min(GetMonitorWidth(display) - 40, int(w * std::max(1.f, GetWindowScaleDPI().x)));
                int targetHeight =
                    std::min(GetMonitorHeight(display) - 90, int(h * std::max(1.f, GetWindowScaleDPI().x)));
                w = targetWidth;
                h = targetHeight;
                SetWindowSize(w, h);
                auto pos = GetMonitorPosition(display);
                SetWindowPosition(int(pos.x) + (GetMonitorWidth(display) - w) / 2,
                                  int(pos.y) + (GetMonitorHeight(display) - h) / 2);
            }
            SetWindowMinSize(780, 510);
            atlas = LoadTexture("Resources/Atlas.png");
            GenTextureMipmaps(&atlas);
            SetTextureFilter(atlas, TEXTURE_FILTER_TRILINEAR);
            App app;
            app.run();
        }
    } catch (const std::exception& ex) {
        TraceLog(LOG_ERROR, "%s", ex.what());
        result = 1;
    }
    if (atlas.id)
        UnloadTexture(atlas);
    faces.clear();
    CloseWindow();
    return result;
}
