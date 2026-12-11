#include "Browser.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

#include <glad/gl.h>
#include <imgui_internal.h>

#include <filesystem>
#include <fstream>
#include <iterator>

#include "Catalog.hpp"
#include "physicslab/core/Png.hpp"
#include "IconsLucide.hpp"
#include "Theme.hpp"

#ifndef PHYSICSLAB_ASSET_DIR
#define PHYSICSLAB_ASSET_DIR "assets"
#endif

namespace pl {

// ------------------------------ préférences --------------------------------

bool Prefs::isFavorite(int sim) const { return std::find(favorites.begin(), favorites.end(), sim) != favorites.end(); }

void Prefs::toggleFavorite(int sim) {
    const auto it = std::find(favorites.begin(), favorites.end(), sim);
    if (it != favorites.end()) favorites.erase(it);
    else favorites.push_back(sim);
}

void Prefs::touch(int sim) {
    recents.erase(std::remove(recents.begin(), recents.end(), sim), recents.end());
    recents.insert(recents.begin(), sim);
    if (recents.size() > 6) recents.resize(6);
    lastSim = sim;
}

namespace {

std::vector<int> parseList(const char* s) {
    std::vector<int> v;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        const int n = std::atoi(item.c_str());
        if (n >= 1 && n <= static_cast<int>(catalog().size()) && std::find(v.begin(), v.end(), n) == v.end()) v.push_back(n);
    }
    return v;
}

std::string joinList(const std::vector<int>& v) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? "," : "") + std::to_string(v[i]);
    return out;
}

void* prefsReadOpen(ImGuiContext*, ImGuiSettingsHandler* h, const char* name) { return std::strcmp(name, "Prefs") == 0 ? h->UserData : nullptr; }

void prefsReadLine(ImGuiContext*, ImGuiSettingsHandler*, void* entry, const char* line) {
    Prefs& p = *static_cast<Prefs*>(entry);
    char key[32];
    int value;
    if (std::sscanf(line, "Favorites=%31s", key) == 1) { p.favorites = parseList(line + 10); return; }
    if (std::sscanf(line, "Recents=%31s", key) == 1) { p.recents = parseList(line + 8); if (p.recents.size() > 6) p.recents.resize(6); return; }
    if (std::sscanf(line, "Last=%d", &value) == 1) p.lastSim = value >= 1 && value <= static_cast<int>(catalog().size()) ? value : 0;
    else if (std::sscanf(line, "Level=%d", &value) == 1) p.level = std::clamp(value, 1, kLevelCount);
    else if (std::sscanf(line, "Mode=%d", &value) == 1) p.mode = value == 0 || value == 1 ? value : -1;
    else if (std::sscanf(line, "Seen=%d", &value) == 1) p.seen = value != 0;
}

void prefsWriteAll(ImGuiContext*, ImGuiSettingsHandler* h, ImGuiTextBuffer* buf) {
    const Prefs& p = *static_cast<Prefs*>(h->UserData);
    buf->appendf("[PhysicsLab][Prefs]\nFavorites=%s\nRecents=%s\nLast=%d\nLevel=%d\nMode=%d\nSeen=%d\n\n", joinList(p.favorites).c_str(), joinList(p.recents).c_str(),
                 p.lastSim, p.level, p.mode, p.seen ? 1 : 0);
}

}  // namespace

void registerPrefs(Prefs* prefs) {
    ImGuiSettingsHandler h;
    h.TypeName = "PhysicsLab";
    h.TypeHash = ImHashStr("PhysicsLab");
    h.UserData = prefs;
    h.ReadOpenFn = prefsReadOpen;
    h.ReadLineFn = prefsReadLine;
    h.WriteAllFn = prefsWriteAll;
    ImGui::AddSettingsHandler(&h);
}

// ------------------------------ navigateur ---------------------------------

