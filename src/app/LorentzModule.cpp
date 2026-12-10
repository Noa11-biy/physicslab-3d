#include "LorentzModule.hpp"

#include <algorithm>
#include <cmath>

#include <implot.h>

#include "physicslab/core/Constants.hpp"

namespace pl {
namespace {

using electro::Particle;

constexpr float kEulerColor[3] = {1.0f, 0.55f, 0.15f};
constexpr float kRK4Color[3] = {0.40f, 0.85f, 0.40f};
constexpr float kBorisColor[3] = {0.30f, 0.95f, 0.85f};
constexpr float kFieldBColor[3] = {0.95f, 0.35f, 0.35f};
constexpr float kFieldEColor[3] = {1.0f, 0.85f, 0.25f};
constexpr size_t kMaxTrail = 6000;

const float* methodColor(int m) { return m == 0 ? kEulerColor : m == 1 ? kRK4Color : kBorisColor; }

// Physique (x, y, z) -> scène (x, z, -y) : B (selon z) pointe vers le haut et le repère reste direct.
Vertex sceneVertex(const Vec3& x, const Vec3& centre, double scale, const float* c) {
    const Vec3 d = (x - centre) * scale;
    const auto cl = [](double v) { return static_cast<float>(std::clamp(v, -14.0, 14.0)); };  // une méthode qui diverge reste dans le cadre
    return {cl(d.x), cl(d.z), cl(-d.y), c[0], c[1], c[2]};
}

void addArrow(std::vector<Vertex>& v, const Vec3& from, const Vec3& to, const float* c) {
    const auto P = [&](const Vec3& a) { return Vertex{static_cast<float>(a.x), static_cast<float>(a.y), static_cast<float>(a.z), c[0], c[1], c[2]}; };
    v.push_back(P(from));
    v.push_back(P(to));
    const Vec3 d = to - from;
    const double len = d.norm();
    if (len < 1e-9) return;
    const Vec3 u = d / len;
    const Vec3 side = std::abs(u.y) < 0.9 ? cross(u, {0, 1, 0}).normalized() : cross(u, {1, 0, 0}).normalized();
    for (int s = -1; s <= 1; s += 2) {
        v.push_back(P(to));
        v.push_back(P(to - u * (0.25 * len) + side * (s * 0.1 * len)));
    }
}

std::string fmtSI(double x, const char* unit) { return strf("%.4g %s", x, unit); }

}  // namespace

LorentzModule::LorentzModule() {
    registerQuantities(); reset(); }

const char* LorentzModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Une particule chargée qui traverse un champ magnétique ne va pas plus vite et ne ralentit pas : elle tourne. "
                   "Dans un champ uniforme, elle décrit des cercles, ou une spirale si elle avance aussi le long du champ. "
                   "C'est ce qui piège les particules du vent solaire autour de la Terre et qui courbe les faisceaux d'un accélérateur. "
                   "Ici l'ordinateur calcule le mouvement pas à pas ; la ligne bleue est le mouvement parfait. "
                   "Un champ électrique, en plus, fait glisser tout le cercle de côté.";
        case Level::Interesse:
            return "Le champ magnétique pousse une charge à angle droit de sa vitesse : il la fait tourner sans jamais lui donner d'énergie. "
                   "Plus le champ est fort ou la particule légère, plus elle tourne vite et serré. Un électron tourne environ 1836 fois plus "
                   "vite qu'un proton dans le même champ, sur un cercle bien plus petit. Si on ajoute un champ électrique perpendiculaire, "
                   "le cercle dérive de côté, à la même vitesse pour toutes les charges, positives ou négatives. "
                   "Le calcul pas à pas risque de tricher : une méthode simple fait grossir ou rétrécir le cercle, une bonne méthode le garde intact.";
        case Level::College:
            return "Force de Lorentz : F = q (E + v × B). Avec seulement B, la force est perpendiculaire à la vitesse : la vitesse change de "
                   "direction, jamais de valeur, et l'énergie cinétique est constante. La trajectoire est un cercle de rayon r = m v / (|q| B), "
                   "parcouru en une période T = 2π m / (|q| B), qui ne dépend pas de la vitesse. Exemple : un proton à 1000 km/s dans 0,1 T "
                   "tourne sur un cercle de 10,4 cm en 0,66 µs. L'ordinateur découpe le temps en petits pas : Euler explicite agrandit "
                   "le cercle à chaque pas, la méthode de Boris le garde exactement.";
        case Level::Lycee:
            return "m dv/dt = q (E + v × B). Décomposons v en v∥ (le long de B) et v⊥. Le long de B, seul E∥ agit : mouvement uniformément "
                   "accéléré. Perpendiculairement : rotation à la pulsation cyclotron ωc = qB/m (rayon r = m v⊥ / |q|B), et si E⊥ ≠ 0 le "
                   "centre du cercle dérive à v_d = E × B / B², vitesse indépendante de q et de m. Trajectoire en hélice dont le pas est "
                   "v∥ T. Puisque B ne travaille pas, ΔEc = q E · Δx : on le vérifie sur les courbes. Numériquement, le défaut "
                   "d'une méthode se lit dans l'écart d'énergie, qui devrait rester nul quand E = 0.";
        case Level::Etudiant:
            return "Intégrateur de Boris (kick – rotation – kick) : v⁻ = v + (qΔt/2m) E ; v⁺ = R v⁻ avec tan(θ/2) = ωc Δt / 2 ; v' = v⁺ + "
                   "(qΔt/2m) E, et la position avance par demi-pas de part et d'autre (dérive – kick – dérive, symétrique, ordre 2). R est une "
                   "rotation exacte : |v| est conservée à l'arrondi près en B pur, pour n'importe quel pas. Seule la phase est fausse : "
                   "la pulsation numérique est 2 arctan(ωc Δt/2) / Δt < ωc. Euler explicite multiplie |v| par √(1 + (ωc Δt)²) à chaque pas ; RK4 "
                   "(ordre 4) amortit lentement. Test : après 200 périodes à 20 pas par période, Boris -4 × 10⁻¹⁴, RK4 -5,1 %. Contrepartie : à 20 pas par période Boris tourne 0,8 % trop lentement, et l'écart de position atteint un rayon de Larmor après 18 périodes, bien plus que RK4.";
        case Level::Chercheur:
            return "Boris est la composition symétrique ψ = D(Δt/2) ∘ K(Δt) ∘ D(Δt/2) avec K = kick_E(Δt/2) ∘ R(B) ∘ kick_E(Δt/2) : réversible en "
                   "temps et, pour la rotation de Cayley R = (1 − ΔtΩ/2)⁻¹ (1 + ΔtΩ/2), de déterminant 1 (conservation du volume de l'espace "
                   "des phases, Qin et al. 2013). Angle de rotation θ = 2 arctan(ωc Δt/2) = ωc Δt − (ωc Δt)³/12 + … : l'erreur de phase est "
                   "d'ordre 2 et s'accumule, alors que le centre-guide est très bien suivi ; une rotation d'angle ωc Δt (algorithme G²h) fait "
                   "l'inverse (Wang et al., arXiv:2503.18482). Mesures ici : pente d'erreur 2,000 (Boris) et 4,000 (RK4), aller-retour "
                   "exact à 10⁻¹³ en champs variables, dérive E×B correcte à wc Δt = 1.";
    }
    return "";
}

