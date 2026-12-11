#include "BlockDiagramModule.hpp"

#include "IconsLucide.hpp"

#include <algorithm>
#include <cmath>

#include <implot.h>

namespace pl {
namespace {

constexpr float kBlockW = 124.0f, kHeader = 30.0f, kRow = 18.0f, kPortR = 5.0f;

float blockHeight(const Block& b) { return kHeader + kRow * static_cast<float>(std::max(1, blockTypeInfo(b.type).inputs)) + 4.0f; }

ImVec2 inputPort(const Block& b, int p, ImVec2 origin) { return {origin.x + b.x, origin.y + b.y + kHeader + kRow * (static_cast<float>(p) + 0.5f)}; }
ImVec2 outputPort(const Block& b, ImVec2 origin) { return {origin.x + b.x + kBlockW, origin.y + b.y + blockHeight(b) * 0.5f}; }

ImU32 blockColor(BlockType t) {
    switch (t) {
        case BlockType::Constant: case BlockType::Step: case BlockType::Sine: return IM_COL32(120, 90, 30, 255);        // sources
        case BlockType::Integrator: return IM_COL32(40, 90, 130, 255);
        case BlockType::Scope: return IM_COL32(50, 110, 70, 255);
        case BlockType::Saturation: return IM_COL32(120, 50, 70, 255);
        default: return IM_COL32(60, 60, 85, 255);
    }
}

float dist(ImVec2 a, ImVec2 b) { return std::hypot(a.x - b.x, a.y - b.y); }

const char* const kPresetNames[] = {"Ressort forcé", "Circuit RLC", "Régulation"};

// x'' = (F - c x' - k x) / m ; rapport de noms : source, vitesse, position.
void buildSecondOrder(BlockDiagram& d, const char* source, const char* velocity, const char* position, const char* gInv, const char* gc, const char* gk,
                      double invM, double c, double k, double x0, double amp, double omega) {
    const int f = d.add(BlockType::Sine, source, 20, 30).id;
    const int sum = d.add(BlockType::Sum, "somme", 190, 30).id;
    const int im = d.add(BlockType::Gain, gInv, 360, 30).id;
    const int v = d.add(BlockType::Integrator, velocity, 520, 30).id;
    const int x = d.add(BlockType::Integrator, position, 680, 30).id;
    const int cc = d.add(BlockType::Gain, gc, 520, 190).id;
    const int kk = d.add(BlockType::Gain, gk, 680, 190).id;
    const int sc = d.add(BlockType::Scope, position, 840, 30).id;
    d.find(f)->p[0] = amp; d.find(f)->p[1] = omega;
    d.find(sum)->p[0] = 1; d.find(sum)->p[1] = -1; d.find(sum)->p[2] = -1;
    d.find(im)->p[0] = invM; d.find(cc)->p[0] = c; d.find(kk)->p[0] = k; d.find(x)->p[0] = x0;
    d.connect(f, sum, 0); d.connect(cc, sum, 1); d.connect(kk, sum, 2);
    d.connect(sum, im, 0); d.connect(im, v, 0); d.connect(v, x, 0);
    d.connect(v, cc, 0); d.connect(x, kk, 0); d.connect(x, sc, 0);
}

}  // namespace

BlockDiagramModule::BlockDiagramModule() {
    registry_.onChange([this] { rebuildSim(); });
    loadPreset(0);
}

void BlockDiagramModule::loadPreset(int index) {
    diagram_ = BlockDiagram{};
    switch (index) {
        case 0: buildSecondOrder(diagram_, "force F", "vitesse v", "position x", "1/m", "frottement c", "raideur k", 1.0, 0.4, 4.0, 0.0, 1.0, 2.0); break;
        case 1: buildSecondOrder(diagram_, "tension U", "courant i", "charge q", "1/L", "résistance R", "1/C", 1.0, 0.2, 1.0, 0.0, 1.0, 1.0); break;
        default: {
            BlockDiagram& d = diagram_;
            const int r = d.add(BlockType::Step, "consigne", 20, 30).id;
            const int e = d.add(BlockType::Sum, "erreur", 180, 30).id;
            const int kp = d.add(BlockType::Gain, "Kp", 340, 30).id;
            const int sat = d.add(BlockType::Saturation, "actionneur", 500, 30).id;
            const int s2 = d.add(BlockType::Sum, "bilan", 660, 30).id;
            const int it = d.add(BlockType::Gain, "1/τ", 820, 30).id;
            const int y = d.add(BlockType::Integrator, "température", 980, 30).id;
            const int sy = d.add(BlockType::Scope, "température", 1140, 30).id;
            const int su = d.add(BlockType::Scope, "commande", 500, 190).id;
            d.find(r)->p[0] = 1.0; d.find(r)->p[1] = 1.0;
            d.find(kp)->p[0] = 8.0; d.find(sat)->p[0] = -0.6; d.find(sat)->p[1] = 0.6; d.find(it)->p[0] = 1.0;
            d.connect(r, e, 0); d.connect(y, e, 1); d.connect(e, kp, 0); d.connect(kp, sat, 0); d.connect(sat, s2, 0); d.connect(y, s2, 1);
            d.connect(s2, it, 0); d.connect(it, y, 0); d.connect(y, sy, 0); d.connect(sat, su, 0);
            break;
        }
    }
    dt_ = 0.005;
    selected_ = 0;
    structural();
}

void BlockDiagramModule::diagramEdited() {
    selected_ = diagram_.find(selected_) ? selected_ : 0;
    structural();
}

void BlockDiagramModule::structural() {
    registerQuantities();
    rebuildSim();
}

void BlockDiagramModule::registerQuantities() {
    registry_.clear();
    registry_.number("dt", "Calcul", "Pas de calcul dt", "", "s", &dt_, 1e-5, 0.05, Level::Interesse, 5, true, true);
    registry_.number("speed", "Calcul", "Vitesse du temps", "", "", &speed_, 0.05, 50.0, Level::Interesse, 2, true, false);
    registry_.addScalar({"t", "Temps", "s", [this] { return sim_ ? sim_->time() : 0.0; }});
    registry_.addScalar({"blocks", "Nombre de blocs", "", [this] { return static_cast<double>(diagram_.blocks.size()); }});
    for (Block& b : diagram_.blocks) {
        const BlockTypeInfo& info = blockTypeInfo(b.type);
        for (int k = 0; k < info.params; ++k)
            registry_.number("b" + std::to_string(b.id) + "_p" + std::to_string(k), "Blocs", b.name + " : " + info.paramNames[k], "", "", &b.p[k], -1e6, 1e6, Level::Vulgarisation, 4, false, true);
        const int id = b.id;
        registry_.addScalar({"out_b" + std::to_string(b.id), "Sortie de « " + b.name + " »", "", [this, id] { return sim_ ? sim_->output(id) : 0.0; }});
    }
    for (ScopeTrace& s : scopes_) {
        const Block* b = diagram_.find(s.blockId);
        registry_.addSeries({"scope_b" + std::to_string(s.blockId), "Oscilloscope « " + (b ? b->name : std::string("?")) + " »", "", seriesGetter(&s.series)});
    }
}

void BlockDiagramModule::rebuildSim() {
    sim_ = std::make_unique<BlockSim>(diagram_);
    accumulator_ = lastSample_ = 0.0;
    // une trace par oscilloscope ; elles sont recréées à chaque reconstruction, donc le registre doit repointer
    scopes_.clear();
    for (const Block& b : diagram_.blocks)
        if (b.type == BlockType::Scope) scopes_.push_back({b.id, {}});
    registry_.clear();
    registerQuantities();
    sample();
}

void BlockDiagramModule::reset() { rebuildSim(); }

void BlockDiagramModule::sample() {
    if (!sim_ || !sim_->ok()) return;
    for (ScopeTrace& s : scopes_) s.series.add(sim_->time(), sim_->output(s.blockId));
}

void BlockDiagramModule::update(double frameSeconds) {
    if (!running_ || !sim_ || !sim_->ok()) return;
    accumulator_ += std::min(frameSeconds, 0.1) * speed_;
    const double every = dt_ * 4.0;
    int guard = 0;
    while (accumulator_ >= dt_ && guard++ < 4000) {
        sim_->step(dt_);
        accumulator_ -= dt_;
        if (sim_->time() - lastSample_ >= every - 1e-12) {
            lastSample_ = sim_->time();
            sample();
        }
    }
}

void BlockDiagramModule::frameCamera(Camera& camera) const {
    camera.target[0] = camera.target[1] = camera.target[2] = 0.0f;
    camera.distance = 6.0f;
}

void BlockDiagramModule::drawScene(Renderer&, const UiContext&) {}

const char* BlockDiagramModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Ici on dessine une expérience avec des boîtes. Chaque boîte fait une petite chose : produire un signal, le multiplier, additionner deux signaux, ou cumuler ce qu'elle reçoit au fil du temps. "
                   "On relie les boîtes avec des fils : tire un fil depuis le rond de droite d'une boîte jusqu'au rond de gauche d'une autre. L'écran vert (oscilloscope) montre la courbe. "
                   "Les trois exemples sont un ressort, un circuit électrique et un thermostat : trois histoires différentes, la même mécanique de boîtes.";
        case Level::Interesse:
            return "Un diagramme de blocs décrit un système par ce qui entre et ce qui sort de chaque boîte. L'intégrateur est la boîte clé : il garde en mémoire ce qui s'est passé avant, comme un niveau d'eau qui monte. "
                   "Un ressort, c'est un intégrateur qui transforme l'accélération en vitesse, puis un second qui transforme la vitesse en position, et des fils qui ramènent la position et la vitesse vers l'entrée : c'est de la rétroaction.";
        case Level::College:
            return "Le ressort amorti forcé s'écrit m x'' = F − c x' − k x. Dans le diagramme : la somme F − c v − k x, un gain 1/m qui donne l'accélération, deux intégrateurs qui donnent v puis x. "
                   "Le circuit RLC série a exactement la même forme (L q'' = U − R q' − q/C) : la masse devient L, le frottement R, la raideur 1/C. Change les gains et regarde la courbe.";
        case Level::Lycee:
            return "Chaque bloc est une relation entrée-sortie : gain y = k u, somme y = Σ s_i u_i, produit y = u1 u2, intégrateur y(t) = y0 + ∫ u dt, saturation y = borné(u). "
                   "À la résonance du ressort sans frottement fort, l'amplitude vaut F0 / (c ω0) : avec c = 0,4 et ω0 = 2, on lit 1,25 sur l'oscilloscope. "
                   "Dans la régulation, le correcteur proportionnel Kp pousse l'erreur vers 0 mais l'actionneur sature : la montée est limitée par la saturation, pas par Kp.";
        case Level::Etudiant:
            return "Le logiciel met le diagramme sous forme d'un système d'EDO : l'état est le vecteur des sorties des intégrateurs, et les autres blocs sont évalués dans un ordre topologique à chaque évaluation de la dérivée. "
                   "On intègre par RK4 à pas fixe (ordre 4). Une boucle sans intégrateur (boucle algébrique) n'a pas d'ordre de calcul : elle est refusée avec un message. "
                   "La solution du ressort libre est comparée à l'exacte dans les tests : écart de l'ordre de 1e-12 à dt = 1e-3.";
        case Level::Chercheur:
            return "La compilation est un tri topologique du graphe privé des arêtes sortant des intégrateurs ; l'absence de composante fortement connexe sans intégrateur garantit l'existence de l'ordre. "
                   "Les non-linéarités (saturation, produit) rendent f non lisse ou non linéaire : RK4 à pas fixe perd son ordre sur les points anguleux et il n'y a pas de détection d'événement ici. "
                   "Les diagrammes s'enregistrent dans le projet JSON (champ diagram) et se rejouent sans fenêtre (--run).";
    }
    return "";
}

