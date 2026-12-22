#include "Bulletin.hpp"
#include "Library.hpp"
#include "Video.hpp"
#include <iostream>
enum class Page { Home, News, Update };
struct App {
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
    }
    void toggle() {
        ToggleBorderlessWindowed();
        full = !full;
    }
    void libraryFrame() {
        float x = 31;
        for (int i = 0; i < 3; i++)
            line(x + i * 10, 57 - i * 5, x + 15 + i * 10, 28 + i * 5, 6,
                 i == 0   ? mint
                 : i == 1 ? C(0x8ab6ff)
                          : WHITE);
        text("Lumora", 82, 43, 34, WHITE);
        if (page != Page::Home && button(288, 16, 210, Icon::ArrowLeft, tr("Back", "Thư viện"), 3))
            page = Page::Home;
        if (button(W - 624, 16, 132, Icon::BookOpen, "News!", page == Page::News ? 1 : 3))
            page = page == Page::News ? Page::Home : Page::News;
        if (button(W - 480, 16, 148, Icon::RotateCcw, "Update", page == Page::Update ? 1 : 3))
            page = page == Page::Update ? Page::Home : Page::Update;
        if (bulletin.feed.Newer())
            disk(W - 336, 20, 7, mint);
        if (button(W - 320, 16, 96, Icon::Languages, lang, 3) && !languages.empty()) {
            auto i = std::find(languages.begin(), languages.end(), lang);
            change(languages[(i - languages.begin() + 1) % languages.size()]);
            Lumora::Write("User/Config.ini", "[General]\nLanguage=" + lang + "\n");
        }
        if (page != Page::Home) {
            bulletin.draw(page == Page::News);
            return;
        }
        if (auto e = library.draw()) {
            player = std::make_unique<Player>(*e);
            library.remember(string(e->id));
        }
    }
    void lesson() {
        auto& e = player->entry;
        if (video.pipe) {
            text("MP4   " + std::to_string(video.frames * 100 / 240) + "%", 30, 43, 24, mint);
            player->render();
            return;
        }
        if (button(20, 16, 171, Icon::ArrowLeft, tr("Back", "Thư viện"), 3)) {
            player.reset();
            return;
        }
        fit(library.title(e), 210, 43, 25, W - 974, WHITE);
        if (e.animated && (button(W - 754, 16, 109, Icon::StepForward, "MP4", 3) || IsKeyPressed(KEY_E)))
            video.begin();
        if (button(W - 635, 16, 92, Icon::Box, player->flat ? "3D" : "2D", 3))
            player->flat = !player->flat;
        if (e.animated && (button(W - 532, 16, 156, player->paused ? Icon::Play : Icon::Pause,
                                  player->paused ? tr("Play", "Chạy") : tr("Pause", "Dừng"), 3) ||
                           IsKeyPressed(KEY_SPACE)))
            player->paused = !player->paused;
        if (button(W - 365, 16, 140, Icon::RotateCcw, tr("Reset", "Đặt lại"), 3) || IsKeyPressed(KEY_R)) {
            player.reset();
            player = std::make_unique<Player>(e);
        }
        player->frame();
    }
    void run() {
        while (!WindowShouldClose()) {
            screen(std::max(1, GetScreenWidth()), std::max(1, GetScreenHeight()));
            press = IsMouseButtonPressed(0);
            hover = false;
            bulletin.poll(lang);
            if (IsKeyPressed(KEY_ESCAPE)) {
                if (video.pipe)
                    video.finish(false);
                else if (full)
                    toggle();
                else if (player)
                    player.reset();
                else if (page != Page::Home)
                    page = Page::Home;
                else if (!library.query.empty())
                    library.query.clear();
                else
                    break;
            }
            BeginDrawing();
            ClearBackground(paper);
            rect(0, 0, W, 86, navy);
            bool resize = button(W - 213, 16, 193, full ? Icon::Minimize : Icon::Maximize,
                                 full ? tr("Small", "Thu nhỏ") : tr("Present", "Trình chiếu"), 2) ||
                          IsKeyPressed(KEY_F11);
            try {
                if (player)
                    lesson();
                else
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
            if (resize)
                toggle();
            SetMouseCursor(hover ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
        }
    }
};
int main(int argc, char** argv) {
    if (argc == 2 && string(argv[1]) == "--catalog") {
        Lumora::Validate(Lumora::Catalog());
        for (auto& e : Lumora::Catalog())
            std::cout << e.id << " " << e.grade << "\n";
        return 0;
    }
#ifndef _WIN32
    std::signal(SIGPIPE, SIG_IGN);
#endif
    if (!ChangeDirectory(GetApplicationDirectory()))
        return 1;
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Lumora");
    if (!IsWindowReady())
        return 1;
    SetWindowMinSize(960, 600);
    SetExitKey(KEY_NULL);
    std::vector<int> chars;
    for (int i = 32; i < 127; i++)
        chars.push_back(i);
    for (int i = 160; i < 384; i++)
        chars.push_back(i);
    for (int i = 0x1ea0; i <= 0x1ef9; i++)
        chars.push_back(i);
    for (int i : {0x1a0, 0x1a1, 0x1af, 0x1b0, 0x2022, 0x2026})
        chars.push_back(i);
    auto font = [&](const char* path) {
        auto f = LoadFontEx(path, 54, chars.data(), int(chars.size()));
        if (f.texture.id != GetFontDefault().texture.id)
            SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
        return f;
    };
    regular = font("Resources/Inter_400Regular.ttf");
    bold = font("Resources/Inter_700Bold.ttf");
    atlas = LoadTexture("Resources/Atlas.png");
    SetTextureFilter(atlas, TEXTURE_FILTER_BILINEAR);
    SetTargetFPS(60);
    int result = 0;
    try {
        App app;
        app.run();
    } catch (const std::exception& e) {
        TraceLog(LOG_ERROR, "%s", e.what());
        result = 1;
    }
    UnloadTexture(atlas);
    UnloadFont(regular);
    UnloadFont(bold);
    CloseWindow();
    return result;
}
