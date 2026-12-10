#include "DipoleModule.hpp"

#include <algorithm>
#include <cmath>

#include <implot.h>

#include "physicslab/core/Constants.hpp"
#include "physicslab/render/FieldPlot.hpp"

namespace pl {
namespace {

namespace fdtd = electro::fdtd;
constexpr double kDx = 1.0e-3;   // maille de 1 mm
constexpr int kFluxRadius = 60, kFluxHalfHeight = 59;

}  // namespace

DipoleModule::DipoleModule() {
    registerQuantities(); reset(); }

double DipoleModule::omega() const { return 2.0 * constants::pi * fdtd::lightSpeed() / (lambdaCells_ * kDx); }

const char* DipoleModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Quand une charge électrique va et vient, elle émet des ondes : c'est le principe de toutes les antennes, de la radio au Wi-Fi. Ici, une petite charge oscille de "
                   "haut en bas au centre. Les ondes partent dans toutes les directions, mais pas avec la même force : très fortes sur les côtés, nulles juste au-dessus et "
                   "au-dessous (comme un haut-parleur qui ne crie pas dans l'axe de son aiguille). Si la charge oscille deux fois plus vite, elle rayonne seize fois plus d'énergie.";
        case Level::Interesse:
            return "Une charge qui oscille crée un champ électrique qui change, donc un champ magnétique, donc de nouveau un champ électrique : l'onde se détache et s'éloigne à la "
                   "vitesse de la lumière. Plus l'oscillation est rapide, plus on rayonne : la puissance varie comme la fréquence à la puissance quatre. C'est pourquoi le ciel est bleu : "
                   "la lumière bleue, plus rapide, est diffusée bien plus que la rouge par les molécules de l'air (diffusion de Rayleigh, qui est le même phénomène en entrée). Aucune "
                   "énergie ne part le long de l'axe de l'oscillation.";
        case Level::College:
            return "Un dipôle de moment p0 qui oscille à la pulsation ω rayonne la puissance moyenne P = p0² ω⁴ / (12π ε0 c³). Pour p0 = 10⁻¹² C·m et une longueur d'onde de 2,4 cm (12,5 GHz), P = 4,2 kW. "
                   "L'énergie est répartie selon sin²θ (θ : angle avec l'axe) : maximale à l'équateur, nulle sur l'axe. Les valeurs mesurées par le logiciel dans la simulation sont comparées à ces formules.";
        case Level::Lycee:
            return "Le champ électrique rayonné à grande distance r vaut E = p0 ω² sinθ / (4π ε0 c² r) : il décroît comme 1/r, donc l'intensité (carré du champ) comme 1/r² et la puissance totale "
                   "à travers une sphère ne dépend pas de son rayon. L'intensité vaut S = p0² ω⁴ sin²θ / (32π² ε0 c³ r²) ; en intégrant sur la sphère (∫ sin³θ dθ = 4/3) on retrouve P = p0² ω⁴ / (12π ε0 c³). "
                   "À distance plus courte, il faut ajouter des termes en 1/r² et 1/r³ (champ proche) qui n'emportent pas d'énergie en moyenne.";
        case Level::Etudiant:
            return "Champ à l'équateur d'un dipôle p(t) = p0 cos ωt, évalué au temps retardé t − r/c : E_z = −(1/4πε0)[p/r³ + ṗ/(c r²) + p̈/(c² r)] (Milonni et Maclay, arXiv:2408.05844 ; Jackson § 9.2). "
                   "La FDTD à symétrie de révolution résout ε ∂E_r/∂t = −∂H/∂z, ε ∂E_z/∂t = (1/r)∂(rH)/∂r − J_z, μ0 ∂H/∂t = ∂E_z/∂r − ∂E_r/∂z, avec J_z = ṗ / (π (d/2)² d) dans la maille de l'axe. "
                   "Mesures du test (λ = 24 mailles) : puissance 1,0019 fois la théorie, diagramme sin²θ à 0,009 près, pente de ln P en ln ω de 3,995, champ à 2λ à 0,2 % près et 0,02 rad de phase.";
        case Level::Chercheur:
            return "Le dipôle ponctuel est discrétisé par un courant dans une seule maille de l'axe (volume π(d/2)²d) ; la régularisation à l'échelle de la maille fixe la partie réactive (singulière) du champ, "
                   "mais la partie rayonnée, qui est ce qu'on mesure (flux de Poynting moyen sur un cylindre fermé, précis à 0,2 % pour λ = 24 d), ne dépend pas d'elle. Le travail de la source −ṗ·E_z dans la "
                   "maille singulière, lui, n'est pas fiable (−14 % mesuré au lieu de +100 %) : la puissance se mesure par le flux, pas par la source. PML à champs séparés (H = H_r + H_z) ; "
                   "la dispersion de la grille (O2) fait baisser légèrement le rayonnement quand λ approche 14 mailles. Limites : dipôle électrique seul, vide, symétrie de révolution (pas de dipôle transverse).";
    }
    return "";
}