void LorentzModule::frameCamera(Camera& camera) const {
    camera.target[0] = camera.target[1] = camera.target[2] = 0.0f;
    camera.distance = 17.0f;
    camera.yaw = 0.6f;
    camera.pitch = 0.45f;
}

// ------------------------------ simulation -----------------------------

void LorentzModule::reset() {
    using namespace pl::constants;
    p0_.charge = species_ == 0 ? e : -e;
    p0_.mass = species_ == 0 ? m_p : m_e;
    Bvec_ = {0, 0, B_};
    E_ = {0, Eperp_, Epar_};
    const double v = speedKms_ * 1e3, a = pitchDeg_ * pi / 180.0;
    p0_.x = {0, 0, 0};
    p0_.v = {v * std::sin(a), 0.0, v * std::cos(a)};
    wc_ = electro::cyclotronOmega(p0_.charge, p0_.mass, B_);
    period_ = electro::cyclotronPeriod(p0_.charge, p0_.mass, B_);
    const double vperp = v * std::sin(a);
    larmor_ = vperp > 0.01 * v ? electro::gyroRadius(p0_.charge, p0_.mass, B_, vperp) : v * period_ / (2.0 * pi);
    dtPhys_ = period_ / stepsPerPeriod_;
    rhs_ = electro::lorentzRhs(p0_.charge, p0_.mass, electro::uniformFields(E_, Bvec_));

    // Cadrage : boîte englobante de la trajectoire exacte.
    Vec3 lo{1e300, 1e300, 1e300}, hi{-1e300, -1e300, -1e300};
    std::vector<Vec3> path;
    for (int i = 0; i <= 600; ++i) {
        Vec3 x, vv;
        electro::exactUniform(p0_, E_, Bvec_, periods_ * period_ * i / 600.0, x, vv);
        path.push_back(x);
        lo = {std::min(lo.x, x.x), std::min(lo.y, x.y), std::min(lo.z, x.z)};
        hi = {std::max(hi.x, x.x), std::max(hi.y, x.y), std::max(hi.z, x.z)};
    }
    sceneCentre_ = (lo + hi) * 0.5;
    const Vec3 half = (hi - lo) * 0.5;
    sceneScale_ = 6.0 / std::max({half.x, half.y, half.z, larmor_});
    const float blue[3] = {kBlue[0] * 0.8f, kBlue[1] * 0.8f, kBlue[2] * 0.8f};
    exactPath_.clear();
    for (const Vec3& x : path) exactPath_.push_back(sceneVertex(x, sceneCentre_, sceneScale_, blue));

    for (int m = 0; m < kMethodCount; ++m) {
        Run& r = runs_[m];
        r.y = electro::toState(p0_);
        r.drift.clear();
        r.error.clear();
        r.trail.clear();
        r.trail.push_back(sceneVertex(p0_.x, sceneCentre_, sceneScale_, methodColor(m)));
        r.relEnergy = r.relError = 0.0;
        r.diverged = false;
    }
    clock_.reset();
    sample();
}