namespace {

// Vignette de la simulation (assets/thumbnails/sNN.png, écrite par `physicslab --thumbnails`) en texture OpenGL ; 0 si absente.
GLuint thumbnailTexture(int sim) {
    static GLuint tex[64] = {};
    static bool tried[64] = {};
    if (sim < 0 || sim >= 64) return 0;
    if (tried[sim]) return tex[sim];
    tried[sim] = true;
    char name[32];
    std::snprintf(name, sizeof name, "s%02d.png", sim);
    std::ifstream f(std::filesystem::path(PHYSICSLAB_ASSET_DIR) / "thumbnails" / name, std::ios::binary);
    if (!f) return 0;
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    int w = 0, h = 0;
    std::vector<std::uint8_t> rgba;
    if (!decodeStoredPng(bytes, w, h, rgba)) return 0;
    glGenTextures(1, &tex[sim]);
    glBindTexture(GL_TEXTURE_2D, tex[sim]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    return tex[sim];
}

constexpr float kCardW = 240.0f, kThumbH = 135.0f, kInfoH = 56.0f, kGutter = 16.0f;

// Une carte de simulation. Renvoie 1 si on l'ouvre, 2 si on bascule le favori.
int card(const SimInfo& s, bool favorite, bool active, float sc) {
    ImGui::PushID(s.sim);
    const ImVec2 size(kCardW * sc, (kThumbH + kInfoH) * sc);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    int result = 0;
    if (ImGui::Selectable("##card", active, ImGuiSelectableFlags_AllowOverlap, size)) result = 1;
    const bool hovered = ImGui::IsItemHovered() || ImGui::IsItemFocused();
    const ImVec2 p1(p0.x + size.x, p0.y + size.y);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 dom = theme::domainColor(s.domain);

    // vignette de repli : domaine à 15 % sur le fond des champs, code centré
    ImVec4 fill = theme::bgInput;
    fill.x += (dom.x - fill.x) * 0.15f; fill.y += (dom.y - fill.y) * 0.15f; fill.z += (dom.z - fill.z) * 0.15f;
    const ImVec2 t1(p1.x, p0.y + kThumbH * sc);
    dl->AddRectFilled(p0, ImVec2(t1.x, t1.y), ImGui::GetColorU32(fill), 4.0f * sc, ImDrawFlags_RoundCornersTop);
    if (const GLuint tex = thumbnailTexture(s.sim)) {
        dl->AddImageRounded(ImTextureRef(static_cast<ImTextureID>(tex)), p0, t1, ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, 4.0f * sc, ImDrawFlags_RoundCornersTop);
        // petit code en coin pour garder le repère quand l'image est sombre
        dl->AddText(theme::fonts().mono, theme::kValue * sc, ImVec2(p0.x + 10.0f * sc, t1.y - 22.0f * sc), ImGui::GetColorU32(theme::textSecondary), s.code);
    } else {
        ImFont* mono = theme::fonts().mono;
        const float codeSize = 32.0f * sc;
        const ImVec2 cs = mono->CalcTextSizeA(codeSize, 1e9f, 0.0f, s.code);
        dl->AddText(mono, codeSize, ImVec2(p0.x + (size.x - cs.x) * 0.5f, p0.y + (kThumbH * sc - cs.y) * 0.5f), ImGui::GetColorU32(dom), s.code);
    }

    // texte (le liseré du domaine se dessine par-dessus la vignette)
    dl->AddRectFilled(ImVec2(p0.x, t1.y), p1, ImGui::GetColorU32(hovered ? theme::hoverRow : theme::bgPanel), 4.0f * sc, ImDrawFlags_RoundCornersBottom);
    dl->AddText(theme::fonts().medium, theme::kBody * sc, ImVec2(p0.x + 10.0f * sc, t1.y + 8.0f * sc), ImGui::GetColorU32(theme::textPrimary), s.title);
    dl->AddText(theme::fonts().sans, theme::kSmall * sc, ImVec2(p0.x + 10.0f * sc, t1.y + 30.0f * sc), ImGui::GetColorU32(theme::textSecondary), s.tagline);
    dl->AddRectFilled(p0, ImVec2(t1.x, p0.y + 3.0f * sc), ImGui::GetColorU32(dom), 4.0f * sc, ImDrawFlags_RoundCornersTop);
    dl->AddRect(p0, p1, ImGui::GetColorU32(active ? theme::accent : theme::borderSubtle), 4.0f * sc, 0, active ? 2.0f : 1.0f);

    // badge GPU
    if (s.needsGl) {
        const char* badge = ICON_LC_CPU " GPU";
        const ImVec2 bs = ImGui::CalcTextSize(badge);
        const ImVec2 b0(p0.x + 8.0f * sc, p0.y + 10.0f * sc);
        dl->AddRectFilled(b0, ImVec2(b0.x + bs.x + 12.0f * sc, b0.y + bs.y + 4.0f * sc), ImGui::GetColorU32(ImVec4(0, 0, 0, 0.55f)), 3.0f * sc);
        dl->AddText(ImVec2(b0.x + 6.0f * sc, b0.y + 2.0f * sc), ImGui::GetColorU32(theme::textPrimary), badge);
    }

    // étoile : visible au survol, toujours si favorite
    const float starSize = 26.0f * sc;
    const ImVec2 sp(p1.x - starSize - 4.0f * sc, p0.y + 8.0f * sc);
    if (favorite || hovered) {
        ImGui::SetCursorScreenPos(sp);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0.45f));
        ImGui::PushStyleColor(ImGuiCol_Text, favorite ? theme::statusWarning : theme::textSecondary);
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
        if (ImGui::Button(ICON_LC_STAR "##fav", ImVec2(starSize, starSize))) result = 2;
        ImGui::PopStyleColor(3);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(favorite ? "Retirer des favoris (F)" : "Ajouter aux favoris (F)");
    }
    if (hovered && ImGui::IsKeyPressed(ImGuiKey_F, false) && !ImGui::GetIO().WantTextInput) result = 2;
    ImGui::PopID();
    return result;
}

