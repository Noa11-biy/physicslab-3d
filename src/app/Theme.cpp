#include "Theme.hpp"

#include <filesystem>

#include <implot.h>

#ifndef PHYSICSLAB_ASSET_DIR
#define PHYSICSLAB_ASSET_DIR "assets"
#endif

namespace pl::theme {

Fonts& fonts() {
    static Fonts f;
    return f;
}

ImVec4 domainColor(int domain) {
    switch (domain) {
        case 0: return domainMecanique;
        case 1: return domainOndes;
        case 2: return domainElectro;
        default: return domainEditeur;
    }
}

namespace {

std::string assetPath(const char* name) { return (std::filesystem::path(PHYSICSLAB_ASSET_DIR) / "fonts" / name).string(); }

const char* systemFallback() {
    static const char* const candidates[] = {"C:/Windows/Fonts/segoeui.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/usr/share/fonts/TTF/DejaVuSans.ttf"};
    for (const char* p : candidates)
        if (std::filesystem::exists(p)) return p;
    return nullptr;
}

// Fusionne `path` dans la police courante (glyphes absents seulement, par ordre d'ajout).
void merge(ImGuiIO& io, const std::string& path, float size, const ImWchar* ranges = nullptr, float minAdvance = 0.0f, float offsetY = 0.0f) {
    if (!std::filesystem::exists(path)) return;
    ImFontConfig cfg;
    cfg.MergeMode = true;
    cfg.GlyphMinAdvanceX = minAdvance;
    cfg.GlyphOffset = ImVec2(0.0f, offsetY);
    io.Fonts->AddFontFromFileTTF(path.c_str(), size, &cfg, ranges);
}

}  // namespace

void loadFonts(ImGuiIO& io, float scale) {
    Fonts& f = fonts();
    const std::string sansPath = assetPath("IBMPlexSans-Regular.ttf"), mediumPath = assetPath("IBMPlexSans-Medium.ttf"),
                      monoPath = assetPath("IBMPlexMono-Regular.ttf"), lucidePath = assetPath("lucide.ttf");
    static const ImWchar lucideRange[] = {0xE000, 0xF8FF, 0};   // Lucide vit dans la zone d'usage privé
    const float body = kBody * scale;
    const char* fallback = systemFallback();

    if (!std::filesystem::exists(sansPath)) {   // polices absentes : l'interface reste utilisable avec la police du système
        f.sans = fallback ? io.Fonts->AddFontFromFileTTF(fallback, body) : io.Fonts->AddFontDefault();
        f.medium = f.mono = f.sans;
        return;
    }
    f.sans = io.Fonts->AddFontFromFileTTF(sansPath.c_str(), body);
    merge(io, lucidePath, body, lucideRange, body, 1.0f * scale);
    if (fallback) merge(io, fallback, body);          // ⊥ et autres symboles absents de Plex
    f.medium = std::filesystem::exists(mediumPath) ? io.Fonts->AddFontFromFileTTF(mediumPath.c_str(), body) : f.sans;
    if (f.medium != f.sans) {
        merge(io, lucidePath, body, lucideRange, body, 1.0f * scale);
        if (fallback) merge(io, fallback, body);
    }
    f.mono = std::filesystem::exists(monoPath) ? io.Fonts->AddFontFromFileTTF(monoPath.c_str(), kValue * scale) : f.sans;
    if (f.mono != f.sans) {
        merge(io, sansPath, kValue * scale);          // Plex Mono n'a pas de lettres grecques : repli sur Plex Sans
        if (fallback) merge(io, fallback, kValue * scale);
    }
}

void apply(float scale) {
    ImGuiStyle& s = ImGui::GetStyle();
    s = ImGuiStyle();
    s.WindowPadding = ImVec2(12.0f, 12.0f);
    s.FramePadding = ImVec2(8.0f, 5.0f);
    s.ItemSpacing = ImVec2(8.0f, 6.0f);
    s.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
    s.CellPadding = ImVec2(6.0f, 4.0f);
    s.IndentSpacing = 16.0f;
    s.ScrollbarSize = 12.0f;
    s.GrabMinSize = 12.0f;
    s.WindowBorderSize = 0.0f;       // les panneaux dockés se séparent par le trait du séparateur
    s.ChildBorderSize = 1.0f;
    s.PopupBorderSize = 1.0f;
    s.FrameBorderSize = 1.0f;        // contour de champ à 3:1 (décidé après la revue des maquettes)
    s.TabBorderSize = 0.0f;
    s.SeparatorTextBorderSize = 1.0f;
    s.WindowRounding = 0.0f;
    s.ChildRounding = 3.0f;
    s.FrameRounding = 3.0f;
    s.TabRounding = 3.0f;
    s.PopupRounding = 4.0f;
    s.GrabRounding = 2.0f;
    s.ScrollbarRounding = 2.0f;
    s.DisabledAlpha = disabledAlpha;
    s.WindowMenuButtonPosition = ImGuiDir_None;   // pas de bouton de repli sur les onglets
    s.TabBarOverlineSize = 2.0f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text] = textPrimary;
    c[ImGuiCol_TextDisabled] = textDisabled;
    c[ImGuiCol_WindowBg] = bgPanel;
    c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg] = bgPopup;
    c[ImGuiCol_Border] = borderField;
    c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_FrameBg] = bgInput;
    c[ImGuiCol_FrameBgHovered] = hoverFrame;
    c[ImGuiCol_FrameBgActive] = pressedFrame;
    c[ImGuiCol_TitleBg] = bgPanelHeader;
    c[ImGuiCol_TitleBgActive] = bgPanelHeader;
    c[ImGuiCol_TitleBgCollapsed] = bgPanelHeader;
    c[ImGuiCol_MenuBarBg] = bgApp;
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = rgb(0x3A3D42);
    c[ImGuiCol_ScrollbarGrabHovered] = rgb(0x484C52);
    c[ImGuiCol_ScrollbarGrabActive] = rgb(0x565A61);
    c[ImGuiCol_CheckMark] = accent;
    c[ImGuiCol_SliderGrab] = accent;
    c[ImGuiCol_SliderGrabActive] = pressedGrab;
    c[ImGuiCol_Button] = button;
    c[ImGuiCol_ButtonHovered] = hoverButton;
    c[ImGuiCol_ButtonActive] = pressedButton;
    c[ImGuiCol_Header] = selected;
    c[ImGuiCol_HeaderHovered] = hoverRow;
    c[ImGuiCol_HeaderActive] = selected;
    c[ImGuiCol_Separator] = borderSubtle;
    c[ImGuiCol_SeparatorHovered] = borderStrong;
    c[ImGuiCol_SeparatorActive] = accent;
    c[ImGuiCol_ResizeGrip] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ResizeGripHovered] = borderStrong;
    c[ImGuiCol_ResizeGripActive] = accent;
    c[ImGuiCol_InputTextCursor] = textPrimary;
    c[ImGuiCol_Tab] = bgPanelHeader;
    c[ImGuiCol_TabHovered] = hoverRow;
    c[ImGuiCol_TabSelected] = bgPanel;
    c[ImGuiCol_TabSelectedOverline] = accent;
    c[ImGuiCol_TabDimmed] = bgPanelHeader;
    c[ImGuiCol_TabDimmedSelected] = bgPanel;
    c[ImGuiCol_TabDimmedSelectedOverline] = borderStrong;
    c[ImGuiCol_DockingPreview] = rgb(0x3D9BE0, 0.35f);
    c[ImGuiCol_DockingEmptyBg] = bgApp;
    c[ImGuiCol_PlotLines] = accent;
    c[ImGuiCol_PlotHistogram] = accent;
    c[ImGuiCol_TableHeaderBg] = bgPanelHeader;
    c[ImGuiCol_TableBorderStrong] = borderStrong;
    c[ImGuiCol_TableBorderLight] = borderSubtle;
    c[ImGuiCol_TableRowBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt] = rgb(0xFFFFFF, 0.03f);
    c[ImGuiCol_TextSelectedBg] = rgb(0x3D9BE0, 0.35f);
    c[ImGuiCol_DragDropTarget] = accent;
    c[ImGuiCol_NavCursor] = focusRing;
    c[ImGuiCol_NavWindowingHighlight] = rgb(0xFFFFFF, 0.7f);
    c[ImGuiCol_NavWindowingDimBg] = rgb(0x000000, 0.4f);
    c[ImGuiCol_ModalWindowDimBg] = rgb(0x000000, 0.55f);
    s.ScaleAllSizes(scale);
    applyPlotStyle();
}

