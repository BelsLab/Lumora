#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct ChemicalBonding final : Simulation {

    static constexpr Camera camera{View::Orbit, {}, 7};
    int mode = 0;
    bool electrons = true;
    void Controls(UI& u) override {
        constexpr std::array opts{Tr("H2", "H₂"), Tr("O2", "O₂"), Tr("N2", "N₂"), Tr("NaCl", "NaCl")};
        u.Choice(Tr("Molecule", "Chất"), mode, opts);
        u.Toggle(Tr("Electrons", "Electron hóa trị"), electrons);
    }
    void Draw(Graphics& g) const override {
        Color c = mode == 0 ? White : mode == 1 ? Red : mode == 2 ? Blue : Gold;
        g.Sphere({-1.1, 0, 0}, .65, c);
        g.Sphere({1.1, 0, 0}, .65, mode == 3 ? Green : c);
        if (mode != 3) {
            for (int i = 0; i <= mode; i++) {
                double y = (i - mode * .5) * .24;
                g.Cylinder({-.65, y, 0}, {.65, y, 0}, .055, Ink);
                if (electrons) {
                    g.Sphere({-.1, y, .18}, .07, Gold);
                    g.Sphere({.1, y, .18}, .07, Gold);
                }
            }
            if (electrons && mode > 0) {
                int lone = 3 - mode;
                for (int side : {-1, 1})
                    for (int i = 0; i < lone; i++) {
                        double a = 1.7 + i * 2.1;
                        Vec3 q{side * (1.1 + .75 * abs(cos(a))), .75 * sin(a), 0};
                        g.Sphere(q, .065, Gold);
                        g.Sphere(q + Vec3{0, 0, .17}, .065, Gold);
                    }
            }
        } else {
            g.Caption({-1.1, 1, 0}, Tr("Na", "$Na^+$"));
            g.Caption({1.1, 1, 0}, Tr("Cl", "$Cl^-$"));
            g.Arrow({-.6, -.9, 0}, {.6, -.9, 0}, Gold);
            if (electrons)
                for (int i = 0; i < 8; i++) {
                    double a = i * std::numbers::pi / 4;
                    g.Sphere({1.1 + .8 * cos(a), .8 * sin(a), 0}, .06, Gold);
                }
        }
        g.Caption({0, 2, 0}, mode == 3 ? Tr("Ionic", "Liên kết ion: lực hút tĩnh điện")
                                       : Tr("Covalent", "Liên kết cộng hóa trị: cặp electron chung"));
    }
};
}
RegisterSimulation(ChemicalBonding, Chemistry, 10, "Liên kết hóa học");
