#include "CoulombModule.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>

#include <implot.h>

#include "physicslab/core/Constants.hpp"

namespace pl {
namespace {

using electro::coulomb::kCoulomb;
constexpr float kPlusColor[3] = {1.0f, 0.35f, 0.35f};
constexpr float kMinusColor[3] = {0.35f, 0.6f, 1.0f};
constexpr float kTrailColor[3] = {0.8f, 0.8f, 0.8f};
constexpr double kBohr = 5.29177210544e-11;
constexpr double kAlphaMass = 6.6446573357e-27;
constexpr double kGoldMass = 196.966569 * 1.66053906892e-27;
constexpr size_t kMaxTrail = 3000;

}  // namespace

CoulombModule::CoulombModule(const std::string& shaderDir) : shaderDir_(shaderDir) {
    registerQuantities(); reset(); }

CoulombModule::~CoulombModule() {
    if (gpu_.ready()) gpu_.shutdown();
}

const char* CoulombModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Deux charges de même signe se repoussent, deux charges de signes opposés s'attirent, et plus elles sont proches, plus la force est "
                   "grande. Trois histoires : un atome, où l'électron tourne autour du proton comme une planète autour de son étoile, mais "
                   "retenu par l'électricité ; une particule envoyée sur un noyau, qui rebondit d'autant plus fort qu'elle vise le centre ; et un nuage de "
                   "charges des deux signes, où tout bouge en même temps. Plus il y a de charges, plus le calcul devient lourd : "
                   "la carte graphique le fait bien plus vite que le processeur.";
        case Level::Interesse:
            return "La force électrique entre deux charges diminue comme le carré de la distance, exactement comme la gravitation, mais elle peut "
                   "attirer ou repousser. L'électron d'un atome d'hydrogène tourne autour du proton en 0,15 millionième de milliardième de seconde. "
                   "En 1911, Rutherford a envoyé des particules alpha sur de l'or et constaté que certaines rebondissaient en arrière : "
                   "il y avait donc un noyau minuscule et dense. Avec beaucoup de charges, chaque charge ressent toutes les autres : "
                   "le calcul croît comme le carré du nombre de charges.";
        case Level::College:
            return "Loi de Coulomb : F = k q1 q2 / r², avec k = 9 × 10⁹ N·m²/C². Atome de Bohr : la force électrique fournit la force centripète, "
                   "m v² / r = k e² / r², d'où v = √(k e² / m r) ; pour r = 0,53 × 10⁻¹⁰ m l'énergie vaut −13,6 eV. Rutherford : plus le "
                   "paramètre d'impact b est petit, plus l'angle de déviation est grand ; pour b = a il vaut 90°. Les résultats sont "
                   "mesurés dans le logiciel et comparés à la formule.";
        case Level::Lycee:
            return "L'énergie potentielle de deux charges est U = k q1 q2 / r (négative si elles s'attirent). Orbite circulaire : "
                   "μ v² / r = k e² / r², donc T = 2π √(μ r³ / k e²) avec la masse réduite μ = m1 m2 / (m1 + m2) ; énergie totale E = −k e² / 2r. "
                   "Positronium (électron et positron) : μ = m/2, la période est donc √2 fois plus courte que celle de l'hydrogène pour le même rayon (elle varie comme √μ). "
                   "Rutherford : tan(θ/2) = a / b avec a = k q1 q2 / (μ v²) ; approche minimale frontale 2a (à 5 MeV sur de l'or : 46 femtomètres).";
        case Level::Etudiant:
            return "Le mouvement relatif de deux charges est le problème de Kepler avec GM → k |q1 q2| / μ ; la diffusion de Rutherford est "
                   "l'hyperbole correspondante, θ = 2 arctan(a/b), distance minimale r_min = a + √(a² + b²). Pour N charges, E_i = k Σ q_j (r_i − r_j) / "
                   "(r² + ε²)^(3/2), accélération (q_i / m_i) E_i, intégrée par Verlet des vitesses (symplectique, ordre 2) : "
                   "énergie, impulsion et moment cinétique sont conservés. Mesures : période de l'atome à 8 × 10⁻⁷ près, angle de Rutherford à "
                   "4 × 10⁻⁴ près, champ GPU float contre CPU double à 10⁻⁶ près (N = 4000).";
        case Level::Chercheur:
            return "Le shader de gravitation de M7 (a_i = G Σ m_j d / (r² + ε²)^(3/2)) calcule le champ de Coulomb avec G = −k et des charges signées à la "
                   "place des masses ; son potentiel renvoie ½ Σ q_i V_i, l'énergie électrostatique. Le barycentre pondéré par des charges de somme "
                   "nulle n'existe pas : le centrage est désactivé (positions déjà centrées en double côté hôte). Le coût reste O(N²) : "
                   "un arbre de Barnes-Hut ou une méthode multipôle rapide (FMM) donnerait O(N log N) ou O(N). L'adoucissement ε remplace la "
                   "singularité 1/r : sans lui, une paire de signes opposés qui se rapproche donne une force infinie et un pas de temps qui "
                   "doit tendre vers 0 ; avec lui, l'énergie (adoucie) est exactement conservée par Verlet à l'ordre dt².";
    }
    return "";
}

