#include "ui/plot_panel.hpp"
#include "implot.h"

void PlotPanel::draw(const std::vector<double> &xs, const std::vector<double> &ys)
{
    if (xs.empty() || ys.empty())
        return;

    ImGui::Begin("Plot");
    if (ImPlot::BeginPlot("RK4 Results"))
    {
        ImPlot::PlotLine("Solution", xs.data(), ys.data(), xs.size());
        ImPlot::EndPlot();
    }
    ImGui::End();
}
