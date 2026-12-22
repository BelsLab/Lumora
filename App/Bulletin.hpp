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
    void draw(bool news) {
        float x = (W - 960) / 2;
        text(news ? tr("NewsTitle", "Tin mới") : tr("UpdateTitle", "Cập nhật"), x, 166, 39, ink);
        string buttonText = request.valid() ? tr("Checking", "Đang kiểm tra…")
                            : news          ? tr("Refresh", "Làm mới")
                                            : tr("Check", "Kiểm tra ngay");
        if (button(x + 705, 137, 255, Icon::RotateCcw, buttonText, 1) && !request.valid()) {
            try {
                request = std::async(std::launch::async, Lumora::FetchFeed);
            } catch (...) {
                status = "Offline";
            }
        }
        rect(x, 225, 960, 359, WHITE, 14);
        if (news) {
            if (!feed.stories.empty()) {
                auto& story = feed.stories.at(page);
                text(story.date, x + 34, 267, 20, blue);
                fit(story.title, x + 34, 321, 30, 881, ink);
                wrap(story.body, x + 34, 378, 875, 24, 6);
                if (feed.stories.size() > 1) {
                    if (button(x, 603, 164, Icon::ArrowLeft, tr("Previous", "Trước")))
                        page = std::max(0, page - 1);
                    text(std::to_string(page + 1) + " / " + std::to_string(feed.stories.size()), W / 2, 630,
                         21, ink, true, .5);
                    if (button(x + 795, 603, 165, Icon::StepForward, tr("Next", "Tiếp")))
                        page = std::min(int(feed.stories.size()) - 1, page + 1);
                }
            }
        } else {
            text(tr("Current", "Đang dùng") + "    " + string(Lumora::Current), x + 36, 286, 23, muted);
            text(tr("Latest", "Bản phát hành") + "    " + feed.latest, x + 36, 344, 23, muted);
            text(feed.Newer() ? tr("Upgrade", "Có phiên bản mới")
                              : tr("Same", "Chưa thấy bản mới hơn trong dữ liệu này"),
                 x + 36, 416, 29, ink);
            if (button(x + 36, 478, 300, Icon::Expand, tr("Release", "Mở trang phát hành"), 1))
                OpenURL("https://github.com/BelsLab/Lumora/releases");
        }
        string message = status == "Online"      ? "Đã kiểm tra trực tuyến"
                         : status == "Offline"   ? "Mất kết nối • Đang dùng dữ liệu đã lưu"
                         : status == "Cached"    ? "Dữ liệu đã lưu"
                         : status == "SaveError" ? "Không lưu được dữ liệu"
                                                 : "Dữ liệu ngoại tuyến";
        text(tr(status, message), x, 703, 21, muted);
        text(tr("Connection", "Chỉ kết nối GitHub khi bạn yêu cầu."), x, 747, 20, muted, false);
    }
};
