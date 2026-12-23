#include <Lumora.hpp>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <string>
#include <utility>

using namespace Lumora;

namespace {
namespace Desk {
constexpr Color Navy{22, 46, 72};
constexpr Color Slate{68, 88, 113};
constexpr Color Sea{0, 113, 103};
constexpr Color Leaf{19, 139, 90};
constexpr Color Sky{23, 99, 180};
constexpr Color Plum{107, 65, 171};
constexpr Color Fire{183, 64, 29};
constexpr Color Sun{231, 144, 19};
constexpr Color Grid{201, 216, 229};
constexpr Color Mist{235, 243, 249};
constexpr Color Water{88, 179, 224};
constexpr Color Paper{248, 251, 254};
constexpr double pi = std::numbers::pi;
using Point = Vec3;
using std::string;

double length(Point a) {
    return std::hypot(a.x, a.y, a.z);
}

double dot(Point a, Point b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Point cross(Point a, Point b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Point normal(Point a) {
    double magnitude = length(a);
    return magnitude > 1e-10 ? a * (1. / magnitude) : Point{};
}

Point polar(double radius, double angle) {
    return {radius * std::cos(angle), radius * std::sin(angle)};
}

Color blend(Color a, Color b, double t) {
    auto channel = [&](int x, int y) {
        return static_cast<unsigned char>(std::clamp(std::lround(x + (y - x) * t), 0L, 255L));
    };
    return {channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b), channel(a.a, b.a)};
}

string number(double value, int precision = 2) {
    if (!std::isfinite(value))
        return "-";
    if (std::abs(value) < 1e-12)
        value = 0;
    bool scientific =
        std::abs(value) > 99999. || (value != 0 && std::abs(value) < .5 * std::pow(.1, precision));
    std::array<char, 64> buffer{};
    auto format = scientific ? std::chars_format::scientific : std::chars_format::fixed;
    auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, format,
                                scientific ? 2 : precision);
    if (result.ec != std::errc{})
        return "?";
    string s(buffer.data(), result.ptr);
    if (!scientific && s.find('.') != string::npos) {
        while (s.back() == '0')
            s.pop_back();
        if (s.back() == '.')
            s.pop_back();
    }
    std::replace(s.begin(), s.end(), '.', ',');
    return s;
}

void label(Graphics& g, Point p, Text text, Color c = Navy) {
    g.Caption(p, Tr(text, text), c);
}

void box(Graphics& g, Point p, double w, double h, Color color) {
    if (w > 0 && h > 0)
        g.Box(p, {w, h, .012}, color);
}

void capsule(Graphics& g, Point a, Point b, double radius, Color color) {
    g.Cylinder(a, b, radius, color);
    g.Sphere(a, radius, color);
    g.Sphere(b, radius, color);
}

void panel(Graphics& g, Point p, double w, double h, double r, Color color) {
    r = std::min({r, w * .49, h * .49});
    box(g, p, w - 2 * r, h, color);
    box(g, p, w, h - 2 * r, color);
    for (double x : {-.5, .5})
        for (double y : {-.5, .5})
            g.Sphere(p + Point{x * (w - 2 * r), y * (h - 2 * r)}, r, color);
}

void ellipse(Graphics& g, Point p, double rx, double ry, Color color, double begin = 0, double end = 2 * pi,
             double width = 3) {
    std::array<Point, 65> curve;
    for (size_t i = 0; i < curve.size(); i++) {
        double a = begin + (end - begin) * i / (curve.size() - 1);
        curve[i] = p + Point{rx * std::cos(a), ry * std::sin(a)};
    }
    g.Polyline(curve, color, width);
}

void dash(Graphics& g, Point a, Point b, Color color, double width = 2, double period = .19) {
    int n = std::clamp(int(std::ceil(length(b - a) / period)), 1, 120);
    for (int i = 0; i < n; i++)
        g.Line(a + (b - a) * (double(i) / n), a + (b - a) * ((i + .54) / n), color, width);
}

void vector(Graphics& g, Point a, Point b, Color color, double size = 1, bool volume = false) {
    Point d = b - a;
    double magnitude = length(d);
    if (magnitude < 1.e-5)
        return;
    Point axis = d * (1. / magnitude);
    double head = std::min(.315 * size, magnitude * .47);
    double half = head * .49;
    double shaft = std::min(.039 * size, .46 * half);
    Point neck = b - axis * head;
    if (volume) {
        Point first = normal(cross(axis, std::abs(axis.z) < .85 ? Point{0, 0, 1} : Point{1, 0, 0}));
        Point second = cross(axis, first);
        g.Cylinder(a, neck, shaft, color);
        for (int i = 0; i < 16; i++) {
            auto vertex = [&](int k) {
                double angle = 2 * pi * k / 16;
                return neck + (first * std::cos(angle) + second * std::sin(angle)) * half;
            };
            g.Triangle(vertex(i), vertex(i + 1), b, blend(color, Navy, .14 + .12 * std::sin(i * pi / 8)));
            g.Triangle(vertex(i + 1), vertex(i), neck, color);
        }
        return;
    }
    Point side = normal(Point{-axis.y, axis.x});
    if (length(side) < .01)
        return;
    auto paint = [&](double margin, Color ink) {
        Point edge = side * (half + 1.6 * margin);
        Point stem = side * (shaft + margin);
        Point root = neck - axis * margin;
        g.Triangle(a + stem, a - stem, neck + stem, ink);
        g.Triangle(a - stem, neck - stem, neck + stem, ink);
        g.Triangle(root + edge, root - edge, b + axis * (2 * margin), ink);
    };
    paint(std::min(.018, shaft * .65), White);
    paint(0, color);
}

void bead(Graphics& g, Point p, double r, Color color) {
    if (r < .14 || color.a < 220 || (color.r > 227 && color.g > 227 && color.b > 227)) {
        g.Sphere(p, r, color);
        return;
    }
    g.Sphere(p, r, blend(color, Navy, .31));
    for (int j = 0; j < 7; j++) {
        double f = j / 7.;
        g.Sphere(p + Point{-.26 * r, .32 * r} * f, r * (.93 - .52 * f),
                 blend(color, White, .03 + .25 * f * f));
    }
    g.Sphere(p + Point{-.32 * r, .4 * r}, r * .15, blend(color, White, .70));
}

struct Projection final : Graphics {
    Graphics& out;
    double scale;
    Point offset;
    bool captions;
    bool volume;
    bool shade;

    Projection(Graphics& target, double ratio, Point origin, bool labels, bool orbit, bool lighting = true)
        : out(target), scale(ratio), offset(origin), captions(labels), volume(orbit), shade(lighting) {}

    Point map(Point p) const {
        return offset + p * scale;
    }

    double weight(double w) const {
        return std::clamp((w >= 2 ? w * 1.28 : w) * std::sqrt(scale), 1., 26.);
    }

    void Line(Point a, Point b, Color c, double w) override {
        if (length(b - a) > 1e-8)
            out.Line(map(a), map(b), c, weight(w));
    }

    void Arrow(Point a, Point b, Color c) override {
        vector(out, map(a), map(b), c, std::sqrt(scale), volume);
    }

    void Sphere(Point p, double r, Color c) override {
        if (r <= 0)
            return;
        if (volume || !shade)
            out.Sphere(map(p), r * scale, c);
        else
            bead(out, map(p), r * scale, c);
    }