void CoulombModule::frameCamera(Camera& camera) const {
    camera.target[0] = camera.target[1] = camera.target[2] = 0.0f;
    camera.distance = scenario_ == kPlasma ? 26.0f : 19.0f;
    camera.yaw = 0.4f;
    camera.pitch = scenario_ == kPlasma ? 0.4f : 1.2f;
}

Vertex CoulombModule::toScene(const Vec3& x, const float* c) const {
    const auto cl = [](double v) { return static_cast<float>(std::clamp(v, -16.0, 16.0)); };
    return {cl(x.x * sceneScale_), cl(x.z * sceneScale_), cl(-x.y * sceneScale_), c[0], c[1], c[2]};
}

void CoulombModule::reset() {
    using namespace pl::constants;
    t_ = 0.0;
    finished_ = false;
    rMin_ = 1e300;
    measuredAngle_ = -1.0;
    energySeries_.clear(); momentumSeries_.clear(); kernelSeries_.clear(); radiusSeries_.clear();
    trails_.clear();
    if (scenario_ == kAtom) {
        const double a = atomRadius_ * kBohr;
        problem_ = atomKind_ == 0 ? electro::CoulombProblem::circularPair(e, m_p, -e, m_e, a) : electro::CoulombProblem::circularPair(e, m_e, -e, m_e, a);
        const double mu = problem_.mass[0] * problem_.mass[1] / (problem_.mass[0] + problem_.mass[1]);
        period_ = 2.0 * pi * std::sqrt(mu * a * a * a / (kCoulomb * e * e));
        dtAtom_ = period_ / 400.0;
        sceneScale_ = 4.0 / a;
        scaleA_ = a;
    } else if (scenario_ == kRutherford) {
        const double q0 = 79.0 * e, q1 = 2.0 * e;
        const double v = std::sqrt(2.0 * alphaMeV_ * 1e6 * e / kAlphaMass);
        const double mu = kAlphaMass * kGoldMass / (kAlphaMass + kGoldMass);
        scaleA_ = kCoulomb * q0 * q1 / (mu * v * v);
        const double b = impact_ * scaleA_;
        const double dStart = 100.0 * (scaleA_ + b);
        // à la distance de départ la particule a déjà perdu de l'énergie cinétique : on corrige la vitesse (énergie) et le décalage (moment cinétique)
        // pour que v et b soient bien les valeurs à l'infini
        const double v0 = std::sqrt(v * v - 2.0 * kCoulomb * q0 * q1 / (mu * dStart));
        problem_ = electro::CoulombProblem::scattering(q0, kGoldMass, q1, kAlphaMass, v0, b * v / v0, dStart);
        sceneScale_ = 8.0 / (scaleA_ + b);
        vRel0_ = v;
        expectedAngle_ = electro::coulomb::rutherfordAngle(kCoulomb * q0 * q1, mu, v, b);
        expectedRMin_ = scaleA_ + std::sqrt(scaleA_ * scaleA_ + b * b);
        rk45_.relTol = 1e-10;
        rk45_.absTol = 1e-30;
    } else {
        problem_ = electro::CoulombProblem::plasma(plasmaN_, 5, plasmaSpeed_, plasmaSoftening_);
        sceneScale_ = 6.0;
        if (useGpu_ && !gpuTried_) {
            gpuTried_ = true;
            gpuOk_ = gpu_.init(shaderDir_, GpuPrecision::Float);
            if (gpuOk_) gpu_.setCentering(false);
        }
        if (useGpu_ && !gpuOk_) useGpu_ = false;
    }
    rhs_ = problem_.rhs();
    y_ = problem_.initialState();
    energy0_ = problem_.energy(y_);
    p0_ = problem_.momentum(y_);
    const int n = problem_.count();
    trails_.assign(scenario_ == kPlasma ? 1 : n, {});
    field_.assign(3 * static_cast<size_t>(n), 0.0);
    if (scenario_ == kPlasma) computeField();
    sample();
}

