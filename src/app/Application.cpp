#include "Application.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <memory>
#include <vector>

#include <glad/gl.h>
// glad doit précéder GLFW
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_internal.h>  // DockBuilder (disposition par défaut)
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <implot.h>

#include "DispersionModule.hpp"
#include "Browser.hpp"
#include "Catalog.hpp"
#include "EditorPanels.hpp"
#include "IconsLucide.hpp"
#include "ModuleFactory.hpp"
#include "Theme.hpp"
#include "physicslab/core/Png.hpp"
#include "physicslab/script/LuaHost.hpp"
#include "BlockDiagramModule.hpp"
#include "SceneModule.hpp"
#include "physicslab/core/Project.hpp"
#include "DoublePendulumModule.hpp"
#include "KeplerModule.hpp"
#include "BounceModule.hpp"
#include "CradleModule.hpp"
#include "RigidBodyModule.hpp"
#include "FrictionModule.hpp"
#include "GpuNBodyModule.hpp"
#include "GpuTest.hpp"
#include "NBodyModule.hpp"
#include "OscillatorModule.hpp"
#include "PendulumModule.hpp"
#include "ProjectileModule.hpp"
#include "SimulationModule.hpp"
#include "StringModule.hpp"
#include "WaveModule.hpp"
#include "WaveTankModule.hpp"
#include "YoungModule.hpp"
#include "AcousticsModule.hpp"
#include "LorentzModule.hpp"
#include "BottleModule.hpp"
#include "PoissonModule.hpp"
#include "CoulombModule.hpp"
#include "CoilsModule.hpp"
#include "FdtdModule.hpp"
#include "RlcModule.hpp"
#include "DipoleModule.hpp"
#include "physicslab/core/Level.hpp"
#include "physicslab/render/Camera.hpp"
#include "physicslab/render/Renderer.hpp"

#ifndef PHYSICSLAB_SHADER_DIR
#define PHYSICSLAB_SHADER_DIR "shaders"
#endif

namespace pl {
namespace {

class App {
public:
    int run(const AppOptions& options);

private:
    bool initWindow(bool visible, int forcedW = 0, int forcedH = 0);
    void initImGui();
    void shutdown();

    void buildUi();
    void buildDefaultLayout(ImGuiID dockId, const ImGuiViewport* viewport);
    void drawMenuBar();
    void drawToolbar();
    void drawStatusBar();
    void drawSimulationsPanel();
    void restart();
    void handleShortcuts();
    void startup();
    bool writeThumbnail(const std::string& dir, int sim, int fbW, int fbH);
    void drawOverlays();
    void setStatus(int kind, std::string text) { statusKind_ = kind; statusText_ = std::move(text); }
    void setLevel(Level l);
    void activate(int index);
    void saveProject(const std::string& path);
    void openProject(const std::string& path);

    // fenêtre et rendu
    GLFWwindow* window_ = nullptr;
    Renderer renderer_;
    Camera camera_;
    float uiScale_ = 1.0f;
    ViewRect viewRect_{0, 0, 1, 1};
    bool resetLayout_ = false;
    // console Lua (V5) : le script pilote la simulation active, ses variables restent d'une exécution à l'autre
    class AppTarget;
    std::unique_ptr<ScriptTarget> scriptTarget_;
    std::unique_ptr<LuaHost> lua_;
    char scriptBuf_[8192] = "-- Exemple : un circuit RLC, par le texte\nsim.select(24)\nsim.set('R', 50)\nsim.run(300)\nprint('f0 =', sim.get('f0'), ' Q =', sim.get('Q'))\n";
    std::string scriptOut_;
    void drawConsole();
    // V2.5 : coque de l'interface
    bool paused_ = false;
    bool simple_ = false;                    // mode Simple (classe) ou Complet
    bool openBrowser_ = false;
    bool welcome_ = false;
    bool startupDone_ = false;
    bool browserWasOpen_ = false;
    AppOptions opts_;
    Prefs prefs_;
    BrowserState browser_;
    bool focusExplanation_ = false;
    int focusBlocks_ = 0;                    // images pendant lesquelles on demande le focus (le dock met une image à se former)
    struct Visibility { bool simulations = true, outliner = true, graphs = true, traces = true, analysis = true, console = true; } vis_;
    char searchBuf_[96] = "";
    int statusKind_ = 0;                     // 0 info, 1 succès, 2 avertissement, 3 erreur
    std::string statusText_;
    bool pointerCaptured_ = false;          // un module garde la souris (glisser une particule)
    bool captureMode_ = false;
    bool captureFailed_ = false;
    bool thumbMode_ = false;
    int thumbSim_ = 1, thumbFrames_ = 0;
    std::vector<PlotState> plotStates_;     // un jeu de réglages de tracé par module

    // pédagogie et simulations
    Level level_ = Level::College;
    std::vector<std::unique_ptr<SimulationModule>> modules_;
    int active_ = 0;
};

// --------------------------- fenêtre / ImGui ---------------------------

bool App::initWindow(bool visible, int forcedW, int forcedH) {
    if (!glfwInit()) {
        std::fprintf(stderr, "GLFW : initialisation impossible\n");
        return false;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, visible ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    // Fenêtre à 85 % de la zone de travail du moniteur principal, centrée (1600x900 si inconnue).
    int width = 1600, height = 900;
    int workX = 0, workY = 0, workW = 0, workH = 0;
    glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(), &workX, &workY, &workW, &workH);
    if (workW > 0 && workH > 0) {
        width = workW * 85 / 100;
        height = workH * 85 / 100;
    }
    if (forcedW > 0 && forcedH > 0) { width = forcedW; height = forcedH; workW = workH = 0; }   // capture : taille exacte, pas de recentrage
    window_ = glfwCreateWindow(width, height, "PhysicsLab 3D", nullptr, nullptr);
    if (!window_) {
        std::fprintf(stderr, "GLFW : OpenGL 4.5 indisponible (pilote graphique trop ancien ?)\n");
        return false;
    }
    if (workW > 0 && workH > 0) glfwSetWindowPos(window_, workX + (workW - width) / 2, workY + (workH - height) / 2);
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);

