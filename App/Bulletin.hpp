#pragma once
#include "Widgets.hpp"
struct Bulletin {
    Lumora::Feed feed{string(Lumora::Current), {}};
    string data, status = "Local";
    std::future<string> request;
#ifdef _WIN32
    std::atomic<int> progress{0};
    // Future must be destroyed (and async work joined) before progress.
    std::future<Lumora::VerifiedInstaller> update;
    string updateError;
#endif
    bool quitRequested = false;
    int page = 0;
    void load(const string& lang) {
        for (const char* name : {"User/Feed.ini", "Resources/Feed.ini"})
            try {
                auto raw = Lumora::Read(name);
                auto candidate = Lumora::Feed::Parse(raw, lang);
                if (!data.empty() &&
                    Lumora::ParseVersion(candidate.latest) < Lumora::ParseVersion(feed.latest))
                    continue;
                if (!data.empty() && candidate.latest == feed.latest)
                    continue;
                data = raw;
                feed = std::move(candidate);
                status = name[0] == 'U' ? "Cached" : "Local";
            } catch (const std::exception&) {
            }
    }
    void poll(const string& lang) {
#ifdef _WIN32
        if (update.valid() && update.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            try {
                auto installer = update.get();
                if (Lumora::LaunchInstaller(installer))
                    quitRequested = true;
                else
                    updateError = "LaunchFailed";
            } catch (const std::exception&) {
                updateError = "DownloadFailed";
            }
        }
#endif
        if (!request.valid() || request.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return;
        try {
            auto raw = request.get();
            auto next = Lumora::Feed::Parse(raw, lang);
            if (Lumora::ParseVersion(next.latest) < Lumora::ParseVersion(feed.latest)) {
                status = "Online";
                return;
            }
            feed = std::move(next);
            data = raw;
            page = 0;
            status = Lumora::Write("User/Feed.ini", data) ? "Online" : "SaveError";
        } catch (const std::exception&) {
            status = "Offline";
        }
    }
    void beginUpdate() {
#ifdef _WIN32
        if (update.valid() || !feed.Newer())
            return;
        auto version = feed.latest;
        updateError.clear();
        progress.store(0);
        try {
            update = std::async(std::launch::async, [this, version] {
                return Lumora::DownloadInstaller(version, progress);
            });
        } catch (const std::exception&) {
            updateError = "DownloadFailed";
        }
#endif
    }
    void draw(bool news, float x, float w, float y) {
        bool small = H < 610;
        float bottom = H - (small ? 48 : 90);
        rect(x, y, w, bottom - y, WHITE, 14);
        float a = x + 22;
        string buttonText = request.valid() ? tr("Checking", "Đang kiểm tra…")
                            : news          ? tr("Refresh", "Làm mới")
                                            : tr("Check", "Kiểm tra ngay");
        if (action(x + w - 209, y + 18, 189, 43, Icon::RotateCcw, buttonText, 1) && !request.valid()) {
#ifdef _WIN32
            updateError.clear();
#endif
            try {
                request = std::async(std::launch::async, Lumora::FetchFeed);
            } catch (...) {
                status = "Offline";
            }
        }
        if (news && !feed.stories.empty()) {
            auto& story = feed.stories.at(page);
            text(story.date, a, y + 39, 19, muted);
            fit(story.title, a, y + 96, 28, w - 44, ink);
            wrap(story.body, a, y + 142, w - 50, small ? 17 : 21,
                 int((bottom - y - 185) / (small ? 22 : 27)));
            if (feed.stories.size() > 1) {
                if (action(a, bottom - 58, 120, 40, Icon::ArrowLeft, tr("Previous", "Trước")))
                    page = std::max(0, page - 1);
                text(std::to_string(page + 1) + " / " + std::to_string(feed.stories.size()), x + w / 2,
                     bottom - 38, 19, ink, true, .5);
                if (action(x + w - 145, bottom - 58, 120, 40, Icon::StepForward, tr("Next", "Tiếp")))
                    page = std::min(int(feed.stories.size()) - 1, page + 1);
            }
        } else if (!news) {
            float top = y + 75;
            float gap = 12, cell = (w - 44 - gap) / 2;
            rect(a, top, cell, 76, paper, 10);
            rect(a + cell + gap, top, cell, 76, paper, 10);
            text(tr("Current", "Đang sử dụng"), a + 14, top + 20, 15, muted, false);
            text(string(Lumora::Current), a + 14, top + 49, 25, ink);
            text(tr("Latest", "Bản phát hành"), a + cell + gap + 14, top + 20, 15, muted, false);
            text(feed.latest, a + cell + gap + 14, top + 49, 25, ink);
            text("Lumora", a, y + 39, 25, ink);
            bool verified = status == "Online" || status == "SaveError";
            bool fresh = verified && !feed.Newer() && !request.valid();
#ifdef _WIN32
            bool updating = update.valid();
            int percent = progress.load();
            if (updating || !updateError.empty())
                fresh = false;
#endif
            float sy = top + 88;
            rect(a, sy, w - 44, 58, fresh ? C(0xe3f4ec) : paper, 10);
            icon(fresh ? Icon::Check : Icon::RotateCcw, a + 14, sy + 18, 22, fresh ? C(0x08734e) : muted);
            string summary = request.valid() ? tr("Checking", "Đang kiểm tra…")
                : feed.Newer() ? tr("Upgrade", "Có phiên bản mới")
                : fresh ? tr("UpToDate", "Bạn đang sử dụng phiên bản mới nhất")
                : tr("Unverified", "Chưa xác nhận phiên bản trực tuyến");
#ifdef _WIN32
            if (updating) {
                summary = tr("Downloading", "Đang tải và kiểm tra bản cập nhật…");
                if (percent > 0)
                    summary += " " + std::to_string(percent) + "%";
            } else if (!updateError.empty()) {
                summary = tr(updateError, updateError == "DownloadFailed" ? "Không tải hoặc xác thực được bản cập nhật"
                                                                           : "Không xác thực hoặc chạy được bộ cài");
            }
#endif
            fit(summary, a + 48, sy + 29, 18, w - 106, ink);
#ifdef _WIN32
            if (feed.Newer()) {
                float bw = std::min(240.f, (w - 44 - 12) / 2);
                string label = updating ? tr("UpdateBusy", "Đang kiểm tra…") : tr("UpdateNow", "Cập nhật ngay");
                if (action(a, sy + 70, bw, 42, Icon::RotateCcw, label, 1) && !updating) {
                    updateError.clear();
                    beginUpdate();
                }
                if (action(a + bw + 12, sy + 70, bw, 42, Icon::Expand, tr("Release", "Mở trang phát hành")))
                    OpenURL("https://github.com/BelsLab/Lumora/releases");
            } else
#endif
            if (action(a, sy + 70, std::min(260.f, w - 44), 42, Icon::Expand, tr("Release", "Mở trang phát hành")))
                OpenURL("https://github.com/BelsLab/Lumora/releases");
        }
        string message = status == "Online"      ? "Đã kiểm tra trực tuyến"
                         : status == "Offline"   ? "Mất kết nối • Đang dùng dữ liệu đã lưu"
                         : status == "Cached"    ? "Dữ liệu đã lưu"
                         : status == "SaveError" ? "Không lưu được dữ liệu"
                                                 : "Dữ liệu ngoại tuyến";
        fit(tr(status, message), x, bottom + 25, 17, w, muted);
        if (!small)
            text(tr("Connection", "Chỉ kết nối GitHub khi bạn yêu cầu."), x, bottom + 55, 17, muted, false);
    }
};