void CoulombModule::computeField() {
    const int n = problem_.count();
    if (useGpu_ && gpuOk_) {
        gpu_.setBodies(y_.data(), problem_.charge.data(), n);
        gpu_.compute(-problem_.k, problem_.softening);
        gpu_.readAccelerations(field_.data());
    } else {
        electro::coulomb::fields(y_.data(), problem_.charge.data(), n, problem_.k, problem_.softening, field_.data());
    }
}

void CoulombModule::updatePlasma() {
    using Clock = std::chrono::steady_clock;
    const int n = problem_.count();
    const int steps = std::max(1, static_cast<int>(stepsPerFrame_));
    const auto t0 = Clock::now();
    for (int s = 0; s < steps; ++s) {
        for (int i = 0; i < n; ++i) {
            const double qm = problem_.charge[i] / problem_.mass[i];
            for (int c = 0; c < 3; ++c) y_[3 * n + 3 * i + c] += 0.5 * plasmaDt_ * qm * field_[3 * i + c];
        }
        for (int i = 0; i < 3 * n; ++i) y_[i] += plasmaDt_ * y_[3 * n + i];
        computeField();
        for (int i = 0; i < n; ++i) {
            const double qm = problem_.charge[i] / problem_.mass[i];
            for (int c = 0; c < 3; ++c) y_[3 * n + 3 * i + c] += 0.5 * plasmaDt_ * qm * field_[3 * i + c];
        }
        t_ += plasmaDt_;
    }
    lastStepMs_ = std::chrono::duration<double, std::milli>(Clock::now() - t0).count() / steps;
    sample();
}

void CoulombModule::updateTwoBody(double frameSeconds) {
    if (finished_) return;
    if (scenario_ == kAtom) {
        const double span = std::min(frameSeconds, 0.1) * playback_ * period_;  // `playback_` tours par seconde
        const int steps = std::max(1, static_cast<int>(span / dtAtom_));
        for (int i = 0; i < steps; ++i) t_ += verlet_.step(rhs_, t_, y_, dtAtom_);
    } else {
        const double ab = scaleA_ * (1.0 + impact_);
        double remaining = 0.0;
        {
            const double r = problem_.relativeVector(y_).norm();
            remaining = std::min(frameSeconds, 0.1) * playback_ * std::clamp(r, 0.3 * ab, 30.0 * ab) / vRel0_ * 0.8;
        }
        int guard = 0;
        while (remaining > 0.0 && guard++ < 3000) {
            const double r = problem_.relativeVector(y_).norm();
            const double h = std::min(remaining, std::max(r / vRel0_ / 25.0, 1e-30));
            const double taken = rk45_.step(rhs_, t_, y_, h);
            t_ += taken;
            remaining -= taken;
            rMin_ = std::min(rMin_, problem_.relativeVector(y_).norm());
        }
        const Vec3 rv = problem_.relativeVector(y_), vv = problem_.relativeVelocity(y_);
        if (dot(rv, vv) > 0.0 && rv.norm() > 0.999 * 100.0 * ab) {   // parti loin et s'éloigne : mesure terminée
            finished_ = true;
            const Vec3 v0{vRel0_, 0, 0};
            measuredAngle_ = std::acos(std::clamp(dot(v0, vv) / (v0.norm() * vv.norm()), -1.0, 1.0));
        }
    }
    sample();
}

void CoulombModule::update(double frameSeconds) {
    if (!running_) return;
    if (scenario_ == kPlasma) updatePlasma();
    else updateTwoBody(frameSeconds);
}