void LorentzModule::advance(double hNorm) {
    const double h = hNorm * period_;
    const double t = clock_.time * period_;
    const electro::FieldFunction f = electro::uniformFields(E_, Bvec_);
    for (int m = 0; m < kMethodCount; ++m) {
        Run& r = runs_[m];
        if (r.diverged) continue;
        if (m == kEuler) euler_.step(rhs_, t, r.y, h);
        else if (m == kRK4) rk4_.step(rhs_, t, r.y, h);
        else {
            Particle p = p0_;
            electro::fromState(r.y, p);
            electro::borisStep(p, f, t, h);
            r.y = electro::toState(p);
        }
        const double speed = std::sqrt(r.y[3] * r.y[3] + r.y[4] * r.y[4] + r.y[5] * r.y[5]);
        if (!std::isfinite(speed) || speed > 1e6 * p0_.v.norm()) r.diverged = true;
    }
}

void LorentzModule::sample() {
    const double tPhys = clock_.time * period_;
    Vec3 xe, ve;
    electro::exactUniform(p0_, E_, Bvec_, tPhys, xe, ve);
    const double v0sq = p0_.v.norm2();
    for (int m = 0; m < kMethodCount; ++m) {
        Run& r = runs_[m];
        if (r.diverged) continue;
        const Vec3 x{r.y[0], r.y[1], r.y[2]}, v{r.y[3], r.y[4], r.y[5]};
        r.relEnergy = (v.norm2() - ve.norm2()) / v0sq;
        r.relError = (x - xe).norm() / larmor_;
        r.drift.add(clock_.time, std::abs(r.relEnergy) + 1e-17);
        r.error.add(clock_.time, r.relError + 1e-17);
        const Vec3 d = (x - sceneCentre_) * sceneScale_;
        if (std::max({std::abs(d.x), std::abs(d.y), std::abs(d.z)}) <= 14.0)  // hors cadre : on arrête la trace
            r.trail.push_back(sceneVertex(x, sceneCentre_, sceneScale_, methodColor(m)));
        if (r.trail.size() > kMaxTrail) r.trail.erase(r.trail.begin(), r.trail.begin() + 500);
    }
}