void DipoleModule::frameCamera(Camera& camera) const {
    camera.target[0] = camera.target[1] = camera.target[2] = 0.0f;
    camera.distance = 19.0f;
    camera.yaw = 0.0f;
    camera.pitch = 0.9f;
}

void DipoleModule::reset() {
    y_ = std::make_unique<fdtd::Yee2DAxi>(kNr, kNz, kDx, 0.95);
    if (pml_) y_->setPml(kPml, 3, 1e-6);
    const double T = 2.0 * constants::pi / omega();
    periodSteps_ = std::max(1, static_cast<int>(std::lround(T / y_->dt())));
    step_ = 0;
    windowFlux_ = 0.0;
    windowCount_ = 0;
    measuredPower_ = 0.0;
    measured_ = false;
    windowPattern_.assign(kPatternCount, 0.0);
    pattern_.assign(kPatternCount, 0.0);
    field_.assign(static_cast<size_t>(2 * kNr + 1) * kNz, 0.0);
    maxAbs_ = 1.0;
    powerSeries_.clear();
}

void DipoleModule::stepOnce() {
    const double w = omega(), T = 2.0 * constants::pi / w, ramp = 4.0 * T;
    const double t = (step_ + 0.5) * y_->dt();
    const double r = t < ramp ? std::pow(std::sin(0.5 * constants::pi * t / ramp), 2) : 1.0;
    const double rd = t < ramp ? std::sin(constants::pi * t / ramp) * 0.5 * constants::pi / ramp : 0.0;   // d(sin^2)/dt
    y_->setDipoleCurrent(p0_ * (rd * std::cos(w * t) - r * w * std::sin(w * t)));
    y_->step();
    ++step_;
    windowFlux_ += y_->cylinderFlux(kFluxRadius, y_->dipoleIndex() - kFluxHalfHeight, y_->dipoleIndex() + kFluxHalfHeight + 1);
    for (int k = 0; k < kPatternCount; ++k) {
        const double th = (k + 1) * 90.0 / kPatternCount * constants::pi / 180.0, rr = kFluxRadius * kDx;
        windowPattern_[k] += y_->radialFluxDensity(rr * std::sin(th), rr * std::cos(th));
    }
    ++windowCount_;
    if (windowCount_ >= periodSteps_) finishWindow();
}

void DipoleModule::finishWindow() {
    measuredPower_ = windowFlux_ / windowCount_;
    for (int k = 0; k < kPatternCount; ++k) pattern_[k] = windowPattern_[k] / windowCount_;
    measured_ = step_ > 8 * periodSteps_;
    powerSeries_.add(y_->time() * 1e9, std::max(measuredPower_, 0.0));
    windowFlux_ = 0.0;
    std::fill(windowPattern_.begin(), windowPattern_.end(), 0.0);
    windowCount_ = 0;
}

void DipoleModule::update(double) {
    const int k = std::max(1, static_cast<int>(stepsPerFrame_));
    for (int i = 0; i < k; ++i) stepOnce();
    double m = 0.0;
    for (int j = 0; j < kNz; ++j)
        for (int i = 0; i <= 2 * kNr; ++i) {
            const int ir = std::abs(i - kNr);
            const double v = y_->ez(ir, j);
            field_[static_cast<size_t>(j) * (2 * kNr + 1) + i] = v;
            if (ir >= 8) m = std::max(m, std::abs(v));
        }
    maxAbs_ = std::max({m, 0.99 * maxAbs_, 1e-6});
}

