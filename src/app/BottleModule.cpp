#include "BottleModule.hpp"

#include <algorithm>
#include <cmath>

#include <implot.h>

#include "physicslab/core/Constants.hpp"

namespace pl {
namespace {

using electro::Particle;

constexpr float kTrappedColor[3] = {0.30f, 0.95f, 0.85f};
constexpr float kLostColor[3] = {1.0f, 0.55f, 0.15f};
constexpr float kTrackedColor[3] = {1.0f, 1.0f, 1.0f};
constexpr float kLineColor[3] = {0.55f, 0.35f, 0.35f};
constexpr float kRadialExaggeration = 3.0f;   // rayon de Larmor central représenté par 3 unités de scène
constexpr float kHalfLengthScene = 10.0f;     // demi-longueur de la bouteille dans la scène

}  // namespace

BottleModule::BottleModule() {
    registerQuantities(); reset(); }

const char* BottleModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Une bouteille magnétique piège des particules chargées sans paroi : le champ est plus fort aux deux bouts, et "
                   "les particules y rebondissent comme sur un miroir, en spiralant autour des lignes de champ. Celles qui "
                   "avancent presque tout droit le long du champ passent entre les mailles et s'échappent. C'est le même principe que les "
                   "ceintures de Van Allen autour de la Terre. Ici, la plupart des particules (cyan) restent prisonnières, les autres (orange) sortent.";
        case Level::Interesse:
            return "Dans une bouteille magnétique, une particule qui spirale vers un bout où le champ se resserre ralentit le long du "
                   "champ, s'arrête, puis repart en arrière : elle est réfléchie. Son énergie ne change pas, seule la répartition "
                   "entre tourner et avancer change. Plus la particule tourne vite par rapport à ce qu'elle avance, mieux elle est piégée. "
                   "Un rapport de miroir de 2 (champ doublé aux bouts) retient environ 71 % des particules, un rapport de 4 en retient 87 %.";
        case Level::College:
            return "Le moment magnétique μ = m v⊥² / (2B) reste presque constant quand la particule va vers un champ plus fort : "
                   "comme B augmente, v⊥ augmente et v∥ diminue (l'énergie totale ne change pas). Elle rebrousse chemin quand v∥ = 0. "
                   "Le rapport de miroir est R = B_max / B_min. Une particule est piégée si sin²θ ≥ 1/R (θ : angle entre sa vitesse et le champ au "
                   "centre). Avec R = 2, l'angle critique est 45° et la fraction perdue est 29,3 %.";
        case Level::Lycee:
            return "Énergie conservée : v∥² + v⊥² = v². Moment magnétique conservé : v⊥² / B = constante, donc v∥²(z) = v² − v⊥,0² B(z)/B0. "
                   "Réflexion à B(z_m) = B0 / sin²θ. Cône de perte : θ_c = arcsin(1/√R) ; pour une distribution isotrope, la fraction "
                   "piégée est cos θ_c = √((R−1)/R). Dans le champ parabolique B(z) = B0 (1 + (R−1) z²/L²) le rebond est un mouvement "
                   "harmonique en z : z_m = L cotθ / √(R−1), période T_b = 2πL / (v sinθ √(R−1)), la même quelle que soit l'amplitude.";
        case Level::Etudiant:
            return "Le moment μ est un invariant adiabatique : dμ/dt = O(ε) μ avec ε = r_L / L_B, L_B = B/|∇B|. Le champ paraxial "
                   "B_z(z) = B0 (1 + (R−1) z²/L²), B_r = −(r/2) ∂B_z/∂z vérifie ∇·B = 0. La force sur le centre-guide est −μ ∂B/∂z ; "
                   "z'' = −μ/m ∂B/∂z = −ω_b² z avec ω_b = v sinθ √(R−1)/L. Simulation de chaque particule par la méthode de Boris "
                   "(E0), qui conserve |v| à l'arrondi près. Mesures du test : μ varie de 0,03 %, z_m et T_b à 0,02 % et 0,01 % de la "
                   "prédiction, fraction perdue 0,2933 contre 0,2929 (R = 2) et 0,1333 contre 0,1340 (R = 4).";
        case Level::Chercheur:
            return "Le cône de perte classique néglige le champ électrique propre du plasma, qui piège en plus des particules à faible μ "
                   "(Einkemmer et al., arXiv:2607.26479, § 3). Ici, particules sans collisions ni champ E : la prédiction est exacte à "
                   "l'ordre adiabatique. La conservation de μ n'est qu'asymptotique (série de Kruskal) : à r_L/L = 0,015 l'oscillation de μ "
                   "reste sous 0,05 % (0,03 % mesuré), et croît avec r_L/L_B. Le champ paraxial n'est que du premier ordre en r : "
                   "∇·B = 0 y est vérifié (2,6 × 10⁻¹² mesuré) mais ∇×B ≠ 0 en toute rigueur (de l'ordre de r/L²), négligeable à cet ordre.";
    }
    return "";
}