void LorentzModule::update(double frameSeconds) {
    if (!running_) return;
    clock_.advance(frameSeconds, periodsPerSecond_, 1.0 / stepsPerPeriod_, periods_, [&](double h) { advance(h); }, [&] { sample(); });
}

bool LorentzModule::isShown(Level level, int m) const {
    if (!atLeast(level, Level::College)) return m == kBoris;
    if (!atLeast(level, Level::Etudiant)) return m == kBoris || m == kEuler;
    return show_[m];
}

std::string LorentzModule::label(Level level, int m) const {
    if (!atLeast(level, Level::College)) return "Ordinateur";
    if (!atLeast(level, Level::Etudiant)) return m == kBoris ? "Ordinateur (Boris)" : "Calcul naïf (Euler)";
    return m == kEuler ? "Euler explicite" : m == kRK4 ? "RK4" : "Boris";
}

// ------------------------------ interface -----------------------------

void LorentzModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    bool changed = false;

    ImGui::SeparatorText("Particule");
    if (ImGui::RadioButton("Proton", species_ == 0)) { species_ = 0; changed = true; }
    ImGui::SameLine();
    if (ImGui::RadioButton("Électron", species_ == 1)) { species_ = 1; changed = true; }

    pushSliderWidth();
    changed |= sliderD(college ? "Champ B (T)" : "Champ magnétique", &B_, 0.001, 2.0, college ? "%.3f" : "", ImGuiSliderFlags_Logarithmic);
    changed |= sliderD(college ? "Vitesse (km/s)" : "Vitesse", &speedKms_, 10.0, 30000.0, college ? "%.0f" : "", ImGuiSliderFlags_Logarithmic);
    if (atLeast(level, Level::Interesse))
        changed |= sliderD(college ? "Angle v-B (°)" : "Inclinaison", &pitchDeg_, 0.0, 90.0, college ? "%.0f" : "");
    if (atLeast(level, Level::Interesse)) {
        changed |= sliderD(college ? "Champ E perp. (V/m)" : "Champ électrique", &Eperp_, 0.0, 3e5, college ? "%.0f" : "");
        if (atLeast(level, Level::Lycee)) changed |= sliderD("Champ E parallèle (V/m)", &Epar_, -5e4, 5e4, "%.0f");
    }
    ImGui::SeparatorText("Calcul");
    if (college) changed |= sliderD("Pas par période", &stepsPerPeriod_, 3.0, 200.0, "%.0f", ImGuiSliderFlags_Logarithmic);
    changed |= sliderD(college ? "Durée (périodes)" : "Durée", &periods_, 2.0, 200.0, college ? "%.0f" : "", ImGuiSliderFlags_Logarithmic);
    sliderD("Lecture (périodes/s)", &periodsPerSecond_, 0.2, 20.0, "%.1f", ImGuiSliderFlags_Logarithmic);
    popSliderWidth();
    if (stepsPerPeriod_ < 3.0) stepsPerPeriod_ = 3.0;

    if (atLeast(level, Level::Etudiant)) {
        ImGui::TextDisabled("Méthodes affichées");
        for (int m = 0; m < kMethodCount; ++m) {
            if (m > 0) ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Text, toImVec4(methodColor(m)));
            ImGui::Checkbox(label(level, m).c_str(), &show_[m]);
            ImGui::PopStyleColor();
        }
    }
    if (ImGui::Button(running_ ? "Pause" : "Reprendre")) running_ = !running_;
    ImGui::SameLine();
    if (ImGui::Button("Recommencer") || changed) reset();
    if (clock_.finished) ImGui::TextDisabled("Terminé.");
}