    void Box(Point p, Point size, Color c) override {
        out.Box(map(p), size * scale, c);
    }

    void Cylinder(Point a, Point b, double r, Color c) override {
        if (length(b - a) > 1e-8 && r > 0)
            out.Cylinder(map(a), map(b), r * scale, c);
    }

    void Triangle(Point a, Point b, Point d, Color c) override {
        out.Triangle(map(a), map(b), map(d), c);
    }

    void Polyline(std::span<const Point> path, Color c, double w) override {
        if (path.size() < 2)
            return;
        std::array<Point, 128> part{};
        size_t start = 0;
        while (start + 1 < path.size()) {
            size_t n = std::min(part.size(), path.size() - start);
            for (size_t i = 0; i < n; i++)
                part[i] = map(path[start + i]);
            out.Polyline({part.data(), n}, c, weight(w));
            start += n - 1;
        }
    }

    void Caption(Point p, Label l, Color c) override {
        if (captions)
            out.Caption(map(p), l, c);
    }

    void Number(Point p, double v, Text unit, int digits) override {
        if (!captions)
            return;
        string s = number(v, digits);
        if (!unit.empty())
            s += " " + string(unit);
        label(out, map(p), s);
    }
};

struct Reading {
    string key, name, units, display;
    double value = 0;
    int digits = 2;
    bool numeric = true;

    string describe(bool includeUnit = true) const {
        if (!numeric)
            return display;
        string formatted = number(value, digits);
        if (includeUnit && !units.empty())
            formatted += " " + units;
        return formatted;
    }
};

struct Survey final : UI {
    std::array<Reading, 24> fields{};
    size_t count = 0;

    Reading* append(Label l) {
        if (count == fields.size())
            return nullptr;
        Reading& field = fields[count++];
        field.key = l.key;
        field.name = l.fallback;
        return &field;
    }

    bool Slider(Label l, double& v, double, double, double increment) override {
        if (auto field = append(l)) {
            field->value = v;
            field->digits = increment >= 1 ? 0 : increment >= .1 ? 1 : increment >= .01 ? 2 : 4;
        }
        return false;
    }

    bool Toggle(Label l, bool& enabled) override {
        if (auto field = append(l)) {
            field->numeric = false;
            field->display = enabled ? "Bật" : "Tắt";
        }
        return false;
    }

    bool Button(Label) override {
        return false;
    }

    bool Choice(Label l, int& i, std::span<const Label> items) override {
        if (auto field = append(l)) {
            field->numeric = false;
            if (i >= 0 && size_t(i) < items.size())
                field->display = items[i].fallback;
        }
        return false;
    }

    void Readout(Label l, double value, Text unit, int digits) override {
        if (auto field = append(l)) {
            field->value = value;
            field->digits = digits;
            field->units = unit;
        }
    }

    bool DragXY(Text, Point&, Point, Point) override {
        return false;
    }

    const Reading* find(Text key) const {
        for (size_t i = 0; i < count; i++)
            if (fields[i].key == key)
                return &fields[i];
        return nullptr;
    }

    template <class State> static Survey inspect(State state) {
        Survey result;
        state.Controls(result);
        return result;
    }
};

template <class State, size_t Capacity> class Recorder {
    struct Sample {
        State state{};
        double time = 0;
    };
    std::array<Sample, Capacity> samples{};
    size_t next = 0;
    size_t used = 0;

  public:
    void insert(const State& state, double time) {
        samples[next] = {state, time};
        next = (next + 1) % Capacity;
        used = std::min(used + 1, Capacity);
    }

    size_t size() const {
        return used;
    }

    const Sample& at(size_t index) const {
        size_t first = (next + Capacity - used) % Capacity;
        return samples[(first + std::min(index, used ? used - 1 : 0)) % Capacity];
    }

    void truncate(size_t count) {
        if (count >= used)
            return;
        next = (next + Capacity - (used - count)) % Capacity;
        used = count;
    }

    void erase(size_t index) {
        if (index >= used)
            return;
        for (size_t i = index; i + 1 < used; i++) {
            size_t k = (next + Capacity - used + i) % Capacity;
            samples[k] = samples[(k + 1) % Capacity];
        }
        truncate(used - 1);
    }
};

struct Navigation {
    enum Mode { Lab, Compare, Replay, Measure, Question };
    Mode mode = Lab;
    bool held = false;

    static Point center(int i) {
        return {(i - 2) * 2.085, -2.68};
    }

    bool update(UI& ui) {
        constexpr std::array<Text, 5> ids{"Desk.Lab", "Desk.Compare", "Desk.Replay", "Desk.Measure",
                                          "Desk.Question"};
        bool touching = false;
        Mode previous = mode;
        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {
                Point p = center(i) + Point{(j - 2) * .35, 0};
                string id = string(ids[i]) + std::to_string(j);
                if (ui.DragXY(id, p, p, p)) {
                    if (!held)
                        mode = Mode(i);
                    touching = true;
                }
            }
        }
        held = touching;
        return previous != mode;
    }

    void draw(Graphics& g) const {
        constexpr std::array names{Tr("Desk.Live", "Mô hình"), Tr("Desk.SideBySide", "Đối chiếu"),
                                   Tr("Desk.History", "Xem lại"), Tr("Desk.Tools", "Đo hình"),
                                   Tr("Desk.Challenge", "Vận dụng")};
        for (int i = 0; i < 5; i++) {
            Point p = center(i);
            bool selected = i == int(mode);
            panel(g, p, 1.99, .51, .095, selected ? Navy : Mist);
            if (selected)
                box(g, p + Point{0, -.235}, 1.45, .035, {52, 206, 173});
            g.Caption(p, names[i], selected ? White : Navy);
        }
    }
};

struct Problem {
    Text setting, prompt;
    std::array<Text, 3> answers;
    int solution;
    Text explanation;
};

struct Challenge {
    int choice = -1;
    int tries = 0;
    bool answered = false;
    bool hint = false;

    void controls(UI& ui, const Problem& task) {
        if (answered) {
            if (ui.Button(Tr("Task.Clear", "Hỏi lại"))) {
                choice = -1;
                answered = false;
                hint = false;
            }
            ui.Toggle(Tr("Task.Detail", "Giải thích"), hint);
            if (ui.Button(Tr("Task.Retry", "Xóa lượt trả lời")))
                *this = {};
            return;
        }
        for (int i = 0; i < 3; i++) {
            constexpr std::array commands{Tr("Task.A", "Chọn A"), Tr("Task.B", "Chọn B"),
                                          Tr("Task.C", "Chọn C")};
            if (ui.Button(commands[i])) {
                choice = i;
                tries++;
                answered = true;
                hint = choice != task.solution;
            }
        }
    }