    if (!gladLoadGL(glfwGetProcAddress)) {
        std::fprintf(stderr, "GLAD : chargement d'OpenGL impossible\n");
        return false;
    }
    std::printf("OpenGL %s | %s\n", reinterpret_cast<const char*>(glGetString(GL_VERSION)),
                reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    glEnable(GL_MULTISAMPLE);

    return renderer_.init(PHYSICSLAB_SHADER_DIR);
}

void App::initImGui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NavEnableKeyboard;
    resetLayout_ = !std::filesystem::exists("imgui.ini");  // 1er lancement : disposition par défaut
    if (captureMode_) {   // une capture est reproductible : disposition par défaut et rien n'est écrit sur le disque
        io.IniFilename = nullptr;
        resetLayout_ = true;
    }

    float xs = 1.0f, ys = 1.0f;
    glfwGetWindowContentScale(window_, &xs, &ys);
    uiScale_ = std::max(1.0f, xs);
    theme::loadFonts(io, uiScale_);
    theme::apply(uiScale_);

    ImGui_ImplGlfw_InitForOpenGL(window_, true);
    ImGui_ImplOpenGL3_Init("#version 450");
}

void App::shutdown() {
    if (ImGui::GetCurrentContext()) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }
    renderer_.shutdown();
    if (window_) glfwDestroyWindow(window_);
    glfwTerminate();
}

void App::activate(int index) {
    active_ = index;
    paused_ = false;
    prefs_.touch(index + 1);
    ImGui::MarkIniSettingsDirty();
    if (index + 1 == 27) focusBlocks_ = 4;   // le diagramme de blocs est l'objet de cette simulation : premier onglet du bas
    modules_[active_]->frameCamera(camera_);
}

// La cible des scripts de la fenêtre : la simulation active.
class App::AppTarget final : public ScriptTarget {
public:
    explicit AppTarget(App& app) : app_(app) {}
    Registry* registry() override { return app_.modules_[app_.active_]->registry(); }
    bool select(int sim) override {
        if (sim < 1 || sim > static_cast<int>(app_.modules_.size())) return false;
        app_.activate(sim - 1);
        return true;
    }
    void run(int frames, double frameSeconds) override {
        for (int i = 0; i < frames; ++i) app_.modules_[app_.active_]->update(frameSeconds);
    }
    void reset() override { app_.modules_[app_.active_]->reset(); }
    Scene* scene() override { return app_.modules_[app_.active_]->scene(); }
    void sceneEdited() override { app_.modules_[app_.active_]->sceneEdited(); }

private:
    App& app_;
};

void App::drawConsole() {
    if (!lua_) {
        scriptTarget_ = std::make_unique<AppTarget>(*this);
        lua_ = std::make_unique<LuaHost>(*scriptTarget_);
    }
    if (!ImGui::Begin("Console###Console", &vis_.console)) { ImGui::End(); return; }
    const float lineH = ImGui::GetTextLineHeightWithSpacing();
    const bool run = ImGui::InputTextMultiline("##script", scriptBuf_, sizeof scriptBuf_, ImVec2(-1.0f, lineH * 7.0f),
                                               ImGuiInputTextFlags_AllowTabInput | ImGuiInputTextFlags_EnterReturnsTrue);
    if (ImGui::Button("Exécuter (Ctrl+Entrée)") || run) {
        lua_->clearOutput();
        const bool ok = lua_->run(scriptBuf_, "console");
        scriptOut_ += lua_->output();
        if (!ok) scriptOut_ += "Erreur : " + lua_->error() + "\n";
        if (scriptOut_.size() > 20000) scriptOut_.erase(0, scriptOut_.size() - 20000);
    }
    ImGui::SameLine();
    if (ImGui::Button("Effacer la sortie")) scriptOut_.clear();
    ImGui::SameLine();
    ImGui::TextDisabled("sim.select(n)  sim.set(id, v)  sim.get(id)  sim.run(images)  sim.series(id)  sim.list()");
    if (ImGui::BeginChild("##sortie", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders)) {
        ImGui::TextUnformatted(scriptOut_.c_str());
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 4.0f) ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();
    ImGui::End();
}

void App::saveProject(const std::string& path) {
    Registry* reg = modules_[active_]->registry();
    if (!reg) { setStatus(2, "Cette simulation n'a pas encore de registre : rien à enregistrer."); return; }
    Project p;
    p.sim = active_ + 1;
    p.level = static_cast<int>(level_) + 1;
    p.params = currentParams(*reg);
    if (Scene* sc = modules_[active_]->scene()) {
        p.hasScene = true;
        p.scene = *sc;
    }
    if (BlockDiagram* dg = modules_[active_]->diagram()) {
        p.hasDiagram = true;
        p.diagram = *dg;
    }
    std::ofstream f(path, std::ios::binary);
    if (!f) { setStatus(3, "Impossible d'écrire " + path); return; }
    f << projectToJson(p);
    setStatus(1, "Enregistré : " + path);
}

