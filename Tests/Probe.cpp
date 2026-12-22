#include <Lumora.hpp>
using namespace Lumora;
namespace {
struct Probe final : Simulation {
    void Update(double t) override {
        if (t < 0)
            throw 1;
    }
    void Draw(Graphics&) const override {}
};
}
RegisterSimulation(Probe, Physics, 12, "Probe");