void applyPlotStyle() {
    ImPlotStyle& p = ImPlot::GetStyle();
    ImVec4* c = p.Colors;
    c[ImPlotCol_PlotBg] = bgInput;
    c[ImPlotCol_PlotBorder] = borderSubtle;
    c[ImPlotCol_FrameBg] = ImVec4(0, 0, 0, 0);
    c[ImPlotCol_LegendBg] = rgb(0x1E1F22, 0.9f);
    c[ImPlotCol_LegendBorder] = borderSubtle;
    c[ImPlotCol_LegendText] = textPrimary;
    c[ImPlotCol_TitleText] = textPrimary;
    c[ImPlotCol_InlayText] = textSecondary;
    c[ImPlotCol_AxisText] = textSecondary;
    c[ImPlotCol_AxisGrid] = borderSubtle;
    c[ImPlotCol_AxisTick] = borderStrong;
    c[ImPlotCol_AxisBg] = ImVec4(0, 0, 0, 0);
    c[ImPlotCol_AxisBgHovered] = hoverFrame;
    c[ImPlotCol_AxisBgActive] = pressedFrame;
    c[ImPlotCol_Selection] = statusWarning;
    c[ImPlotCol_Crosshairs] = textSecondary;
    static ImVec4 series[6] = {rgb(0x3D9BE0), rgb(0xE8B23A), rgb(0x5CC47F), rgb(0xD46A9F), rgb(0x35B5A6), rgb(0xC9824A)};
    static ImPlotColormap map = ImPlot::AddColormap("PhysicsLab", series, 6, true);
    ImPlot::PushColormap(map);   // reste actif toute la session
}

}  // namespace pl::theme
