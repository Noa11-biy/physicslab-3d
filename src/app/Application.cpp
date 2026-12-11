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
#include "EditorPanels.hpp"
#include "ModuleFactory.hpp"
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

void applyTheme(float scale) {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 6.0f;
    s.ChildRounding = 4.0f;
    s.FrameRounding = 4.0f;
    s.PopupRounding = 4.0f;
    s.GrabRounding = 4.0f;
    s.TabRounding = 4.0f;
    s.WindowBorderSize = 0.0f;
    s.FrameBorderSize = 0.0f;
    s.WindowPadding = ImVec2(12.0f, 10.0f);
    s.FramePadding = ImVec2(8.0f, 5.0f);
    s.ItemSpacing = ImVec2(8.0f, 7.0f);

    const ImVec4 bg(0.105f, 0.115f, 0.135f, 0.96f);
    const ImVec4 panel(0.15f, 0.165f, 0.19f, 1.0f);
    const ImVec4 accent(0.20f, 0.60f, 0.78f, 1.0f);
    const ImVec4 accentHi(0.27f, 0.70f, 0.88f, 1.0f);
    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = bg;
    c[ImGuiCol_PopupBg] = ImVec4(0.12f, 0.13f, 0.15f, 0.98f);
    c[ImGuiCol_MenuBarBg] = ImVec4(0.09f, 0.10f, 0.12f, 1.0f);
    c[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.10f, 0.12f, 1.0f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.11f, 0.12f, 0.14f, 1.0f);
    c[ImGuiCol_FrameBg] = panel;
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.19f, 0.21f, 0.25f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.22f, 0.24f, 0.29f, 1.0f);
    c[ImGuiCol_SliderGrab] = accent;
    c[ImGuiCol_SliderGrabActive] = accentHi;
    c[ImGuiCol_CheckMark] = accentHi;
    c[ImGuiCol_Button] = ImVec4(0.17f, 0.36f, 0.46f, 1.0f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.20f, 0.46f, 0.58f, 1.0f);
    c[ImGuiCol_ButtonActive] = accent;
    c[ImGuiCol_Header] = ImVec4(0.17f, 0.36f, 0.46f, 0.55f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.20f, 0.46f, 0.58f, 0.80f);
    c[ImGuiCol_HeaderActive] = accent;
    c[ImGuiCol_Tab] = panel;
    c[ImGuiCol_TabHovered] = accent;
    c[ImGuiCol_TabSelected] = ImVec4(0.17f, 0.36f, 0.46f, 1.0f);
    c[ImGuiCol_DockingPreview] = ImVec4(0.20f, 0.60f, 0.78f, 0.45f);
    s.ScaleAllSizes(scale);
}

void loadFont(ImGuiIO& io, float size) {
    // Police système lisible (accents, symboles) ; à défaut, la police intégrée d'ImGui.
    const char* candidates[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
    };
    for (const char* path : candidates) {
        if (std::filesystem::exists(path) && io.Fonts->AddFontFromFileTTF(path, size)) return;
    }
}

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
    std::string projectStatus_;
    // console Lua (V5) : le script pilote la simulation active, ses variables restent d'une exécution à l'autre
    class AppTarget;
    std::unique_ptr<ScriptTarget> scriptTarget_;
    std::unique_ptr<LuaHost> lua_;
    char scriptBuf_[8192] = "-- Exemple : un circuit RLC, par le texte\nsim.select(24)\nsim.set('R', 50)\nsim.run(300)\nprint('f0 =', sim.get('f0'), ' Q =', sim.get('Q'))\n";
    std::string scriptOut_;
    bool showConsole_ = true;
    void drawConsole();
    bool pointerCaptured_ = false;          // un module garde la souris (glisser une particule)
    bool captureMode_ = false;
    bool captureFailed_ = false;
    bool showEditor_ = true;                // panneaux « Détails » et « Tracés »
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
    loadFont(io, 17.0f * uiScale_);
    applyTheme(uiScale_);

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
    ImGui::Begin("Console");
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
    if (!reg) { projectStatus_ = "Cette simulation n'a pas encore de registre : rien à enregistrer."; return; }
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
    if (!f) { projectStatus_ = "Impossible d'écrire " + path; return; }
    f << projectToJson(p);
    projectStatus_ = "Enregistré : " + path;
}

