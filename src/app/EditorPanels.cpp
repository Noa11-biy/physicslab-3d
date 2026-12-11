#include "EditorPanels.hpp"

#include <fstream>

#include <imgui.h>
#include <implot.h>

#include "Theme.hpp"
#include "UiCommon.hpp"
#include "physicslab/core/Export.hpp"

namespace pl {

void drawScalarList(const Registry& registry) {
    if (registry.scalars().empty()) return;
    if (!ImGui::TreeNode("Toutes les mesures")) return;
    for (const Scalar& s : registry.scalars()) {
        ImGui::TextColored(theme::textSecondary, "%s", s.label.c_str());
        ImGui::SameLine();
        ImGui::PushFont(theme::fonts().mono, theme::kValue * (ImGui::GetFontSize() / theme::kBody));
        ImGui::Text("%.6g %s", s.get(), s.unit.c_str());
        ImGui::PopFont();
    }
    ImGui::TreePop();
}

bool drawDetailsPanel(Registry& registry, Level level) {
    pushSliderWidth();
    bool restart = drawParams(registry, level);
    popSliderWidth();
    if (!registry.scalars().empty()) {
        ImGui::SeparatorText("Mesures");
        for (const Scalar& s : registry.scalars()) {
            const double v = s.get();
            if (s.unit.empty()) ImGui::Text("%s : %.6g", s.label.c_str(), v);
            else ImGui::Text("%s : %.6g %s", s.label.c_str(), v, s.unit.c_str());
        }
    }
    return restart;
}

void drawPlotPanel(const Registry& registry, PlotState& st) {
    const std::vector<SeriesOut>& list = registry.series();
    if (list.empty()) {
        ImGui::TextDisabled("Cette simulation n'a pas encore de courbes dans le registre.");
        return;
    }
    st.chosen.resize(list.size(), 0);

    ImGui::SeparatorText("Courbes");
    if (ImGui::BeginChild("##choix", ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() * 6.5f), ImGuiChildFlags_Borders)) {
        for (std::size_t k = 0; k < list.size(); ++k) {
            bool on = st.chosen[k] != 0;
            const std::string label = list[k].label + "  [" + list[k].id + "]" + (list[k].unit.empty() ? "" : "  " + list[k].unit);
            if (ImGui::Checkbox(label.c_str(), &on)) st.chosen[k] = on ? 1 : 0;
        }
    }
    ImGui::EndChild();

    ImGui::SetNextItemWidth(260.0f);
    const char* xName = st.xSource < 0 ? "temps (abscisse de chaque courbe)" : list[st.xSource].label.c_str();
    if (ImGui::BeginCombo("Abscisse", xName)) {
        if (ImGui::Selectable("temps (abscisse de chaque courbe)", st.xSource < 0)) st.xSource = -1;
        for (int k = 0; k < static_cast<int>(list.size()); ++k)
            if (ImGui::Selectable(list[k].label.c_str(), st.xSource == k)) st.xSource = k;
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::Checkbox("Ordonnée log", &st.logY);

    // données des courbes cochées
    std::vector<NamedSeries> data;
    std::vector<double> xs, ys;
    std::string note;
    std::vector<double> xRef;
    if (st.xSource >= 0) list[st.xSource].get(xs, xRef);   // la valeur (y) de la série sert d'abscisse
    for (std::size_t k = 0; k < list.size(); ++k) {
        if (!st.chosen[k]) continue;
        NamedSeries s;
        s.id = list[k].id;
        list[k].get(xs, ys);
        if (st.xSource < 0) {
            s.x = xs;
            s.y = ys;
        } else if (ys.size() == xRef.size()) {
            s.x = xRef;
            s.y = ys;
        } else {
            note += " " + list[k].id + " (longueur différente)";
            continue;
        }
        data.push_back(std::move(s));
    }
    if (!note.empty()) ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.3f, 1.0f), "Non tracées :%s", note.c_str());

    if (ImPlot::BeginPlot("##trace", ImVec2(-1.0f, -ImGui::GetFrameHeightWithSpacing() * 1.2f))) {
        ImPlot::SetupAxes(st.xSource < 0 ? "t" : list[st.xSource].label.c_str(), "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
        if (st.logY) ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
        for (const NamedSeries& s : data)
            if (!s.x.empty()) ImPlot::PlotLine(s.id.c_str(), s.x.data(), s.y.data(), static_cast<int>(s.x.size()));
        if (ImPlot::IsPlotHovered() && !data.empty()) {
            const ImPlotPoint m = ImPlot::GetPlotMousePos();
            ImGui::BeginTooltip();
            ImGui::Text("x = %.6g", m.x);
            for (const NamedSeries& s : data) {
                const int i = nearestIndex(s.x, m.x);
                if (i >= 0) ImGui::Text("%s = %.6g  (en x = %.6g)", s.id.c_str(), s.y[i], s.x[i]);
            }
            ImGui::EndTooltip();
        }
        ImPlot::EndPlot();
    }

    ImGui::SetNextItemWidth(260.0f);
    char buf[256];
    std::snprintf(buf, sizeof buf, "%s", st.path.c_str());
    if (ImGui::InputText("##fichier", buf, sizeof buf)) st.path = buf;
    ImGui::SameLine();
    if (ImGui::Button("Exporter en CSV")) {
        std::ofstream f(st.path, std::ios::binary);
        if (data.empty()) st.status = "Rien à exporter : coche au moins une courbe.";
        else if (!f) st.status = "Impossible d'écrire " + st.path;
        else {
            f << seriesToCsv(data);
            st.status = "Écrit : " + st.path + " (" + std::to_string(data.size()) + " courbe(s))";
        }
    }
    if (!st.status.empty()) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", st.status.c_str());
    }
}

}  // namespace pl
