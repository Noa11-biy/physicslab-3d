#include "RlcModule.hpp"

#include <algorithm>
#include <cmath>

#include <implot.h>

#include "physicslab/core/Constants.hpp"

namespace pl {
namespace {

constexpr double kTwoPi = 2.0 * constants::pi;
constexpr float kRColor[3] = {1.0f, 0.55f, 0.15f};
constexpr float kLColor[3] = {0.75f, 0.50f, 0.95f};
constexpr float kCColor[3] = {0.30f, 0.95f, 0.85f};
constexpr float kSColor[3] = {1.0f, 0.9f, 0.3f};

}  // namespace

RlcModule::RlcModule() {
    registerQuantities();
    reset();
}

void RlcModule::registerQuantities() {
    registry_.onChange([this] { reset(); });
    const auto isForced = [this] { return forced_; };
    // Source (les deux premiers ne sont offerts qu'en régime forcé)
    registry_.addParam({"ratio", "Source", "Fréquence ω / ω0", "Fréquence de la source", "", &ratio_, 0.3, 1.8, false, true, Level::Vulgarisation, 3, isForced});
    registry_.addParam({"U", "Source", "Tension U", "", "V", &sourceVolts_, 0.1, 10.0, true, true, Level::Lycee, 2, isForced});
    // Composants
    registry_.addParam({"R", "Composants", "Résistance R", "Résistance (frottement)", "Ω", &resistance_, 1.0, 1000.0, true, true, Level::Vulgarisation, 1});
    registry_.addParam({"L", "Composants", "Bobine L", "Bobine", "mH", &inductanceMilli_, 1.0, 100.0, true, true, Level::Interesse, 1});
    registry_.addParam({"C", "Composants", "Condensateur C", "Condensateur", "nF", &capacitanceNano_, 10.0, 10000.0, true, true, Level::Interesse, 0});
    registry_.addParam({"speed", "Composants", "Lecture", "", "périodes/s", &periodsPerSecond_, 0.5, 50.0, true, false, Level::Vulgarisation, 1});

    // Mesures instantanées (unités SI)
    const auto at = [this](int which) {
        double q, i, vs, vl;
        state(time_, q, i, vs, vl);
        const electro::SeriesRlc c = circuit();
        switch (which) {
            case 0: return q;
            case 1: return i;
            case 2: return q / c.capacitance;
            case 3: return c.resistance * i;
            case 4: return vl;
            case 5: return vs;
            default: return c.storedEnergy(q, i);
        }
    };
    registry_.addScalar({"t", "Temps", "s", [this] { return time_; }});
    registry_.addScalar({"q", "Charge", "C", [at] { return at(0); }});
    registry_.addScalar({"i", "Courant", "A", [at] { return at(1); }});
    registry_.addScalar({"vC", "Tension du condensateur", "V", [at] { return at(2); }});
    registry_.addScalar({"vR", "Tension de la résistance", "V", [at] { return at(3); }});
    registry_.addScalar({"vL", "Tension de la bobine", "V", [at] { return at(4); }});
    registry_.addScalar({"vS", "Tension de la source", "V", [at] { return at(5); }});
    registry_.addScalar({"energy", "Énergie stockée", "J", [at] { return at(6); }});
    registry_.addScalar({"f0", "Fréquence propre", "Hz", [this] { return circuit().frequency0(); }});
    registry_.addScalar({"Q", "Facteur de qualité", "", [this] { return circuit().quality(); }});
    registry_.addScalar({"kirchhoff", "Écart max de la loi des mailles", "", [this] { return kirchhoffResidual_; }});
    // Courbes (abscisse : périodes propres ; q et i sont normalisées par leur valeur initiale ou maximale)
    registry_.addSeries({"q_norm", "Charge normalisée", "", seriesGetter(&qSeries_)});
    registry_.addSeries({"i_norm", "Courant normalisé", "", seriesGetter(&iSeries_)});
    registry_.addSeries({"vC", "Tension du condensateur", "V", seriesGetter(&vcSeries_)});
    registry_.addSeries({"vR", "Tension de la résistance", "V", seriesGetter(&vrSeries_)});
    registry_.addSeries({"vL", "Tension de la bobine", "V", seriesGetter(&vlSeries_)});
    registry_.addSeries({"vS", "Tension de la source", "V", seriesGetter(&vsSeries_)});
    registry_.addSeries({"energy", "Énergie stockée", "J", seriesGetter(&energySeries_)});
    registry_.addTable({"resonance", "Courbe de résonance : courant et déphasage selon ω / ω0",
                        [this](std::vector<std::string>& n, std::vector<std::vector<double>>& c) {
                            n = {"omega_ratio", "current_over_U_over_R", "phase_deg"};
                            c = {sweepW_, sweepI_, sweepPhase_};
                        }});
}

electro::SeriesRlc RlcModule::circuit() const {
    electro::SeriesRlc c;
    c.inductance = inductanceMilli_ * 1e-3;
    c.capacitance = capacitanceNano_ * 1e-9;
    c.resistance = resistance_;
    return c;
}

const char* RlcModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Un circuit avec une bobine et un condensateur est comme un ressort avec une masse : l'énergie passe sans cesse de l'un à l'autre. Le condensateur chargé "
                   "se vide dans la bobine, la bobine le recharge dans l'autre sens, et ainsi de suite. Une résistance joue le rôle du frottement : elle transforme peu à peu "
                   "l'énergie en chaleur et les oscillations s'éteignent. Si on pousse le circuit au bon rythme avec une source, il oscille de plus en plus fort : c'est la résonance, "
                   "comme pousser une balançoire. C'est ce qui permet à une radio de choisir une station.";
        case Level::Interesse:
            return "Le circuit a une fréquence propre qui ne dépend que de la bobine et du condensateur : plus ils sont grands, plus elle est basse. La résistance fixe la rapidité "
                   "avec laquelle les oscillations s'éteignent : on la résume par le facteur de qualité Q, qui est à peu près le nombre d'oscillations visibles avant l'extinction. "
                   "Un Q élevé donne une résonance très étroite : le circuit ne répond qu'à une fréquence très précise, ce qui rend une radio sélective. À la résonance, la bobine et le "
                   "condensateur se compensent et seule la résistance limite le courant.";
        case Level::College:
            return "Fréquence propre : f0 = 1 / (2π√(LC)). Avec L = 10 mH et C = 100 nF : f0 = 5,03 kHz. Facteur de qualité Q = (1/R)√(L/C) : avec R = 10 Ω, Q = 31,6. En régime "
                   "forcé, le courant maximal vaut I = U/Z avec Z = √(R² + (Lω − 1/Cω)²). À la résonance Z = R et I = U/R. Loi des mailles : à chaque instant, "
                   "u_R + u_L + u_C = u_source ; le logiciel affiche les trois tensions.";
        case Level::Lycee:
            return "Équation du circuit : L q'' + R q' + q/C = U cos(ωt) avec i = q'. C'est la même équation que le ressort amorti forcé (m ↔ L, c ↔ R, k ↔ 1/C). Régime libre : pseudo-pulsation "
                   "ω_d = √(ω0² − γ²), γ = R/2L, amplitude en e^(−γt), et ω_d/γ = √(4Q² − 1). Régime forcé : le courant est en phase avec la source à la résonance ; le déphasage vaut ±45° aux "
                   "fréquences où le courant est tombé à 1/√2 de son maximum. Bande passante : Δω = R/L, soit Q = ω0/Δω.";
        case Level::Etudiant:
            return "Impédance complexe Z = R + j(Lω − 1/Cω) ; amplitude du courant I(ω) = U/|Z|, maximale en ω0 exactement ; amplitude de la charge q(ω) = I/ω maximale à ω_q = √(ω0² − R²/2L²) "
                   "(la tension du condensateur culmine donc sous ω0). Points à demi-puissance ω± = ω0(√(1 + 1/4Q²) ± 1/2Q) : ω+ − ω− = R/L et ω+ω− = ω0². Bilan d'énergie : dW/dt = −R i² + u i, W = "
                   "Li²/2 + q²/2C. Mesures du test : ω0 à 10⁻⁹, largeur de bande R/L à 10⁻¹², déphasage ±45,0000°, chaleur dissipée égale à l'énergie perdue à 10⁻⁶ près (20 pseudo-périodes).";
        case Level::Chercheur:
            return "Le circuit RLC série est l'oscillateur harmonique amorti forcé : sa fonction de transfert q/U = 1/(1/C − Lω² + jRω) a deux pôles s = −γ ± jω_d (régime sous-amorti, Q > 1/2) ; la "
                   "résonance est le passage de la courbe de réponse près du pôle. Les trois résonances (courant en ω0, charge en ω_q, énergie en ω0 √(1 − 1/2Q²)…) ne coïncident que pour Q ≫ 1. "
                   "La loi des mailles est exacte à 10⁻¹⁰ près ici (L di/dt est calculé par différences finies de la solution exacte). Limites : composants idéaux (pas de résistance de bobine, de capacité parasite, "
                   "de non-linéarité du noyau), régime linéaire, source sinusoïdale pure. Reproduction de l'expérience d'arXiv:2308.03315 (bouton « Expérience publiée ») : f0 = 1562,9 Hz contre 1560,5 ± 5,9 Hz ajusté.";
    }
    return "";
}