void CoulombModule::sample() {
    const int n = problem_.count();
    double u = 0.0;
    if (scenario_ == kPlasma && useGpu_ && gpuOk_) u = gpu_.potentialEnergy();
    else u = problem_.potentialEnergy(y_);
    const double e = problem_.kineticEnergy(y_) + u;
    energySeries_.add(t_, std::max(std::abs(e / energy0_ - 1.0), 1e-16));
    momentumSeries_.add(t_, (problem_.momentum(y_) - p0_).norm() + 1e-30);
    if (scenario_ == kPlasma) kernelSeries_.add(t_, lastStepMs_);
    if (scenario_ != kPlasma) {
        radiusSeries_.add(t_, problem_.relativeVector(y_).norm() / scaleA_);
        for (int i = 0; i < n; ++i) {
            const Vec3 x{y_[3 * i], y_[3 * i + 1], y_[3 * i + 2]};
            trails_[i].push_back(toScene(x, kTrailColor));
            if (trails_[i].size() > kMaxTrail) trails_[i].erase(trails_[i].begin(), trails_[i].begin() + 300);
        }
    }
}

void CoulombModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    bool changed = false;

    ImGui::SeparatorText("Scénario");
    const char* names[3] = {"Atome", "Rutherford", "Plasma"};
    for (int i = 0; i < 3; ++i) {
        if (i > 0) ImGui::SameLine();
        if (ImGui::RadioButton(names[i], scenario_ == i)) { scenario_ = i; changed = true; }
    }
    pushSliderWidth();
    if (scenario_ == kAtom) {
        if (ImGui::RadioButton("Hydrogène", atomKind_ == 0)) { atomKind_ = 0; changed = true; }
        ImGui::SameLine();
        if (ImGui::RadioButton("Positronium", atomKind_ == 1)) { atomKind_ = 1; changed = true; }
        changed |= sliderD(college ? "Rayon (a0)" : "Taille de l'orbite", &atomRadius_, 0.5, 5.0, college ? "%.2f" : "");
        sliderD("Tours par seconde", &playback_, 0.05, 1.0, "%.2f", ImGuiSliderFlags_Logarithmic);
    } else if (scenario_ == kRutherford) {
        changed |= sliderD(college ? "Paramètre d'impact b / a" : "Visée (0 = en plein centre)", &impact_, 0.1, 10.0, college ? "%.2f" : "", ImGuiSliderFlags_Logarithmic);
        if (atLeast(level, Level::Lycee)) changed |= sliderD("Énergie de l'alpha (MeV)", &alphaMeV_, 1.0, 10.0, "%.1f");
        sliderD("Vitesse de lecture", &playback_, 0.2, 5.0, "%.1f", ImGuiSliderFlags_Logarithmic);
    } else {
        double n = plasmaN_;
        if (sliderD(college ? "Nombre de charges" : "Quantité de charges", &n, 20.0, 4000.0, college ? "%.0f" : "", ImGuiSliderFlags_Logarithmic)) { plasmaN_ = 2 * static_cast<int>(n / 2); changed = true; }
        if (atLeast(level, Level::Interesse)) changed |= sliderD(college ? "Agitation (vitesse)" : "Agitation", &plasmaSpeed_, 0.05, 1.0, college ? "%.2f" : "");
        if (atLeast(level, Level::Etudiant)) {
            changed |= sliderD("Adoucissement ε", &plasmaSoftening_, 0.01, 0.2, "%.3f", ImGuiSliderFlags_Logarithmic);
            changed |= sliderD("Pas de temps", &plasmaDt_, 1e-4, 5e-3, "%.1e", ImGuiSliderFlags_Logarithmic);
        }
        sliderD(college ? "Pas par image" : "Vitesse de lecture", &stepsPerFrame_, 1.0, 40.0, college ? "%.0f" : "");
        if (college) {
            ImGui::TextDisabled("Calcul du champ");
            if (ImGui::RadioButton("Processeur (double)", !useGpu_)) { useGpu_ = false; changed = true; }
            ImGui::SameLine();
            if (ImGui::RadioButton("Carte graphique (float)", useGpu_)) { useGpu_ = true; changed = true; }
        } else {
            useGpu_ = true;
        }
    }
    popSliderWidth();
    if (ImGui::Button(running_ ? "Pause" : "Reprendre")) running_ = !running_;
    ImGui::SameLine();
    if (ImGui::Button("Recommencer") || changed) reset();
    if (scenario_ == kPlasma && useGpu_ && !gpuOk_) ImGui::TextColored(ImVec4(1, 0.5f, 0.3f, 1), "GPU indisponible : calcul sur processeur.");
}