void App::openProject(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) { setStatus(3, "Introuvable : " + path); return; }
    std::stringstream buffer;
    buffer << in.rdbuf();
    Project p;
    std::string err;
    if (!parseProject(buffer.str(), p, err)) { setStatus(3, "Projet invalide : " + err); return; }
    activate(p.sim - 1);
    if (p.level) level_ = static_cast<Level>(p.level - 1);
    Registry* reg = modules_[active_]->registry();
    if (!reg) { setStatus(2, "Cette simulation n'a pas encore de registre."); return; }
    if (p.hasScene) {
        if (Scene* sc = modules_[active_]->scene()) {
            sc->particles = p.scene.particles;
            modules_[active_]->sceneEdited();
        }
    }
    if (p.hasDiagram) {
        if (BlockDiagram* dg = modules_[active_]->diagram()) {
            *dg = p.diagram;
            modules_[active_]->diagramEdited();
        }
    }
    const std::vector<std::string> unknown = applyParams(*reg, p);
    if (unknown.empty()) setStatus(1, "Ouvert : " + path);
    else setStatus(2, "Ouvert, paramètre inconnu : " + unknown[0]);
}

// --------------------------------- UI ----------------------------------

namespace {

// Pastille de domaine (8 points) alignée sur la ligne de texte courante.
void domainDot(int domain, float scale) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float r = 4.0f * scale, h = ImGui::GetTextLineHeight();
    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(p.x + r, p.y + h * 0.5f), r, ImGui::GetColorU32(theme::domainColor(domain)));
    ImGui::Dummy(ImVec2(2.0f * r, h));
}

// Bouton principal (le seul plein de l'écran : Lecture/Pause).
bool primaryButton(const char* label, const ImVec2& size) {
    ImGui::PushStyleColor(ImGuiCol_Button, theme::accentFill);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, theme::hoverPrimary);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, theme::pressedPrimary);
    ImGui::PushStyleColor(ImGuiCol_Text, theme::textOnAccent);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
    const bool pressed = ImGui::Button(label, size);
    ImGui::PopStyleColor(5);
    return pressed;
}

// Segment d'un contrôle à crans : sélectionné = fond `selected` + liseré `accent` en bas.
bool segmentButton(const char* label, bool on, const ImVec2& size, float scale) {
    if (on) {
        ImGui::PushStyleColor(ImGuiCol_Button, theme::selected);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, theme::selectedHover);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, theme::selected);
    }
    const bool pressed = ImGui::Button(label, size);
    if (on) {
        ImGui::PopStyleColor(3);
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(a.x, b.y - 2.0f * scale), b, ImGui::GetColorU32(theme::accent));
    }
    return pressed;
}

const char* const kLevelHints[kLevelCount] = {
    "images et analogies, aucune équation", "les concepts et les formules en mots", "grandeurs, unités, premières formules",
    "vecteurs, dérivées, énergie, lois de Newton", "équations différentielles, Maxwell (L1-L3)", "formulations complètes, analyse d'erreur"};

}  // namespace

void App::drawMenuBar() {
    if (!ImGui::BeginMainMenuBar()) return;
    if (ImGui::BeginMenu("Fichier")) {
        if (ImGui::MenuItem(ICON_LC_SAVE "  Enregistrer le projet (projet.json)")) saveProject("projet.json");
        if (ImGui::MenuItem(ICON_LC_FOLDER_OPEN "  Ouvrir projet.json")) openProject("projet.json");
        ImGui::Separator();
        if (ImGui::MenuItem("Quitter")) glfwSetWindowShouldClose(window_, GLFW_TRUE);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Simulation")) {
        if (ImGui::MenuItem(ICON_LC_LAYOUT_GRID "  Parcourir les simulations", "Ctrl+O")) openBrowser_ = true;
        ImGui::Separator();
        if (ImGui::MenuItem(paused_ ? ICON_LC_PLAY "  Lecture" : ICON_LC_PAUSE "  Pause", "Espace")) paused_ = !paused_;
        if (ImGui::MenuItem(ICON_LC_ROTATE_CCW "  Recommencer", "R")) restart();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Fenêtre")) {
        ImGui::MenuItem("Simulations", nullptr, &vis_.simulations);
        ImGui::MenuItem("Outliner", nullptr, &vis_.outliner);
        ImGui::MenuItem("Graphes", nullptr, &vis_.graphs);
        ImGui::MenuItem("Tracés", nullptr, &vis_.traces);
        ImGui::MenuItem("Analyse", nullptr, &vis_.analysis);
        ImGui::MenuItem("Console (script Lua)", nullptr, &vis_.console);
        ImGui::Separator();
        if (ImGui::MenuItem("Réinitialiser la disposition")) resetLayout_ = true;
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Aide")) {
        ImGui::TextDisabled("PhysicsLab 3D · édition V2");
        ImGui::TextDisabled("Raccourcis : Espace, R, Ctrl+1 à 6, Ctrl+O");
        ImGui::EndMenu();
    }
    ImGui::EndMainMenuBar();
}

void App::restart() {
    modules_[active_]->reset();
    statusKind_ = 0;
    statusText_.clear();
}

void App::setLevel(Level l) {
    level_ = l;
    prefs_.level = static_cast<int>(l) + 1;
    ImGui::MarkIniSettingsDirty();
}