void App::openProject(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) { projectStatus_ = "Introuvable : " + path; return; }
    std::stringstream buffer;
    buffer << in.rdbuf();
    Project p;
    std::string err;
    if (!parseProject(buffer.str(), p, err)) { projectStatus_ = "Projet invalide : " + err; return; }
    activate(p.sim - 1);
    if (p.level) level_ = static_cast<Level>(p.level - 1);
    Registry* reg = modules_[active_]->registry();
    if (!reg) { projectStatus_ = "Cette simulation n'a pas encore de registre."; return; }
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
    projectStatus_ = unknown.empty() ? "Ouvert : " + path : "Ouvert, paramètre inconnu : " + unknown[0];
}

// --------------------------------- UI ----------------------------------

void App::drawMenuBar() {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("Fichier")) {
        if (ImGui::MenuItem("Enregistrer le projet (projet.json)")) saveProject("projet.json");
        if (ImGui::MenuItem("Ouvrir projet.json")) openProject("projet.json");
        if (!projectStatus_.empty()) ImGui::TextDisabled("%s", projectStatus_.c_str());
        ImGui::Separator();
        if (ImGui::MenuItem("Quitter")) glfwSetWindowShouldClose(window_, GLFW_TRUE);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Simulation")) {
        const char* section = nullptr;
        for (int i = 0; i < static_cast<int>(modules_.size()); ++i) {
            if (!section || std::strcmp(section, modules_[i]->domain()) != 0) {  // nouvelle section du menu
                section = modules_[i]->domain();
                ImGui::TextDisabled("%s", section);
            }
            if (ImGui::MenuItem(modules_[i]->title(), nullptr, i == active_) && i != active_) activate(i);
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Fenêtre")) {
        ImGui::MenuItem("Détails et Tracés (éditeur)", nullptr, &showEditor_);
        ImGui::MenuItem("Console (script Lua)", nullptr, &showConsole_);
        if (ImGui::MenuItem("Réinitialiser la disposition")) resetLayout_ = true;
        ImGui::EndMenu();
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Niveau");
    ImGui::SetNextItemWidth(250.0f * uiScale_);
    const int idx = static_cast<int>(level_);
    if (ImGui::BeginCombo("##niveau", levelName(level_))) {
        for (int i = 0; i < kLevelCount; ++i) {
            const Level l = static_cast<Level>(i);
            if (ImGui::Selectable(levelName(l), i == idx)) level_ = l;
        }
        ImGui::EndCombo();
    }
    ImGui::EndMainMenuBar();
}

void App::buildDefaultLayout(ImGuiID dockId, const ImGuiViewport* viewport) {
    ImGui::DockBuilderRemoveNode(dockId);
    ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace | ImGuiDockNodeFlags_PassthruCentralNode);
    ImGui::DockBuilderSetNodeSize(dockId, viewport->Size);

    ImGuiID rest = dockId;
    const ImGuiID left = ImGui::DockBuilderSplitNode(rest, ImGuiDir_Left, 0.27f, nullptr, &rest);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(rest, ImGuiDir_Down, 0.34f, nullptr, &rest);
    const ImGuiID right = ImGui::DockBuilderSplitNode(rest, ImGuiDir_Right, 0.34f, nullptr, &rest);

    ImGui::DockBuilderDockWindow("Simulation", left);
    ImGui::DockBuilderDockWindow("Détails", left);
    ImGui::DockBuilderDockWindow("Explication", left);
    ImGui::DockBuilderDockWindow("Graphes", bottom);
    ImGui::DockBuilderDockWindow("Analyse", bottom);
    ImGui::DockBuilderDockWindow("Tracés", bottom);
    ImGui::DockBuilderDockWindow("Console", bottom);
    ImGui::DockBuilderDockWindow("Invariants", right);
    ImGui::DockBuilderFinish(dockId);
}