// Grille de cartes : renvoie la simulation à ouvrir (0 si aucune) ; les bascules de favori sont appliquées ici.
int grid(const std::vector<int>& sims, Prefs& prefs, int activeSim, float sc) {
    if (sims.empty()) return 0;
    const float avail = ImGui::GetContentRegionAvail().x;
    const int cols = std::max(1, static_cast<int>((avail + kGutter * sc) / ((kCardW + kGutter) * sc)));
    int open = 0;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float stepX = (kCardW + kGutter) * sc, stepY = (kThumbH + kInfoH + kGutter) * sc;
    for (std::size_t i = 0; i < sims.size(); ++i) {
        const int col = static_cast<int>(i) % cols, row = static_cast<int>(i) / cols;
        ImGui::SetCursorScreenPos(ImVec2(origin.x + static_cast<float>(col) * stepX, origin.y + static_cast<float>(row) * stepY));
        const int r = card(simInfo(sims[i]), prefs.isFavorite(sims[i]), sims[i] == activeSim, sc);
        if (r == 1) open = sims[i];
        if (r == 2) prefs.toggleFavorite(sims[i]);
    }
    const int rows = (static_cast<int>(sims.size()) + cols - 1) / cols;
    ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + static_cast<float>(rows) * stepY));
    ImGui::Dummy(ImVec2(1.0f, 1.0f));
    return open;
}

void sectionHeader(int domain, float sc) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(p.x + 5.0f * sc, p.y + 12.0f * sc), 4.0f * sc, ImGui::GetColorU32(theme::domainColor(domain)));
    ImGui::SetCursorScreenPos(ImVec2(p.x + 18.0f * sc, p.y));
    ImGui::PushFont(theme::fonts().medium, theme::kTitle * sc);
    ImGui::TextUnformatted(domainName(domain));
    ImGui::PopFont();
    ImGui::SameLine(0.0f, 14.0f * sc);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(theme::textSecondary, "%s", domainDescription(domain));
    ImGui::Spacing();
}

}  // namespace