// Vignette 16:9 de 320x180 : la vue 3D de la dernière image, recadrée au centre et réduite (moyenne par blocs).
bool App::writeThumbnail(const std::string& dir, int sim, int fbW, int fbH) {
    if (viewRect_.w < 32 || viewRect_.h < 18) return false;
    std::vector<std::uint8_t> px(static_cast<std::size_t>(fbW) * fbH * 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, fbW, fbH, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    // zone source : centre de la vue, au format 16:9 (viewRect_ a l'origine en haut à gauche, glReadPixels en bas à gauche)
    int sw = viewRect_.w, sh = viewRect_.w * 9 / 16;
    if (sh > viewRect_.h) { sh = viewRect_.h; sw = viewRect_.h * 16 / 9; }
    const int sx = viewRect_.x + (viewRect_.w - sw) / 2, sy = viewRect_.y + (viewRect_.h - sh) / 2;
    constexpr int kW = 320, kH = 180;
    std::vector<std::uint8_t> out(static_cast<std::size_t>(kW) * kH * 4, 255);
    for (int y = 0; y < kH; ++y)
        for (int x = 0; x < kW; ++x) {
            const int x0 = sx + x * sw / kW, x1 = std::max(x0 + 1, sx + (x + 1) * sw / kW), y0 = sy + y * sh / kH, y1 = std::max(y0 + 1, sy + (y + 1) * sh / kH);
            int sum[3] = {0, 0, 0}, n = 0;
            for (int yy = y0; yy < y1; ++yy)
                for (int xx = x0; xx < x1 && xx < fbW; ++xx) {
                    const std::uint8_t* p = &px[(static_cast<std::size_t>(fbH - 1 - yy) * fbW + xx) * 4];
                    sum[0] += p[0]; sum[1] += p[1]; sum[2] += p[2];
                    ++n;
                }
            for (int c = 0; c < 3 && n > 0; ++c) out[(static_cast<std::size_t>(y) * kW + x) * 4 + c] = static_cast<std::uint8_t>(sum[c] / n);
        }
    std::filesystem::create_directories(dir);
    char name[32];
    std::snprintf(name, sizeof name, "s%02d.png", sim);
    return writePng((std::filesystem::path(dir) / name).string(), out.data(), kW, kH);
}

// Une fois, à la première image (imgui.ini est alors chargé) : reprend la session précédente, ou prépare l'accueil du premier lancement.
void App::startup() {
    startupDone_ = true;
    const bool fresh = !prefs_.seen && !captureMode_ && !opts_.simSet && !opts_.levelSet && !opts_.smokeTest;
    if (prefs_.seen && !captureMode_) {
        if (!opts_.levelSet) level_ = static_cast<Level>(prefs_.level - 1);
        if (!opts_.simSet && prefs_.lastSim >= 1) activate(prefs_.lastSim - 1);
        if (opts_.simple < 0 && prefs_.mode >= 0) simple_ = prefs_.mode == 1;
    }
    if (ImGui::GetIO().DisplaySize.x / uiScale_ < 1280.0f) vis_.simulations = false;   // petit écran : le panneau de gauche démarre masqué (Ctrl+O reste là)
    if (fresh || opts_.welcome) welcome_ = true;
    if (opts_.openBrowser) openBrowser_ = true;
    if (opts_.simple < 0 && !prefs_.seen) simple_ = static_cast<int>(level_) <= 2;
}

// Navigateur et accueil : tout l'écran sous la barre de menu, au-dessus du reste.
void App::drawOverlays() {
    if (welcome_) {
        const int l = drawWelcome(uiScale_);
        if (l) {
            setLevel(static_cast<Level>(l - 1));
            simple_ = l <= 3;
            prefs_.mode = simple_ ? 1 : 0;
            prefs_.seen = true;
            welcome_ = false;
            openBrowser_ = true;
            ImGui::MarkIniSettingsDirty();
        }
        return;
    }
    if (!openBrowser_) { browserWasOpen_ = false; return; }
    if (!browserWasOpen_) { browser_.focusSearch = true; browserWasOpen_ = true; }
    const int r = drawBrowser(browser_, prefs_, active_ + 1, uiScale_);
    ImGui::MarkIniSettingsDirty();
    if (r > 0) { activate(r - 1); openBrowser_ = false; }
    else if (r < 0) openBrowser_ = false;
}

// Raccourcis : Espace (Lecture/Pause), R (Recommencer), Ctrl+1 à 6 (niveau), Ctrl+O (navigateur). Jamais pendant une saisie de texte.
void App::handleShortcuts() {
    const ImGuiIO& io = ImGui::GetIO();
    if (!startupDone_) startup();
    if (welcome_) return;
    if (openBrowser_) {
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) openBrowser_ = false;
        return;
    }
    if (io.KeyCtrl) {
        for (int i = 0; i < kLevelCount; ++i)
            if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_1 + i), false)) setLevel(static_cast<Level>(i));
        if (ImGui::IsKeyPressed(ImGuiKey_O, false)) openBrowser_ = true;
        return;
    }
    if (io.WantTextInput) return;
    if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) paused_ = !paused_;
    if (ImGui::IsKeyPressed(ImGuiKey_R, false)) restart();
}

