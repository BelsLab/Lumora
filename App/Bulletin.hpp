#pragma once
#include "Widgets.hpp"
struct Bulletin {
    Lumora::Feed feed{string(Lumora::Current), {}};
    string data, status = "Local";
    std::future<string> request;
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
        if (!request.valid() || request.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return;
        try {
            auto raw = request.get();
            auto next = Lumora::Feed::Parse(raw, lang);
            if (Lumora::ParseVersion(next.latest) < Lumora::ParseVersion(feed.latest))
                throw std::runtime_error("Stale");
            feed = std::move(next);
            data = raw;
            page = 0;
            status = Lumora::Write("User/Feed.ini", data) ? "Online" : "SaveError";
        } catch (const std::exception&) {
            status = "Offline";
        }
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
            text("Lumora   " + string(Lumora::Current), a, y + 39, 24, ink);
            text(tr("Latest", "Bản phát hành") + "    " + feed.latest, a, y + 100, 21, muted);
            fit(feed.Newer() ? tr("Upgrade", "Có phiên bản mới")
                             : tr("Same", "Chưa thấy bản mới hơn trong dữ liệu này"),
                a, y + 151, 23, w - 40, ink);
            if (action(a, y + 197, 261, 44, Icon::Expand, tr("Release", "Mở trang phát hành"), 1))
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