    void draw(Graphics& g, const Problem& task) const {
        g.Caption({0, 2.18}, Tr("Task.Scene", task.setting), Sea);
        g.Caption({0, 1.62}, Tr("Task.Prompt", task.prompt), Navy);
        constexpr std::array<Text, 3> ids{"A", "B", "C"};
        constexpr std::array<Text, 3> keys{"Task.First", "Task.Second", "Task.Third"};
        for (int i = 0; i < 3; i++) {
            double y = .91 - .665 * i;
            bool right = answered && i == task.solution;
            bool wrong = answered && i == choice && !right;
            Color tint = right ? Sea : wrong ? Fire : Navy;
            panel(g, {0, y}, 8.65, .56, .11,
                  right   ? Color{215, 246, 234}
                  : wrong ? Color{255, 232, 220}
                          : Mist);
            g.Sphere({-3.95, y}, .213, tint);
            label(g, {-3.95, y}, ids[i], White);
            g.Caption({.15, y}, Tr(keys[i], task.answers[i]), tint);
            if (right) {
                g.Line({3.69, y}, {3.82, y - .11}, Sea, 5);
                g.Line({3.82, y - .11}, {4.05, y + .12}, Sea, 5);
            }
            if (wrong)
                for (int d : {-1, 1})
                    g.Line({3.72, y + d * .11}, {3.94, y - d * .11}, Fire, 5);
        }
        if (answered) {
            bool right = choice == task.solution;
            g.Caption({0, -1.2},
                      right ? Tr("Task.Yes", "Đúng rồi") : Tr("Task.No", "Xem lại phương án màu xanh"),
                      right ? Sea : Fire);
            if (hint)
                g.Caption({0, -1.84}, Tr("Task.Why", task.explanation), Navy);
            else
                g.Caption({0, -1.84}, Tr("Task.Explain", "Bật Giải thích để kiểm tra lập luận"), Slate);
        } else {
            g.Caption({0, -1.42}, Tr("Task.Before", "Chọn một đáp án và giải thích cho cả lớp"), Slate);
            if (tries)
                label(g, {0, -1.97}, "Lượt trả lời trước đó  " + std::to_string(tries), Sea);
        }
    }
};

struct Tools {
    enum Instrument { Angle, Scale, Pen, Focus };
    int instrument = Angle;
    Point pivot{-.65, -.57}, left{2.12, -.57}, right{.77, 1.27};
    Point lens{0, .14};
    double calibration = 1;
    double power = 1.65;
    bool guides = true;
    bool snapping = false;
    bool active = false;
    int paint = 0;
    int unit = 0;
    struct Stroke {
        Point p;
        int shade;
        bool first;
    };
    std::array<Stroke, 640> strokes{};
    size_t marked = 0;
    Point tip{-3.25, 1.37};

    static bool move(UI& ui, Text key, Point& p, bool snap) {
        Point next = p;
        if (!ui.DragXY(key, next, {-4.59, -1.83}, {4.59, 1.95}))
            return false;
        if (snap) {
            next.x = std::round(next.x * 4) * .25;
            next.y = std::round(next.y * 4) * .25;
        }
        p = next;
        return true;
    }

    void controls(UI& ui) {
        constexpr std::array names{Tr("Tool.Angle", "Góc"), Tr("Tool.Distance", "Thước"),
                                   Tr("Tool.Pen", "Bút"), Tr("Tool.Lens", "Kính phóng")};
        if (ui.Choice(Tr("Tool.Mode", "Dụng cụ"), instrument, names))
            active = false;
        if (instrument == Angle) {
            ui.Toggle(Tr("Tool.Grid", "Lưới tọa độ"), guides);
            ui.Toggle(Tr("Tool.Snap", "Bám lưới"), snapping);
            move(ui, "Tool.Center", pivot, snapping);
            move(ui, "Tool.LegA", left, snapping);
            move(ui, "Tool.LegB", right, snapping);
        }
        if (instrument == Scale) {
            ui.Slider(Tr("Tool.Cal", "Một ô lớn ứng với"), calibration, .1, 10, .1);
            constexpr std::array units{Tr("Tool.cm", "cm"), Tr("Tool.m", "m"), Tr("Tool.mm", "mm"),
                                       Tr("Tool.Box", "ô")};
            ui.Choice(Tr("Tool.Unit", "Đơn vị"), unit, units);
            move(ui, "Tool.LegA", left, snapping);
            move(ui, "Tool.LegB", right, snapping);
        }
        if (instrument == Focus) {
            ui.Slider(Tr("Tool.Zoom", "Độ phóng"), power, 1, 3, .05);
            ui.Toggle(Tr("Tool.Axes", "Tâm ngắm"), guides);
            Point probe = Point{3.15, .95} + lens * .316;
            if (ui.DragXY("Tool.CenterLens", probe, {1.74, .33}, {4.56, 1.57}))
                lens = (probe - Point{3.15, .95}) * (1. / .316);
        }
        if (instrument == Pen) {
            constexpr std::array paints{Tr("Tool.Red", "Đỏ"), Tr("Tool.Blue", "Lam"),
                                        Tr("Tool.Green", "Lục")};
            ui.Choice(Tr("Tool.Color", "Màu bút"), paint, paints);
            if (ui.Button(Tr("Tool.Undo", "Xóa nét cuối"))) {
                while (marked && !strokes[--marked].first) {
                }
                active = false;
            }
            if (ui.Button(Tr("Tool.Clear", "Xóa hết nét"))) {
                marked = 0;
                active = false;
            }
            bool held = move(ui, "Tool.Nib", tip, false);
            if (held && marked < strokes.size()) {
                if (!active || !marked || length(tip - strokes[marked - 1].p) > .032)
                    strokes[marked++] = {tip, paint, !active};
            }
            active = held;
        }
        if (ui.Button(Tr("Tool.Default", "Đặt lại dụng cụ")))
            *this = {};
    }

    static void drawGrid(Graphics& g) {
        Color major{116, 145, 175, 100}, minor{130, 155, 182, 50};
        for (int i = -18; i <= 18; i++) {
            double x = i * .25;
            g.Line({x, -1.92}, {x, 1.93}, i % 4 ? minor : major, i % 4 ? 1 : 2);
        }
        for (int i = -7; i <= 7; i++) {
            double y = i * .25;
            g.Line({-4.5, y}, {4.5, y}, i % 4 ? minor : major, i % 4 ? 1 : 2);
        }
    }

    static void handle(Graphics& g, Point p, Color color, Text name) {
        g.Sphere(p, .211, White);
        g.Sphere(p, .175, color);
        label(g, p, name, White);
    }

    void drawPen(Graphics& g) const {
        constexpr std::array palette{Fire, Sky, Sea};
        for (size_t i = 0; i < marked; i++) {
            const Stroke& step = strokes[i];
            if (i && !step.first)
                g.Line(strokes[i - 1].p, step.p, palette[step.shade], 5);
            g.Sphere(step.p, .032, palette[step.shade]);
        }
        handle(g, tip, palette[paint], "+");
        panel(g, {0, -2.12}, 7.64, .43, .1, White);
        g.Caption({0, -2.12},
                  marked == strokes.size() ? Tr("Tool.Full", "Bút đã đầy, xóa một nét để tiếp tục")
                                           : Tr("Tool.Mark", "Kéo dấu cộng để khoanh vùng cần chú ý"),
                  Navy);
    }