void App::drawToolbar() {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    const float sc = uiScale_;
    ImGui::PushStyleColor(ImGuiCol_WindowBg, theme::bgPanelHeader);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f * sc, 6.0f * sc));
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse;
    if (ImGui::BeginViewportSideBar("##toolbar", vp, ImGuiDir_Up, theme::kToolbarHeight * sc, flags)) {
        const ImVec2 icon(theme::kControlHeight * sc, theme::kControlHeight * sc);
        if (ImGui::Button(ICON_LC_LAYOUT_GRID "  Simulations")) openBrowser_ = true;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Parcourir les simulations (Ctrl+O)");

        // simulation active : pastille, code, titre court (un clic ouvre le navigateur)
        ImGui::SameLine(0.0f, 14.0f * sc);
        const SimInfo& info = simInfo(active_ + 1);
        ImGui::AlignTextToFramePadding();
        domainDot(info.domain, sc);
        ImGui::SameLine(0.0f, 6.0f * sc);
        ImGui::PushFont(theme::fonts().mono, theme::kValue * sc);
        ImGui::TextColored(theme::textSecondary, "%s", info.code);
        ImGui::PopFont();
        ImGui::SameLine(0.0f, 8.0f * sc);
        ImGui::PushFont(theme::fonts().medium, theme::kTitle * sc);
        ImGui::TextUnformatted(info.title);
        ImGui::PopFont();
        if (ImGui::IsItemClicked()) openBrowser_ = true;

        // temps : Lecture/Pause (principal) et Recommencer
        ImGui::SameLine(0.0f, 20.0f * sc);
        if (primaryButton(paused_ ? ICON_LC_PLAY "  Lecture" : ICON_LC_PAUSE "  Pause", ImVec2(0.0f, theme::kControlHeight * sc))) paused_ = !paused_;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(paused_ ? "Reprendre la simulation (Espace)" : "Mettre en pause (Espace)");
        ImGui::SameLine();
        if (ImGui::Button(ICON_LC_ROTATE_CCW "  Recommencer")) restart();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Recommencer (R)");

        // niveau : 6 crans
        ImGui::SameLine(0.0f, 24.0f * sc);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(theme::textSecondary, "Niveau");
        for (int i = 0; i < kLevelCount; ++i) {
            ImGui::SameLine(0.0f, i == 0 ? 8.0f * sc : 2.0f * sc);
            const std::string label = std::to_string(i + 1) + "##niv" + std::to_string(i);
            if (segmentButton(label.c_str(), static_cast<int>(level_) == i, ImVec2(32.0f * sc, theme::kControlHeight * sc), sc)) setLevel(static_cast<Level>(i));
            if (ImGui::IsItemHovered()) {
                const std::string name = levelName(static_cast<Level>(i));
                ImGui::SetTooltip("%s : %s\nCtrl+%d", name.c_str(), kLevelHints[i], i + 1);
            }
        }
        ImGui::SameLine(0.0f, 8.0f * sc);
        ImGui::PushFont(theme::fonts().medium, theme::kBody * sc);
        {
            std::string name = levelName(level_);
            const std::size_t dash = name.find(" - ");
            if (dash != std::string::npos) name.replace(dash, 3, " · ");
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(name.c_str());
        }
        ImGui::PopFont();

        // mode Simple / Complet, à droite
        const float segW = 74.0f * sc;
        ImGui::SameLine(ImGui::GetWindowWidth() - 2.0f * segW - 2.0f * sc - ImGui::GetStyle().WindowPadding.x);
        if (segmentButton("Simple", simple_, ImVec2(segW, theme::kControlHeight * sc), sc)) { simple_ = true; prefs_.mode = 1; ImGui::MarkIniSettingsDirty(); }
        ImGui::SameLine(0.0f, 2.0f * sc);
        if (segmentButton("Complet", !simple_, ImVec2(segW, theme::kControlHeight * sc), sc)) { simple_ = false; prefs_.mode = 0; ImGui::MarkIniSettingsDirty(); }
        (void)icon;
    }
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void App::drawStatusBar() {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    const float sc = uiScale_;
    ImGui::PushStyleColor(ImGuiCol_WindowBg, theme::bgPanelHeader);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f * sc, 3.0f * sc));
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse;
    if (ImGui::BeginViewportSideBar("##status", vp, ImGuiDir_Down, theme::kStatusHeight * sc, flags)) {
        ImGui::PushFont(theme::fonts().sans, theme::kSmall * sc);
        // état et temps simulé
        if (paused_) ImGui::TextColored(theme::textSecondary, ICON_LC_PAUSE "  En pause");
        else ImGui::TextColored(theme::statusSuccess, ICON_LC_PLAY "  En cours");
        if (Registry* reg = modules_[active_]->registry()) {
            if (const std::optional<double> t = reg->get("t")) {
                ImGui::SameLine(0.0f, 14.0f * sc);
                ImGui::PushFont(theme::fonts().mono, theme::kValue * sc);
                ImGui::Text("t = %.3f", *t);
                ImGui::PopFont();
            }
        }
        // dernier message
        if (!statusText_.empty()) {
            ImGui::SameLine(0.0f, 24.0f * sc);
            const ImVec4 col = statusKind_ == 3 ? theme::statusError : statusKind_ == 2 ? theme::statusWarning : statusKind_ == 1 ? theme::statusSuccess : theme::textSecondary;
            const char* icon = statusKind_ == 3 ? ICON_LC_CIRCLE_ALERT : statusKind_ == 2 ? ICON_LC_TRIANGLE_ALERT : statusKind_ == 1 ? ICON_LC_CIRCLE_CHECK : "";
            ImGui::TextColored(col, "%s %s", icon, statusText_.c_str());
        }
        // à droite : images par seconde et calcul
        const std::string right = strf("%s%.0f i/s", simInfo(active_ + 1).needsGl ? ICON_LC_CPU "  GPU    " : "", ImGui::GetIO().Framerate);
        ImGui::SameLine(ImGui::GetWindowWidth() - ImGui::CalcTextSize(right.c_str()).x - ImGui::GetStyle().WindowPadding.x);
        ImGui::TextColored(theme::textSecondary, "%s", right.c_str());
        ImGui::PopFont();
    }
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void App::drawSimulationsPanel() {
    const float sc = uiScale_;
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##recherche", ICON_LC_SEARCH "  Rechercher…", searchBuf_, sizeof searchBuf_);
    ImGui::Spacing();
    const std::vector<int> hits = searchCatalog(searchBuf_);
    const auto row = [&](const SimInfo& s) {
        const bool on = s.sim - 1 == active_;
        ImGui::PushID(s.sim);
        ImGui::AlignTextToFramePadding();
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##row", on, 0, ImVec2(0.0f, 24.0f * sc))) { activate(s.sim - 1); }
        const ImVec2 p1 = ImGui::GetItemRectMax();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float cy = p0.y + (p1.y - p0.y) * 0.5f;
        dl->AddCircleFilled(ImVec2(p0.x + 8.0f * sc, cy), 4.0f * sc, ImGui::GetColorU32(theme::domainColor(s.domain)));
        dl->AddText(theme::fonts().mono, theme::kValue * sc, ImVec2(p0.x + 20.0f * sc, cy - 0.5f * theme::kValue * sc), ImGui::GetColorU32(on ? theme::textPrimary : theme::textSecondary), s.code);
        dl->AddText(theme::fonts().sans, theme::kBody * sc, ImVec2(p0.x + 62.0f * sc, cy - 0.5f * theme::kBody * sc), ImGui::GetColorU32(theme::textPrimary), s.title);
        ImGui::PopID();
    };
    if (hits.empty()) {
        ImGui::TextDisabled("Aucune simulation pour « %s ».", searchBuf_);
        return;
    }
    for (int d = 0; d < kDomainCount; ++d) {
        int n = 0;
        for (const int sim : hits) if (simInfo(sim).domain == d) ++n;
        if (n == 0) continue;
        const std::string header = strf("%s  %d###dom%d", domainName(d), n, d);
        ImGui::PushStyleColor(ImGuiCol_Header, theme::bgPanelHeader);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, theme::hoverRow);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, theme::hoverRow);
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
        const bool open = ImGui::CollapsingHeader(header.c_str());
        ImGui::PopStyleColor(3);
        if (open) {
            for (const int sim : hits) if (simInfo(sim).domain == d) row(simInfo(sim));
        }
    }
}