void DipoleModule::runSweep() {
    sweepOmega_.clear(); sweepPower_.clear(); sweepTheory_.clear();
    const double lambdas[5] = {44.0, 36.0, 28.0, 22.0, 17.0};
    for (double lc : lambdas) {
        fdtd::Yee2DAxi y(kNr, kNz, kDx, 0.95);
        y.setPml(kPml, 3, 1e-6);
        const double w = 2.0 * constants::pi * fdtd::lightSpeed() / (lc * kDx), T = 2.0 * constants::pi / w, ramp = 4.0 * T;
        const int nWarm = static_cast<int>(8.0 * T / y.dt()), nMeas = static_cast<int>(4.0 * T / y.dt());
        double sum = 0.0;
        for (int n = 0; n < nWarm + nMeas; ++n) {
            const double t = (n + 0.5) * y.dt();
            const double r = t < ramp ? std::pow(std::sin(0.5 * constants::pi * t / ramp), 2) : 1.0;
            const double rd = t < ramp ? std::sin(constants::pi * t / ramp) * 0.5 * constants::pi / ramp : 0.0;
            y.setDipoleCurrent(p0_ * (rd * std::cos(w * t) - r * w * std::sin(w * t)));
            y.step();
            if (n >= nWarm) sum += y.cylinderFlux(kFluxRadius, y.dipoleIndex() - kFluxHalfHeight, y.dipoleIndex() + kFluxHalfHeight + 1);
        }
        sweepOmega_.push_back(w);
        sweepPower_.push_back(sum / nMeas);
        sweepTheory_.push_back(fdtd::dipoleRadiatedPower(p0_, w));
    }
    // pente de ln P en fonction de ln w
    const size_t n = sweepOmega_.size();
    double mx = 0.0, my = 0.0;
    for (size_t k = 0; k < n; ++k) { mx += std::log(sweepOmega_[k]) / n; my += std::log(sweepPower_[k]) / n; }
    double sxy = 0.0, sxx = 0.0;
    for (size_t k = 0; k < n; ++k) {
        sxy += (std::log(sweepOmega_[k]) - mx) * (std::log(sweepPower_[k]) - my);
        sxx += (std::log(sweepOmega_[k]) - mx) * (std::log(sweepOmega_[k]) - mx);
    }
    sweepSlope_ = sxy / sxx;
}

void DipoleModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    bool changed = false;
    pushSliderWidth();
    changed |= sliderD(college ? "Longueur d'onde λ (mailles de 1 mm)" : "Longueur d'onde", &lambdaCells_, 14.0, 48.0, college ? "%.0f" : "");
    if (atLeast(level, Level::Interesse)) {
        double p = p0_ * 1e12;
        if (sliderD(college ? "Moment p0 (pC·m)" : "Intensité du dipôle", &p, 0.1, 10.0, college ? "%.2f" : "", ImGuiSliderFlags_Logarithmic)) { p0_ = p * 1e-12; changed = true; }
    }
    sliderD(college ? "Pas par image" : "Vitesse de lecture", &stepsPerFrame_, 1.0, 40.0, college ? "%.0f" : "");
    popSliderWidth();
    if (ImGui::Checkbox(college ? "Couche absorbante PML (sinon mur conducteur)" : "Bord absorbant", &pml_)) changed = true;
    if (college && ImGui::Button("Balayage de fréquence (loi en ω⁴)")) runSweep();
    if (ImGui::Button("Recommencer") || changed) reset();
}

void DipoleModule::drawInvariants(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    if (!college) {
        wrapped("Les couleurs montrent le champ électrique : il part en anneaux, fort sur les côtés, nul au-dessus et au-dessous.");
        return;
    }
    const double w = omega();
    const double pTheory = fdtd::dipoleRadiatedPower(p0_, w);
    ImGui::Text("Fréquence f = %.2f GHz  (λ = %.0f mm)", w / (2.0 * constants::pi) * 1e-9, lambdaCells_ * kDx * 1e3);
    ImGui::Text("Puissance théorique : %.4g W", pTheory);
    if (measured_) {
        ImGui::Text("Puissance mesurée : %.4g W", measuredPower_);
        ImGui::Text("Rapport mesurée / théorique : %.4f", measuredPower_ / pTheory);
        if (!pml_) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "Murs : l'énergie revient et fausse la mesure.");
    } else {
        ImGui::TextDisabled("Mesure après 8 périodes…");
    }
    if (atLeast(level, Level::Etudiant) && !sweepOmega_.empty()) ImGui::Text("Balayage : pente de ln P en ln ω = %.4f (théorie 4)", sweepSlope_);
}