void BottleModule::frameCamera(Camera& camera) const {
    camera.target[0] = camera.target[1] = camera.target[2] = 0.0f;
    camera.distance = 28.0f;
    camera.yaw = 0.5f;
    camera.pitch = 0.35f;
}

Vertex BottleModule::toScene(const Vec3& x, const float* c) const {
    // (x, y, z) -> (z, x, y) : l'axe de la bouteille est horizontal, la rotation reste directe.
    const float sz = kHalfLengthScene / static_cast<float>(bottle_.length);
    const auto cl = [](double v) { return static_cast<float>(std::clamp(v, -16.0, 16.0)); };
    return {cl(x.z * sz), cl(x.x * radialScale_), cl(x.y * radialScale_), c[0], c[1], c[2]};
}

void BottleModule::reset() {
    using namespace pl::constants;
    p0_.charge = species_ == 0 ? e : -e;
    p0_.mass = species_ == 0 ? m_p : m_e;
    bottle_.B0 = B0_;
    bottle_.R = mirrorRatio_;
    bottle_.length = length_;
    field_ = bottle_.fieldFunction();
    const double v = speedKms_ * 1e3;
    larmor_ = electro::gyroRadius(p0_.charge, p0_.mass, B0_, v);
    radialScale_ = kRadialExaggeration / larmor_;
    const double tMin = electro::cyclotronPeriod(p0_.charge, p0_.mass, B0_ * mirrorRatio_);
    dt_ = tMin / 24.0;

    const double alphaC = bottle_.lossConeAngle();
    totalSteps_ = static_cast<long long>(4.0 * bottle_.bouncePeriod(v, alphaC) / dt_);

    // Ensemble isotrope : |cos α| régulièrement réparti (suite de Weyl), phases de gyration et sens de v∥ pseudo-aléatoires.
    ensemble_.assign(std::max(count_, 1), Tracer{});
    for (size_t i = 0; i < ensemble_.size(); ++i) {
        const double ca = std::fmod(0.5 + 0.6180339887498949 * static_cast<double>(i + 1), 1.0);
        const double sa = std::sqrt(1.0 - ca * ca);
        const double phi = 2.0 * pi * std::fmod(0.7548776662466927 * static_cast<double>(i + 1), 1.0);
        const double sign = (i % 2 == 0) ? 1.0 : -1.0;
        Particle p = p0_;
        p.x = {0, 0, 0};
        p.v = {v * sa * std::cos(phi), v * sa * std::sin(phi), sign * v * ca};
        ensemble_[i].p = p;
        ensemble_[i].lost = false;
    }
    const double a = trackedDeg_ * pi / 180.0;
    tracked_.p = p0_;
    tracked_.p.x = {0, 0, 0};
    tracked_.p.v = {v * std::sin(a), 0.0, v * std::cos(a)};
    tracked_.lost = false;
    mu0_ = electro::magneticMoment(tracked_.p, field_(tracked_.p.x, 0.0).B);
    zmaxSeen_ = 0.0;
    muMin_ = muMax_ = mu0_;
    crossings_.clear();
    prevZ_ = 0.0;
    lostCount_ = 0;
    step_ = 0;
    trail_.clear();
    zSeries_.clear(); muSeries_.clear(); lostSeries_.clear(); theorySeries_.clear();
    sample();
}