void LorentzModule::drawInvariants(const UiContext& ctx) {
    const Level level = ctx.level;
    if (!atLeast(level, Level::College)) {
        wrapped("Le champ magnétique fait tourner la particule sans lui donner d'énergie : sa vitesse reste la même. "
                "Si le calcul la fait grossir ou rétrécir, c'est le calcul qui se trompe, pas la physique.");
        return;
    }
    const double v = p0_.v.norm();
    const double vperp = std::hypot(p0_.v.x, p0_.v.y);
    ImGui::TextDisabled("Valeurs exactes (champs uniformes)");
    ImGui::Text("Pulsation cyclotron ωc = %s", fmtSI(std::abs(wc_), "rad/s").c_str());
    ImGui::Text("Période T = %s", fmtSI(period_, "s").c_str());
    ImGui::Text("Rayon de Larmor r = %s", fmtSI(electro::gyroRadius(p0_.charge, p0_.mass, B_, std::max(vperp, 1e-9)), "m").c_str());
    if (atLeast(level, Level::Lycee)) {
        if (Eperp_ > 0.0) ImGui::Text("Dérive E×B = %s", fmtSI(Eperp_ / B_, "m/s").c_str());
        ImGui::Text("Pas de l'hélice = %s", fmtSI(p0_.v.z * period_, "m").c_str());
        ImGui::Text("Énergie cinétique initiale = %s", fmtSI(0.5 * p0_.mass * v * v / constants::e, "eV").c_str());
    }
    if (atLeast(level, Level::Etudiant)) {
        const double x = std::abs(wc_) * dtPhys_;
        ImGui::Text("ωc Δt = %.4f ; Boris tourne à %.5f ωc", x, electro::borisOmega(x, 1.0) / x);
    }
    if (v > 0.1 * constants::c) ImGui::TextColored(ImVec4(1, 0.5f, 0.3f, 1), "Vitesse relativiste : le modèle non relativiste ne vaut plus.");

    ImGui::Spacing();
    std::vector<TableRow> rows;
    for (int m = 0; m < kMethodCount; ++m) {
        if (!isShown(level, m)) continue;
        const Run& r = runs_[m];
        TableRow row;
        row.name = label(level, m);
        row.color = methodColor(m);
        row.cells = r.diverged ? std::vector<std::string>{"diverge", "-"} : std::vector<std::string>{strf("%+.3e", r.relEnergy), strf("%.3e", r.relError)};
        rows.push_back(row);
    }
    drawResultTable("##resultats", {"dE / E0", "écart / r"}, rows);
}

