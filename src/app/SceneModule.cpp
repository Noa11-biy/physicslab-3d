#include "SceneModule.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include <implot.h>

namespace pl {
namespace {

constexpr float kPositive[3] = {1.0f, 0.42f, 0.30f};
constexpr float kNegative[3] = {0.35f, 0.65f, 1.0f};
constexpr float kNeutral[3] = {0.85f, 0.85f, 0.85f};

const float* colorOf(const SceneParticle& p) { return p.charge > 0.0 ? kPositive : p.charge < 0.0 ? kNegative : kNeutral; }

SceneParticle particle(const char* name, double m, double q, double x, double y, double z, double vx, double vy, double vz) {
    SceneParticle p;
    p.name = name;
    p.mass = m;
    p.charge = q;
    p.position[0] = x; p.position[1] = y; p.position[2] = z;
    p.velocity[0] = vx; p.velocity[1] = vy; p.velocity[2] = vz;
    return p;
}

const char* const kPresetNames[] = {"Orbite (étoile et planète)", "Atome (charge + et -)", "Diffusion de Rutherford", "Le « huit » (3 corps)"};

}  // namespace

SceneModule::SceneModule() {
    registerQuantities();
    loadPreset(0);
}

void SceneModule::registerQuantities() {
    registry_.onChange([this] { rebuild(); });
    registry_.number("G", "Lois", "Constante G", "", "", &scene_.G, 0.0, 10.0, Level::College, 3);
    registry_.number("k", "Lois", "Constante de Coulomb k", "", "", &scene_.k, 0.0, 10.0, Level::College, 3);
    registry_.number("softening", "Lois", "Adoucissement ε", "", "", &scene_.softening, 0.0, 0.5, Level::Etudiant, 3);
    registry_.number("dt", "Calcul", "Pas de calcul dt", "", "", &dt_, 1e-4, 0.05, Level::Etudiant, 4, true, true);
    registry_.number("speed", "Calcul", "Vitesse du temps", "", "", &speed_, 0.05, 20.0, Level::Interesse, 2, true, false);
    registry_.choice("gravity", "Lois", "Gravitation (0 non, 1 oui)", 1.0, [this] { return scene_.gravity ? 1.0 : 0.0; },
                     [this](double v) { scene_.gravity = v > 0.5; }, true);
    registry_.choice("coulomb", "Lois", "Coulomb (0 non, 1 oui)", 1.0, [this] { return scene_.coulomb ? 1.0 : 0.0; },
                     [this](double v) { scene_.coulomb = v > 0.5; }, true);
    registry_.choice("solver", "Calcul", "Schéma (0 Verlet, 1 RK4, 2 Euler)", 2.0, [this] { return static_cast<double>(solverIndex_); },
                     [this](double v) { solverIndex_ = static_cast<int>(v); }, true);

    registry_.addScalar({"t", "Temps", "", [this] { return time_; }});
    registry_.addScalar({"count", "Nombre de particules", "", [this] { return static_cast<double>(scene_.particles.size()); }});
    registry_.addScalar({"energy", "Énergie totale", "", [this] { return system_ ? system_->energy(y_) : 0.0; }});
    registry_.addScalar({"drift", "Dérive relative de l'énergie", "", [this] { return system_ ? (system_->energy(y_) - e0_) / std::abs(e0_) : 0.0; }});
    registry_.addScalar({"kinetic", "Énergie cinétique", "", [this] { return system_ ? system_->kineticEnergy(y_) : 0.0; }});
    registry_.addScalar({"potential", "Énergie potentielle", "", [this] { return system_ ? system_->potentialEnergy(y_) : 0.0; }});
    registry_.addScalar({"Lz", "Moment cinétique (z)", "", [this] { return system_ ? system_->angularMomentum(y_).z : 0.0; }});
    registry_.addSeries({"energy_drift", "Dérive relative de l'énergie", "", seriesGetter(&drift_)});
    registry_.addSeries({"kinetic", "Énergie cinétique", "", seriesGetter(&kinetic_)});
    registry_.addSeries({"potential", "Énergie potentielle", "", seriesGetter(&potential_)});
    registry_.addTable({"particles", "État des particules", [this](std::vector<std::string>& n, std::vector<std::vector<double>>& c) {
                            n = {"index", "mass", "charge", "x", "y", "z", "vx", "vy", "vz"};
                            c.assign(n.size(), {});
                            const int count = static_cast<int>(scene_.particles.size());
                            for (int i = 0; i < count && static_cast<int>(y_.size()) == 6 * count; ++i) {
                                const double row[9] = {static_cast<double>(i), scene_.particles[i].mass, scene_.particles[i].charge,
                                                       y_[3 * i], y_[3 * i + 1], y_[3 * i + 2],
                                                       y_[3 * count + 3 * i], y_[3 * count + 3 * i + 1], y_[3 * count + 3 * i + 2]};
                                for (int k = 0; k < 9; ++k) c[k].push_back(row[k]);
                            }
                        }});
}

void SceneModule::loadPreset(int index) {
    scene_.particles.clear();
    scene_.softening = 0.02;
    switch (index) {
        case 0:   // v = sqrt(G M / r) = 1 à r = 1 : orbite circulaire
            scene_.gravity = true; scene_.coulomb = false; scene_.G = 1.0;
            scene_.particles = {particle("étoile", 1.0, 0.0, 0, 0, 0, 0, 0, 0), particle("planète", 1e-3, 0.0, 1, 0, 0, 0, 1.0, 0)};
            dt_ = 0.005;
            break;
        case 1:   // deux charges opposées de masse 1 à d = 1 : v = sqrt(k q² / (m d) * (d/2) / ... ) = 0,7071 chacune
            scene_.gravity = false; scene_.coulomb = true; scene_.k = 1.0;
            scene_.particles = {particle("proton", 1.0, 1.0, -0.5, 0, 0, 0, -std::sqrt(0.5), 0), particle("électron", 1.0, -1.0, 0.5, 0, 0, 0, std::sqrt(0.5), 0)};
            dt_ = 0.005;
            break;
        case 2:
            scene_.gravity = false; scene_.coulomb = true; scene_.k = 1.0;
            scene_.particles = {particle("noyau", 1000.0, 4.0, 0, 0, 0, 0, 0, 0), particle("projectile", 1.0, 1.0, -6.0, 0.8, 0, 2.0, 0, 0)};
            dt_ = 0.002;
            break;
        default:  // Chenciner-Montgomery : x3 = 0, x1 = -x2, v1 = v2 = -v3 / 2
            scene_.gravity = true; scene_.coulomb = false; scene_.G = 1.0; scene_.softening = 0.0;
            scene_.particles = {particle("A", 1.0, 0.0, 0.97000436, -0.24308753, 0, 0.46620369, 0.43236573, 0),
                                particle("B", 1.0, 0.0, -0.97000436, 0.24308753, 0, 0.46620369, 0.43236573, 0),
                                particle("C", 1.0, 0.0, 0, 0, 0, -0.93240737, -0.86473146, 0)};
            dt_ = 0.005;
            break;
    }
    selected_ = 0;
    rebuild();
}

void SceneModule::addParticle(const SceneParticle& base) {
    SceneParticle p = base;
    p.name = "particule " + std::to_string(scene_.particles.size() + 1);
    scene_.particles.push_back(p);
    selected_ = static_cast<int>(scene_.particles.size()) - 1;
    rebuild();
}

void SceneModule::sceneEdited() {
    selected_ = std::clamp(selected_, 0, std::max(0, static_cast<int>(scene_.particles.size()) - 1));
    rebuild();
}

void SceneModule::rebuild() {
    system_ = std::make_unique<SceneSystem>(scene_);
    rhs_ = system_->rhs();
    y_ = system_->initialState();
    switch (solverIndex_) {
        case 1: solver_ = std::make_unique<RK4>(); break;
        case 2: solver_ = std::make_unique<ExplicitEuler>(); break;
        default: solver_ = std::make_unique<VelocityVerlet>(); break;
    }
    time_ = accumulator_ = lastSample_ = 0.0;
    e0_ = system_->energy(y_);
    if (e0_ == 0.0) e0_ = 1.0;
    drift_.clear(); kinetic_.clear(); potential_.clear();
    trails_.assign(scene_.particles.size(), {});
    sample();
}

void SceneModule::reset() { rebuild(); }

void SceneModule::sample() {
    if (!system_ || system_->count() == 0) return;
    const double e = system_->energy(y_);
    drift_.add(time_, (e - e0_) / std::abs(e0_));
    kinetic_.add(time_, system_->kineticEnergy(y_));
    potential_.add(time_, system_->potentialEnergy(y_));
    const int n = system_->count();
    for (int i = 0; i < n && i < static_cast<int>(trails_.size()); ++i) {
        const float* c = colorOf(scene_.particles[i]);
        trails_[i].push_back({static_cast<float>(y_[3 * i]), static_cast<float>(y_[3 * i + 1]), static_cast<float>(y_[3 * i + 2]), 0.5f * c[0], 0.5f * c[1], 0.5f * c[2]});
        if (trails_[i].size() > 1500) trails_[i].erase(trails_[i].begin(), trails_[i].begin() + 150);
    }
}

void SceneModule::update(double frameSeconds) {
    if (!running_ || !system_ || system_->count() == 0) return;
    accumulator_ += std::min(frameSeconds, 0.1) * speed_;
    const double sampleEvery = std::max(dt_, 0.02);
    int guard = 0;
    while (accumulator_ >= dt_ && guard++ < 2000) {
        solver_->step(rhs_, time_, y_, dt_);
        time_ += dt_;
        accumulator_ -= dt_;
        if (time_ - lastSample_ >= sampleEvery - 1e-12) {
            lastSample_ = time_;
            sample();
        }
    }
}

bool SceneModule::viewPointer(const ViewPointer& p) {
    if (!p.camera || scene_.particles.empty()) return false;
    if (p.pressed) {
        // particule la plus proche du pointeur, à moins de 22 pixels
        int best = -1;
        float bestD = 22.0f;
        for (int i = 0; i < static_cast<int>(scene_.particles.size()); ++i) {
            const float w[3] = {static_cast<float>(system_ ? y_[3 * i] : scene_.particles[i].position[0]),
                                static_cast<float>(system_ ? y_[3 * i + 1] : scene_.particles[i].position[1]),
                                static_cast<float>(system_ ? y_[3 * i + 2] : scene_.particles[i].position[2])};
            float nx, ny;
            if (!p.camera->project(p.aspect, w, nx, ny)) continue;
            const float dx = (nx - p.ndcX) * p.pixelsPerNdcY * p.aspect, dy = (ny - p.ndcY) * p.pixelsPerNdcY;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d < bestD) { bestD = d; best = i; }
        }
        if (best < 0) return false;
        selected_ = best;
        drag_ = p.shift ? Drag::Velocity : Drag::Move;
        for (int c = 0; c < 3; ++c) dragPlane_[c] = scene_.particles[best].position[c];
        return true;
    }
    if (drag_ == Drag::None) return false;
    if (p.released || !p.down) { drag_ = Drag::None; return false; }