void App::buildDefaultLayout(ImGuiID dockId, const ImGuiViewport* viewport) {
    const float sc = uiScale_;
    ImGui::DockBuilderRemoveNode(dockId);
    ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace | ImGuiDockNodeFlags_PassthruCentralNode);
    ImGui::DockBuilderSetNodeSize(dockId, viewport->WorkSize);

    const float w = std::max(1.0f, viewport->WorkSize.x);
    ImGuiID rest = dockId;
    const ImGuiID left = ImGui::DockBuilderSplitNode(rest, ImGuiDir_Left, std::min(0.30f, theme::kLeftPanelWidth * sc / w), nullptr, &rest);
    const ImGuiID right = ImGui::DockBuilderSplitNode(rest, ImGuiDir_Right, std::min(0.40f, theme::kRightPanelWidth * sc / (w - theme::kLeftPanelWidth * sc)), nullptr, &rest);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(rest, ImGuiDir_Down, 0.27f, nullptr, &rest);
    ImGuiID rightBottom = 0;
    const ImGuiID rightTop = ImGui::DockBuilderSplitNode(right, ImGuiDir_Up, 0.35f, nullptr, &rightBottom);

    ImGui::DockBuilderDockWindow("Simulations###Simulations", left);
    ImGui::DockBuilderDockWindow("Outliner###Outliner", rightTop);
    ImGui::DockBuilderDockWindow("Détails###Details", rightBottom);
    ImGui::DockBuilderDockWindow("Explication###Explanation", bottom);
    ImGui::DockBuilderDockWindow("Graphes###Graphs", bottom);
    ImGui::DockBuilderDockWindow("Tracés###Traces", bottom);
    ImGui::DockBuilderDockWindow("Analyse###Analysis", bottom);
    ImGui::DockBuilderDockWindow("Console###Console", bottom);
    ImGui::DockBuilderDockWindow("Diagramme de blocs###BlockDiagram", bottom);
    ImGui::DockBuilderFinish(dockId);
    focusExplanation_ = true;
}