void LorentzModule::drawGraphs(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    if (!college) {
        wrapped("Regarde la scène 3D : la ligne bleue est le mouvement parfait. La trace de l'ordinateur doit la suivre.");
        return;
    }
    if (ImPlot::BeginSubplots("##graphes", 1, 2, ImVec2(-1.0f, -1.0f))) {
        if (ImPlot::BeginPlot("Écart d'énergie |dE/E0|")) {
            ImPlot::SetupAxes("t (périodes)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
            for (int m = 0; m < kMethodCount; ++m) {
                if (!isShown(level, m) || runs_[m].drift.size() == 0) continue;
                const Series& s = runs_[m].drift;
                ImPlot::PlotLine(label(level, m).c_str(), s.x.data(), s.y.data(), s.size(), lineSpec(methodColor(m), s.offset));
            }
            ImPlot::EndPlot();
        }
        if (ImPlot::BeginPlot("Écart de position / rayon de Larmor")) {
            ImPlot::SetupAxes("t (périodes)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
            for (int m = 0; m < kMethodCount; ++m) {
                if (!isShown(level, m) || runs_[m].error.size() == 0) continue;
                const Series& s = runs_[m].error;
                ImPlot::PlotLine(label(level, m).c_str(), s.x.data(), s.y.data(), s.size(), lineSpec(methodColor(m), s.offset));
            }
            ImPlot::EndPlot();
        }
        ImPlot::EndSubplots();
    }
}

void LorentzModule::drawScene(Renderer& renderer, const UiContext& ctx) {
    renderer.draw(Primitive::Lines, makeGrid(8, 1.0f));
    renderer.draw(Primitive::LineStrip, exactPath_);
    for (int m = 0; m < kMethodCount; ++m) {
        if (!isShown(ctx.level, m) || runs_[m].trail.empty()) continue;
        renderer.draw(Primitive::LineStrip, runs_[m].trail);
        std::vector<Vertex> head{runs_[m].trail.back()};
        renderer.draw(Primitive::Points, head, 9.0f);
    }
    // flèches des champs, dans un coin de la scène
    std::vector<Vertex> arrows;
    const Vec3 corner{-7.5, 0.0, -7.5};
    addArrow(arrows, corner, corner + Vec3{0, 3.0, 0}, kFieldBColor);
    if (Eperp_ > 0.0 || std::abs(Epar_) > 0.0) {
        // E dans la scène : (Ex, Ez, -Ey)
        const double en = std::max(1.0, std::hypot(Eperp_, Epar_));
        addArrow(arrows, corner, corner + Vec3{0.0, 3.0 * Epar_ / en, -3.0 * Eperp_ / en}, kFieldEColor);
    }
    renderer.draw(Primitive::Lines, arrows);
}

void LorentzModule::registerQuantities() {
    registry_.onChange([this] { reset(); });
    registry_.number("B", "Champs", "Champ B", "Champ magnétique", "T", &B_, 0.001, 2.0, Level::Vulgarisation, 3, true, true);
    registry_.number("speed", "Champs", "Vitesse", "", "km/s", &speedKms_, 10.0, 30000.0, Level::Vulgarisation, 0, true, true);
    registry_.number("pitch", "Champs", "Angle v-B", "Inclinaison", "deg", &pitchDeg_, 0.0, 90.0, Level::Interesse, 0, false, true);
    registry_.number("E_perp", "Champs", "Champ E perpendiculaire", "Champ électrique", "V/m", &Eperp_, 0.0, 300000.0, Level::Interesse, 0, false, true);
    registry_.number("E_par", "Champs", "Champ E parallèle", "", "V/m", &Epar_, -50000.0, 50000.0, Level::Lycee, 0, false, true);
    registry_.number("steps", "Calcul", "Pas par période", "", "", &stepsPerPeriod_, 3.0, 200.0, Level::College, 0, true, true);
    registry_.number("periods", "Calcul", "Durée", "", "périodes", &periods_, 2.0, 200.0, Level::Vulgarisation, 0, true, true);
    registry_.number("speed_play", "Calcul", "Lecture", "", "périodes/s", &periodsPerSecond_, 0.2, 20.0, Level::Vulgarisation, 1, true, false);
    registry_.addScalar({"omega_c", "Pulsation cyclotron", "rad/s", [this] { return wc_; }});
    registry_.addScalar({"period", "Période cyclotron", "s", [this] { return period_; }});
    registry_.addScalar({"larmor", "Rayon de Larmor", "m", [this] { return larmor_; }});
    registry_.choice("species", "Particule", "Particule (0 proton, 1 électron)", 1.0, [this] { return static_cast<double>(species_); },
                     [this](double v) { species_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
    static const char* const kMethods[kMethodCount] = {"euler", "rk4", "boris"};
    for (int m = 0; m < kMethodCount; ++m) {
        registry_.addSeries({std::string("drift_") + kMethods[m], std::string("Dérive d'énergie (") + kMethods[m] + ")", "", seriesGetter(&runs_[m].drift)});
        registry_.addSeries({std::string("error_") + kMethods[m], std::string("Écart à la solution exacte (") + kMethods[m] + ")", "", seriesGetter(&runs_[m].error)});
    }
}

}  // namespace pl
