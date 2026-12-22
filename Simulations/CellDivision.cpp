#include <Lumora.hpp>
#include <algorithm>
#include <numbers>
using namespace Lumora;
namespace {
struct CellDivision final : Simulation {

    int mode = 0;
    double stage = 0;
    bool play = false;
    void Controls(UI& u) override {
        constexpr std::array opts{Tr("Mitosis", "Nguyên phân"), Tr("Meiosis", "Giảm phân")};
        if (u.Choice(Tr("Mode", "Kiểu phân bào"), mode, opts))
            stage = 0;
        u.Slider(Tr("Stage", "Giai đoạn"), stage, 0, mode ? 8 : 4, .01);
        u.Toggle(Tr("Play", "Chạy"), play);
        if (u.Button(Tr("Reset", "Đặt lại")))
            stage = 0;
    }
    void Update(double dt) override {
        if (play)
            stage = std::min(mode ? 8. : 4., stage + dt * .35);
    }
    void Draw(Graphics& g) const override {
        int cells = stage >= 4 ? (mode && stage >= 8 ? 4 : 2) : 1;
        double phase = stage >= 4 ? stage - 4 : stage;
        for (int j = 0; j < cells; j++) {
            Vec3 center{cells == 1 ? 0 : (j % 2 ? 1.65 : -1.65), cells == 4 ? (j / 2 ? 1.1 : -1.1) : 0, 0};
            double r = cells == 1 ? 1.75 : cells == 4 ? .9 : 1.3;
            std::array<Vec3, 97> ring;
            for (int i = 0; i <= 96; i++) {
                double a = i * 2 * std::numbers::pi / 96;
                ring[i] = center + Vec3{r * cos(a), r * sin(a), 0};
            }
            g.Polyline(ring, Green);
            int n = mode && cells >= 2 ? 2 : 4;
            for (int i = 0; i < n; i++) {
                double y = (i - (n - 1) * .5) * .28;
                Color c = (mode && cells >= 2 ? j % 2 : i % 2) ? Red : Blue;
                double spread = phase >= 2 && phase < 4 ? std::min(.75, (phase - 2) * .6) : 0;
                bool single = mode ? cells == 4 : cells == 2;
                if (spread > 0) {
                    for (int s : {-1, 1})
                        g.Line(center + Vec3{s * spread - .07, y - .11, 0},
                               center + Vec3{s * spread + .07, y + .11, 0}, c, 4);
                } else {
                    g.Line(center + Vec3{-.09, y - .11, 0}, center + Vec3{.09, y + .11, 0}, c, 4);
                    if (!single)
                        g.Line(center + Vec3{.09, y - .11, 0}, center + Vec3{-.09, y + .11, 0}, c, 4);
                }
            }
        }
        g.Caption({-3, 2.25, 0}, mode ? Tr("ModelM", "Giảm phân: mô hình 2n = 4, hai lần phân bào")
                                      : Tr("Model", "Nguyên phân: mô hình 2n = 4"));
    }
};
}
RegisterSimulation(CellDivision, Biology, 10, "Nguyên phân và giảm phân");