    // point du rayon du pointeur sur le plan perpendiculaire au regard passant par la particule saisie
    float o[3], d[3], f[3];
    p.camera->ray(p.aspect, p.ndcX, p.ndcY, o, d);
    p.camera->forward(f);
    const double denom = static_cast<double>(d[0]) * f[0] + static_cast<double>(d[1]) * f[1] + static_cast<double>(d[2]) * f[2];
    if (std::abs(denom) < 1e-6) return true;
    const double t = ((dragPlane_[0] - o[0]) * f[0] + (dragPlane_[1] - o[1]) * f[1] + (dragPlane_[2] - o[2]) * f[2]) / denom;
    if (t <= 0.0) return true;
    SceneParticle& s = scene_.particles[selected_];
    for (int c = 0; c < 3; ++c) {
        const double hit = o[c] + t * d[c];
        if (drag_ == Drag::Move) s.position[c] = hit;
        else s.velocity[c] = hit - s.position[c];     // la flèche va de la particule au pointeur : 1 unité d'écran = 1 unité de vitesse
    }
    rebuild();
    return true;
}

void SceneModule::frameCamera(Camera& camera) const {
    camera.target[0] = camera.target[1] = camera.target[2] = 0.0f;
    camera.distance = 6.0f;
    camera.yaw = 0.4f;
    camera.pitch = 0.5f;
}