void DipoleModule::drawGraphs(const UiContext& ctx) {
    if (!atLeast(ctx.level, Level::College)) {
        wrapped("Regarde la scène : le relief est le champ électrique de l'onde.");
        return;
    }
    if (ImPlot::BeginSubplots("##graphes", 1, 2, ImVec2(-1.0f, -1.0f))) {
        if (ImPlot::BeginPlot("Diagramme de rayonnement <S>(θ) / <S>(90°)")) {
            ImPlot::SetupAxes("θ (°)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            std::vector<double> th, meas, theo;
            const double eq = pattern_[kPatternCount - 1] != 0.0 ? pattern_[kPatternCount - 1] : 1.0;
            for (int k = 0; k < kPatternCount; ++k) {
                const double a = (k + 1) * 90.0 / kPatternCount;
                th.push_back(a);
                meas.push_back(pattern_[k] / eq);
                theo.push_back(std::pow(std::sin(a * constants::pi / 180.0), 2));
            }
            ImPlot::PlotLine("sin²θ", th.data(), theo.data(), static_cast<int>(th.size()), lineSpec(kBlue, 0));
            ImPlot::PlotScatter("mesuré", th.data(), meas.data(), static_cast<int>(th.size()));
            ImPlot::EndPlot();
        }
        if (!sweepOmega_.empty()) {
            if (ImPlot::BeginPlot("Puissance rayonnée en fonction de ω (échelles log)")) {
                ImPlot::SetupAxes("ω (rad/s)", "P (W)", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                ImPlot::SetupAxisScale(ImAxis_X1, ImPlotScale_Log10);
                ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
                ImPlot::PlotLine("ω⁴ (théorie)", sweepOmega_.data(), sweepTheory_.data(), static_cast<int>(sweepOmega_.size()), lineSpec(kBlue, 0));
                ImPlot::PlotScatter("mesurée", sweepOmega_.data(), sweepPower_.data(), static_cast<int>(sweepOmega_.size()));
                ImPlot::EndPlot();
            }
        } else if (ImPlot::BeginPlot("Puissance mesurée par période (W)")) {
            ImPlot::SetupAxes("t (ns)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            if (powerSeries_.size() > 0) ImPlot::PlotLine("P", powerSeries_.x.data(), powerSeries_.y.data(), powerSeries_.size(), lineSpec(kBlue, powerSeries_.offset));
            ImPlot::EndPlot();
        }
        ImPlot::EndSubplots();
    }
}

void DipoleModule::drawScene(Renderer& renderer, const UiContext&) {
    const int nx = 2 * kNr + 1;
    const double sdx = 15.0 / nx;
    renderer.draw(Primitive::Lines, makeRelief(field_, nx, kNz, sdx, static_cast<float>(2.5 / maxAbs_), static_cast<float>(maxAbs_), 3));
    std::vector<Vertex> src{{0.0f, 0.1f, 0.0f, 1.0f, 0.9f, 0.3f}};
    renderer.draw(Primitive::Points, src, 9.0f);
    // cylindre de mesure du flux
    std::vector<Vertex> ring;
    const float c[3] = {0.5f, 0.8f, 0.5f};
    for (int s = -1; s <= 1; s += 2) {
        const float x = static_cast<float>(s * kFluxRadius * sdx);
        ring.push_back({x, 0.05f, static_cast<float>(-kFluxHalfHeight * sdx), c[0], c[1], c[2]});
        ring.push_back({x, 0.05f, static_cast<float>(kFluxHalfHeight * sdx), c[0], c[1], c[2]});
    }
    for (int s = -1; s <= 1; s += 2) {
        const float z = static_cast<float>(s * kFluxHalfHeight * sdx);
        ring.push_back({static_cast<float>(-kFluxRadius * sdx), 0.05f, z, c[0], c[1], c[2]});
        ring.push_back({static_cast<float>(kFluxRadius * sdx), 0.05f, z, c[0], c[1], c[2]});
    }
    renderer.draw(Primitive::Lines, ring);
}

void DipoleModule::registerQuantities() {
    registry_.onChange([this] { reset(); });
    registry_.number("lambda", "Dipôle", "Longueur d'onde λ (mailles de 1 mm)", "Longueur d'onde", "mailles", &lambdaCells_, 14.0, 48.0, Level::Vulgarisation, 0, false, true);
    registry_.number("steps", "Lecture", "Pas par image", "Vitesse de lecture", "", &stepsPerFrame_, 1.0, 40.0, Level::Vulgarisation, 0, false, false);
    registry_.addScalar({"measured_power", "Puissance mesurée", "W", [this] { return measuredPower_; }});
    registry_.addScalar({"sweep_slope", "Pente du balayage en ω", "", [this] { return sweepSlope_; }});
    registry_.addSeries({"power", "Puissance mesurée par période", "W", seriesGetter(&powerSeries_)});
    registry_.choice("p0", "Dipôle", "Moment p0", 10.0, [this] { return p0_ * 1e12; }, [this](double v) { p0_ = v * 1e-12; }, true, 0.1, Level::Vulgarisation, false, 2);
    registry_.choice("pml", "Dipôle", "Couche absorbante PML (0 mur conducteur, 1 PML)", 1.0, [this] { return static_cast<double>(pml_); },
                     [this](double v) { pml_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
    registry_.addTable({"sweep", "Balayage en fréquence : puissance mesurée et théorique",
                        [this](std::vector<std::string>& n, std::vector<std::vector<double>>& c) {
                            if (sweepOmega_.empty()) runSweep();
                            n = {"omega", "power", "theory"};
                            c = {sweepOmega_, sweepPower_, sweepTheory_};
                        }});
    registry_.addScalar({"sweep_slope_now", "Pente du balayage (ln P selon ln ω)", "", [this] { if (sweepOmega_.empty()) runSweep(); return sweepSlope_; }});
}

}  // namespace pl