void RlcModule::frameCamera(Camera& camera) const {
    camera.target[0] = 0.0f;
    camera.target[1] = 2.0f;
    camera.target[2] = 0.0f;
    camera.distance = 16.0f;
    camera.yaw = 0.2f;
    camera.pitch = 0.2f;
}

void RlcModule::state(double t, double& q, double& i, double& vs, double& vl) const {
    problem_.exact(t, q, i);
    const electro::SeriesRlc c = circuit();
    const double w = problem_.forceFrequency;
    vs = forced_ ? sourceVolts_ * std::cos(w * t) : 0.0;
    const double h = 1e-4 / c.omega0();
    double qp, ip, qm, im;
    problem_.exact(t + h, qp, ip);
    problem_.exact(t - h, qm, im);
    vl = c.inductance * (ip - im) / (2.0 * h);
}

void RlcModule::reset() {
    const electro::SeriesRlc c = circuit();
    const double w = ratio_ * c.omega0();
    // libre : capacité chargée à 10 V ; forcé : repos initial
    const double q0 = forced_ ? 0.0 : 10.0 * c.capacitance;
    problem_ = c.toOscillator(forced_ ? sourceVolts_ : 0.0, w, q0, 0.0);
    time_ = 0.0;
    qSeries_.clear(); iSeries_.clear(); vcSeries_.clear(); vrSeries_.clear(); vlSeries_.clear(); vsSeries_.clear(); energySeries_.clear();
    trail_.clear();
    kirchhoffResidual_ = 0.0;
    if (forced_) {
        qScale_ = std::max(c.chargeAmplitude(w, sourceVolts_), 1e-30) * 1.5;
        iScale_ = std::max(c.currentAmplitude(w, sourceVolts_), 1e-30) * 1.5;
        const double iAmp = c.currentAmplitude(w, sourceVolts_);
        vScale_ = std::max({sourceVolts_, iAmp * c.resistance, iAmp * w * c.inductance, iAmp / (w * c.capacitance)}) * 1.2;
    } else {
        qScale_ = q0;
        iScale_ = q0 * c.omega0() * 0.9;
        vScale_ = 10.0;
    }
    // balayage de la courbe de résonance : 0,4 à 1,6 w0
    sweepW_.clear(); sweepI_.clear(); sweepPhase_.clear();
    for (int k = 0; k <= 600; ++k) {
        const double r = 0.4 + 1.2 * k / 600.0;
        const double ww = r * c.omega0();
        sweepW_.push_back(r);
        sweepI_.push_back(c.currentAmplitude(ww, 1.0) * c.resistance);   // I / (V0 / R) : 1 au maximum
        sweepPhase_.push_back(c.phase(ww) * 180.0 / constants::pi);
    }
    sample();
}