    void drawRuler(Graphics& g) const {
        Point delta = right - left;
        double span = length(delta);
        Point side = normal({-delta.y, delta.x});
        if (side.y < 0)
            side = side * (-1);
        g.Line(left, right, White, 10);
        g.Line(left, right, Sea, 5);
        if (span > .01) {
            Point direction = normal(delta);
            for (int i = 0; i <= std::floor(span * 10); i++) {
                Point p = left + direction * (i * .1);
                g.Line(p, p + side * (i % 10 == 0 ? .17 : i % 5 == 0 ? .115 : .064), Sea, 3);
            }
        }
        handle(g, left, Sea, "A");
        handle(g, right, Fire, "B");
        constexpr std::array<Text, 4> units{"cm", "m", "mm", "ô"};
        panel(g, {0, 2.18}, 8.6, .42, .08, White);
        label(g, {0, 2.18},
              "AB = " + number(span, 2) + " ô    ×    " + number(calibration, 1) + "    =    " +
                  number(calibration * span, 2) + " " + string(units[unit]),
              Sea);
        panel(g, {0, -2.13}, 9.52, .44, .09, White);
        g.Caption({0, -2.13}, Tr("Tool.Note", "Đo trên hình chiếu. Tự đặt tỉ lệ khi hình có thước chuẩn."),
                  Slate);
    }

    void drawAngle(Graphics& g) const {
        Point d1 = left - pivot, d2 = right - pivot;
        double start = std::atan2(d1.y, d1.x);
        double turn = std::atan2(cross(d1, d2).z, dot(d1, d2));
        double radius = std::min({.85, .72 * length(d1), .72 * length(d2)});
        if (radius > .04) {
            int count = std::max(1, int(std::ceil(std::abs(turn) * 24)));
            Point last = pivot + polar(radius, start);
            for (int j = 1; j <= count; j++) {
                Point p = pivot + polar(radius, start + turn * j / count);
                g.Triangle(pivot, last, p, {242, 181, 57, 94});
                last = p;
            }
            ellipse(g, pivot, radius, radius, Sun, start, start + turn, 5);
            int direction = turn < 0 ? -1 : 1;
            for (int i = 0; i <= std::abs(turn) * 36 / pi; i++) {
                double a = start + direction * i * pi / 36;
                g.Line(pivot + polar(radius, a), pivot + polar(radius + (i % 3 ? .045 : .088), a), Navy, 2);
            }
        }
        for (Point end : {left, right})
            g.Line(pivot, end, White, 9);
        g.Line(pivot, left, Sea, 5);
        g.Line(pivot, right, Fire, 5);
        handle(g, left, Sea, "A");
        handle(g, right, Fire, "B");
        handle(g, pivot, Navy, "O");
        panel(g, {0, -2.12}, 8.45, .46, .09, White);
        if (radius < .04)
            g.Caption({0, -2.12}, Tr("Tool.NoAngle", "Kéo A và B ra khỏi O"), Fire);
        else
            label(g, {0, -2.12},
                  "Góc AOB   " + number(std::abs(turn) * 180 / pi, 1) + "°       •       Kéo A, O hoặc B",
                  Navy);
    }

