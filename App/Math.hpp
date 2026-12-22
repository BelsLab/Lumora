#pragma once
#include "Widgets.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// A compact LaTeX math typesetter for lesson captions. It intentionally covers
// the notation used in school science lessons: scripts, fractions, roots,
// Greek letters, vectors, accents, delimiters and common operators.
namespace MathText {
using std::string;
using std::vector;

struct Prim {
    enum class Kind { Glyph, Line } kind = Kind::Glyph;
    string text;
    float x = 0, y = 0, x2 = 0, y2 = 0;
    float size = 0, thick = 0;
    bool bold = true;
};

struct Box {
    float w = 0, up = 0, down = 0;
    vector<Prim> prims;
};

inline float BaselineOffset(const Font& f) {
    for (int i = 0; i < f.glyphCount; i++)
        if (f.glyphs[i].value == 'x')
            return float(f.glyphs[i].offsetY + f.glyphs[i].image.height);
    return f.baseSize * .78f;
}

inline void AddLine(Box& b, float x1, float y1, float x2, float y2, float thick) {
    Prim p;
    p.kind = Prim::Kind::Line;
    p.x = x1;
    p.y = y1;
    p.x2 = x2;
    p.y2 = y2;
    p.thick = thick;
    b.prims.push_back(std::move(p));
}

inline Box Glyph(const string& s, float size, bool bold = true) {
    Box b;
    if (s.empty())
        return b;
    b.w = measure(s, size, bold);
    b.up = size * .72f;
    b.down = size * .22f;
    Prim p;
    p.kind = Prim::Kind::Glyph;
    p.text = s;
    p.size = size;
    p.bold = bold;
    b.prims.push_back(std::move(p));
    return b;
}

inline Box Space(float w) {
    Box b;
    b.w = std::max(0.f, w);
    return b;
}

inline Box Pad(Box b, float left, float right) {
    Box out;
    out.prims.reserve(b.prims.size());
    for (auto p : b.prims) {
        p.x += left;
        if (p.kind == Prim::Kind::Line)
            p.x2 += left;
        out.prims.push_back(std::move(p));
    }
    out.w = left + b.w + right;
    out.up = b.up;
    out.down = b.down;
    return out;
}

inline void Append(Box& row, const Box& child) {
    float dx = row.w;
    for (auto p : child.prims) {
        p.x += dx;
        if (p.kind == Prim::Kind::Line)
            p.x2 += dx;
        row.prims.push_back(std::move(p));
    }
    row.w = dx + child.w;
    row.up = std::max(row.up, child.up);
    row.down = std::max(row.down, child.down);
}

inline void Append(Box& row, const Box& child, float dx, float dy) {
    for (auto p : child.prims) {
        p.x += dx;
        p.y += dy;
        if (p.kind == Prim::Kind::Line) {
            p.x2 += dx;
            p.y2 += dy;
        }
        row.prims.push_back(std::move(p));
    }
}

inline Box AngleBox(float size) {
    Box b;
    b.w = size * .62f;
    b.up = size * .64f;
    b.down = size * .10f;
    float thick = std::max(1.f, size * .055f);
    AddLine(b, size * .04f, 0, size * .58f, 0, thick);
    AddLine(b, size * .04f, 0, size * .58f, -size * .52f, thick);
    return b;
}

inline Box EquivBox(float size) {
    Box b;
    b.w = size * .66f;
    b.up = size * .54f;
    b.down = size * .12f;
    float thick = std::max(1.f, size * .055f);
    float x0 = size * .08f, x1 = size * .58f;
    AddLine(b, x0, -size * .42f, x1, -size * .42f, thick);
    AddLine(b, x0, -size * .24f, x1, -size * .24f, thick);
    AddLine(b, x0, -size * .06f, x1, -size * .06f, thick);
    return b;
}

inline Box MinusPlusBox(float size) {
    Box b;
    b.w = size * .62f;
    b.up = size * .64f;
    b.down = size * .12f;
    float thick = std::max(1.f, size * .055f);
    AddLine(b, size * .08f, -size * .34f, size * .54f, -size * .34f, thick);
    float cx = size * .31f, cy = -size * .04f, r = size * .19f;
    AddLine(b, cx - r, cy, cx + r, cy, thick);
    AddLine(b, cx, cy - r, cx, cy + r, thick);
    return b;
}

inline Box OperatorBox(const string& s, float size, float left, float right) {
    return Pad(Glyph(s, size), size * left, size * right);
}

inline Box Fraction(const Box& num, const Box& den, float size) {
    const float axis = size * .28f;
    const float gap = size * .12f;
    const float pad = size * .12f;
    const float thick = std::max(1.f, size * .055f);
    float bar = std::max(num.w, den.w) + 2 * pad;
    float yNum = -axis - gap - num.down;
    float yDen = -axis + gap + den.up;
    Box b;
    b.w = bar;
    Append(b, num, (bar - num.w) / 2, yNum);
    Append(b, den, (bar - den.w) / 2, yDen);
    AddLine(b, 0, -axis, bar, -axis, thick);
    float top = std::min(yNum - num.up, yDen - den.up);
    float bottom = std::max(yNum + num.down, yDen + den.down);
    b.up = std::max({0.f, -top, axis + thick / 2});
    b.down = std::max({0.f, bottom, axis + thick / 2});
    return b;
}

inline Box Sqrt(const Box& arg, const Box& index, bool hasIndex, float size) {
    const float thick = std::max(1.2f, size * .06f);
    const float left = size * .46f;
    const float top = -(arg.up + size * .16f);
    const float bottom = std::max(arg.down, size * .08f);
    Box rad;
    rad.w = left + arg.w + size * .08f;
    rad.up = -top;
    rad.down = bottom;
    Append(rad, arg, left, 0);
    float bottomY = bottom * .72f;
    float x0 = 0, x1 = size * .11f, x2 = size * .28f, x3 = left;
    AddLine(rad, x0, -size * .28f, x1, -size * .38f, thick);
    AddLine(rad, x1, -size * .38f, x2, bottomY, thick);
    AddLine(rad, x2, bottomY, x3, top, thick);
    AddLine(rad, x3, top, rad.w, top, thick);
    if (!hasIndex)
        return rad;
    Box out;
    float indexY = top + index.down + size * .02f;
    Append(out, index, 0, indexY);
    Append(out, rad, std::max(0.f, index.w - size * .08f), 0);
    out.w = std::max(rad.w, index.w - size * .08f + rad.w);
    out.up = std::max(rad.up, index.up - indexY);
    out.down = rad.down;
    return out;
}

inline Box VecArrow(const Box& arg, float size) {
    Box b = arg;
    float y = -(arg.up + size * .24f);
    float x1 = size * .08f;
    float x2 = std::max(x1 + size * .22f, arg.w - size * .08f);
    float thick = std::max(1.f, size * .055f);
    float head = size * .11f;
    AddLine(b, x1, y, x2, y, thick);
    AddLine(b, x2, y, x2 - head, y - head * .75f, thick);
    AddLine(b, x2, y, x2 - head, y + head * .75f, thick);
    b.up = std::max(b.up, -y + head * .75f);
    return b;
}

inline Box Overline(const Box& arg, float size) {
    Box b = arg;
    float y = -(arg.up + size * .12f);
    float thick = std::max(1.f, size * .055f);
    AddLine(b, 0, y, arg.w, y, thick);
    b.up = std::max(b.up, -y + thick / 2);
    return b;
}

inline Box Underline(const Box& arg, float size) {
    Box b = arg;
    float y = arg.down + size * .12f;
    float thick = std::max(1.f, size * .055f);
    AddLine(b, 0, y, arg.w, y, thick);
    b.down = std::max(b.down, y + thick / 2);
    return b;
}

inline Box Hat(const Box& arg, float size) {
    Box b = arg;
    float thick = std::max(1.f, size * .055f);
    float y = -(arg.up + size * .12f);
    float h = size * .18f;
    float w = std::max(arg.w, size * .4f);
    float cx = arg.w / 2;
    AddLine(b, cx - w * .32f, y, cx, y - h, thick);
    AddLine(b, cx, y - h, cx + w * .32f, y, thick);
    b.up = std::max(b.up, -y + h);
    return b;
}

inline Box Delimited(const Box& inner, const string& left, const string& right, float size) {
    auto delim = [&](const string& d) {
        if (d.empty() || d == ".")
            return Box{};
        float h = inner.up + inner.down;
        float target = std::max(size * .95f, h * 1.12f);
        float dsize = size * std::clamp(target / (size * .95f), 1.f, 2.2f);
        Box g = Glyph(d, dsize);
        float center = (inner.down - inner.up) / 2;
        float dy = center + (g.up - g.down) / 2;
        Box out;
        Append(out, g, 0, dy);
        out.w = g.w;
        out.up = std::max(0.f, g.up - dy);
        out.down = std::max(0.f, g.down + dy);
        return out;
    };
    Box L = delim(left), R = delim(right);
    Box b;
    Append(b, L, 0, 0);
    Append(b, inner, L.w, 0);
    Append(b, R, L.w + inner.w, 0);
    b.w = L.w + inner.w + R.w;
    b.up = std::max({inner.up, L.up, R.up});
    b.down = std::max({inner.down, L.down, R.down});
    return b;
}

inline Box Scripts(const Box& base, const Box& sup, const Box& sub, bool hasSup, bool hasSub, float size) {
    Box out;
    out.w = base.w;
    out.up = base.up;
    out.down = base.down;
    Append(out, base, 0, 0);
    float raise = std::max(0.f, base.up - size * .72f);
    float drop = std::max(0.f, base.down - size * .22f);
    float supY = -size * .42f - raise;
    float subY = size * .18f + drop;
    float gap = size * .025f;
    if (hasSup && hasSub) {
        float extra = std::max(sup.w, sub.w) + gap;
        Append(out, sup, base.w + gap, supY);
        Append(out, sub, base.w + gap, subY);
        out.w = base.w + extra;
        out.up = std::max(out.up, -supY + sup.up);
        out.down = std::max(out.down, subY + sub.down);
    } else if (hasSup) {
        Append(out, sup, base.w + gap, supY);
        out.w = base.w + gap + sup.w;
        out.up = std::max(out.up, -supY + sup.up);
    } else if (hasSub) {
        Append(out, sub, base.w + gap, subY);
        out.w = base.w + gap + sub.w;
        out.down = std::max(out.down, subY + sub.down);
    }
    return out;
}

inline const std::unordered_map<string, string>& SymbolMap() {
    static const std::unordered_map<string, string> symbols = {
        {"alpha", "α"},      {"beta", "β"},       {"gamma", "γ"},      {"delta", "δ"},
        {"epsilon", "ε"},    {"varepsilon", "ε"}, {"zeta", "ζ"},       {"eta", "η"},
        {"theta", "θ"},      {"vartheta", "ϑ"},   {"iota", "ι"},       {"kappa", "κ"},
        {"lambda", "λ"},     {"mu", "μ"},         {"nu", "ν"},         {"xi", "ξ"},
        {"omicron", "ο"},    {"pi", "π"},         {"varpi", "ϖ"},      {"rho", "ρ"},
        {"varrho", "ϱ"},     {"sigma", "σ"},      {"varsigma", "ς"},   {"tau", "τ"},
        {"upsilon", "υ"},    {"phi", "φ"},        {"varphi", "φ"},     {"chi", "χ"},
        {"psi", "ψ"},        {"omega", "ω"},      {"Gamma", "Γ"},      {"Delta", "Δ"},
        {"Theta", "Θ"},      {"Lambda", "Λ"},     {"Xi", "Ξ"},         {"Pi", "Π"},
        {"Sigma", "Σ"},      {"Upsilon", "Υ"},    {"Phi", "Φ"},        {"Psi", "Ψ"},
        {"Omega", "Ω"},      {"cdot", "·"},       {"times", "×"},      {"div", "÷"},
        {"pm", "±"},         {"le", "≤"},         {"leq", "≤"},        {"leqslant", "≤"},
        {"ge", "≥"},         {"geq", "≥"},        {"geqslant", "≥"},   {"ne", "≠"},
        {"neq", "≠"},        {"approx", "≈"},     {"sim", "~"},        {"simeq", "≈"},
        {"cong", "≈"},       {"doteq", "≈"},      {"propto", "~"},     {"infty", "∞"},
        {"partial", "∂"},    {"sum", "∑"},        {"prod", "∏"},       {"int", "∫"},
        {"oint", "∫"},       {"to", "→"},         {"rightarrow", "→"}, {"longrightarrow", "→"},
        {"leftarrow", "←"},  {"longleftarrow", "←"}, {"leftrightarrow", "↔"},
        {"Rightarrow", "⇒"}, {"Longrightarrow", "⇒"}, {"implies", "⇒"},
        {"Leftarrow", "⇐"},  {"Leftrightarrow", "⇔"}, {"Longleftrightarrow", "⇔"},
        {"iff", "⇔"},        {"uparrow", "↑"},    {"downarrow", "↓"},
        {"dots", "…"},       {"ldots", "…"},      {"cdots", "…"},      {"prime", "′"},
        {"degree", "°"},     {"circ", "°"},       {"langle", "<"},     {"rangle", ">"},
        {"lvert", "|"},      {"rvert", "|"},      {"vert", "|"},       {"Vert", "‖"},
        {"lVert", "‖"},      {"rVert", "‖"},      {"lbrace", "{"},     {"rbrace", "}"},
        {"lbrack", "["},     {"rbrack", "]"},     {"lt", "<"},         {"gt", ">"},
        {"mid", "|"},        {"colon", ":"},       {"ell", "ℓ"},
        {"%", "%"},          {"{", "{"},          {"}", "}"},          {"&", "&"},
        {"#", "#"},          {"_", "_"},          {"$", "$"},
    };
    return symbols;
}

inline bool IsRelation(const string& c) {
    return c == "le" || c == "leq" || c == "leqslant" || c == "ge" || c == "geq" ||
           c == "geqslant" || c == "ne" || c == "neq" || c == "approx" || c == "sim" ||
           c == "simeq" || c == "cong" || c == "doteq" || c == "propto" || c == "to" ||
           c == "rightarrow" || c == "longrightarrow" || c == "leftarrow" ||
           c == "longleftarrow" || c == "leftrightarrow" || c == "Rightarrow" ||
           c == "Longrightarrow" || c == "implies" || c == "Leftarrow" ||
           c == "Leftrightarrow" || c == "Longleftrightarrow" || c == "iff" ||
           c == "lt" || c == "gt";
}

inline bool IsBinary(const string& c) {
    return c == "pm" || c == "mp" || c == "times" || c == "div" || c == "cdot";
}

inline bool IsFunction(const string& c) {
    static const std::unordered_map<string, bool> names = {
        {"sin", true},  {"cos", true},  {"tan", true},  {"cot", true},  {"sec", true},
        {"csc", true},  {"arcsin", true}, {"arccos", true}, {"arctan", true},
        {"sinh", true}, {"cosh", true}, {"tanh", true}, {"log", true},  {"ln", true},
        {"lg", true},   {"exp", true},  {"lim", true},  {"max", true},  {"min", true},
        {"det", true},
    };
    return names.contains(c);
}

class Parser {
  public:
    Parser(const string& text, float size) : src(text), base(size) {}
    Box Parse() { return ParseRow(base, false, false); }

