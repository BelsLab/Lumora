#include "SimulationLanguage.hpp"
#include <iostream>
#include <stdexcept>

using namespace Lumora;
namespace {
void equals(Text actual, Text expected) {
    if (actual != expected)
        throw std::runtime_error("Expected '" + String(expected) + "', got '" + String(actual) + "'");
}
}

int main() {
    try {
        auto sample = Ini::Parse(
            "[Simulation.Common]\nDesk.Live=Model\nTool.Red=Red\nReset=Never globally translated\n"
            "[Lesson]\n@Common=1\nDesk.Live=Experiment\n"
            "[Other]\n@Common=1\nDesk.Live=\n"
            "[Custom]\nName=Custom module\n"
            "[Disabled]\n@Common=0\n");
        equals(SimulationLabel(sample, "Lesson", Tr("Desk.Live", "Local")), "Experiment");
        equals(SimulationLabel(sample, "Lesson", Tr("Tool.Red", "Color")), "Red");
        equals(SimulationLabel(sample, "Lesson", Tr("Reset", "Reset me")), "Reset me");
        equals(SimulationLabel(sample, "Lesson", Tr("Task.Unknown", "Untranslated")), "Untranslated");
        equals(SimulationLabel(sample, "Other", Tr("Desk.Live", "Local")), "Model");
        equals(SimulationLabel(sample, "Custom", Tr("Desk.Live", "Custom label")), "Custom label");
        equals(SimulationLabel(sample, "Disabled", Tr("Desk.Live", "Disabled label")), "Disabled label");
        equals(SimulationLabel(sample, "Missing", Tr("Desk.Live", "Not in file")), "Not in file");
        equals(SimulationLabel({}, "Lesson", Tr("Tool.Red", "Source language")), "Source language");
        auto en = Ini::Parse(Read("Resources/Languages/en.ini", MaxLanguagePack));
        equals(en.Get("FreeFall", "Name"), "Free fall");
        equals(en.Get("IdealGas", "Name"), "Ideal gas equation");
        equals(SimulationLabel(en, "FreeFall", Tr("Desk.Live", "Model fallback")), "Model");
        equals(SimulationLabel(en, "FreeFall", Tr("Input", "Time fallback")), "Time (s)");
        equals(SimulationLabel(en, "IdealGas", Tr("Parameter", "Temperature fallback")), "Temperature (K)");
        equals(SimulationLabel(en, "IdealGas", Tr("Task.Third", "Answer fallback")), "Increases by 50%");
        auto vi = Ini::Parse(Read("Resources/Languages/vi.ini", MaxLanguagePack));
        equals(SimulationLabel(vi, "FreeFall", Tr("Desk.Live", "Mô hình")), "Mô hình");
        std::cout << "Simulation language checks passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