    template <class State> void draw(Graphics& g, const State& frozen) const {
        if (instrument == Focus) {
            Projection enlarged(g, power, lens * (-power), false, false);
            frozen.Draw(enlarged);
            if (guides) {
                ellipse(g, {0, 0}, .275, .275, Sky);
                for (int k = 0; k < 4; k++)
                    g.Line(polar(.18, k * pi / 2), polar(.42, k * pi / 2), Sky, 3);
            }
            box(g, {0, 4.51}, 30, 5, Paper);
            box(g, {0, -4.51}, 30, 5, Paper);
            label(g, {0, 2.22}, "Phóng " + number(power, 2) + " lần    •    Kéo tâm trên bản thu nhỏ", Navy);
            panel(g, {3.15, .95}, 3.45, 1.96, .11, Grid);
            panel(g, {3.15, .95}, 3.39, 1.90, .10, White);
            Projection minimap(g, .316, {3.15, .95}, false, false, false);
            frozen.Draw(minimap);
            Point focus = minimap.map(lens);
            ellipse(g, focus, .157, .157, Fire);
            g.Sphere(focus, .057, Fire);
            return;
        }
        Projection view(g, 1, {}, false, false);
        frozen.Draw(view);
        if (instrument == Scale || (instrument == Angle && guides))
            drawGrid(g);
        if (instrument == Pen)
            drawPen(g);
        if (instrument == Angle)
            drawAngle(g);
        if (instrument == Scale)
            drawRuler(g);
    }
};

template <class State> struct Playback {
    Recorder<State, 241> tape;
    double clock = 0;
    double cursor = 0;
    double speed = .5;
    bool running = false;
    bool showGhost = false;
    bool caption = true;
    bool loop = false;
    bool resume = false;
    double start = 0;
    double end = 0;

    void record(const State& state, double time) {
        if (!tape.size() || time - clock >= .049999) {
            tape.insert(state, time);
            clock = time;
        }
    }

    void open(const State& state, double time) {
        if (!tape.size() || std::abs(time - clock) > 1e-6)
            tape.insert(state, time);
        start = 0;
        end = double(tape.size() - 1);
        cursor = end;
        running = false;
        resume = false;
    }

    void advance(double dt) {
        if (!running)
            return;
        cursor += dt * speed * 20;
        if (cursor > end) {
            if (loop && end > start)
                cursor = start;
            else {
                cursor = end;
                running = false;
            }
        }
    }

    size_t frame() const {
        return size_t(std::lround(std::clamp(cursor, start, end)));
    }

    void controls(UI& ui) {
        if (tape.size() > 1 && ui.Slider(Tr("Replay.Cursor", "Khung hình"), cursor, 0, tape.size() - 1, 1)) {
            running = false;
            cursor = std::clamp(cursor, start, end);
        }
        if (ui.Toggle(Tr("Replay.Play", "Phát đoạn đã lưu"), running) && running && cursor >= end)
            cursor = start;
        if (ui.Button(Tr("Replay.Continue", "Tiếp tục từ đây")))
            resume = true;
        ui.Slider(Tr("Replay.Speed", "Tốc độ phát"), speed, .1, 1.5, .1);
        if (ui.Button(Tr("Replay.Back", "Lùi một khung"))) {
            running = false;
            cursor = std::max(start, cursor - 1);
        }
        if (ui.Button(Tr("Replay.Forward", "Tiến một khung"))) {
            running = false;
            cursor = std::min(end, cursor + 1);
        }
        ui.Toggle(Tr("Replay.Repeat", "Lặp đoạn"), loop);
        if (ui.Button(Tr("Replay.MarkA", "Đặt đầu đoạn")) && cursor < end)
            start = std::round(cursor);
        if (ui.Button(Tr("Replay.MarkB", "Đặt cuối đoạn")) && cursor > start)
            end = std::round(cursor);
        ui.Toggle(Tr("Replay.Legend", "Chú thích"), caption);
        ui.Toggle(Tr("Replay.Compare", "Đặt cạnh khung đầu"), showGhost);
        if (ui.Button(Tr("Replay.All", "Cả đoạn"))) {
            start = 0;
            end = double(tape.size() - 1);
        }
    }

    void restore(State& state, double& time) {
        auto index = frame();
        state = tape.at(index).state;
        time = tape.at(index).time;
        tape.truncate(index + 1);
        clock = time;
        resume = false;
    }

    void draw(Graphics& g) const {
        if (!tape.size())
            return;
        const auto& now = tape.at(frame());
        if (showGhost) {
            const auto& earlier = tape.at(size_t(start));
            Projection first(g, .52, {-2.62, .15}, false, false);
            Projection second(g, .52, {2.62, .15}, false, false);
            earlier.state.Draw(first);
            now.state.Draw(second);
            label(g, {-2.62, 1.92}, "A    " + number(earlier.time, 2) + " s", Plum);
            label(g, {2.62, 1.92}, "B    " + number(now.time, 2) + " s", Sea);
            g.Line({0, -1.5}, {0, 1.6}, Grid, 2);
        } else {
            Projection view(g, .88, {0, .29}, caption, State::camera.view == View::Orbit);
            now.state.Draw(view);
        }
        double last = std::max(1., double(tape.size()) - 1.);
        auto position = [&](double i) { return Point{-3.16 + 6.25 * i / last, -2.075}; };
        capsule(g, position(0), position(last), .039, Grid);
        if (end > start)
            capsule(g, position(start), position(end), .041, Sea);
        for (size_t i = 0; i < tape.size(); i += 20) {
            Point p = position(i);
            g.Line(p + Point{0, .046}, p - Point{0, .046}, Navy, 2);
        }
        g.Sphere(position(cursor), .128, Navy);
        g.Sphere(position(cursor), .071, White);
        label(g, {-4.26, -2.075}, number(now.time, 2) + " s", Sea);
        label(g, {4.21, -2.075}, number(speed, 1) + " ×", Slate);
    }
};

template <class State> struct Notebook {
    Recorder<State, 8> records;
    int mode = 0;
    int field = 0;
    double index = 0;
    double row = 0;
    bool restore = false;
    bool freeze = false;
    bool bars = false;
    bool join = true;

    void save(const State& state, double time) {
        records.insert(state, time);
        index = double(records.size() - 1);
        row = 0;
        field = 0;
    }

    size_t chosen() const {
        return std::min(size_t(std::max(0L, std::lround(index))), records.size() - 1);
    }

    void controls(UI& ui, const State& live, double time) {
        constexpr std::array pages{Tr("Book.Pair", "Hai hình"), Tr("Book.Table", "Bảng số"),
                                   Tr("Book.Plot", "Biến đổi")};
        if (ui.Button(Tr("Book.Save", "Lưu mốc hiện tại")))
            save(live, time);
        ui.Choice(Tr("Book.Page", "Cách xem"), mode, pages);
        if (ui.Button(Tr("Book.Load", "Dùng lại mốc A")))
            restore = true;
        if (records.size() > 1)
            ui.Slider(Tr("Book.Sample", "Mốc A từ 0"), index, 0, records.size() - 1, 1);
        else
            ui.Readout(Tr("Book.Samples", "Số mốc"), records.size(), "", 0);
        ui.Toggle(Tr("Book.Pause", "Dừng hình B"), freeze);
        if (ui.Button(Tr("Book.Remove", "Xóa mốc A")) && records.size() > 1) {
            records.erase(chosen());
            index = std::min(index, double(records.size() - 1));
        }
        auto survey = Survey::inspect(live);
        if (mode == 1 && survey.count > 5)
            ui.Slider(Tr("Book.Row", "Dòng đầu từ 0"), row, 0, double(survey.count - 5), 1);
        if (mode == 2 && survey.count) {
            if (ui.Button(Tr("Book.Next", "Đại lượng kế tiếp")))
                field = (field + 1) % int(survey.count);
            ui.Toggle(Tr("Book.Bars", "Cột"), bars);
            ui.Toggle(Tr("Book.Join", "Nối các mốc"), join);
        }
    }

    void pair(Graphics& g, const State& live) const {
        auto& saved = records.at(chosen());
        Projection left(g, .53, {-2.61, .22}, false, false);
        Projection right(g, .53, {2.61, .22}, false, false);
        panel(g, {-2.61, .22}, 5.05, 3.30, .11, White);
        panel(g, {2.61, .22}, 5.05, 3.30, .11, White);
        saved.state.Draw(left);
        live.Draw(right);
        label(g, {-2.61, 2.11},
              "A   •   Mốc " + std::to_string(chosen()) + "   /   " + number(saved.time, 2) + " s", Plum);
        g.Caption({2.61, 2.11},
                  freeze ? Tr("Book.Held", "B   •   Đang giữ hình") : Tr("Book.Current", "B   •   Hiện tại"),
                  Sea);
        dash(g, {0, -1.43}, {0, 1.76}, Grid, 3);
        auto before = Survey::inspect(saved.state);
        auto after = Survey::inspect(live);
        for (size_t i = 0; i < after.count; i++) {
            auto& b = after.fields[i];
            if (auto a = before.find(b.key); a && a->describe() != b.describe()) {
                label(g, {0, -1.76}, b.name, Slate);
                label(g, {-2.61, -2.1}, a->describe(), Plum);
                label(g, {2.61, -2.1}, b.describe(), Sea);
                return;
            }
        }
        g.Caption({0, -1.78}, Tr("Book.How", "Lưu mốc A, về Mô hình để đổi một điều kiện."), Slate);
        g.Caption({0, -2.16}, Tr("Book.How2", "Mở Đối chiếu lần nữa để xem hai kết quả."), Slate);
    }

    void table(Graphics& g, const State& live) const {
        auto before = Survey::inspect(records.at(chosen()).state);
        auto after = Survey::inspect(live);
        size_t first =
            std::min(size_t(std::max(0L, std::lround(row))), after.count > 5 ? after.count - 5 : 0);
        g.Caption({-3.07, 2.05}, Tr("Book.Name", "Đại lượng"), Navy);
        label(g, {-.36, 2.05}, "A" + std::to_string(chosen()), Plum);
        label(g, {1.68, 2.05}, "B", Sea);
        label(g, {3.84, 2.05}, "B − A", Navy);
        for (size_t i = first; i < std::min(first + 5, after.count); i++) {
            auto& b = after.fields[i];
            auto a = before.find(b.key);
            double y = 1.33 - .672 * (i - first);
            if ((i - first) % 2 == 0)
                panel(g, {0, y}, 10.25, .59, .09, Mist);
            g.Caption({-3.07, y}, Tr(b.key, b.name), Navy);
            label(g, {1.68, y}, b.describe(false), Sea);
            if (!a)
                continue;
            label(g, {-.36, y}, a->describe(false), Plum);
            if (a->numeric && b.numeric) {
                double change = b.value - a->value;
                string sign = change > 1e-10 ? "+" : "";
                label(g, {3.84, y}, sign + number(change, b.digits), Navy);
            } else
                label(g, {3.84, y}, a->display == b.display ? "=" : "Khác", Slate);
        }
        if (!after.count)
            g.Caption({0, 0}, Tr("Book.None", "Dùng Hai hình để đối chiếu bài này"), Fire);
        label(g, {0, -2.02},
              "Mốc lưu   " + std::to_string(records.size()) + " / 8     •     B là trạng thái hiện tại",
              Slate);
    }

    void graph(Graphics& g, const State& live) const {
        auto survey = Survey::inspect(live);
        if (!survey.count) {
            g.Caption({0, 0}, Tr("Book.Empty", "Bài này chưa có dữ liệu hiển thị"), Navy);
            return;
        }
        auto& current = survey.fields[size_t(field) % survey.count];
        label(g, {0, 2.13}, current.name + "  " + current.units, Navy);
        std::array<std::optional<double>, 9> values;
        double low = current.value, high = low;
        size_t total = records.size();
        for (size_t i = 0; i <= total; i++) {
            auto source = i < total ? Survey::inspect(records.at(i).state) : survey;
            auto f = source.find(current.key);
            if (!f)
                continue;
            if (!current.numeric) {
                if (i < 8) {
                    Point center{-2.45 + 4.9 * (i % 2), 1.25 - .72 * (i / 2)};
                    panel(g, center, 4.64, .61, .09, Mist);
                    label(g, center, "Mốc " + std::to_string(i) + "   " + f->describe(), Navy);
                }
                continue;
            }
            values[i] = f->value;
            low = std::min(low, f->value);
            high = std::max(high, f->value);
        }
        if (!current.numeric) {
            label(g, {0, -1.93}, "Hiện tại   " + current.describe(), Sea);
            return;
        }
        if (bars) {
            low = std::min(low, 0.);
            high = std::max(high, 0.);
        }
        if (high - low < 1e-12) {
            low -= .5;
            high += .5;
        }
        auto at = [&](size_t index, double v) {
            return Point{-3.53 + 7.52 * index / std::max(size_t(1), total),
                         -1.11 + 2.37 * (v - low) / (high - low)};
        };
        for (int i = 0; i <= 4; i++) {
            double v = low + i * (high - low) / 4;
            Point a = at(0, v);
            g.Line(a, at(total, v), Grid, 2);
            label(g, {-4.43, a.y}, number(v, std::max(current.digits, 2)), Slate);
        }
        for (size_t i = 0; i <= total; i++) {
            if (!values[i])
                continue;
            Point p = at(i, *values[i]);
            Color c = i == total ? Sea : i == chosen() ? Plum : Sky;
            if (bars) {
                Point origin = at(i, 0);
                box(g, (p + origin) * .5, .49, std::max(.016, std::abs(p.y - origin.y)), c);
            } else {
                if (join && i > 0 && values[i - 1])
                    g.Line(at(i - 1, *values[i - 1]), p, c, 4);
                g.Sphere(p, .107, c);
                g.Sphere(p, .044, White);
            }
            label(g, {p.x, -1.48}, i == total ? "B" : std::to_string(i), c);
        }
        label(g, {0, -2.06}, "B   " + current.describe() + "      •      Trục ngang theo thứ tự lưu", Sea);
    }

    void draw(Graphics& g, const State& live) const {
        if (!records.size())
            return;
        if (mode == 0)
            pair(g, live);
        if (mode == 1)
            table(g, live);
        if (mode == 2)
            graph(g, live);
    }
};

struct PanelUI final : UI {
    UI& target;
    size_t slots = 0;
    bool compact = false;
    explicit PanelUI(UI& host, bool brief) : target(host), compact(brief) {}