void BottleModule::stepAll() {
    const double t = static_cast<double>(step_) * dt_;
    for (Tracer& tr : ensemble_) {
        if (tr.lost) continue;
        electro::borisStep(tr.p, field_, t, dt_);
        if (std::abs(tr.p.x.z) > bottle_.length) {
            tr.lost = true;
            ++lostCount_;
        }
    }
    if (!tracked_.lost) {
        electro::borisStep(tracked_.p, field_, t, dt_);
        const double z = tracked_.p.x.z;
        zmaxSeen_ = std::max(zmaxSeen_, std::abs(z));
        const double mu = electro::magneticMoment(tracked_.p, field_(tracked_.p.x, t).B);
        muMin_ = std::min(muMin_, mu);
        muMax_ = std::max(muMax_, mu);
        if (prevZ_ < 0.0 && z >= 0.0) crossings_.push_back(static_cast<double>(step_ + 1) * dt_);
        prevZ_ = z;
        if (std::abs(z) > bottle_.length) tracked_.lost = true;
    }
    ++step_;
}

void BottleModule::sample() {
    const double t = static_cast<double>(step_) * dt_;
    const double tb = bottle_.bouncePeriod(speedKms_ * 1e3, bottle_.lossConeAngle());
    const double x = t / tb;
    zSeries_.add(x, tracked_.p.x.z / bottle_.length);
    muSeries_.add(x, electro::magneticMoment(tracked_.p, field_(tracked_.p.x, t).B) / mu0_ - 1.0);
    lostSeries_.add(x, static_cast<double>(lostCount_) / static_cast<double>(ensemble_.size()));
    theorySeries_.add(x, 1.0 - bottle_.trappedFraction());
    trail_.push_back(toScene(tracked_.p.x, kTrackedColor));
    if (trail_.size() > 2500) trail_.erase(trail_.begin(), trail_.begin() + 250);
}

void BottleModule::update(double) {
    if (!running_ || step_ >= totalSteps_) return;
    const long long n = std::min<long long>(static_cast<long long>(stepsPerFrame_), totalSteps_ - step_);
    for (long long i = 0; i < n; ++i) {
        stepAll();
        if (step_ % 4 == 0) sample();
    }
}

void BottleModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    bool changed = false;

    ImGui::SeparatorText("Bouteille");
    pushSliderWidth();
    changed |= sliderD(college ? "Rapport de miroir R" : "Force des miroirs", &mirrorRatio_, 1.2, 8.0, college ? "%.2f" : "");
    if (atLeast(level, Level::Interesse))
        changed |= sliderD(college ? "Champ central B0 (T)" : "Champ central", &B0_, 0.01, 1.0, college ? "%.3f" : "", ImGuiSliderFlags_Logarithmic);
    if (college) changed |= sliderD("Demi-longueur L (m)", &length_, 1.0, 20.0, "%.1f");
    ImGui::SeparatorText("Particules");
    if (college) {
        if (ImGui::RadioButton("Proton", species_ == 0)) { species_ = 0; changed = true; }
        ImGui::SameLine();
        if (ImGui::RadioButton("Électron", species_ == 1)) { species_ = 1; changed = true; }
        changed |= sliderD("Vitesse (km/s)", &speedKms_, 50.0, 20000.0, "%.0f", ImGuiSliderFlags_Logarithmic);
        double c = count_;
        if (sliderD("Nombre de particules", &c, 20.0, 400.0, "%.0f")) { count_ = static_cast<int>(c); changed = true; }
    }
    if (atLeast(level, Level::Interesse))
        changed |= sliderD(college ? "Angle v-B suivi (°)" : "Inclinaison de la particule suivie", &trackedDeg_, 10.0, 90.0, college ? "%.0f" : "");
    sliderD("Lecture (pas par image)", &stepsPerFrame_, 5.0, 400.0, "%.0f", ImGuiSliderFlags_Logarithmic);
    popSliderWidth();

    if (ImGui::Button(running_ ? "Pause" : "Reprendre")) running_ = !running_;
    ImGui::SameLine();
    if (ImGui::Button("Recommencer") || changed) reset();
    if (step_ >= totalSteps_) ImGui::TextDisabled("Terminé.");
    ImGui::TextDisabled("Échelle radiale dilatée x%.0f (axe z à l'échelle de L).",
                        static_cast<double>(radialScale_) / (kHalfLengthScene / length_));
}

