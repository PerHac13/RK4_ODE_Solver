#pragma once
#include <string>
#include <functional>

class InputPanel
{
public:
    InputPanel();

    void draw(
        std::string &equation,
        double &stepSize,
        double &startX,
        double &endX,
        std::function<void()> onRunSolver);

private:
    bool solverRequested;
};