bool BlockDiagramModule::hasOutliner() const { return true; }

void BlockDiagramModule::drawOutliner(const UiContext&) {
    if (ImGui::BeginCombo("##ajout", ICON_LC_PLUS " Ajouter un bloc")) {
        for (int t = 0; t < static_cast<int>(BlockType::Count); ++t) {
            const BlockTypeInfo& info = blockTypeInfo(static_cast<BlockType>(t));
            if (ImGui::Selectable(info.label)) {
                const int n = static_cast<int>(diagram_.blocks.size());
                selected_ = diagram_.add(static_cast<BlockType>(t), info.label, 40.0f + 24.0f * static_cast<float>(n % 8), 260.0f + 18.0f * static_cast<float>(n % 8)).id;
                structural();
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::Button(ICON_LC_TRASH " Supprimer") && diagram_.find(selected_)) {
        diagram_.remove(selected_);
        selected_ = 0;
        structural();
    }
    if (diagram_.blocks.empty()) ImGui::TextDisabled("Aucun bloc : ajoute-en un.");
    for (const Block& b : diagram_.blocks) {
        const std::string label = strf("%s   (%s)###b%d", b.name.c_str(), blockTypeInfo(b.type).label, b.id);
        if (ImGui::Selectable(label.c_str(), b.id == selected_)) selected_ = b.id;
    }
}

void BlockDiagramModule::drawControls(const UiContext& ctx) {
    ImGui::SeparatorText("Préréglages");
    for (int i = 0; i < 3; ++i) {
        if (i && ImGui::GetContentRegionAvail().x > ImGui::CalcTextSize(kPresetNames[i]).x + 3.0f * ImGui::GetStyle().FramePadding.x + ImGui::GetStyle().ItemSpacing.x) ImGui::SameLine();
        if (ImGui::Button(kPresetNames[i])) loadPreset(i);
    }

    if (Block* b = diagram_.find(selected_)) {
        const BlockTypeInfo& info = blockTypeInfo(b->type);
        ImGui::TextDisabled("%s", info.label);
        char name[64];
        std::snprintf(name, sizeof name, "%s", b->name.c_str());
        if (ImGui::InputText("Nom", name, sizeof name)) { b->name = name; registerQuantities(); }
        bool edited = false;
        for (int k = 0; k < info.params; ++k) edited |= ImGui::DragScalar(info.paramNames[k], ImGuiDataType_Double, &b->p[k], 0.01f, nullptr, nullptr, "%.4g");
        if (edited) rebuildSim();
    } else {
        ImGui::TextDisabled("Clique sur un bloc du diagramme pour le régler.");
    }

    ImGui::SeparatorText("Calcul");
    pushSliderWidth();
    if (drawParams(registry_, ctx.level, "Calcul")) rebuildSim();
    popSliderWidth();

    if (sim_ && !sim_->ok()) ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.35f, 1.0f), "%s", sim_->error().c_str());
    else if (sim_) for (const std::string& w : sim_->warnings()) ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "%s", w.c_str());
}

