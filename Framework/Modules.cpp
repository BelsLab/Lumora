#include "Modules.hpp"
#include <algorithm>
#include <stdexcept>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
namespace Lumora {
namespace {
namespace fs = std::filesystem;
using namespace ABI;
struct Handle {
#ifdef _WIN32
    HMODULE h;
    explicit Handle(const fs::path& file)
        : h(LoadLibraryExW(file.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {}
    ~Handle() {
        if (h)
            FreeLibrary(h);
    }
#else
    void* h;
    explicit Handle(const fs::path& file) : h(dlopen(file.c_str(), RTLD_NOW | RTLD_LOCAL)) {}
    ~Handle() {
        if (h)
            dlclose(h);
    }
#endif
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    const Descriptor& get(const fs::path& file) const {
        if (!h)
            throw std::runtime_error("load");
#ifdef _WIN32
        auto symbol = GetProcAddress(h, "LumoraModuleV1");
#else
        auto symbol = dlsym(h, "LumoraModuleV1");
#endif
        if (!symbol)
            throw std::runtime_error("symbol");
        auto d = reinterpret_cast<const Descriptor* (*)() noexcept>(symbol)();
        if (!d || d->version != ABI::Version || d->size != sizeof(Descriptor) || !d->id || !d->title ||
            !d->create || !d->destroy || !d->run)
            throw std::runtime_error("ABI");
        if (file.stem() != d->id || Text(d->id) == "General" || !*d->title || d->subject < 0 ||
            d->subject > 2 || d->grade < MinGrade || d->grade > MaxGrade || !std::isfinite(d->height) ||
            d->height <= 0 || !std::isfinite(d->target.x) || !std::isfinite(d->target.y) ||
            !std::isfinite(d->target.z))
            throw std::runtime_error("metadata");
        return *d;
    }
};
Text view(Slice s) {
    return s.n ? Text(s.p, s.n) : Text{};
}
Label label(Name l) {
    return {view(l.key), view(l.value)};
}
int draw(void* p, Call* c) noexcept {
    try {
        auto& g = *static_cast<Graphics*>(p);
        auto& q = *c;
        switch (q.op) {
        case Op::Line:
            g.Line(q.a, q.b, q.tint, q.x);
            break;
        case Op::Arrow:
            g.Arrow(q.a, q.b, q.tint);
            break;
        case Op::Sphere:
            g.Sphere(q.a, q.x, q.tint);
            break;
        case Op::Cylinder:
            g.Cylinder(q.a, q.b, q.x, q.tint);
            break;
        case Op::Box:
            g.Box(q.a, q.b, q.tint);
            break;
        case Op::Triangle:
            g.Triangle(q.a, q.b, q.c, q.tint);
            break;
        case Op::Polyline:
            g.Polyline({q.points, q.count}, q.tint, q.x);
            break;
        case Op::Caption:
            g.Caption(q.a, label(q.label), q.tint);
            break;
        case Op::Number:
            g.Number(q.a, q.x, view(q.unit), q.index);
            break;
        default:
            return -1;
        }
        return 0;
    } catch (...) {
        return -1;
    }
}
int control(void* p, Call* c) noexcept {
    try {
        auto& ui = *static_cast<UI*>(p);
        auto& q = *c;
        auto l = label(q.label);
        switch (q.op) {
        case Op::Button:
            return ui.Button(l);
        case Op::Slider:
            return ui.Slider(l, q.x, q.y, q.z, q.step);
        case Op::Toggle: {
            bool b = q.index;
            bool r = ui.Toggle(l, b);
            q.index = b;
            return r;
        }
        case Op::Choice: {
            std::vector<Label> opts;
            opts.reserve(q.count);
            for (size_t i = 0; i < q.count; i++)
                opts.push_back(label(q.names[i]));
            return ui.Choice(l, q.index, opts);
        }
        case Op::Readout:
            ui.Readout(l, q.x, view(q.unit), q.index);
            return 0;
        case Op::Drag:
            return ui.DragXY(view(q.unit), q.a, q.b, q.c);
        default:
            return -1;
        }
    } catch (...) {
        return -1;
    }
}
struct Instance final : Simulation {
    Handle lib;
    const Descriptor& d;
    void* state;
    explicit Instance(const Entry& e) : lib(e.path), d(lib.get(e.path)), state(d.create()) {
        if (!state)
            throw std::runtime_error("create");
    }
    ~Instance() {
        d.destroy(state);
    }
    void call(unsigned mode, double dt, void* host, Invoke fn) const {
        if (d.run(state, mode, dt, host, fn))
            throw std::runtime_error("module call");
    }
    void Controls(UI& ui) override {
        call(0, 0, &ui, control);
    }
    void Update(double dt) override {
        call(1, dt, nullptr, nullptr);
    }
    void Draw(Graphics& g) const override {
        call(2, 0, &g, draw);
    }
};
}
std::unique_ptr<Simulation> Entry::create() const {
    return std::make_unique<Instance>(*this);
}
const Entry* Modules::find(Text id) const {
    auto match = std::find_if(entries.begin(), entries.end(), [id](const auto& entry) { return entry.id == id; });
    return match == entries.end() ? nullptr : &*match;
}
const Entry* Modules::planLesson(const LessonPlan& plan, Text current, int direction) const {
    if (direction != -1 && direction != 1)
        return nullptr;
    const auto& ids = plan.Ids();
    auto index = int(std::find(ids.begin(), ids.end(), current) - ids.begin());
    if (current.empty())
        index = -1;
    else if (index == int(ids.size()))
        return nullptr;
    for (index += direction; index >= 0 && index < int(ids.size()); index += direction)
        if (auto entry = find(ids[index]))
            return entry;
    return nullptr;
}
void Modules::scan(const fs::path& folder) {
    Modules next;
#ifdef _WIN32
    constexpr auto ext = ".dll";
#else
    constexpr auto ext = ".so";
#endif
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        auto path = fs::absolute(it->path());
        if (path.extension() != ext)
            continue;
        try {
            if (!fs::is_regular_file(it->symlink_status()))
                throw std::runtime_error("file");
            Handle lib(path);
            auto& d = lib.get(path);
            next.entries.push_back({d.id,
                                    d.title,
                                    Subject(d.subject),
                                    d.grade,
                                    {d.orbit ? View::Orbit : View::Flat, d.target, d.height},
                                    bool(d.animated),
                                    path});
        } catch (const std::exception& e) {
            next.errors.push_back(path.filename().string() + ": " + e.what());
        }
    }
    if (ec)
        next.errors.push_back(ec.message());
    std::sort(next.entries.begin(), next.entries.end(),
              [](auto& a, auto& b) { return std::tie(a.grade, a.id) < std::tie(b.grade, b.id); });
    *this = std::move(next);
}
}