    bool accept() {
        size_t i = slots++;
        return !compact || i < 3;
    }

    bool Slider(Label key, double& value, double low, double high, double step) override {
        if (!accept())
            return false;
        double next = value;
        if (!target.Slider(key, next, low, high, step) || !std::isfinite(next))
            return false;
        if (step > 0)
            next = low + std::round((next - low) / step) * step;
        next = std::clamp(next, low, high);
        if (std::abs(value - next) < 1.e-10)
            return false;
        value = next;
        return true;
    }

    bool Toggle(Label key, bool& state) override {
        return accept() && target.Toggle(key, state);
    }

    bool Button(Label key) override {
        return accept() && target.Button(key);
    }

    bool Choice(Label key, int& i, std::span<const Label> items) override {
        if (!accept() || items.empty())
            return false;
        int selected = i;
        if (!target.Choice(key, selected, items))
            return false;
        int old = i;
        i = std::clamp(selected, 0, int(items.size() - 1));
        return old != i;
    }

    void Readout(Label key, double value, Text units, int digits) override {
        if (accept())
            target.Readout(key, value, units, digits);
    }

    bool DragXY(Text id, Point& p, Point low, Point high) override {
        Point next = p;
        if (!target.DragXY(id, next, low, high))
            return false;
        if (!std::isfinite(next.x) || !std::isfinite(next.y))
            return false;
        p.x = std::clamp(next.x, low.x, high.x);
        p.y = std::clamp(next.y, low.y, high.y);
        return true;
    }
};
}
}

namespace {
constexpr Color Teal{0, 116, 114}, Rust{190, 65, 31}, Fog{202, 219, 230}, Purple{100, 65, 185};
constexpr double Pi = std::numbers::pi;

struct Experiment final : Simulation {
    static constexpr Camera camera{View::Flat, {}, 8};

    static constexpr double low = 0, high = 50;
    double input = 25, parameter = 25, previous = 25, elapsed = 0;
    int page = 3;
    bool compare = false, visible = true, showQuestion = false, sweep = false;