void BlockDiagramModule::drawInvariants(const UiContext&) {
    if (!sim_) return;
    ImGui::Text("t = %.4f s   (%d blocs, %d états)", sim_->time(), static_cast<int>(diagram_.blocks.size()), sim_->stateCount());
    if (!sim_->ok()) return;
    for (const Block& b : diagram_.blocks)
        if (b.type == BlockType::Scope || b.type == BlockType::Integrator) ImGui::Text("%s = %.5g", b.name.c_str(), sim_->output(b.id));
    wrapped("Tire un fil depuis le rond de droite d'un bloc jusqu'au rond d'une entrée. Clic droit sur une entrée : retire son fil. Suppr : supprime le bloc sélectionné. Molette ou clic milieu : déplacer la vue.", true);
}

void BlockDiagramModule::drawGraphs(const UiContext&) {
    if (scopes_.empty()) {
        wrapped("Ajoute un bloc « Oscilloscope » et branche-le pour voir une courbe.");
        return;
    }
    if (ImPlot::BeginPlot("Oscilloscopes", ImVec2(-1.0f, -1.0f))) {
        ImPlot::SetupAxes("t (s)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
        for (const ScopeTrace& s : scopes_) {
            const Block* b = diagram_.find(s.blockId);
            if (s.series.size() > 0) ImPlot::PlotLine(b ? b->name.c_str() : "?", s.series.x.data(), s.series.y.data(), s.series.size(), ImPlotSpec(ImPlotProp_Offset, s.series.offset));
        }
        ImPlot::EndPlot();
    }
}

void BlockDiagramModule::drawExtraWindows(const UiContext&) {
    ImGui::SetNextWindowSize(ImVec2(900.0f, 480.0f), ImGuiCond_FirstUseEver);   // flottante seulement si l'utilisateur l'a détachée
    if (ImGui::Begin("Diagramme de blocs###BlockDiagram")) drawCanvas();
    ImGui::End();
}

void BlockDiagramModule::drawCanvas() {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImVec2 size = ImGui::GetContentRegionAvail();
    size.x = std::max(size.x, 100.0f);
    size.y = std::max(size.y, 100.0f);
    ImGui::InvisibleButton("##canvas", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
    const bool hovered = ImGui::IsItemHovered();
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec2 origin{p0.x + scroll_.x, p0.y + scroll_.y};
    const ImVec2 mouse = io.MousePos;

    dl->AddRectFilled(p0, ImVec2(p0.x + size.x, p0.y + size.y), IM_COL32(24, 26, 34, 255));
    dl->PushClipRect(p0, ImVec2(p0.x + size.x, p0.y + size.y), true);
    for (float gx = std::fmod(scroll_.x, 40.0f); gx < size.x; gx += 40.0f)
        for (float gy = std::fmod(scroll_.y, 40.0f); gy < size.y; gy += 40.0f) dl->AddCircleFilled(ImVec2(p0.x + gx, p0.y + gy), 1.2f, IM_COL32(70, 72, 90, 255));

    // gestes
    const auto hitBlock = [&]() -> Block* {
        for (auto it = diagram_.blocks.rbegin(); it != diagram_.blocks.rend(); ++it) {
            const ImVec2 a{origin.x + it->x, origin.y + it->y};
            if (mouse.x >= a.x && mouse.x <= a.x + kBlockW && mouse.y >= a.y && mouse.y <= a.y + blockHeight(*it)) return &*it;
        }
        return nullptr;
    };
    const auto hitInput = [&](int& blockId, int& port) {
        for (const Block& b : diagram_.blocks)
            for (int p = 0; p < blockTypeInfo(b.type).inputs; ++p)
                if (dist(mouse, inputPort(b, p, origin)) < 9.0f) { blockId = b.id; port = p; return true; }
        return false;
    };
    const auto hitOutput = [&]() -> const Block* {
        for (const Block& b : diagram_.blocks)
            if (b.type != BlockType::Scope && dist(mouse, outputPort(b, origin)) < 9.0f) return &b;
        return nullptr;
    };

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        int tb = 0, tp = 0;
        if (const Block* out = hitOutput()) connectingFrom_ = out->id;
        else if (hitInput(tb, tp)) {
            // saisir un fil existant : on le détache et on le retire de son entrée
            for (const Wire& w : diagram_.wires)
                if (w.to == tb && w.port == tp) { connectingFrom_ = w.from; diagram_.disconnect(tb, tp); structural(); break; }
        } else if (Block* b = hitBlock()) { selected_ = b->id; dragging_ = b->id; }
        else selected_ = 0;
    }
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        int tb = 0, tp = 0;
        if (hitInput(tb, tp)) { diagram_.disconnect(tb, tp); structural(); }
    }
    if (dragging_ && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        if (Block* b = diagram_.find(dragging_)) { b->x += io.MouseDelta.x; b->y += io.MouseDelta.y; }
    } else dragging_ = 0;
    if (hovered && (ImGui::IsMouseDragging(ImGuiMouseButton_Middle) || io.MouseWheel != 0.0f)) {
        scroll_.x += io.MouseDelta.x * (ImGui::IsMouseDown(ImGuiMouseButton_Middle) ? 1.0f : 0.0f);
        scroll_.y += io.MouseDelta.y * (ImGui::IsMouseDown(ImGuiMouseButton_Middle) ? 1.0f : 0.0f) + io.MouseWheel * 30.0f;
    }
    if (connectingFrom_ && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        int tb = 0, tp = 0;
        if (hitInput(tb, tp) && tb != 0) { diagram_.connect(connectingFrom_, tb, tp); structural(); }
        connectingFrom_ = 0;
    }
    if (ImGui::IsWindowFocused() && selected_ && ImGui::IsKeyPressed(ImGuiKey_Delete)) {
        diagram_.remove(selected_);
        selected_ = 0;
        structural();
    }

    // fils
    for (const Wire& w : diagram_.wires) {
        const Block* a = diagram_.find(w.from);
        const Block* b = diagram_.find(w.to);
        if (!a || !b) continue;
        const ImVec2 s = outputPort(*a, origin), e = inputPort(*b, w.port, origin);
        dl->AddBezierCubic(s, ImVec2(s.x + 60.0f, s.y), ImVec2(e.x - 60.0f, e.y), e, IM_COL32(190, 200, 230, 255), 2.0f);
    }
    if (connectingFrom_) {
        if (const Block* a = diagram_.find(connectingFrom_)) {
            const ImVec2 s = outputPort(*a, origin);
            dl->AddBezierCubic(s, ImVec2(s.x + 60.0f, s.y), ImVec2(mouse.x - 60.0f, mouse.y), mouse, IM_COL32(255, 220, 120, 255), 2.0f);
        }
    }

    // blocs
    for (const Block& b : diagram_.blocks) {
        const BlockTypeInfo& info = blockTypeInfo(b.type);
        const ImVec2 a{origin.x + b.x, origin.y + b.y};
        const ImVec2 z{a.x + kBlockW, a.y + blockHeight(b)};
        dl->AddRectFilled(a, z, blockColor(b.type), 6.0f);
        dl->AddRect(a, z, b.id == selected_ ? IM_COL32(255, 255, 255, 255) : IM_COL32(20, 20, 30, 255), 6.0f, 0, b.id == selected_ ? 2.5f : 1.0f);
        dl->AddText(ImVec2(a.x + 8.0f, a.y + 4.0f), IM_COL32(240, 240, 245, 255), b.name.c_str());
        std::string sub = info.label;
        if (b.type == BlockType::Gain) sub = strf("gain %.4g", b.p[0]);
        else if (b.type == BlockType::Sine) sub = strf("%.3g sin(%.3g t)", b.p[0], b.p[1]);
        else if (b.type == BlockType::Step) sub = strf("échelon %.3g à t=%.3g", b.p[1], b.p[0]);
        else if (b.type == BlockType::Constant) sub = strf("constante %.4g", b.p[0]);
        else if (b.type == BlockType::Integrator) sub = strf("1/s   (x0 = %.3g)", b.p[0]);
        else if (b.type == BlockType::Saturation) sub = strf("[%.3g ; %.3g]", b.p[0], b.p[1]);
        else if (b.type == BlockType::Sum) sub = strf("signes %+.0f %+.0f %+.0f", b.p[0], b.p[1], b.p[2]);
        dl->AddText(ImVec2(a.x + 8.0f, a.y + 17.0f), IM_COL32(190, 195, 215, 255), sub.c_str());
        for (int p = 0; p < info.inputs; ++p) dl->AddCircleFilled(inputPort(b, p, origin), kPortR, IM_COL32(120, 200, 255, 255));
        if (b.type != BlockType::Scope) dl->AddCircleFilled(outputPort(b, origin), kPortR, IM_COL32(255, 190, 90, 255));
    }
    dl->PopClipRect();
}

}  // namespace pl