int drawBrowser(BrowserState& st, Prefs& prefs, int activeSim, float sc) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, theme::bgApp);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24.0f * sc, 16.0f * sc));
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoCollapse;
    int result = 0;
    if (ImGui::Begin("##browser", nullptr, flags)) {
        ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) result = -1;

        // en-tête : titre, fermeture
        ImGui::PushFont(theme::fonts().medium, 22.0f * sc);
        ImGui::TextUnformatted("Simulations");
        ImGui::PopFont();
        ImGui::SameLine(ImGui::GetWindowWidth() - 36.0f * sc - ImGui::GetStyle().WindowPadding.x);
        if (ImGui::Button(ICON_LC_X, ImVec2(theme::kControlHeight * sc, theme::kControlHeight * sc))) result = -1;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Fermer (Échap)");

        // recherche
        ImGui::Spacing();
        if (st.focusSearch) { ImGui::SetKeyboardFocusHere(); st.focusSearch = false; }
        ImGui::SetNextItemWidth(std::min(640.0f * sc, ImGui::GetContentRegionAvail().x));
        const bool entered = ImGui::InputTextWithHint("##q", ICON_LC_SEARCH "  Rechercher : pendule, ressort, lumière, aimant…", st.search, sizeof st.search, ImGuiInputTextFlags_EnterReturnsTrue);

        // filtres
        static const char* const kFilters[] = {"Tout", "Favoris", "Récents"};
        ImGui::Spacing();
        for (int f = 0; f < 3 + kDomainCount; ++f) {
            if (f) ImGui::SameLine(0.0f, 4.0f * sc);
            std::string label = f < 3 ? kFilters[f] : domainName(f - 3);
            if (f >= 3) {
                int n = 0;
                for (const SimInfo& s : catalog()) if (s.domain == f - 3) ++n;
                label += "  " + std::to_string(n);
            }
            label += "##f" + std::to_string(f);
            ImGui::PushStyleColor(ImGuiCol_Button, st.filter == f ? theme::selected : theme::button);
            if (ImGui::Button(label.c_str(), ImVec2(0.0f, theme::kControlHeight * sc))) st.filter = f;
            ImGui::PopStyleColor();
        }
        ImGui::Separator();
        ImGui::Spacing();

        // contenu
        if (ImGui::BeginChild("##contenu", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None)) {
            const std::vector<int> hits = searchCatalog(st.search);
            const auto inHits = [&](int sim) { return std::find(hits.begin(), hits.end(), sim) != hits.end(); };
            const bool searching = st.search[0] != '\0';
            if (entered && !hits.empty()) result = hits.front();
            if (hits.empty()) {
                ImGui::Spacing();
                ImGui::PushFont(theme::fonts().medium, theme::kTitle * sc);
                ImGui::Text("Aucune simulation pour « %s ».", st.search);
                ImGui::PopFont();
                ImGui::TextColored(theme::textSecondary, "Essayez : pendule, onde, aimant.");
                if (ImGui::Button("Effacer la recherche")) { st.search[0] = '\0'; st.focusSearch = true; }
            } else if (st.filter == 1 || st.filter == 2) {
                std::vector<int> list;
                if (st.filter == 1) { for (const int f : prefs.favorites) if (inHits(f)) list.push_back(f); }
                else { for (const int r : prefs.recents) if (inHits(r)) list.push_back(r); }
                if (list.empty()) {
                    ImGui::Spacing();
                    ImGui::TextColored(theme::textSecondary, "%s", st.filter == 1 ? "Aucun favori. Cliquez sur l'étoile d'une simulation pour la retrouver ici."
                                                                              : "Aucune simulation récente. Celles que vous lancez apparaissent ici.");
                } else {
                    const int r = grid(list, prefs, activeSim, sc);
                    if (r) result = r;
                }
            } else {
                if (st.filter == 0 && !searching && !prefs.recents.empty()) {   // « Reprendre » : 4 cartes au plus
                    ImGui::PushFont(theme::fonts().medium, theme::kTitle * sc);
                    ImGui::TextUnformatted("Reprendre");
                    ImGui::PopFont();
                    ImGui::Spacing();
                    std::vector<int> recent(prefs.recents.begin(), prefs.recents.begin() + std::min<std::size_t>(4, prefs.recents.size()));
                    const int r = grid(recent, prefs, activeSim, sc);
                    if (r) result = r;
                    ImGui::Spacing();
                }
                for (int d = 0; d < kDomainCount; ++d) {
                    if (st.filter >= 3 && st.filter - 3 != d) continue;
                    std::vector<int> list;
                    for (const int sim : hits) if (simInfo(sim).domain == d) list.push_back(sim);
                    if (list.empty()) continue;
                    sectionHeader(d, sc);
                    const int r = grid(list, prefs, activeSim, sc);
                    if (r) result = r;
                }
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    return result;
}

int drawWelcome(float sc) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, theme::bgApp);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoCollapse;
    int chosen = 0;
    if (ImGui::Begin("##welcome", nullptr, flags)) {
        ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
        const float w = std::min(720.0f * sc, ImGui::GetContentRegionAvail().x);
        ImGui::SetCursorPosX((ImGui::GetWindowWidth() - w) * 0.5f);
        ImGui::SetCursorPosY(ImGui::GetWindowHeight() * 0.16f);
        ImGui::BeginGroup();
        ImGui::PushFont(theme::fonts().medium, 28.0f * sc);
        ImGui::TextUnformatted("PhysicsLab 3D");
        ImGui::PopFont();
        ImGui::TextColored(theme::textSecondary, "Un même phénomène, six profondeurs. Choisissez le niveau pour commencer :");
        ImGui::Spacing();
        static const char* const kNames[kLevelCount] = {"Vulgarisation", "Intéressé", "Collège", "Lycée", "Étudiant (L1-L3)", "Doctorant / Chercheur"};
        static const char* const kText[kLevelCount] = {"Images et analogies, aucune équation.", "Les concepts et les formules en mots.",
                                                       "Grandeurs, unités, premières formules.", "Vecteurs, dérivées, énergie, lois de Newton.",
                                                       "Équations différentielles, Maxwell.", "Formulations complètes, analyse d'erreur."};
        for (int i = 0; i < kLevelCount; ++i) {
            ImGui::PushID(i);
            ImGui::PushStyleColor(ImGuiCol_Button, theme::button);
            ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.0f, 0.5f));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(16.0f * sc, 5.0f * sc));
            const std::string label = std::to_string(i + 1) + "   " + kNames[i];
            if (ImGui::Button(label.c_str(), ImVec2(w, 44.0f * sc))) chosen = i + 1;
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor();
            const ImVec2 r0 = ImGui::GetItemRectMin(), r1 = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddText(theme::fonts().sans, theme::kSmall * sc, ImVec2(r1.x - ImGui::CalcTextSize(kText[i]).x - 16.0f * sc, r0.y + (r1.y - r0.y - theme::kSmall * sc) * 0.5f),
                                                ImGui::GetColorU32(theme::textSecondary), kText[i]);
            ImGui::PopID();
        }
        ImGui::Spacing();
        ImGui::TextColored(theme::textSecondary, "Les niveaux 1 à 3 démarrent en mode Simple (vue 3D, réglages, explication) ; 4 à 6 en mode Complet.");
        ImGui::TextColored(theme::textSecondary, "Vous pourrez changer de niveau et de mode à tout moment dans la barre du haut.");
        ImGui::EndGroup();
    }
    ImGui::End();
    ImGui::PopStyleColor();
    return chosen;
}

}  // namespace pl
