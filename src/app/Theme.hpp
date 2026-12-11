// V2.5 : jetons de design (couleurs, polices, espacements) du brief docs/design/brief.md. Toutes les couleurs de l'interface passent par ici.
// Écarts voulus avec le brief (décidés avec l'utilisateur après la revue des maquettes) :
//  - bouton principal : repos #2570AB, survol #2A78B8 (le survol ne fait plus baisser le contraste du texte blanc sous 4,5:1) ;
//  - contours de champ : #6A6F78 (3,2:1 sur le fond des panneaux) au lieu de #4A4E55 ;
//  - cran de niveau actif : fond `selected` + liseré `accent` (un seul bouton plein par écran : Lecture).
#pragma once

#include <imgui.h>

namespace pl::theme {

constexpr ImVec4 rgb(unsigned hex, float a = 1.0f) {
    return ImVec4(static_cast<float>((hex >> 16) & 255u) / 255.0f, static_cast<float>((hex >> 8) & 255u) / 255.0f, static_cast<float>(hex & 255u) / 255.0f, a);
}

// surfaces et texte
constexpr ImVec4 bgApp = rgb(0x121314);
constexpr ImVec4 bgPanel = rgb(0x1E1F22);
constexpr ImVec4 bgPanelHeader = rgb(0x17181A);
constexpr ImVec4 bgInput = rgb(0x2A2C30);
constexpr ImVec4 bgPopup = rgb(0x26282B);
constexpr ImVec4 borderSubtle = rgb(0x33363B);
constexpr ImVec4 borderStrong = rgb(0x4A4E55);
constexpr ImVec4 borderField = rgb(0x6A6F78);
constexpr ImVec4 textPrimary = rgb(0xE6E6E3);
constexpr ImVec4 textSecondary = rgb(0xA4A7AC);
constexpr ImVec4 textDisabled = rgb(0x6B6F75);
constexpr ImVec4 textOnAccent = rgb(0xFFFFFF);

// accent et états
constexpr ImVec4 accent = rgb(0x3D9BE0);
constexpr ImVec4 accentFill = rgb(0x2570AB);
constexpr ImVec4 hoverFrame = rgb(0x33363B);
constexpr ImVec4 hoverButton = rgb(0x383B40);
constexpr ImVec4 hoverRow = rgb(0x2A2D31);
constexpr ImVec4 hoverPrimary = rgb(0x2A78B8);
constexpr ImVec4 pressedFrame = rgb(0x3B3F45);
constexpr ImVec4 pressedButton = rgb(0x42464C);
constexpr ImVec4 pressedPrimary = rgb(0x1F5C8F);
constexpr ImVec4 pressedGrab = rgb(0x6CB8F0);
constexpr ImVec4 selected = rgb(0x22415C);
constexpr ImVec4 selectedHover = rgb(0x284C6B);
constexpr ImVec4 focusRing = rgb(0x6CB8F0);
constexpr ImVec4 button = rgb(0x2E3034);
constexpr ImVec4 disabledFill = rgb(0x26282B);
constexpr float disabledAlpha = 0.45f;

// couleurs de voie (domaines) : pastille ou liseré seulement
constexpr ImVec4 domainMecanique = rgb(0xC9824A);
constexpr ImVec4 domainOndes = rgb(0x35B5A6);
constexpr ImVec4 domainElectro = rgb(0xD46A9F);
constexpr ImVec4 domainEditeur = rgb(0x9AA0A6);

// statuts (toujours icône + mot)
constexpr ImVec4 statusSuccess = rgb(0x5CC47F);
constexpr ImVec4 statusWarning = rgb(0xE8B23A);
constexpr ImVec4 statusError = rgb(0xF0706A);

// dimensions logiques (multipliées par l'échelle de l'interface)
constexpr float kToolbarHeight = 40.0f;
constexpr float kStatusHeight = 24.0f;
constexpr float kControlHeight = 26.0f;
constexpr float kLeftPanelWidth = 240.0f;
constexpr float kRightPanelWidth = 320.0f;

struct Fonts {
    ImFont* sans = nullptr;     // Plex Sans Regular (+ Lucide)
    ImFont* medium = nullptr;   // Plex Sans Medium (+ Lucide)
    ImFont* mono = nullptr;     // Plex Mono Regular (grec et symboles repris de Plex Sans)
};
Fonts& fonts();

// Tailles typographiques (points logiques)
constexpr float kTitle = 18.0f, kBody = 15.0f, kSmall = 13.0f, kValue = 14.0f;

// Charge les polices de assets/fonts (repli : Segoe UI ou DejaVu, puis la police d'ImGui). À appeler avant le premier NewFrame.
void loadFonts(ImGuiIO& io, float scale);
// Applique couleurs, arrondis et espacements du brief.
void apply(float scale);

// couleur d'un domaine : 0 mécanique, 1 ondes, 2 électrodynamique, 3 éditeur
ImVec4 domainColor(int domain);

// Palette des tracés (ImPlot) dans l'ordre du brief.
void applyPlotStyle();

}  // namespace pl::theme
