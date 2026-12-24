#include "Brand.hpp"
#include "Bulletin.hpp"
#include "Library.hpp"
#include "TextInput.hpp"
#include "Video.hpp"
#include <iostream>
#include <rlgl.h>
enum class Page { Home, Plan, News, Update, About };
struct App {
    bool wantToggle = false, newStory = false;
    Video video;
    Library library;
    Bulletin bulletin;
    Texture2D qr{};
    std::unique_ptr<Player> player;
    bool presentingPlan = false;
    Page page = Page::Home;
    std::vector<string> languages;
    string lang = "vi";
    bool full = false;
    double errorUntil = 0;
    void change(string id) {
        try {
            auto cfg = Lumora::Ini::Parse(
                Lumora::Read(fs::path("Resources/Languages") / (id + ".ini"), Lumora::MaxLanguagePack));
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
        qr = LoadTexture("Resources/mbv_qr_841.png");
        if (qr.id) {
            GenTextureMipmaps(&qr);
            SetTextureFilter(qr, TEXTURE_FILTER_TRILINEAR);
        }
    }
    ~App() {
        if (qr.id)
            UnloadTexture(qr);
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
        float pitch = H < 500 ? 40 : H < 560 ? 48 : 57;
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
        const string names[] = {tr("Home", "Thư viện"), tr("PlanTitle", "Bài dạy"),
                                tr("NewsTitle", "Tin mới"), tr("UpdateTitle", "Cập nhật"),
                                tr("About", "Giới thiệu")};
        const Icon symbols[] = {Icon::Grid2x2, Icon::BookOpen, Icon::Tags, Icon::RotateCcw, Icon::Lightbulb};
        for (int i = 0; i < int(std::size(names)); i++) {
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
            if ((Page(i) == Page::Update && bulletin.feed.Newer()) || (Page(i) == Page::News && newStory))
                disk(side - 24, y + 15, 4, C(0xffbd69));
        }
        if (page == Page::News && newStory) {
            newStory = false;
            Lumora::Write("User/Seen.txt", bulletin.feed.stories.front().date);
        }
        float ry = head + std::size(names) * pitch + 40;
        if (!slim && ry + 71 < H - 186) {
            line(24, ry - 26, side - 24, ry - 26, 1, C(0x32505e));
            text(tr("Recent", "VỪA MỞ"), 26, ry + 4, 15, C(0xa6bdcb));
            int n = 0;
            for (auto& id : library.recent) {
                auto entry = library.find(id);
                if (!entry)
                    continue;
                float y = ry + 25 + n++ * 43;
                if (y + 43 > H - 172)
                    break;
                auto s = ui.zone(14, y, side - 28, 40);
                if (s.heat > .01f)
                    rect(14, y, side - 28, 40, Fade(WHITE, s.heat * .12f), 6);
                icon(Library::icons[1 + int(entry->subject)], 25, y + 11, 18, mint);
                fit(library.title(*entry), 51, y + 20, 17, side - 68, WHITE);
                if (s.click) {
                    open(*entry);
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
        } else if (page == Page::Plan) {
            if (auto e = library.drawPlan(x, w, head + 8 * (1 - t)))
                open(*e, true);
        } else if (page == Page::About) {
            about(x, w, head + 8);
        } else
            bulletin.draw(page == Page::News, x, w, head + 8 * (1 - t));
        if (t < 1)
            rect(side, head, W - side, H - head, Fade(Light, .5f * (1 - t)));
    }
    void about(float x, float w, float y) {
        float bottom = H - 18;
        float ph = bottom - y;
        rect(x, y, w, ph, WHITE, 14);
        float pad = ph < 380 ? 14 : ph < 520 ? 20 : 28;
        float inner = w - 2 * pad;
        float leftW = std::clamp(inner * .42f, 250.f, 370.f);
        float leftX = x + pad;
        float cx = leftX + leftW / 2;
        float s = std::clamp(leftW / 880.f, .28f, .44f);
        float markRel = 148 * s;
        float nameRel = markRel + 75 * s + 16;
        float top = y + std::max(pad, (ph - nameRel - 236) * .42f);
        float markY = top + markRel;
        float nameY = top + nameRel;
        Brand::mark(cx, markY, s, 2);
        text("Lumora", cx, nameY, s < .34f ? 26 : 30, ink, true, .5);
        float tagY = nameY + 28;
        text("Science Made Visible", cx, tagY, 16, muted, false, .5);
        text("v" + string(Lumora::Current) + "  •  MIT", cx, tagY + 24, 15, muted, false, .5);
        float divY = tagY + 46;
        line(leftX + 12, divY, leftX + leftW - 12, divY, 1, border);
        text(tr("DevelopedBy", "Phát triển bởi"), cx, divY + 22, 15, muted, false, .5);
        text("BelsLab", cx, divY + 48, 23, ink, true, .5);
        text("Le Hung Quang Minh", cx, divY + 72, 17, ink, false, .5);
        float btnW = std::min(240.f, leftW);
        float btnY = divY + 94;
        if (action(leftX + (leftW - btnW) / 2, btnY, btnW, 40, Icon::Expand,
                   tr("Source", "Mã nguồn GitHub"), 1))
            OpenURL("https://github.com/BelsLab/Lumora");
        if (btnY + 70 < bottom - 10)
            text("raylib  •  Lucide  •  Inter  •  FFmpeg", cx, btnY + 64, 14, muted, false, .5);

        float gap = inner < 680 ? 16 : 24;
        float rx = leftX + leftW + gap;
        float rw = leftX + inner - rx;
        float cardY = y + pad;
        float cardH = ph - 2 * pad;
        rect(rx - 1, cardY - 1, rw + 2, cardH + 2, border, 13);
        rect(rx, cardY, rw, cardH, C(0xf1f8f6), 12);
        float inPad = rw < 330 ? 12 : 18;
        float cardTop = cardY + inPad;
        float cardBottom = cardY + cardH - inPad;
        float rcx = rx + rw / 2;
        float titleSize = cardH < 330 ? 18 : 22;
        float titleY = cardTop + 8 + titleSize * .5f;
        text(tr("Donate", "Ủng hộ Lumora"), rcx, titleY, titleSize, C(0x0b635d), true, .5);
        float row = cardTop + 8 + titleSize + 10;
        if (cardH >= 330) {
            text(tr("DonateHint", "Quét mã để ủng hộ em Minh nha!"), rcx, row + 8, 15, muted,
                 false, .5);
            row += 24;
            text(tr("DonateFree", "Phần mềm miễn phí • Ủng hộ tuỳ tâm"), rcx, row + 8, 13, muted,
                 false, .5);
            row += 22;
        }
        bool compact = cardH < 320;
        float accountH = compact ? 22 : 44;
        float imgTop = row + 8;
        float imgBottom = cardBottom - accountH - 4;
        float availH = std::max(0.f, imgBottom - imgTop);
        float availW = std::max(0.f, rw - 2 * inPad - 16);
        float ratio = qr.id ? float(qr.width) / qr.height : 1080.f / 1571.f;
        float imgH = std::min(availH, availW / ratio);
        float imgW = imgH * ratio;
        float imgX = rcx - imgW / 2;
        float imgY = imgTop + (availH - imgH) / 2;
        if (qr.id && imgH > 10) {
            rect(imgX - 3, imgY - 3, imgW + 6, imgH + 6, WHITE, 8);
            Rectangle src{0, 0, float(qr.width), float(qr.height)};
            Rectangle dst{roundf(imgX * k), roundf(imgY * k), roundf((imgX + imgW) * k) - roundf(imgX * k),
                          roundf((imgY + imgH) * k) - roundf(imgY * k)};
            DrawTexturePro(qr, src, dst, {0, 0}, 0, WHITE);
        }
        if (compact) {
            text(tr("DonateBank", "MBV • 1006 2011"), rcx, cardBottom - 10, 16, ink, true, .5);
        } else {
            text(tr("DonateBank", "MBV • 1006 2011"), rcx, cardBottom - 32, 18, ink, true, .5);
            text(tr("DonateName", "LE HUNG QUANG MINH"), rcx, cardBottom - 8, 14, muted, false, .5);
        }
    }
    void open(const Lumora::Entry& e, bool fromPlan = false) {
        player = std::make_unique<Player>(e);
        presentingPlan = fromPlan;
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
        float titleX = 86;
        if (presentingPlan) {
            auto before = library.planLesson(e.id, -1);
            auto after = library.planLesson(e.id, 1);
            bool goBefore = IsKeyPressed(KEY_PAGE_UP), goAfter = IsKeyPressed(KEY_PAGE_DOWN);
            if (W >= 800) {
                goBefore |= Library::planArrow(83, 24, 38, true, before != nullptr, true);
                goAfter |= Library::planArrow(127, 24, 38, false, after != nullptr, true);
                titleX = 179;
            }
            if (auto target = goBefore ? before : goAfter ? after : nullptr) {
                open(*target, true);
                return;
            }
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
        fit(library.title(e), titleX, 43, 22, a - titleX - 6, WHITE);
        player->frame();
    }
    void run() {
        TextInput::Clear();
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
            if (player || page != Page::Home)
                TextInput::Clear();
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
            if (!player && (page == Page::Plan || page == Page::Home) && GetTime() < library.planErrorUntil) {
                constexpr float noticeWidth = 340;
                rect((W - noticeWidth) / 2, H - 48, noticeWidth, 37, WHITE, 8);
                text(tr("PlanSaveFailed", "Không lưu được danh sách bài dạy"), W / 2, H - 29, 17, orange,
                     true, .5);
            }
            if (GetTime() < video.until)
                text(video.message, W / 2, 122, 22, ink, true, .5);
            EndDrawing();
            if (bulletin.quitRequested)
                break;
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
    TextInput::Install(GetWindowHandle());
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
    TextInput::Uninstall();
    CloseWindow();
    return result;
}