void CoulombModule::drawInvariants(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    const double e = problem_.energy(y_);
    if (!college) {
        wrapped(scenario_ == kAtom ? "L'électron reste sur son orbite : rien ne le fait ralentir." :
                scenario_ == kRutherford ? "Plus la particule vise près du centre du noyau, plus elle est déviée." :
                "Chaque charge est poussée ou attirée par toutes les autres, en même temps.");
        return;
    }
    using namespace pl::constants;
    if (scenario_ == kAtom) {
        const double a = scaleA_;
        const double mu = problem_.mass[0] * problem_.mass[1] / (problem_.mass[0] + problem_.mass[1]);
        const double vrel = std::sqrt(kCoulomb * constants::e * constants::e / (mu * a));
        ImGui::Text("Période T = %.5e s", period_);
        ImGui::Text("Vitesse relative = %.4g m/s", vrel);
        ImGui::Text("Énergie = %.5f eV", e / constants::e);
        if (atLeast(level, Level::Lycee)) ImGui::Text("Formule −k e²/2a = %.5f eV", -kCoulomb * constants::e * constants::e / (2 * a) / constants::e);
        ImGui::Text("Écart d'énergie : %.2e", std::abs(e / energy0_ - 1.0));
    } else if (scenario_ == kRutherford) {
        const double ab = scaleA_;
        ImGui::Text("a = k q1 q2 / μ v² = %.4g m", ab);
        ImGui::Text("Approche minimale : prévue %.4g m", expectedRMin_);
        ImGui::Text("   mesurée %.4g m", rMin_ < 1e299 ? rMin_ : 0.0);
        ImGui::Text("Angle prévu θ = %.3f°", expectedAngle_ * 180.0 / pi);
        if (finished_) ImGui::Text("Angle mesuré θ = %.3f° (écart %.1e)", measuredAngle_ * 180.0 / pi, std::abs(measuredAngle_ / expectedAngle_ - 1.0));
        else ImGui::TextDisabled("Angle mesuré : en cours…");
    } else {
        ImGui::Text("N = %d, t = %.3f", problem_.count(), t_);
        ImGui::Text("Énergie %+.4f, écart %.2e", e, std::abs(e / energy0_ - 1.0));
        ImGui::Text("Impulsion : écart %.2e", (problem_.momentum(y_) - p0_).norm());
        ImGui::Text("%.2f ms par pas (%s)", lastStepMs_, useGpu_ && gpuOk_ ? "GPU float" : "CPU double");
        if (atLeast(level, Level::Etudiant)) ImGui::Text("Moment cinétique : %.4f", problem_.angularMomentum(y_).norm());
    }
}