const char* SceneModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Ici tu construis ta propre expérience. Clique sur une bille dans la vue 3D et glisse-la ; avec Maj enfoncée, tu tires la flèche de sa vitesse. Chaque bille est une particule : plus elle est lourde, plus elle attire les autres ; une charge positive (rouge) et une charge négative (bleue) "
                   "s'attirent, deux charges de même couleur se repoussent. Ajoute des billes, change leur poids, leur charge et leur vitesse, puis regarde ce qui arrive. "
                   "Les boutons de départ montrent une planète qui tourne autour d'une étoile, un atome, un projectile qui rebondit sur un noyau et trois corps qui se poursuivent en forme de huit.";
        case Level::Interesse:
            return "Deux forces agissent entre les particules : la gravitation, qui attire toujours, proportionnelle aux masses ; et la force de Coulomb, qui attire ou repousse selon le signe des charges. "
                   "Les deux ont la même forme : elles diminuent comme le carré de la distance. Tu peux les activer séparément. Pour une planète il suffit de la gravitation, pour un atome de Coulomb. "
                   "Essaie de lancer la planète plus vite : l'orbite devient une ellipse, puis la planète s'échappe.";
        case Level::College:
            return "Gravitation : F = G m1 m2 / d². Coulomb : F = k q1 q2 / d² (répulsive si q1 q2 > 0). Les unités sont normalisées (G = k = 1) pour que les nombres restent simples. "
                   "Une orbite circulaire de rayon r autour d'une masse M demande la vitesse v = √(G M / r) : avec M = 1 et r = 1, v = 1. "
                   "Le logiciel affiche l'énergie totale et sa dérive : une simulation correcte la conserve.";
        case Level::Lycee:
            return "Accélération de la particule i : a_i = Σ_j G m_j (r_j − r_i)/|r_j − r_i|³ + (q_i / m_i) Σ_j k q_j (r_i − r_j)/|r_i − r_j|³. L'énergie E = Σ ½ m v² − Σ_{i<j} G m_i m_j / d_ij + Σ_{i<j} k q_i q_j / d_ij, "
                   "l'impulsion Σ m v et le moment cinétique Σ m r × v sont conservés. Deux charges opposées liées sont un problème de Kepler avec G M → k |q1 q2| / μ (μ : masse réduite).";
        case Level::Etudiant:
            return "Le calcul est l'intégration de dy/dt = f(y) avec y = [positions | vitesses], par Verlet des vitesses (ordre 2, symplectique), RK4 (ordre 4) ou Euler explicite (ordre 1, l'énergie dérive). "
                   "Le pas dt et l'adoucissement de Plummer ε (qui remplace d² par d² + ε²) sont réglables : un ε trop petit avec un dt trop grand fait diverger une rencontre proche. "
                   "L'interaction est un calcul direct O(N²) à double précision.";
        case Level::Chercheur:
            return "Le système est un N-corps hamiltonien à potentiel mixte U = −G Σ m_i m_j / d_ε + k Σ q_i q_j / d_ε. Verlet conserve un hamiltonien modifié H̃ = H + O(dt²) : la dérive d'énergie reste bornée, sans croissance séculaire, "
                   "tant que le pas résout la rencontre la plus proche (pas adaptatif absent ici : une collision serrée demande un dt plus petit ou un ε plus grand). "
                   "Les cas de référence sont dans les modules M4b (huit, période 6,3259) et E2b (Bohr, Rutherford). Les scènes s'enregistrent en JSON (menu Fichier) et se rejouent sans fenêtre (--run).";
    }
    return "";
}

void SceneModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool interesse = atLeast(level, Level::Interesse);
    bool edited = false;

    ImGui::SeparatorText("Préréglages");
    for (int i = 0; i < 4; ++i) {
        if (i % 2) ImGui::SameLine();
        if (ImGui::Button(kPresetNames[i])) loadPreset(i);
    }

    ImGui::SeparatorText("Scène");
    if (ImGui::Button("Ajouter")) addParticle(particle("", 1.0, 0.0, 0.5, 0.5, 0.0, 0.0, 0.0, 0.0));
    ImGui::SameLine();
    if (ImGui::Button("Dupliquer") && !scene_.particles.empty()) addParticle(scene_.particles[selected_]);
    ImGui::SameLine();
    if (ImGui::Button("Supprimer") && !scene_.particles.empty()) {
        scene_.particles.erase(scene_.particles.begin() + selected_);
        selected_ = std::clamp(selected_, 0, std::max(0, static_cast<int>(scene_.particles.size()) - 1));
        edited = true;
    }
    if (ImGui::BeginChild("##liste", ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() * 6.5f), ImGuiChildFlags_Borders)) {
        for (int i = 0; i < static_cast<int>(scene_.particles.size()); ++i) {
            const SceneParticle& p = scene_.particles[i];
            ImGui::PushStyleColor(ImGuiCol_Text, toImVec4(colorOf(p)));
            const std::string label = strf("%d  %s   m = %.3g   q = %+.3g###p%d", i + 1, p.name.c_str(), p.mass, p.charge, i);
            if (ImGui::Selectable(label.c_str(), i == selected_)) selected_ = i;
            ImGui::PopStyleColor();
        }
    }
    ImGui::EndChild();

    if (!scene_.particles.empty() && interesse) {
        SceneParticle& p = scene_.particles[selected_];
        ImGui::SeparatorText("Particule sélectionnée");
        char name[64];
        std::snprintf(name, sizeof name, "%s", p.name.c_str());
        if (ImGui::InputText("Nom", name, sizeof name)) p.name = name;
        edited |= ImGui::DragScalar("Masse", ImGuiDataType_Double, &p.mass, 0.01f, nullptr, nullptr, "%.4g");
        p.mass = std::max(p.mass, 1e-9);
        edited |= ImGui::DragScalar("Charge", ImGuiDataType_Double, &p.charge, 0.01f, nullptr, nullptr, "%+.4g");
        edited |= ImGui::DragScalarN("Position", ImGuiDataType_Double, p.position, 3, 0.01f, nullptr, nullptr, "%.3f");
        edited |= ImGui::DragScalarN("Vitesse", ImGuiDataType_Double, p.velocity, 3, 0.01f, nullptr, nullptr, "%.3f");
    }

    if (atLeast(level, Level::College)) {
        ImGui::SeparatorText("Lois");
        edited |= ImGui::Checkbox("Gravitation", &scene_.gravity);
        ImGui::SameLine();
        edited |= ImGui::Checkbox("Coulomb", &scene_.coulomb);
        pushSliderWidth();
        edited |= drawParams(registry_, level, "Lois");
        if (atLeast(level, Level::Etudiant)) {
            ImGui::SeparatorText("Calcul");
            static const char* kSolvers[] = {"Verlet (ordre 2)", "RK4 (ordre 4)", "Euler explicite (ordre 1)"};
            edited |= ImGui::Combo("Schéma", &solverIndex_, kSolvers, 3);
            edited |= drawParams(registry_, level, "Calcul") ;
        }
        popSliderWidth();
    }
    if (edited) rebuild();

    ImGui::SeparatorText("Temps");
    if (ImGui::Button(running_ ? "Pause" : "Lecture")) running_ = !running_;
    ImGui::SameLine();
    if (ImGui::Button("Recommencer")) rebuild();
    if (interesse) {
        pushSliderWidth();
        sliderD("Vitesse du temps", &speed_, 0.05, 20.0, "x%.2f", ImGuiSliderFlags_Logarithmic);
        popSliderWidth();
    }
}