void App::buildUi() {
    drawMenuBar();

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const ImGuiID dockId = ImGui::DockSpaceOverViewport(0, vp, ImGuiDockNodeFlags_PassthruCentralNode);
    if (resetLayout_) {
        buildDefaultLayout(dockId, vp);
        resetLayout_ = false;
    }

    // L'application ouvre les fenêtres, le module actif les remplit.
    SimulationModule& sim = *modules_[active_];
    const UiContext ctx{level_, uiScale_};

    ImGui::Begin("Simulation");
    sim.drawControls(ctx);
    ImGui::End();

    ImGui::Begin("Explication");
    ImGui::TextColored(ImVec4(0.45f, 0.80f, 0.95f, 1.0f), "%s", sim.title());
    ImGui::TextDisabled("Niveau %s", levelName(level_));
    ImGui::Separator();
    ImGui::TextWrapped("%s", sim.explanation(level_));
    ImGui::End();

    ImGui::Begin("Invariants");
    sim.drawInvariants(ctx);
    ImGui::End();

    ImGui::Begin("Graphes");
    sim.drawGraphs(ctx);
    ImGui::End();

    // Panneaux générés depuis le registre de grandeurs (modules migrés seulement).
    if (showEditor_) {
        if (Registry* reg = sim.registry()) {
            ImGui::Begin("Détails");
            if (drawDetailsPanel(*reg, level_)) sim.reset();
            ImGui::End();
            ImGui::Begin("Tracés");
            drawPlotPanel(*reg, plotStates_[active_]);
            ImGui::End();
        }
    }

    sim.drawExtraWindows(ctx);
    if (showConsole_) drawConsole();

    if (sim.hasAnalysis(ctx)) {
        ImGui::Begin("Analyse");
        sim.drawAnalysis(ctx);
        ImGui::End();
    }

    // Zone laissée libre au centre par les panneaux : c'est là que se dessine la 3D.
    const ImGuiIO& io = ImGui::GetIO();
    ImVec2 pos = vp->Pos, size = vp->Size;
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
    captureMode_ = !options.capturePath.empty();
    if (!initWindow(!options.smokeTest && !options.gpuTest && !captureMode_, captureMode_ ? options.captureWidth : 0, captureMode_ ? options.captureHeight : 0)) {
        shutdown();
        return 1;
    }
    if (options.gpuTest) {  // pas d'interface : seulement le contexte OpenGL, pour le calcul GPU
        const int code = runGpuTest(PHYSICSLAB_SHADER_DIR, options.gpuMaxN);
        shutdown();
        return code;
    }
    level_ = static_cast<Level>(options.level - 1);
    initImGui();

    for (int sim = 1; sim <= kModuleCount; ++sim) modules_.push_back(makeModule(sim));
    plotStates_.resize(modules_.size());
    activate(std::clamp(options.simulation - 1, 0, static_cast<int>(modules_.size()) - 1));

    using Clock = std::chrono::steady_clock;
    auto last = Clock::now();
    int frames = 0;

    while (!glfwWindowShouldClose(window_)) {
        glfwPollEvents();

        const auto now = Clock::now();
        const double frameSeconds = std::chrono::duration<double>(now - last).count();
        last = now;

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window_, &fbW, &fbH);
        if (fbW == 0 || fbH == 0) {  // fenêtre réduite
            glfwWaitEventsTimeout(0.1);
            continue;
        }

        modules_[active_]->update(frameSeconds);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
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
        if (captureMode_ && ++frames >= options.captureFrames) {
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