    static double Evaluate(double x, double y) {
        return .1 * (y - x);
    }
    void Controls(UI& ui) override {
        if (ui.Slider(Tr("Input", "NaOH 0,1 M (mL)"), input, low, high, .1))
            sweep = false;
        ui.Slider(Tr("Parameter", "HCl 0,1 M (mL)"), parameter, 5, 40, 1);
        constexpr std::array views{Tr("Curve", "Đồ thị"), Tr("Table", "Bảng"), Tr("Predict", "Dự đoán"),
                                   Tr("Apparatus", "Dụng cụ")};
        if (ui.Choice(Tr("Page", "Xem"), page, views)) {
            if (page == 2) {
                visible = false;
                sweep = false;
            }
        }
        ui.Toggle(Tr("Reveal", "Kết quả"), visible);
        if (ui.Button(Tr("Capture", "Giữ đường chuẩn"))) {
            previous = parameter;
            compare = true;
        }
        ui.Toggle(Tr("Compare", "So sánh"), compare);
        ui.Toggle(Tr("Question", "Câu hỏi"), showQuestion);
        ui.Toggle(Tr("Scan", "Quét trục ngang"), sweep);
        if (ui.Button(Tr("Reset", "Mặc định")))
            *this = {};
        if (visible)
            ui.Readout(Tr("Result", "HCl dư có dấu"), Evaluate(input, parameter), "mmol", 3);
    }
    void Update(double dt) override {
        elapsed = std::fmod(elapsed + dt, 120.);
        if (sweep)
            input = low + (high - low) * (.5 - .5 * std::cos(Pi * elapsed / 4));
    }
    void Draw(Graphics& g) const override {
        if (page == 3) {
            using namespace Desk;
            const double result = Evaluate(input, parameter);
            [[maybe_unused]] double u = (input - low) / (high - low);
            g.Caption({0, 2.15},
                      showQuestion ? Tr("Inquiry", "Khi nào vừa đủ?")
                                   : Tr("Condition", "HCl + NaOH tạo NaCl và nước"),
                      Navy);
            auto indicator = [](double acidity) {
                constexpr std::array<Color, 8> colors{Color{186, 32, 62}, {237, 78, 46}, {242, 144, 31},
                                                      {223, 202, 36},     {66, 169, 87}, {10, 147, 169},
                                                      {58, 79, 187},      {118, 41, 144}};
                double p = std::clamp(acidity, 0., 14.) * .5;
                int i = std::min(6, int(p));
                return blend(colors[i], colors[i + 1], p - i);
            };
            auto beaker = [&](double center, double level, Color liquid) {
                double base = -1.14;
                double h = .17 + 2.09 * std::clamp(level, 0., 1.);
                for (int i = 0; i < 32; i++)
                    box(g, {center, base + h * (i + .5) / 32}, 2.12, h / 32 + .008,
                        blend(liquid, White, .11 + .22 * i / 32.));
                box(g, {center, base + h}, 2.12, .048, liquid);
                for (int side : {-1, 1}) {
                    double x = center + 1.10 * side;
                    g.Line({x, base}, {x, 1.29}, Slate, 4);
                    g.Line({x, 1.29}, {x + .14 * side, 1.45}, Slate, 4);
                }
                g.Line({center - 1.11, base}, {center + 1.11, base}, Navy, 5);
                g.Line({center - .86, base + .09}, {center - .86, 1.18}, {255, 255, 255, 185}, 8);
                for (int i = 1; i < 12; i++) {
                    double y = base + i * .19;
                    g.Line({center + .72, y}, {center + (i % 2 ? .88 : 1.04), y}, Navy, 2);
                }
            };
            double acidity = result == 0  ? 7.
                             : result > 0 ? -std::log10(result / (input + parameter))
                                          : 14 + std::log10(-result / (input + parameter));
            beaker(-2.66, (.25 + .7 * (input + parameter) / 90.), indicator(acidity));
            label(g, {-2.66, -1.54}, "Màu chỉ thị quy ước", Slate);
            for (int i = 0; i < 15; i++) {
                double x = -.38 + i * .33;
                box(g, {x, .18}, .318, .59, indicator(i));
                if (i % 2 == 0)
                    g.Number({x, -.41}, i, "", 0);
            }
            g.Arrow({-.38 + acidity * .33, 1.02}, {-.38 + acidity * .33, .52}, Navy);
            if (visible) {
                label(g, {1.95, 1.48}, "pH    " + number(acidity, 2), Navy);
                label(g, {1.95, -1.12},
                      acidity < 6.999   ? "Môi trường acid"
                      : acidity > 7.001 ? "Môi trường base"
                                        : "Trung tính ở 25 °C",
                      Sea);
            }

            if (visible)
                label(g, {0, -2.11}, "HCl dư có dấu    " + number(result, 3) + " mmol", Sea);
            else
                g.Caption({0, -2.11}, Tr("Inquiry", "Khi nào vừa đủ?"), Slate);
            return;
        }
        constexpr int samples = 160;
        std::array<double, samples + 1> values{}, reference{};
        double minimum = 0, maximum = 0;
        for (int i = 0; i <= samples; ++i) {
            double x = low + (high - low) * i / samples;
            values[i] = Evaluate(x, parameter);
            reference[i] = Evaluate(x, previous);
            minimum = std::min({minimum, values[i], compare ? reference[i] : 0.});
            maximum = std::max({maximum, values[i], compare ? reference[i] : 0.});
        }
        const double result = Evaluate(input, parameter);
        const double y = std::abs(result) < 1e-12 ? 0 : result;
        if (page == 1) {
            g.Caption({0, 2.05}, Tr("Data", "Đọc bảng • NaOH 0,1 M (mL)"));
            g.Caption({-2.99, 1.47}, Tr("Argument", "Đầu vào"));
            g.Caption({-.97, 1.47}, Tr("Active", "Hiện tại"), Teal);
            g.Caption({1.07, 1.47}, Tr("Default", "Chuẩn"), Purple);
            g.Caption({3.08, 1.47}, Tr("Diff", "Chênh lệch"), Rust);
            for (int i = 0; i < 6; i++) {
                double a = low + std::round((high - low) * i / (5. * .1)) * .1;
                a = std::clamp(a, low, high);
                double row = 1. - .47 * i;
                if (i % 2 == 0)
                    g.Box({0, row}, {8., .43, .04}, {228, 239, 245});
                g.Number({-2.99, row}, a, "", 2);
                if (!visible)
                    continue;
                double b = Evaluate(a, parameter), c = Evaluate(a, previous);
                g.Number({-.97, row}, b, "", 3);
                g.Number({1.07, row}, c, "", 3);
                g.Number({3.08, row}, b - c, "", 3);
            }
            g.Caption({0, -1.99}, Tr("Units", "Kết quả • mmol   /   Chênh lệch = hiện tại trừ chuẩn"));
            return;
        }
        if (page == 2) {
            double other =
                std::clamp(input + (input < .5 * (low + high) ? 1 : -1) *
                                       std::max(.1 * 1., std::round((high - low) / (.1 * 4.)) * .1),
                           low, high);
            double z = Evaluate(other, parameter);
            g.Caption({0, 2.02}, Tr("Prediction", "B lớn hơn, nhỏ hơn hay bằng A?"));
            g.Caption({0, 1.44}, Tr("Measure", "NaOH 0,1 M (mL)"));
            g.Number({-2, .93}, input, "", 2);
            g.Number({2, .93}, other, "", 2);
            g.Caption({-2, .29}, Tr("CaseA", "A"), Teal);
            g.Caption({2, .29}, Tr("CaseB", "B"), Purple);
            if (visible) {
                g.Number({-2, -.35}, y, "mmol", 4);
                g.Number({2, -.35}, z, "mmol", 4);
                double scale = 1.4 / std::max({1.e-10, std::abs(y), std::abs(z)});
                for (double j : {-1., 1.}) {
                    Vec3 p{2 * j, -1.09};
                    double amount = j < 0 ? y : z;
                    g.Line(p - Vec3{1.48, 0}, p + Vec3{1.48, 0}, Fog, 4);
                    if (std::abs(amount) > 1.e-12)
                        g.Arrow(p, p + Vec3{amount * scale, 0}, j < 0 ? Teal : Purple);
                    g.Sphere(p, .052, Ink);
                }
                g.Caption({0, -1.95}, Tr("Relation", "HCl + NaOH tạo NaCl và nước"));
            } else
                g.Caption({0, -1.42}, Tr("Guess", "Bật Kết quả để kiểm tra"));
            return;
        }
        minimum = std::min(minimum, y);
        maximum = std::max(maximum, y);
        const double width = std::max(1e-14, maximum - minimum);
        const double u = (input - low) / (high - low);
        [[maybe_unused]] const double v = (parameter - (5)) / double((40) - (5));
        [[maybe_unused]] const double phase = elapsed * 2 * Pi;
        auto point = [&](double a, double b) {
            return Vec3{-.51 + 4.45 * a, -1.04 + 2.14 * (b - minimum) / width};
        };
        g.Caption({0, 2.12},
                  showQuestion ? Tr("Prompt", "Khi nào vừa đủ?") : Tr("Law", "HCl + NaOH tạo NaCl và nước"));
        g.Caption({1.68, 1.53}, Tr("Output", "HCl dư có dấu (mmol)"), Teal);
        g.Caption({1.68, -1.68}, Tr("Axis", "NaOH 0,1 M (mL)"));
        g.Caption({-2.75, 1.53}, Tr("Variable", "HCl 0,1 M (mL)"), Purple);
        g.Number({-2.75, 1.04}, parameter, "", 2);
        for (int i = 0; i <= 4; ++i) {
            double f = i * .25;
            g.Line(point(f, minimum), point(f, maximum), Fog, 1);
            g.Line(point(0, minimum + width * f), point(1, minimum + width * f), Fog, 1);
        }
        g.Line(point(0, 0), point(1, 0), Ink);
        g.Number({-.51, -1.34}, low, "", 2);
        g.Number({3.94, -1.34}, high, "", 2);
        g.Line(point(u, minimum), point(u, maximum), Gold, 2);
        if (visible) {
            g.Number({-.94, 1.13}, maximum, "", 2);
            g.Number({-.94, -1.06}, minimum, "", 2);
            for (int i = 1; i <= samples; i++) {
                double a = double(i - 1) / samples, b = double(i) / samples;
                if (compare && i % 4 < 2)
                    g.Line(point(a, reference[i - 1]), point(b, reference[i]), Purple, 3);
                g.Line(point(a, values[i - 1]), point(b, values[i]), Teal, 3);
            }
            g.Sphere(point(u, y), .105, Rust);
            g.Number({-2.75, -1.39}, y, "mmol", 3);
            g.Caption({0, -2.16},
                      compare ? Tr("Guide", "Tím đứt nét • đường chuẩn")
                              : Tr("Answer", "Giá trị âm biểu thị lượng base dư"),
                      Teal);
        } else {
            g.Caption({-2.75, -1.39}, Tr("GuessChart", "Dự đoán?"), Rust);
            g.Caption({0, -2.16}, Tr("Ask", "Bật Kết quả để kiểm tra"), Teal);
        }
        for (int i = 0; i < 11; i++) {
            double x = -4 + 2.5 * i / 10;
            g.Line({x, -.24}, {x, i % 5 == 0 ? .05 : -.09}, Ink);
        }
        g.Line({-4, -.24}, {-1.5, -.24}, Ink);
        g.Sphere({-4 + 2.5 * u, -.24}, .105, Blue);
        g.Number({-2.75, .44}, input, "", 3);
    }
};
}