void SceneModule::drawInvariants(const UiContext& ctx) {
    if (!system_ || system_->count() == 0) {
        wrapped("La scène est vide : ajoute une particule.");
        return;
    }
    ImGui::Text("t = %.3f   (%d particules)", time_, system_->count());
    if (!atLeast(ctx.level, Level::College)) {
        wrapped("Si la simulation est bonne, l'énergie totale reste la même au cours du temps.");
        return;
    }
    const double e = system_->energy(y_);
    ImGui::Text("Énergie totale = %.6g", e);
    ImGui::Text("Dérive relative = %+.2e", (e - e0_) / std::abs(e0_));
    if (atLeast(ctx.level, Level::Lycee)) {
        const Vec3 p = system_->momentum(y_), l = system_->angularMomentum(y_);
        ImGui::Text("Impulsion = (%.3g ; %.3g ; %.3g)", p.x, p.y, p.z);
        ImGui::Text("Moment cinétique = (%.3g ; %.3g ; %.3g)", l.x, l.y, l.z);
        ImGui::Text("Cinétique %.4g   Potentielle %.4g", system_->kineticEnergy(y_), system_->potentialEnergy(y_));
    }
}

void SceneModule::drawGraphs(const UiContext& ctx) {
    if (!atLeast(ctx.level, Level::College)) {
        wrapped("Les courbes d'énergie apparaissent à partir du niveau Collège.");
        return;
    }
    if (ImPlot::BeginSubplots("##graphes", 1, 2, ImVec2(-1.0f, -1.0f))) {
        if (ImPlot::BeginPlot("Énergies")) {
            ImPlot::SetupAxes("t", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            if (kinetic_.size() > 0) ImPlot::PlotLine("cinétique", kinetic_.x.data(), kinetic_.y.data(), kinetic_.size(), lineSpec(kPositive, kinetic_.offset));
            if (potential_.size() > 0) ImPlot::PlotLine("potentielle", potential_.x.data(), potential_.y.data(), potential_.size(), lineSpec(kNegative, potential_.offset));
            ImPlot::EndPlot();
        }
        if (ImPlot::BeginPlot("Dérive relative de l'énergie")) {
            ImPlot::SetupAxes("t", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            if (drift_.size() > 0) ImPlot::PlotLine("(E - E0) / |E0|", drift_.x.data(), drift_.y.data(), drift_.size(), lineSpec(kNeutral, drift_.offset));
            ImPlot::EndPlot();
        }
        ImPlot::EndSubplots();
    }
}

void SceneModule::drawScene(Renderer& renderer, const UiContext&) {
    // repère
    const float axis[3] = {0.28f, 0.28f, 0.33f};
    std::vector<Vertex> cross = {{-3, 0, 0, axis[0], axis[1], axis[2]}, {3, 0, 0, axis[0], axis[1], axis[2]},
                                 {0, -3, 0, axis[0], axis[1], axis[2]}, {0, 3, 0, axis[0], axis[1], axis[2]},
                                 {0, 0, -3, axis[0], axis[1], axis[2]}, {0, 0, 3, axis[0], axis[1], axis[2]}};
    renderer.draw(Primitive::Lines, cross);
    if (!system_) return;
    const int n = system_->count();
    for (int i = 0; i < n && i < static_cast<int>(trails_.size()); ++i)
        if (trails_[i].size() > 1) renderer.draw(Primitive::LineStrip, trails_[i]);
    // flèches de vitesse (scène de départ) : la particule sélectionnée en blanc
    std::vector<Vertex> arrows;
    for (int i = 0; i < n; ++i) {
        const SceneParticle& q = scene_.particles[i];
        const float g = i == selected_ ? 1.0f : 0.45f;
        const float vlen = static_cast<float>(std::sqrt(q.velocity[0] * q.velocity[0] + q.velocity[1] * q.velocity[1] + q.velocity[2] * q.velocity[2]));
        if (vlen < 1e-9f) continue;
        arrows.push_back({static_cast<float>(q.position[0]), static_cast<float>(q.position[1]), static_cast<float>(q.position[2]), g, g, g});
        arrows.push_back({static_cast<float>(q.position[0] + q.velocity[0]), static_cast<float>(q.position[1] + q.velocity[1]),
                          static_cast<float>(q.position[2] + q.velocity[2]), g, g, g});
    }
    if (!arrows.empty() && time_ < 1e-12) renderer.draw(Primitive::Lines, arrows);   // seulement avant le départ : après, elles ne décrivent plus l'état
    for (int i = 0; i < n; ++i) {
        const SceneParticle& p = scene_.particles[i];
        const float* c = colorOf(p);
        const float size = std::clamp(6.0f + 3.0f * std::cbrt(static_cast<float>(p.mass)), 6.0f, 24.0f);
        const Vertex v{static_cast<float>(y_[3 * i]), static_cast<float>(y_[3 * i + 1]), static_cast<float>(y_[3 * i + 2]), c[0], c[1], c[2]};
        if (i == selected_) renderer.draw(Primitive::Points, {Vertex{v.x, v.y, v.z, 1.0f, 1.0f, 1.0f}}, size + 8.0f);
        renderer.draw(Primitive::Points, {v}, size);
    }
}

}  // namespace pl
