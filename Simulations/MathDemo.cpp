#include <Lumora.hpp>
using namespace Lumora;
namespace {
struct MathDemo final : Simulation {
    void Draw(Graphics& g) const override {
        g.Caption({0, 2.2, 0}, Tr("A", "$x = v_x t;\\; y = h + v_y t - \\frac{1}{2}gt^2$"), Ink);
        g.Caption({0, 1.5, 0}, Tr("B", "$v = \\omega r;\\; a = \\frac{v^2}{r} = \\omega^2 r$"), Blue);
        g.Caption({0, .8, 0}, Tr("C", "$E = mgh + \\frac{1}{2}mv^2 = \\text{hằng số}$"), Green);
        g.Caption({0, .1, 0}, Tr("D", "$\\vec{F}_{\\text{hợp}} = m\\vec{a};\\; N = mg$"), Ink);
        g.Caption({0, -.6, 0}, Tr("E", "$x = \\frac{-b \\pm \\sqrt{b^2 - 4ac}}{2a}$"), Ink);
        g.Caption({0, -1.3, 0}, Tr("F", "$\\left(\\frac{a}{b}\\right)^2 \\le \\sqrt[3]{x^2 + y^2};\\; \\angle = 90^\\circ$"), Ink);
    }
};
}
RegisterSimulation(MathDemo, Physics, 10, "Math Demo");