void App::buildUi() {
    drawMenuBar();
    drawToolbar();
    drawStatusBar();

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const ImGuiID dockId = ImGui::DockSpaceOverViewport(0, vp, ImGuiDockNodeFlags_PassthruCentralNode);
    if (resetLayout_) {
        buildDefaultLayout(dockId, vp);
        resetLayout_ = false;
    }

    // L'application ouvre les fenêtres, le module actif les remplit.
    SimulationModule& sim = *modules_[active_];
    const UiContext ctx{level_, uiScale_};
    const SimInfo& info = simInfo(active_ + 1);
    const bool full = !simple_;

    if (full && vis_.simulations) {
        if (ImGui::Begin("Simulations###Simulations", &vis_.simulations)) drawSimulationsPanel();
        ImGui::End();
    }
    if (full && vis_.outliner && sim.hasOutliner()) {
        if (ImGui::Begin("Outliner###Outliner", &vis_.outliner)) sim.drawOutliner(ctx);
        ImGui::End();
    }

    // Détails : réglages du module, puis mesures (ex-« Invariants »)
    if (ImGui::Begin("Détails###Details")) {
        const auto section = [&](const char* label) {
            ImGui::PushStyleColor(ImGuiCol_Header, theme::bgPanelHeader);
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, theme::hoverRow);
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, theme::hoverRow);
            ImGui::PushFont(theme::fonts().medium, theme::kBody * uiScale_);
            const bool open = ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen);
            ImGui::PopFont();
            ImGui::PopStyleColor(3);
            return open;
        };
        const bool params = section(ICON_LC_SLIDERS "  Paramètres");
        if (params) sim.drawControls(ctx);
        const bool measures = section(ICON_LC_GAUGE "  Mesures");
        if (measures) {
            sim.drawInvariants(ctx);
            if (full && atLeast(level_, Level::Etudiant)) {
                if (Registry* reg = sim.registry()) drawScalarList(*reg);
            }
        }
    }
    ImGui::End();

    // Explication : en-tête (pastille, titre, niveau) puis texte à 90 caractères au plus par ligne
    if (ImGui::Begin("Explication###Explanation")) {
        domainDot(info.domain, uiScale_);
        ImGui::SameLine(0.0f, 6.0f * uiScale_);
        ImGui::PushFont(theme::fonts().medium, theme::kTitle * uiScale_);
        ImGui::TextUnformatted(info.title);
        ImGui::PopFont();
        ImGui::SameLine(0.0f, 12.0f * uiScale_);
        ImGui::TextColored(theme::textSecondary, "Niveau %s", levelName(level_));
        ImGui::Separator();
        ImGui::PushTextWrapPos(std::min(ImGui::GetContentRegionAvail().x, ImGui::CalcTextSize("M").x * 90.0f));
        ImGui::TextUnformatted(sim.explanation(level_));
        ImGui::PopTextWrapPos();
    }
    ImGui::End();

    if (full && vis_.graphs) {
        if (ImGui::Begin("Graphes###Graphs", &vis_.graphs)) sim.drawGraphs(ctx);
        ImGui::End();
    }
    if (full && vis_.traces) {
        if (Registry* reg = sim.registry()) {
            if (ImGui::Begin("Tracés###Traces", &vis_.traces)) drawPlotPanel(*reg, plotStates_[active_]);
            ImGui::End();
        }
    }
    if (full && vis_.analysis && sim.hasAnalysis(ctx)) {
        if (ImGui::Begin("Analyse###Analysis", &vis_.analysis)) sim.drawAnalysis(ctx);
        ImGui::End();
    }
    if (full && vis_.console) drawConsole();
    if (full) sim.drawExtraWindows(ctx);

    drawOverlays();

    if (focusBlocks_ > 0 && full) {
        ImGui::SetWindowFocus("Diagramme de blocs###BlockDiagram");
        --focusBlocks_;
        focusExplanation_ = false;
    } else if (focusExplanation_) {
        ImGui::SetWindowFocus("Explication###Explanation");
        focusExplanation_ = false;
    }

    // Zone laissée libre au centre par les panneaux : c'est là que se dessine la 3D.
    const ImGuiIO& io = ImGui::GetIO();
    ImVec2 pos = vp->WorkPos, size = vp->WorkSize;
    if (const ImGuiDockNode* central = ImGui::DockBuilderGetCentralNode(dockId)) {
        if (central->Size.x > 1.0f && central->Size.y > 1.0f) {
            pos = central->Pos;
            size = central->Size;
        }
    }
    viewRect_ = {static_cast<int>(pos.x * io.DisplayFramebufferScale.x),
                 static_cast<int>(pos.y * io.DisplayFramebufferScale.y),
                 std::max(1, static_cast<int>(size.x * io.DisplayFramebufferScale.x)),
                 std::max(1, static_cast<int>(size.y * io.DisplayFramebufferScale.y))};
}

// ------------------------------ boucle ---------------------------------

