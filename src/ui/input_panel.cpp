#include "ui/input_panel.hpp"
#include "imgui.h"
#include "imgui_stdlib.h"

InputPanel::InputPanel() : solverRequested(false) {}

void InputPanel::draw(
    std::string &equation,
    double &stepSize,
    double &startX,
    double &endX,
    std::function<void()> onRunSolver)
{
    ImGui::Begin("Input Panel");

    ImGui::InputText("Equation", &equation);
    ImGui::InputDouble("Step Size", &stepSize);
    ImGui::InputDouble("Start X", &startX);
    ImGui::InputDouble("End X", &endX);

    if (ImGui::Button("Run Solver"))
    {
        solverRequested = true;
    }

    if (solverRequested)
    {
        onRunSolver();
        solverRequested = false;
    }

    ImGui::End();
}