void RlcModule::sample() {
    const electro::SeriesRlc c = circuit();
    double q, i, vs, vl;
    state(time_, q, i, vs, vl);
    const double vc = q / c.capacitance, vr = c.resistance * i;
    kirchhoffResidual_ = std::max(kirchhoffResidual_, std::abs(vr + vl + vc - vs) / std::max(vScale_, 1e-30));
    const double tau = time_ * c.omega0() / kTwoPi;   // en périodes propres
    qSeries_.add(tau, q / qScale_);
    iSeries_.add(tau, i / iScale_);
    vcSeries_.add(tau, vc);
    vrSeries_.add(tau, vr);
    vlSeries_.add(tau, vl);
    vsSeries_.add(tau, vs);
    energySeries_.add(tau, std::max(c.storedEnergy(q, i), 1e-30));
    trail_.push_back({static_cast<float>(5.0 * q / qScale_), 2.0f + static_cast<float>(2.0 * i / iScale_), 0.0f, 0.9f, 0.9f, 0.9f});
    if (trail_.size() > 3000) trail_.erase(trail_.begin(), trail_.begin() + 300);
}

void RlcModule::update(double frameSeconds) {
    const electro::SeriesRlc c = circuit();
    const double span = std::min(frameSeconds, 0.1) * periodsPerSecond_ * kTwoPi / c.omega0();
    const int sub = 8;
    for (int s = 0; s < sub; ++s) {
        time_ += span / sub;
        if (s == sub - 1) sample();
    }
}

void RlcModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    bool changed = false;

    ImGui::SeparatorText("Source");
    if (ImGui::RadioButton("Libre (capacité chargée)", !forced_)) { forced_ = false; changed = true; }
    ImGui::SameLine();
    if (ImGui::RadioButton("Forcé (source)", forced_)) { forced_ = true; changed = true; }
    pushSliderWidth();
    changed |= drawParams(registry_, level, "Source");
    ImGui::SeparatorText("Composants");
    changed |= drawParams(registry_, level, "Composants");
    popSliderWidth();
    if (college) {
        if (ImGui::Button("Circuit de référence")) { inductanceMilli_ = 10.0; capacitanceNano_ = 100.0; resistance_ = 10.0; changed = true; }
        ImGui::SameLine();
        if (atLeast(level, Level::Lycee) && ImGui::Button("Expérience publiée")) { inductanceMilli_ = 10.37; capacitanceNano_ = 1000.0; resistance_ = 250.0; changed = true; }
    }
    if (ImGui::Button("Recommencer") || changed) reset();
}

void RlcModule::drawInvariants(const UiContext& ctx) {
    const Level level = ctx.level;
    const electro::SeriesRlc c = circuit();
    if (!atLeast(level, Level::College)) {
        wrapped("L'énergie va et vient entre la bobine (violet) et le condensateur (cyan) ; la résistance (orange) la transforme en chaleur.");
        return;
    }
    ImGui::Text("f0 = %.2f Hz  (ω0 = %.1f rad/s)", c.frequency0(), c.omega0());
    ImGui::Text("Facteur de qualité Q = %.3f", c.quality());
    if (atLeast(level, Level::Lycee)) {
        if (c.quality() > 0.5) ImGui::Text("Pseudo-période = %.4g s, γ = %.1f /s", 2.0 * constants::pi / c.dampedOmega(), c.gamma());
        else ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "Q < 1/2 : pas d'oscillation (apériodique)");
        double lo, hi;
        c.halfPower(lo, hi);
        ImGui::Text("Bande passante : %.1f rad/s (R/L)", hi - lo);
    }
    if (forced_) {
        const double w = ratio_ * c.omega0();
        ImGui::Text("Courant maximal : %.4g A (U/R = %.4g A)", c.currentAmplitude(w, sourceVolts_), sourceVolts_ / c.resistance);
        ImGui::Text("Déphasage du courant : %+.1f°", c.phase(w) * 180.0 / constants::pi);
    }
    if (atLeast(level, Level::Etudiant)) {
        double q, i, vs, vl;
        state(time_, q, i, vs, vl);
        ImGui::Text("Énergie : %.4e J", c.storedEnergy(q, i));
        ImGui::Text("Loi des mailles : écart max %.1e", kirchhoffResidual_);
    }
}