int App::run(const AppOptions& options) {
    opts_ = options;
    thumbMode_ = !options.thumbnailsDir.empty();
    captureMode_ = !options.capturePath.empty() || thumbMode_;
    if (!initWindow(!options.smokeTest && !options.gpuTest && !captureMode_, captureMode_ ? (thumbMode_ ? 1280 : options.captureWidth) : 0, captureMode_ ? (thumbMode_ ? 720 : options.captureHeight) : 0)) {
        shutdown();
        return 1;
    }
    if (options.gpuTest) {  // pas d'interface : seulement le contexte OpenGL, pour le calcul GPU
        const int code = runGpuTest(PHYSICSLAB_SHADER_DIR, options.gpuMaxN);
        shutdown();
        return code;
    }
    level_ = static_cast<Level>(options.level - 1);
    if (options.simple >= 0) simple_ = options.simple == 1;
    initImGui();
    registerPrefs(&prefs_);

    for (int sim = 1; sim <= kModuleCount; ++sim) modules_.push_back(makeModule(sim));
    plotStates_.resize(modules_.size());
    activate(std::clamp(options.simulation - 1, 0, static_cast<int>(modules_.size()) - 1));

    using Clock = std::chrono::steady_clock;
    auto last = Clock::now();
    int frames = 0;

    while (!glfwWindowShouldClose(window_)) {
        glfwPollEvents();

        const auto now = Clock::now();
        const double frameSeconds = thumbMode_ ? 1.0 / 30.0 : std::chrono::duration<double>(now - last).count();   // vignettes : temps simulé identique à chaque exécution
        last = now;

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window_, &fbW, &fbH);
        if (fbW == 0 || fbH == 0) {  // fenêtre réduite
            glfwWaitEventsTimeout(0.1);
            continue;
        }

        if (!paused_) modules_[active_]->update(frameSeconds);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        handleShortcuts();
        buildUi();

        // Caméra : la souris pilote la scène 3D tant qu'elle n'est pas sur un panneau.
        const ImGuiIO& io = ImGui::GetIO();
        // Pointeur de la vue 3D : un module (éditeur de scène) peut prendre la main sur un clic qui touche un de ses objets.
        {
            ViewPointer vp;
            vp.camera = &camera_;
            vp.aspect = static_cast<float>(viewRect_.w) / static_cast<float>(std::max(1, viewRect_.h));
            const float mx = io.MousePos.x * io.DisplayFramebufferScale.x, my = io.MousePos.y * io.DisplayFramebufferScale.y;
            vp.ndcX = 2.0f * (mx - static_cast<float>(viewRect_.x)) / static_cast<float>(std::max(1, viewRect_.w)) - 1.0f;
            vp.ndcY = 1.0f - 2.0f * (my - static_cast<float>(viewRect_.y)) / static_cast<float>(std::max(1, viewRect_.h));
            vp.pixelsPerNdcY = 0.5f * static_cast<float>(viewRect_.h);
            vp.down = ImGui::IsMouseDown(ImGuiMouseButton_Left);
            vp.pressed = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
            vp.released = ImGui::IsMouseReleased(ImGuiMouseButton_Left);
            vp.shift = io.KeyShift;
            const bool inView = vp.ndcX >= -1.0f && vp.ndcX <= 1.0f && vp.ndcY >= -1.0f && vp.ndcY <= 1.0f;
            if (pointerCaptured_ || (vp.pressed && !io.WantCaptureMouse && inView)) {
                const bool consumed = modules_[active_]->viewPointer(vp);
                pointerCaptured_ = consumed && !vp.released;
            }
        }
        if (!io.WantCaptureMouse && !pointerCaptured_) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) camera_.orbit(io.MouseDelta.x, io.MouseDelta.y);
            if (ImGui::IsMouseDown(ImGuiMouseButton_Right) || ImGui::IsMouseDown(ImGuiMouseButton_Middle))
                camera_.pan(io.MouseDelta.x, io.MouseDelta.y);
            if (io.MouseWheel != 0.0f) camera_.zoom(io.MouseWheel);
        }

        ImGui::Render();

        const float clear[3] = {0.055f, 0.06f, 0.075f};
        renderer_.beginFrame(fbW, fbH, viewRect_, camera_, clear);
        modules_[active_]->drawScene(renderer_, UiContext{level_, uiScale_});
        glDisable(GL_SCISSOR_TEST);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        if (thumbMode_) {
            if (thumbFrames_ == 0) { activate(thumbSim_ - 1); simple_ = true; }
            if (++thumbFrames_ >= 60) {   // 2 s simulées
                const int ok = writeThumbnail(options.thumbnailsDir, thumbSim_, fbW, fbH);
                std::printf("vignette %2d  %-4s %s\n", thumbSim_, simInfo(thumbSim_).code, ok ? "ok" : "ÉCHEC");
                captureFailed_ = captureFailed_ || !ok;
                thumbFrames_ = 0;
                if (++thumbSim_ > kModuleCount) break;
            }
        } else if (captureMode_ && ++frames >= options.captureFrames) {
            std::vector<std::uint8_t> px(static_cast<std::size_t>(fbW) * fbH * 4), flipped(px.size());
            glReadBuffer(GL_BACK);
            glReadPixels(0, 0, fbW, fbH, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
            for (int y = 0; y < fbH; ++y)   // OpenGL lit de bas en haut
                std::copy_n(&px[static_cast<std::size_t>(fbH - 1 - y) * fbW * 4], static_cast<std::size_t>(fbW) * 4, &flipped[static_cast<std::size_t>(y) * fbW * 4]);
            const bool ok = writePng(options.capturePath, flipped.data(), fbW, fbH);
            std::printf("capture : %s (%dx%d)%s\n", options.capturePath.c_str(), fbW, fbH, ok ? "" : " : ÉCHEC d'écriture");
            captureFailed_ = !ok;
            break;
        }
        glfwSwapBuffers(window_);

        if (options.smokeTest && ++frames >= 30) break;
    }

    if (options.smokeTest) std::puts("smoke-test : OK");
    modules_.clear();
    shutdown();
    return captureFailed_ ? 1 : 0;
}

}  // namespace

bool moduleNeedsGl(int sim) {
    return sim == 11 || sim == 15 || sim == 16 || sim == 17 || sim == 21;
}

std::unique_ptr<SimulationModule> makeModule(int sim) {
    switch (sim) {
        case 1: return std::make_unique<ProjectileModule>();
        case 2: return std::make_unique<OscillatorModule>();
        case 3: return std::make_unique<PendulumModule>();
        case 4: return std::make_unique<DoublePendulumModule>();
        case 5: return std::make_unique<KeplerModule>();
        case 6: return std::make_unique<NBodyModule>();
        case 7: return std::make_unique<FrictionModule>();
        case 8: return std::make_unique<BounceModule>();
        case 9: return std::make_unique<CradleModule>();
        case 10: return std::make_unique<RigidBodyModule>();
        case 11: return std::make_unique<GpuNBodyModule>(PHYSICSLAB_SHADER_DIR);
        case 12: return std::make_unique<WaveModule>();
        case 13: return std::make_unique<StringModule>();
        case 14: return std::make_unique<DispersionModule>();
        case 15: return std::make_unique<WaveTankModule>(PHYSICSLAB_SHADER_DIR);
        case 16: return std::make_unique<YoungModule>(PHYSICSLAB_SHADER_DIR);
        case 17: return std::make_unique<AcousticsModule>(PHYSICSLAB_SHADER_DIR);
        case 18: return std::make_unique<LorentzModule>();
        case 19: return std::make_unique<BottleModule>();
        case 20: return std::make_unique<PoissonModule>();
        case 21: return std::make_unique<CoulombModule>(PHYSICSLAB_SHADER_DIR);
        case 22: return std::make_unique<CoilsModule>();
        case 23: return std::make_unique<FdtdModule>();
        case 24: return std::make_unique<RlcModule>();
        case 25: return std::make_unique<DipoleModule>();
        case 26: return std::make_unique<SceneModule>();
        case 27: return std::make_unique<BlockDiagramModule>();
        default: return nullptr;
    }
}

int runApplication(const AppOptions& options) {
    App app;
    return app.run(options);
}

}  // namespace pl