void CoulombModule::drawGraphs(const UiContext& ctx) {
    if (!atLeast(ctx.level, Level::College)) {
        wrapped("Regarde la scène : rouge pour les charges positives, bleu pour les négatives.");
        return;
    }
    if (ImPlot::BeginSubplots("##graphes", 1, 2, ImVec2(-1.0f, -1.0f))) {
        if (scenario_ == kPlasma) {
            if (ImPlot::BeginPlot("Temps de calcul par pas (ms)")) {
                ImPlot::SetupAxes("t", "ms", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                ImPlot::PlotLine(useGpu_ && gpuOk_ ? "GPU" : "CPU", kernelSeries_.x.data(), kernelSeries_.y.data(), kernelSeries_.size(), lineSpec(kPlusColor, kernelSeries_.offset));
                ImPlot::EndPlot();
            }
        } else if (ImPlot::BeginPlot("Distance relative / a")) {
            ImPlot::SetupAxes("t (s)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            if (scenario_ == kRutherford) ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
            ImPlot::PlotLine("r / a", radiusSeries_.x.data(), radiusSeries_.y.data(), radiusSeries_.size(), lineSpec(kBlue, radiusSeries_.offset));
            ImPlot::EndPlot();
        }
        if (ImPlot::BeginPlot("Écart d'énergie |dE/E0|")) {
            ImPlot::SetupAxes("t", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
            ImPlot::PlotLine("énergie", energySeries_.x.data(), energySeries_.y.data(), energySeries_.size(), lineSpec(kPlusColor, energySeries_.offset));
            ImPlot::EndPlot();
        }
        ImPlot::EndSubplots();
    }
}

void CoulombModule::drawScene(Renderer& renderer, const UiContext&) {
    const int n = problem_.count();
    std::vector<Vertex> pos, neg;
    for (int i = 0; i < n; ++i) {
        const Vec3 x{y_[3 * i], y_[3 * i + 1], y_[3 * i + 2]};
        (problem_.charge[i] > 0 ? pos : neg).push_back(toScene(x, problem_.charge[i] > 0 ? kPlusColor : kMinusColor));
    }
    if (scenario_ != kPlasma) {
        for (const auto& tr : trails_)
            if (tr.size() > 1) renderer.draw(Primitive::LineStrip, tr);
    }
    const float size = scenario_ == kPlasma ? (n > 1000 ? 3.0f : 5.0f) : 13.0f;
    if (!pos.empty()) renderer.draw(Primitive::Points, pos, size);
    if (!neg.empty()) renderer.draw(Primitive::Points, neg, size);
}

void CoulombModule::registerQuantities() {
    registry_.onChange([this] { reset(); });
    registry_.number("radius", "Atome", "Rayon (a0)", "Taille de l'orbite", "", &atomRadius_, 0.5, 5.0, Level::Vulgarisation, 2, false, true);
    registry_.number("impact", "Rutherford", "Paramètre d'impact b / a", "Visée (0 = en plein centre)", "", &impact_, 0.1, 10.0, Level::Vulgarisation, 2, true, true);
    registry_.number("alpha", "Rutherford", "Énergie de l'alpha", "", "MeV", &alphaMeV_, 1.0, 10.0, Level::Lycee, 1, false, true);
    registry_.number("agitation", "Plasma", "Agitation (vitesse)", "Agitation", "", &plasmaSpeed_, 0.05, 1.0, Level::Interesse, 2, false, true);
    registry_.number("softening", "Plasma", "Adoucissement ε", "", "", &plasmaSoftening_, 0.01, 0.2, Level::Etudiant, 3, true, true);
    registry_.number("dt", "Plasma", "Pas de temps", "", "s", &plasmaDt_, 0.0001, 0.005, Level::Etudiant, -1, true, true);
    registry_.number("steps", "Lecture", "Pas par image", "Vitesse de lecture", "", &stepsPerFrame_, 1.0, 40.0, Level::Vulgarisation, 0, false, false);
    registry_.number("playback", "Lecture", "Vitesse de lecture", "", "", &playback_, 0.05, 5.0, Level::Vulgarisation, 2, true, false);
    registry_.addSeries({"energy", "Écart d'énergie", "", seriesGetter(&energySeries_)});
    registry_.addSeries({"momentum", "Écart d'impulsion", "", seriesGetter(&momentumSeries_)});
    registry_.addSeries({"kernel", "Temps de calcul par pas", "ms", seriesGetter(&kernelSeries_)});
    registry_.addSeries({"radius", "Distance relative", "", seriesGetter(&radiusSeries_)});
    registry_.choice("scenario", "Scénario", "Scénario (0 atome, 1 Rutherford, 2 plasma)", 2.0, [this] { return static_cast<double>(scenario_); },
                     [this](double v) { scenario_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
    registry_.choice("atom", "Atome", "Atome (0 hydrogène, 1 positronium)", 1.0, [this] { return static_cast<double>(atomKind_); },
                     [this](double v) { atomKind_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
    registry_.choice("plasma_n", "Plasma", "Nombre de charges", 4000.0, [this] { return static_cast<double>(plasmaN_); },
                     [this](double v) { plasmaN_ = 2 * static_cast<int>(v / 2.0); }, true, 20, Level::Vulgarisation);
    registry_.choice("gpu", "Calcul", "Carte graphique (0 non, 1 oui)", 1.0, [this] { return static_cast<double>(useGpu_); },
                     [this](double v) { useGpu_ = static_cast<int>(v); }, true, 0, Level::College);
}

}  // namespace pl