void RlcModule::drawGraphs(const UiContext& ctx) {
    const Level level = ctx.level;
    if (!atLeast(level, Level::College)) {
        wrapped("Regarde les barres colorées : la somme des tensions de la bobine, de la résistance et du condensateur égale celle de la source.");
        return;
    }
    const bool phase = atLeast(level, Level::Lycee);
    if (ImPlot::BeginSubplots("##graphes", 1, forced_ ? (phase ? 3 : 2) : 2, ImVec2(-1.0f, -1.0f))) {
        if (ImPlot::BeginPlot("Charge et courant (normalisés)")) {
            ImPlot::SetupAxes("t (périodes propres)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            if (qSeries_.size() > 0) ImPlot::PlotLine("q", qSeries_.x.data(), qSeries_.y.data(), qSeries_.size(), lineSpec(kCColor, qSeries_.offset));
            if (iSeries_.size() > 0) ImPlot::PlotLine("i", iSeries_.x.data(), iSeries_.y.data(), iSeries_.size(), lineSpec(kRColor, iSeries_.offset));
            ImPlot::EndPlot();
        }
        if (forced_ || true) {
            if (ImPlot::BeginPlot(forced_ ? "Résonance : I / (U/R)" : "Énergie stockée (J)")) {
                if (forced_) {
                    ImPlot::SetupAxes("ω / ω0", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                    ImPlot::PlotLine("courant", sweepW_.data(), sweepI_.data(), static_cast<int>(sweepW_.size()), lineSpec(kBlue, 0));
                    const double x[1] = {ratio_};
                    ImPlot::PlotInfLines("source", x, 1);
                } else {
                    ImPlot::SetupAxes("t (périodes propres)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                    ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
                    if (energySeries_.size() > 0) ImPlot::PlotLine("W", energySeries_.x.data(), energySeries_.y.data(), energySeries_.size(), lineSpec(kLColor, energySeries_.offset));
                }
                ImPlot::EndPlot();
            }
        }
        if (forced_ && phase && ImPlot::BeginPlot("Déphasage du courant (°)")) {
            ImPlot::SetupAxes("ω / ω0", "°", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            ImPlot::PlotLine("φ", sweepW_.data(), sweepPhase_.data(), static_cast<int>(sweepW_.size()), lineSpec(kSColor, 0));
            const double x[1] = {ratio_};
            ImPlot::PlotInfLines("source", x, 1);
            ImPlot::EndPlot();
        }
        ImPlot::EndSubplots();
    }
}

void RlcModule::drawScene(Renderer& renderer, const UiContext&) {
    const electro::SeriesRlc c = circuit();
    double q, i, vs, vl;
    state(time_, q, i, vs, vl);
    const double vc = q / c.capacitance, vr = c.resistance * i;
    const float s = static_cast<float>(3.5 / vScale_);
    // barres : R, L, C, somme, source (hauteur signée, la barre part de y = 2)
    std::vector<Vertex> bars;
    const float base = 2.0f;
    const auto bar = [&](float x, double v, const float* col) {
        const float h = std::clamp(static_cast<float>(v) * s, -3.5f, 3.5f);
        for (int k = -1; k <= 1; ++k) {
            bars.push_back({x + 0.06f * k, base, 0.0f, col[0], col[1], col[2]});
            bars.push_back({x + 0.06f * k, base + h, 0.0f, col[0], col[1], col[2]});
        }
    };
    bar(-9.0f, vr, kRColor);
    bar(-8.0f, vl, kLColor);
    bar(-7.0f, vc, kCColor);
    bar(-5.5f, vr + vl + vc, kBlue);
    bar(-4.5f, vs, kSColor);
    const float axis[3] = {0.4f, 0.4f, 0.4f};
    bars.push_back({-9.6f, base, 0.0f, axis[0], axis[1], axis[2]});
    bars.push_back({-4.0f, base, 0.0f, axis[0], axis[1], axis[2]});
    renderer.draw(Primitive::Lines, bars);
    // portrait de phase (q, i) : cadre et trace
    std::vector<Vertex> frame;
    const float g[3] = {0.35f, 0.35f, 0.4f};
    for (int k = 0; k < 4; ++k) {
        const float x0[4] = {-5.0f, 5.0f, 5.0f, -5.0f}, y0[4] = {0.0f, 0.0f, 4.0f, 4.0f};
        frame.push_back({x0[k] + 2.0f, y0[k], 0.0f, g[0], g[1], g[2]});
        frame.push_back({x0[(k + 1) % 4] + 2.0f, y0[(k + 1) % 4], 0.0f, g[0], g[1], g[2]});
    }
    renderer.draw(Primitive::Lines, frame);
    std::vector<Vertex> shifted = trail_;
    for (Vertex& v : shifted) v.x += 2.0f;
    if (shifted.size() > 1) renderer.draw(Primitive::LineStrip, shifted);
    if (!shifted.empty()) {
        std::vector<Vertex> head{shifted.back()};
        head[0].r = 1.0f; head[0].g = 0.4f; head[0].b = 0.4f;
        renderer.draw(Primitive::Points, head, 9.0f);
    }
}

}  // namespace pl