namespace {
struct Neutralization final : Simulation {
    static constexpr Camera camera{Experiment::camera.view, {}, 9.2};
    static constexpr Desk::Problem task = {"Có 25 mL HCl 0,1 M, thêm 20 mL NaOH 0,1 M.",
                                           "Sau phản ứng chất nào dư?",
                                           {"Không còn acid hay base dư", "NaOH", "HCl"},
                                           2,
                                           "Phản ứng theo tỉ lệ 1 với 1, HCl còn dư 0,5 mmol."};
    Experiment live{};
    Desk::Navigation tabs;
    Desk::Playback<Experiment> replay;
    Desk::Notebook<Experiment> notebook;
    Desk::Tools tools;
    Desk::Challenge exercise;
    double elapsed = 0;
    double rate = 1;
    bool lighting = true;
    bool compact = false;
    bool running = true;
    bool showLabels = true;
    bool hold = false;
    int speedOption = 1;
    double checkpoint = 0;
    bool stopwatch = false;

    Neutralization() {
        replay.tape.insert(live, 0);
        notebook.save(live, 0);
    }

    void select(Desk::Navigation::Mode page) {
        tabs.mode = page;
        if (page == Desk::Navigation::Replay)
            replay.open(live, elapsed);
        if (page == Desk::Navigation::Measure)
            tools.active = false;
        if (page == Desk::Navigation::Compare)
            notebook.restore = false;
    }

    void singleStep(double seconds) {
        int ticks = std::max(1, int(std::round(seconds * 120)));
        for (int i = 0; i < ticks; i++) {
            live.Update(1. / 120);
            elapsed += 1. / 120;
            replay.record(live, elapsed);
        }
    }

    void displayControls(UI& ui) {
        constexpr std::array names{Tr("Display.Slow", "Chậm"), Tr("Display.Normal", "Chuẩn"),
                                   Tr("Display.Fast", "Nhanh")};
        if (ui.Choice(Tr("Display.Speed", "Tốc độ"), speedOption, names))
            rate = std::array{.25, 1., 2.}[speedOption];
        ui.Toggle(Tr("Display.Labels", "Hiện chữ trên hình"), showLabels);
        ui.Toggle(Tr("Display.Lighting", "Tạo khối"), lighting);
        if (ui.Button(Tr("Display.Tick", "Tiến 0,1 s"))) {
            running = false;
            singleStep(.1);
        }
        ui.Toggle(Tr("Display.Play", "Chạy thời gian"), running);
        if (ui.Button(Tr("Display.Save", "Ghi mốc đối chiếu")))
            notebook.save(live, elapsed);
        if (ui.Button(Tr("Display.StartWatch", "Bắt đầu bấm giờ"))) {
            checkpoint = elapsed;
            stopwatch = true;
            hold = false;
        }
        if (ui.Button(Tr("Display.StopWatch", "Dừng bấm giờ")) && stopwatch && !hold) {
            checkpoint = elapsed - checkpoint;
            hold = true;
        }
        if (ui.Button(Tr("Display.ClearWatch", "Ẩn đồng hồ")))
            stopwatch = false;
    }

    void Controls(UI& ui) override {
        using Page = Desk::Navigation;
        if (tabs.update(ui))
            select(tabs.mode);
        switch (tabs.mode) {
        case Page::Lab: {
            Desk::PanelUI panel(ui, compact);
            live.Controls(panel);
        }
            ui.Toggle(Tr("Desk.Essentials", "Chỉ ba nút chính"), compact);
            if (!compact)
                displayControls(ui);
            break;
        case Page::Compare:
            notebook.controls(ui, live, elapsed);
            if (notebook.restore) {
                live = notebook.records.at(notebook.chosen()).state;
                notebook.restore = false;
                replay.tape.insert(live, elapsed);
                select(Page::Lab);
            }
            break;
        case Page::Replay:
            replay.controls(ui);
            if (replay.resume) {
                replay.restore(live, elapsed);
                running = true;
                stopwatch = false;
                select(Page::Lab);
            }
            break;
        case Page::Measure:
            tools.controls(ui);
            break;
        case Page::Question:
            exercise.controls(ui, task);
            break;
        }
    }

    void Update(double dt) override {
        using Page = Desk::Navigation;
        if (!std::isfinite(dt) || dt <= 0)
            return;
        if (tabs.mode == Page::Replay) {
            replay.advance(dt);
            return;
        }
        if (tabs.mode == Page::Compare && notebook.freeze)
            return;
        if (tabs.mode != Page::Lab && tabs.mode != Page::Compare)
            return;
        if (!running)
            return;
        double left = rate * std::min(dt, .1);
        while (left > 1.e-10) {
            double step = std::min(left, 1. / 120);
            live.Update(step);
            elapsed += step;
            replay.record(live, elapsed);
            left -= step;
        }
    }

    void drawLive(Graphics& g) const {
        bool orbit = Experiment::camera.view == View::Orbit;
        Desk::Projection view(g, 1, {}, showLabels, orbit, lighting);
        live.Draw(view);
        if (stopwatch) {
            double value = hold ? checkpoint : elapsed - checkpoint;
            Desk::panel(g, {4.38, 2.15}, 1.69, .49, .1, Desk::Navy);
            Desk::label(g, {4.38, 2.15}, Desk::number(value, 2) + " s", White);
        }
    }

    void Draw(Graphics& g) const override {
        using Page = Desk::Navigation;
        switch (tabs.mode) {
        case Page::Lab:
            drawLive(g);
            break;
        case Page::Compare:
            notebook.draw(g, live);
            break;
        case Page::Replay:
            replay.draw(g);
            break;
        case Page::Measure:
            tools.draw(g, live);
            break;
        case Page::Question:
            exercise.draw(g, task);
            break;
        }
        tabs.draw(g);
    }
};
}
RegisterSimulation(Neutralization, Chemistry, 8, "Trung hòa acid và base");