  private:
    const string& src;
    float base;
    size_t pos = 0;

    bool Eof() const { return pos >= src.size(); }
    char Peek(size_t offset = 0) const { return pos + offset < src.size() ? src[pos + offset] : '\0'; }
    bool IsCommand(const char* name) const {
        size_t n = std::char_traits<char>::length(name);
        if (Peek() != '\\' || src.compare(pos + 1, n, name) != 0)
            return false;
        char c = pos + 1 + n < src.size() ? src[pos + 1 + n] : '\0';
        return !std::isalpha(static_cast<unsigned char>(c));
    }
    string NextChar() {
        if (Eof())
            return {};
        unsigned char c = static_cast<unsigned char>(src[pos]);
        size_t n = c < 0x80 ? 1 : c < 0xe0 ? 2 : c < 0xf0 ? 3 : 4;
        n = std::min(n, src.size() - pos);
        string out = src.substr(pos, n);
        pos += n;
        return out;
    }
    string ReadCommand() {
        pos++;
        string name;
        if (Eof())
            return name;
        if (std::isalpha(static_cast<unsigned char>(Peek()))) {
            while (!Eof() && std::isalpha(static_cast<unsigned char>(Peek())))
                name += src[pos++];
        } else
            name += NextChar();
        return name;
    }
    string ReadNumber() {
        size_t start = pos;
        bool dot = false;
        while (!Eof()) {
            char c = Peek();
            if (std::isdigit(static_cast<unsigned char>(c)))
                pos++;
            else if (c == '.' && !dot) {
                dot = true;
                pos++;
            } else
                break;
        }
        return src.substr(start, pos - start);
    }
    string ReadRaw() {
        string out;
        while (Peek() == ' ' || Peek() == '\t')
            pos++;
        if (Peek() != '{') {
            if (!Eof())
                out = NextChar();
            return out;
        }
        pos++;
        int depth = 1;
        while (!Eof() && depth > 0) {
            char c = src[pos++];
            if (c == '\\' && !Eof()) {
                out += c;
                out += src[pos++];
            } else if (c == '{') {
                depth++;
                if (depth > 1)
                    out += c;
            } else if (c == '}') {
                depth--;
                if (depth > 0)
                    out += c;
            } else
                out += c;
        }
        return out;
    }
    string ReadDelimiter() {
        while (Peek() == ' ' || Peek() == '\t')
            pos++;
        if (Eof())
            return {};
        if (Peek() == '\\') {
            string c = ReadCommand();
            if (c == "{" || c == "}" || c == "|")
                return c;
            if (c == "vert" || c == "lvert" || c == "rvert")
                return "|";
            if (c == "Vert" || c == "lVert" || c == "rVert")
                return "‖";
            if (c == "langle")
                return "<";
            if (c == "rangle")
                return ">";
            if (c == "lbrace")
                return "{";
            if (c == "rbrace")
                return "}";
            if (c == "lbrack")
                return "[";
            if (c == "rbrack")
                return "]";
            if (c == "uparrow")
                return "↑";
            if (c == "downarrow")
                return "↓";
            if (c == "backslash")
                return "\\";
            return c;
        }
        return NextChar();
    }
    Box ParseGroup(float size) {
        Box b = ParseRow(size, true, false);
        if (Peek() == '}')
            pos++;
        return b;
    }
    Box ParseArg(float size) {
        while (Peek() == ' ' || Peek() == '\t')
            pos++;
        if (Peek() == '{') {
            pos++;
            return ParseGroup(size);
        }
        return ParseSingle(size);
    }
    Box ParseSingle(float size) {
        if (Eof())
            return {};
        if (Peek() == '\\') {
            string cmd = ReadCommand();
            return ParseCommand(cmd, size);
        }
        if (Peek() == '{') {
            pos++;
            return ParseGroup(size);
        }
        if (std::isdigit(static_cast<unsigned char>(Peek())))
            return Glyph(NextChar(), size);
        string ch = NextChar();
        if (ch == "-")
            ch = "−";
        return Glyph(ch, size);
    }
    Box ParseCommand(const string& cmd, float size) {
        if (cmd.empty())
            return {};
        if (cmd == "mp")
            return Pad(MinusPlusBox(size), size * .12f, size * .12f);
        if (cmd == "equiv")
            return Pad(EquivBox(size), size * .16f, size * .16f);
        if (cmd == "angle")
            return AngleBox(size);
        if (auto it = SymbolMap().find(cmd); it != SymbolMap().end()) {
            Box b = Glyph(it->second, size);
            if (IsRelation(cmd))
                return Pad(std::move(b), size * .16f, size * .16f);
            if (IsBinary(cmd))
                return Pad(std::move(b), size * .12f, size * .12f);
            return b;
        }
        if (IsFunction(cmd))
            return Pad(Glyph(cmd, size), 0, size * .08f);
        if (cmd == ",")
            return Space(size * .17f);
        if (cmd == ":" || cmd == ">")
            return Space(size * .22f);
        if (cmd == ";" || cmd == "quad")
            return Space(size * (cmd == ";" ? .28f : 1.f));
        if (cmd == "qquad")
            return Space(size * 2.f);
        if (cmd == "!" || cmd == " ")
            return Space(cmd == "!" ? 0.f : size * .25f);
        if (cmd == "\\")
            return Space(size * .2f);
        if (cmd == "frac" || cmd == "dfrac" || cmd == "tfrac") {
            Box num = ParseArg(size * .85f);
            Box den = ParseArg(size * .85f);
            return Fraction(num, den, size);
        }
        if (cmd == "sqrt") {
            while (Peek() == ' ' || Peek() == '\t')
                pos++;
            bool hasIndex = false;
            Box index;
            if (Peek() == '[') {
                size_t start = ++pos;
                while (!Eof() && Peek() != ']')
                    pos++;
                string raw = src.substr(start, pos - start);
                if (Peek() == ']')
                    pos++;
                Parser sub(raw, size * .55f);
                index = sub.Parse();
                hasIndex = true;
            }
            Box arg = ParseArg(size);
            return Sqrt(arg, index, hasIndex, size);
        }
        if (cmd == "text" || cmd == "textrm" || cmd == "mathrm" || cmd == "operatorname" ||
            cmd == "mathbf" || cmd == "boldsymbol" || cmd == "mathit" || cmd == "mathsf" ||
            cmd == "texttt")
            return Glyph(ReadRaw(), size);
        if (cmd == "vec" || cmd == "overrightarrow") {
            Box arg = ParseArg(size);
            return VecArrow(arg, size);
        }
        if (cmd == "overline" || cmd == "bar") {
            Box arg = ParseArg(size);
            return Overline(arg, size);
        }
        if (cmd == "underline") {
            Box arg = ParseArg(size);
            return Underline(arg, size);
        }
        if (cmd == "hat" || cmd == "widehat") {
            Box arg = ParseArg(size);
            return Hat(arg, size);
        }
        if (cmd == "left") {
            string left = ReadDelimiter();
            Box inner = ParseRow(size, true, true);
            string right;
            if (IsCommand("right")) {
                ReadCommand();
                right = ReadDelimiter();
            }
            return Delimited(inner, left, right, size);
        }
        if (cmd == "right") {
            string d = ReadDelimiter();
            return d == "." ? Box{} : Glyph(d, size);
        }
        if (cmd == "big" || cmd == "Big" || cmd == "bigg" || cmd == "Bigg") {
            string d = ReadDelimiter();
            float scale = cmd == "big" ? 1.2f : cmd == "Big" ? 1.45f : cmd == "bigg" ? 1.7f : 1.95f;
            return d == "." ? Box{} : Glyph(d, size * scale);
        }
        if (cmd == "perp") {
            Box b;
            b.w = size * .62f;
            b.up = size * .62f;
            b.down = size * .12f;
            float thick = std::max(1.f, size * .055f);
            AddLine(b, size * .31f, -size * .52f, size * .31f, size * .04f, thick);
            AddLine(b, size * .04f, size * .04f, size * .58f, size * .04f, thick);
            return b;
        }
        if (cmd == "parallel") {
            Box b;
            b.w = size * .62f;
            b.up = size * .62f;
            b.down = size * .12f;
            float thick = std::max(1.f, size * .055f);
            AddLine(b, size * .14f, size * .04f, size * .38f, -size * .52f, thick);
            AddLine(b, size * .30f, size * .04f, size * .54f, -size * .52f, thick);
            return b;
        }
        return Glyph(cmd, size);
    }
    Box ParseAtom(float size) {
        if (Eof())
            return {};
        char c = Peek();
        if (c == '{') {
            pos++;
            return ParseGroup(size);
        }
        if (c == '}') {
            pos++;
            return {};
        }
        if (c == '\\') {
            string cmd = ReadCommand();
            return ParseCommand(cmd, size);
        }
        if (c == '^' || c == '_') {
            pos++;
            return ParseArg(size * .68f);
        }
        if (c == '$') {
            pos++;
            return {};
        }
        if (std::isdigit(static_cast<unsigned char>(c)))
            return Glyph(ReadNumber(), size);
        if (std::isalpha(static_cast<unsigned char>(c))) {
            size_t start = pos;
            while (!Eof() && std::isalpha(static_cast<unsigned char>(Peek())))
                pos++;
            return Glyph(src.substr(start, pos - start), size);
        }
        if (c == ' ' || c == '\t' || c == '\n') {
            pos++;
            return Space(size * .25f);
        }
        if (c == '~') {
            pos++;
            return Space(size * .28f);
        }
        if (c == '=') {
            pos++;
            return OperatorBox("=", size, .18f, .18f);
        }
        if (c == '<') {
            pos++;
            return OperatorBox("<", size, .15f, .15f);
        }
        if (c == '>') {
            pos++;
            return OperatorBox(">", size, .15f, .15f);
        }
        if (c == '+') {
            pos++;
            return OperatorBox("+", size, .12f, .12f);
        }
        if (c == '-') {
            pos++;
            return OperatorBox("−", size, .12f, .12f);
        }
        if (c == '*') {
            pos++;
            return OperatorBox("·", size, .1f, .1f);
        }
        if (c == ',') {
            pos++;
            return OperatorBox(",", size, 0, .12f);
        }
        if (c == ';') {
            pos++;
            return OperatorBox(";", size, 0, .14f);
        }
        if (c == ':') {
            pos++;
            return OperatorBox(":", size, .08f, .12f);
        }
        if (c == '\'') {
            pos++;
            return Glyph("′", size);
        }
        return Glyph(NextChar(), size);
    }
    Box ParseScripted(float size) {
        Box baseBox = ParseAtom(size);
        bool hasSup = false, hasSub = false;
        Box sup, sub;
        for (;;) {
            if (Peek() == '^') {
                pos++;
                hasSup = true;
                sup = ParseArg(size * .68f);
            } else if (Peek() == '_') {
                pos++;
                hasSub = true;
                sub = ParseArg(size * .68f);
            } else
                break;
        }
        if (!hasSup && !hasSub)
            return baseBox;
        return Scripts(baseBox, sup, sub, hasSup, hasSub, size);
    }
    Box ParseRow(float size, bool stopBrace, bool stopRight) {
        Box row;
        while (!Eof()) {
            if (stopBrace && Peek() == '}')
                break;
            if (stopRight && IsCommand("right"))
                break;
            Box atom = ParseScripted(size);
            Append(row, atom);
        }
        return row;
    }
};

inline Box Mixed(const string& s, float size) {
    Box row;
    string plain;
    auto flush = [&]() {
        if (!plain.empty()) {
            Append(row, Glyph(plain, size));
            plain.clear();
        }
    };
    for (size_t i = 0; i < s.size();) {
        if (s[i] == '$') {
            size_t delim = (i + 1 < s.size() && s[i + 1] == '$') ? 2 : 1;
            size_t start = i + delim;
            size_t end = s.find(delim == 2 ? "$$" : "$", start);
            if (end != string::npos) {
                flush();
                string tex = s.substr(start, end - start);
                Parser p(tex, size);
                Append(row, p.Parse());
                i = end + delim;
                continue;
            }
        }
        plain += s[i++];
    }
    flush();
    return row;
}

inline void DrawBox(const Box& b, float x, float baseline, Color color) {
    for (const auto& p : b.prims) {
        if (p.kind == Prim::Kind::Glyph) {
            Font f = faces.get(p.size, p.bold);
            float offset = BaselineOffset(f);
            float px = (x + p.x) * k;
            float py = (baseline + p.y) * k - offset;
            DrawTextEx(f, p.text.c_str(), {roundf(px), roundf(py)}, float(f.baseSize), 0, color);
        } else
            line(x + p.x, baseline + p.y, x + p.x2, baseline + p.y2, p.thick, color);
    }
}

inline void DrawCentered(const Box& b, float x, float y, Color color, float align) {
    float left = x - align * b.w;
    float baseline = y + (b.up - b.down) / 2;
    DrawBox(b, left, baseline, color);
}

// Renders a complete LaTeX formula (without $ delimiters).
inline void Formula(const string& latex, float x, float y, float size, Color color, float align = .5f) {
    string s = latex;
    while (s.size() >= 2 && s.front() == '$' && s.back() == '$')
        s = s.substr(1, s.size() - 2);
    Parser p(s, size);
    DrawCentered(p.Parse(), x, y, color, align);
}

// Renders text with optional inline $...$ math segments.
inline void Rich(const string& s, float x, float y, float size, Color color, float align = .5f) {
    if (s.find('$') == string::npos) {
        ::text(s, x, y, size, color, true, align);
        return;
    }
    DrawCentered(Mixed(s, size), x, y, color, align);
}
}