void BottleModule::drawInvariants(const UiContext& ctx) {
    const Level level = ctx.level;
    const double lostFrac = static_cast<double>(lostCount_) / static_cast<double>(ensemble_.size());
    const double theory = 1.0 - bottle_.trappedFraction();
    ImGui::Text("Particules perdues : %d sur %zu (%.1f %%)", lostCount_, ensemble_.size(), 100.0 * lostFrac);
    if (!atLeast(level, Level::College)) {
        wrapped("Les particules qui avancent presque tout droit le long du champ s'échappent par les bouts.");
        return;
    }
    ImGui::Text("Prévu par le cône de perte : %.1f %%", 100.0 * theory);
    ImGui::Text("Angle critique θc = %.1f°", bottle_.lossConeAngle() * 180.0 / constants::pi);
    if (atLeast(level, Level::Lycee)) {
        const double v = speedKms_ * 1e3, a = trackedDeg_ * constants::pi / 180.0;
        ImGui::Spacing();
        ImGui::TextDisabled("Particule suivie (angle %.0f°)", trackedDeg_);
        if (a < bottle_.lossConeAngle()) {
            ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "Dans le cône de perte : elle sort.");
        } else {
            ImGui::Text("Rebroussement : prévu %.3f m, mesuré %.3f m", bottle_.mirrorPoint(a), zmaxSeen_);
            ImGui::Text("Période de rebond : prévue %.4g s", bottle_.bouncePeriod(v, a));
            if (crossings_.size() >= 2)
                ImGui::Text("   mesurée %.4g s", (crossings_.back() - crossings_.front()) / static_cast<double>(crossings_.size() - 1));
        }
        ImGui::Text("Rayon de Larmor au centre : %.4g m (L = %.1f m)", larmor_, length_);
    }
    if (atLeast(level, Level::Etudiant))
        ImGui::Text("μ : de %+.3f %% à %+.3f %%", 100.0 * (muMin_ / mu0_ - 1.0), 100.0 * (muMax_ / mu0_ - 1.0));
}

void BottleModule::drawGraphs(const UiContext& ctx) {
    const Level level = ctx.level;
    if (!atLeast(level, Level::College)) {
        wrapped("Regarde la scène : en cyan, les particules piégées ; en orange, celles qui sont sorties. La particule blanche laisse sa trace.");
        return;
    }
    const bool mu = atLeast(level, Level::Etudiant);
    if (ImPlot::BeginSubplots("##graphes", 1, mu ? 3 : 2, ImVec2(-1.0f, -1.0f))) {
        if (ImPlot::BeginPlot("Particule suivie : z / L")) {
            ImPlot::SetupAxes("t / T(θc)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            if (zSeries_.size() > 0) ImPlot::PlotLine("z / L", zSeries_.x.data(), zSeries_.y.data(), zSeries_.size(), lineSpec(kTrackedColor, zSeries_.offset));
            ImPlot::EndPlot();
        }
        if (ImPlot::BeginPlot("Fraction perdue")) {
            ImPlot::SetupAxes("t / T(θc)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            if (lostSeries_.size() > 0) ImPlot::PlotLine("mesurée", lostSeries_.x.data(), lostSeries_.y.data(), lostSeries_.size(), lineSpec(kLostColor, lostSeries_.offset));
            if (theorySeries_.size() > 0) ImPlot::PlotLine("cône de perte", theorySeries_.x.data(), theorySeries_.y.data(), theorySeries_.size(), lineSpec(kBlue, theorySeries_.offset));
            ImPlot::EndPlot();
        }
        if (mu && ImPlot::BeginPlot("Moment magnétique : μ/μ0 − 1")) {
            ImPlot::SetupAxes("t / T(θc)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            if (muSeries_.size() > 0) ImPlot::PlotLine("μ/μ0 − 1", muSeries_.x.data(), muSeries_.y.data(), muSeries_.size(), lineSpec(kTrappedColor, muSeries_.offset));
            ImPlot::EndPlot();
        }
        ImPlot::EndSubplots();
    }
}

void BottleModule::drawScene(Renderer& renderer, const UiContext&) {
    const float sz = kHalfLengthScene / static_cast<float>(bottle_.length);
    // lignes de champ : r(z) = r0 sqrt(B0 / Bz(z)), conservation du flux (4 azimuts, 3 rayons)
    std::vector<Vertex> lines;
    for (int ring = 1; ring <= 3; ++ring) {
        const double r0 = ring * larmor_ * 1.2;
        for (int az = 0; az < 4; ++az) {
            const double c = std::cos(az * 1.5707963267948966), s = std::sin(az * 1.5707963267948966);
            for (int i = 0; i < 40; ++i) {
                Vec3 a, b;
                const double z0 = bottle_.length * (-1.0 + 2.0 * i / 40.0), z1 = bottle_.length * (-1.0 + 2.0 * (i + 1) / 40.0);
                const double ra = r0 * std::sqrt(bottle_.B0 / bottle_.Bz(z0)), rb = r0 * std::sqrt(bottle_.B0 / bottle_.Bz(z1));
                a = {ra * c, ra * s, z0};
                b = {rb * c, rb * s, z1};
                lines.push_back(toScene(a, kLineColor));
                lines.push_back(toScene(b, kLineColor));
            }
        }
    }
    renderer.draw(Primitive::Lines, lines);

    // champ de vecteurs : flèches de B dans le plan y = 0, longueur et couleur selon |B|
    std::vector<Vertex> arrows;
    for (int iz = -4; iz <= 4; ++iz) {
        for (int ix = -2; ix <= 2; ++ix) {
            if (ix == 0 && iz % 2 != 0) continue;
            const Vec3 x{ix * larmor_ * 1.4, 0.0, iz * bottle_.length / 4.0};
            const electro::Fields f = bottle_.fields(x);
            const double bn = f.B.norm();
            const float k = static_cast<float>((bn / (bottle_.B0 * bottle_.R)));  // 0..1
            const float col[3] = {0.35f + 0.65f * k, 0.45f + 0.15f * (1.0f - k), 1.0f - 0.7f * k};
            const Vec3 d = f.B / bn;
            // flèche dessinée en coordonnées de scène : direction (Bz, Bx radial dilaté)
            const Vertex a = toScene(x, col);
            const float lenScene = 0.9f + 0.9f * k;
            const float dx = static_cast<float>(d.z) * lenScene;
            // pente réelle de la ligne : dr/dz = B_r / B_z, convertie dans l'échelle de scène
            const float slope = static_cast<float>(d.x / d.z) * static_cast<float>(radialScale_) / sz;
            Vertex b = a;
            b.x += dx;
            b.y += dx * slope;
            arrows.push_back(a);
            arrows.push_back(b);
            const float hx = -0.25f * dx;
            const float hy = 0.1f * std::abs(dx);
            for (int sgn = -1; sgn <= 1; sgn += 2) {
                arrows.push_back(b);
                Vertex h = b;
                h.x += hx;
                h.y += hx * slope + sgn * hy;
                arrows.push_back(h);
            }
        }
    }
    renderer.draw(Primitive::Lines, arrows);

    // plans des miroirs (|z| = L)
    std::vector<Vertex> ends;
    const float wall[3] = {0.5f, 0.5f, 0.5f};
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 24; ++i) {
            const double a0 = 2.0 * constants::pi * i / 24, a1 = 2.0 * constants::pi * (i + 1) / 24;
            const double r = larmor_ * 3.6 / std::sqrt(bottle_.R);
            ends.push_back(toScene({r * std::cos(a0), r * std::sin(a0), s * bottle_.length}, wall));
            ends.push_back(toScene({r * std::cos(a1), r * std::sin(a1), s * bottle_.length}, wall));
        }
    renderer.draw(Primitive::Lines, ends);

    std::vector<Vertex> kept, gone;
    for (const Tracer& tr : ensemble_) (tr.lost ? gone : kept).push_back(toScene(tr.p.x, tr.lost ? kLostColor : kTrappedColor));
    if (!kept.empty()) renderer.draw(Primitive::Points, kept, 4.0f);
    if (!gone.empty()) renderer.draw(Primitive::Points, gone, 4.0f);
    if (trail_.size() > 1) renderer.draw(Primitive::LineStrip, trail_);
    std::vector<Vertex> head{toScene(tracked_.p.x, kTrackedColor)};
    renderer.draw(Primitive::Points, head, 9.0f);
}

void BottleModule::registerQuantities() {
    registry_.onChange([this] { reset(); });
    registry_.number("R", "Bouteille", "Rapport de miroir R", "Force des miroirs", "", &mirrorRatio_, 1.2, 8.0, Level::Vulgarisation, 2, false, true);
    registry_.number("B0", "Bouteille", "Champ central B0", "Champ central", "T", &B0_, 0.01, 1.0, Level::Interesse, 3, true, true);
    registry_.number("L", "Bouteille", "Demi-longueur L", "", "m", &length_, 1.0, 20.0, Level::College, 1, false, true);
    registry_.number("speed", "Particules", "Vitesse", "", "km/s", &speedKms_, 50.0, 20000.0, Level::Interesse, 0, true, true);
    registry_.number("tracked", "Particules", "Angle v-B suivi", "Inclinaison de la particule suivie", "deg", &trackedDeg_, 10.0, 90.0, Level::Interesse, 0, false, true);
    registry_.number("play", "Calcul", "Lecture", "", "pas/image", &stepsPerFrame_, 5.0, 400.0, Level::Vulgarisation, 0, true, false);
    registry_.addScalar({"lost_count", "Particules perdues", "", [this] { return static_cast<double>(lostCount_); }});
    registry_.addSeries({"z", "Position de la particule suivie", "", seriesGetter(&zSeries_)});
    registry_.addSeries({"mu", "Moment magnétique (écart relatif)", "", seriesGetter(&muSeries_)});
    registry_.addSeries({"lost", "Fraction perdue", "", seriesGetter(&lostSeries_)});
    registry_.addSeries({"lost_theory", "Fraction perdue (théorie)", "", seriesGetter(&theorySeries_)});
    registry_.choice("species", "Particules", "Particule (0 proton, 1 électron)", 1.0, [this] { return static_cast<double>(species_); },
                     [this](double v) { species_ = static_cast<int>(v); }, true, 0, Level::Interesse);
    registry_.choice("count", "Particules", "Nombre de particules", 400.0, [this] { return static_cast<double>(count_); },
                     [this](double v) { count_ = static_cast<int>(v); }, true, 20, Level::Interesse);
}

}  // namespace pl
