#include "FdtdModule.hpp"

#include <algorithm>
#include <cmath>

#include <implot.h>

#include "physicslab/core/Constants.hpp"
#include "physicslab/render/FieldPlot.hpp"

namespace pl {
namespace {

namespace fdtd = electro::fdtd;
constexpr int kCells1D = 1500;
constexpr double kDx1D = 1e-3;          // 1 mm
constexpr int kNodes2D = 200;
constexpr double kLambda2D = 0.03;      // 3 cm : 10 GHz
constexpr float kBoxColor[3] = {0.9f, 0.7f, 0.3f};
constexpr float kPmlColor[3] = {0.5f, 0.5f, 0.55f};

void addLine(std::vector<Vertex>& v, float x0, float y0, float z0, float x1, float y1, float z1, const float* c) {
    v.push_back({x0, y0, z0, c[0], c[1], c[2]});
    v.push_back({x1, y1, z1, c[0], c[1], c[2]});
}

}  // namespace

FdtdModule::FdtdModule() {
    registerQuantities(); reset(); }

const char* FdtdModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "La lumière, les ondes radio et les micro-ondes sont la même chose : des ondes électromagnétiques. Ici l'ordinateur les calcule case par case, comme "
                   "des vagues sur une grille. Quand l'onde arrive sur un matériau transparent comme du verre, une partie rebondit et une partie passe en ralentissant. "
                   "Si le bord de la grille est un mur, l'onde revient et brouille tout ; si le bord est une « éponge » spéciale (la PML), l'onde disparaît sans retour, comme "
                   "si l'espace continuait à l'infini.";
        case Level::Interesse:
            return "Une onde électromagnétique avance à la vitesse de la lumière dans le vide, plus lentement dans un matériau : dans un matériau d'indice 2, elle va deux fois "
                   "moins vite et sa longueur d'onde est deux fois plus courte. À l'entrée d'un tel matériau, un tiers de l'amplitude est renvoyé (en s'inversant), deux "
                   "tiers passent. Pour simuler l'espace libre sur un ordinateur, il faut absorber l'onde au bord de la grille sans la réfléchir : c'est le rôle de la couche "
                   "parfaitement adaptée, inventée en 1994 par Bérenger.";
        case Level::College:
            return "Dans le vide, v = c = 3 × 10⁸ m/s ; dans un matériau d'indice n, v = c/n et λ = λ0/n. Pour un faisceau qui arrive de face sur un matériau d'indice n "
                   "depuis l'air, l'amplitude du champ électrique réfléchi vaut r = (1 − n)/(1 + n) et celle du champ transmis t = 2/(1 + n). Pour n = 2 : r = −1/3, t = 2/3. L'énergie "
                   "réfléchie est r² = 1/9 et la transmise 8/9. Les valeurs mesurées par le logiciel sont comparées à ces formules.";
        case Level::Lycee:
            return "Équations de Maxwell dans un milieu d'indice n sans charge : ε ∂E/∂t = rot H et μ0 ∂H/∂t = −rot E ; en 1D, ε ∂E/∂t = ∂H/∂x. La grille de Yee place E et H "
                   "décalés d'une demi-case et d'un demi-pas de temps : on avance H avec E, puis E avec H. Stabilité : c Δt ≤ Δx en 1D. Réflexion à l'interface : R = r² = ((n1 − n2)/(n1 + n2))², "
                   "T = (n2/n1) t², avec R + T = 1 (conservation de l'énergie). Loi du pas magique : à c Δt = Δx, l'impulsion se propage sans la moindre déformation.";
        case Level::Etudiant:
            return "Schéma de Yee 1D : H_{i+½}^{n+½} = H_{i+½}^{n−½} + (Δt/μ0Δx)(E_{i+1}^n − E_i^n) ; E_i^{n+1} = E_i^n + (Δt/εΔx)(H_{i+½}^{n+½} − H_{i−½}^{n+½}). Dispersion : "
                   "sin(ωΔt/2) = S sin(kΔx/2) avec S = cΔt/Δx (même loi que la corde et la cuve de la partie Ondes). Interface : l'écart à Fresnel est d'ordre 2 en Δx/λ. PML de Bérenger : "
                   "σ(ρ) = σ_max (ρ/δ)^m, σ* = σ μ0/ε0, σ_max = −(m+1) ln R(0) / (2 η δ). Mesures : pas magique à 7 × 10⁻¹⁶, période de cavité à 10⁻⁸ près, énergie conservée à 8 × 10⁻¹⁵, "
                   "r = −0,33355 (−1/3), t = 0,66678 (2/3), réflexion de la PML 1,07 fois la cible à 10⁻².";
        case Level::Chercheur:
            return "Pour un maillage de Yee, l'interface de permittivité se répartit sur une couche d'une maille et les coefficients de Fresnel discrets s'écartent des exacts en O((Δx/λ)²) "
                   "(Makarov et Shcheglov, arXiv:2512.14863). La PML à champs séparés (TM_z : E_z = E_zx + E_zy) est adaptée dans le continu pour toute fréquence et tout angle ; "
                   "sa réflexion numérique vient de la discrétisation du profil de σ, qui diminue en augmentant l'ordre m ou l'épaisseur. À incidence rasante et pour les ondes évanescentes la PML "
                   "à champs séparés se dégrade (CPML de Roden et Gedney, UPML de Gedney : non faits ici). Limites : pas de dispersion en fréquence du milieu, pas de TE_z, 2D seulement pour "
                   "l'onde plane en champ lointain, bloc de diélectrique à l'intérieur de la zone utile (jamais dans la PML).";
    }
    return "";
}

void FdtdModule::frameCamera(Camera& camera) const {
    camera.target[0] = camera.target[1] = camera.target[2] = 0.0f;
    camera.distance = scenario_ == kSlab1D ? 20.0f : 18.0f;
    camera.yaw = scenario_ == kSlab1D ? 0.15f : 0.5f;
    camera.pitch = scenario_ == kSlab1D ? 0.25f : 0.8f;
}

void FdtdModule::reset() {
    if (scenario_ == kSlab1D) {
        y1_ = std::make_unique<fdtd::Yee1D>(kCells1D, kDx1D, courant_);
        if (pml_) y1_->setPml(20, 20, 3, 1e-6);
        y1_->setRelativePermittivity(interfaceNode_, slabEnd_, epsilonR_);
        trA_.clear(); trB_.clear(); trT_.clear();
        incident_ = reflected_ = transmitted_ = 0.0;
        measured_ = false;
        steps1D_ = 0;
        probeASeries_.clear();
        probeBSeries_.clear();
        profile_.assign(kCells1D + 1, 0.0);
    } else {
        const double dx = kLambda2D / lambdaCells_;
        y2_ = std::make_unique<fdtd::Yee2D>(kNodes2D, kNodes2D, dx, 0.95);
        if (pml_) y2_->setPml(12, 3, 1e-6);
        y2_->setRelativePermittivityBox(115, 55, 165, 145, epsilonR_);
        steps2D_ = 0;
        maxAbs_ = 1e-3;
        energySeries_.clear();
        probe2Series_.clear();
        field2_.assign(static_cast<size_t>(kNodes2D) * kNodes2D, 0.0);
    }
}

void FdtdModule::step1D() {
    // impulsion gaussienne (largeur 40 mailles, retard 160) : la même que dans test_fdtd
    const double tc = fdtd::lightSpeed() * y1_->time() / kDx1D;
    y1_->addToE(srcNode_, std::exp(-((tc - 160.0) / 40.0) * ((tc - 160.0) / 40.0)));
    y1_->step();
    ++steps1D_;
    const double tn = fdtd::lightSpeed() * y1_->time() / kDx1D;
    trT_.push_back(tn);
    trA_.push_back(y1_->ez[probeA_]);
    trB_.push_back(y1_->ez[probeB_]);
    if (steps1D_ % 6 == 0) {
        probeASeries_.add(tn, y1_->ez[probeA_]);
        probeBSeries_.add(tn, y1_->ez[probeB_]);
    }
}

void FdtdModule::measure1D() {
    // fenêtres de temps (en mailles c t / dx) : incident avant 700, réfléchi entre 700 et 1400 à la sonde A, transmis avant 1500 à la sonde B
    double inc = -1e300, refl = 1e300, trans = -1e300;
    for (size_t i = 0; i < trT_.size(); ++i) {
        const double t = trT_[i];
        if (t <= 700.0) inc = std::max(inc, trA_[i]);
        if (t > 700.0 && t <= 1400.0) refl = std::min(refl, trA_[i]);
        if (t <= 1500.0) trans = std::max(trans, trB_[i]);
    }
    incident_ = inc;
    reflected_ = refl;
    transmitted_ = trans;
    measured_ = true;
}

void FdtdModule::step2D() {
    const double f = fdtd::lightSpeed() / kLambda2D;
    const double t = y2_->time();
    const double ramp = 1.0 - std::exp(-t * f / 2.0);
    y2_->addToEz(55, kNodes2D / 2, ramp * std::sin(2.0 * constants::pi * f * t));
    y2_->step();
    ++steps2D_;
}

void FdtdModule::update(double) {
    const int k = std::max(1, static_cast<int>(stepsPerFrame_));
    if (scenario_ == kSlab1D) {
        if (steps1D_ >= 3600) { if (!measured_) measure1D(); return; }
        for (int i = 0; i < k && steps1D_ < 3600; ++i) step1D();
        profile_ = y1_->ez;
        if (steps1D_ >= 3600 && !measured_) measure1D();
    } else {
        for (int i = 0; i < k; ++i) step2D();
        double m = 0.0;
        for (int j = 0; j < kNodes2D; ++j)
            for (int i = 0; i < kNodes2D; ++i) {
                const double v = y2_->ez(i, j);
                field2_[static_cast<size_t>(j) * kNodes2D + i] = v;
                m = std::max(m, std::abs(v));
            }
        maxAbs_ = std::max(m, 0.995 * maxAbs_);
        maxAbs_ = std::max(maxAbs_, 1e-3);
        energySeries_.add(y2_->time() * 1e9, std::max(y2_->energy(), 1e-30));
        probe2Series_.add(y2_->time() * 1e9, y2_->ez(150, 100));
    }
}

void FdtdModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    bool changed = false;

    ImGui::SeparatorText("Scénario");
    if (ImGui::RadioButton("Impulsion sur une lame (1D)", scenario_ == kSlab1D)) { scenario_ = kSlab1D; changed = true; }
    if (ImGui::RadioButton("Onde dans un plan (2D)", scenario_ == kWave2D)) { scenario_ = kWave2D; changed = true; }
    pushSliderWidth();
    changed |= sliderD(college ? "Permittivité ε_r" : "Matériau (1 = air)", &epsilonR_, 1.0, 12.0, college ? "%.2f" : "");
    popSliderWidth();
    if (ImGui::Checkbox(college ? "Couche absorbante PML (sinon mur conducteur)" : "Bord absorbant", &pml_)) changed = true;
    if (scenario_ == kSlab1D && atLeast(level, Level::Etudiant)) {
        pushSliderWidth();
        changed |= sliderD("Courant S = cΔt/Δx", &courant_, 0.2, 1.0, "%.2f");
        popSliderWidth();
    }
    pushSliderWidth();
    sliderD(college ? "Pas par image" : "Vitesse de lecture", &stepsPerFrame_, 1.0, 60.0, college ? "%.0f" : "");
    popSliderWidth();
    if (ImGui::Button("Recommencer") || changed) reset();
    if (scenario_ == kSlab1D && steps1D_ >= 3600) ImGui::TextDisabled("Terminé.");
}

void FdtdModule::drawInvariants(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    const double n = std::sqrt(epsilonR_);
    if (!college) {
        wrapped(scenario_ == kSlab1D ? "Une partie de l'onde rebondit sur le matériau, une partie le traverse en ralentissant." :
                                       "Avec le bord absorbant, l'onde sort sans revenir ; avec un mur, elle revient.");
        return;
    }
    if (scenario_ == kSlab1D) {
        const double rExact = (1.0 - n) / (1.0 + n), tExact = 2.0 / (1.0 + n);
        ImGui::Text("Indice n = %.3f", n);
        ImGui::Text("Fresnel : r = %.5f, t = %.5f", rExact, tExact);
        if (measured_ && incident_ > 0.0) {
            const double r = reflected_ / incident_, t = transmitted_ / incident_;
            ImGui::Text("Mesuré : r = %.5f, t = %.5f", r, t);
            if (atLeast(level, Level::Lycee)) ImGui::Text("R + T = %.5f (énergie)", r * r + n * t * t);
            if (!pml_) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "Murs : les réflexions du bord faussent la mesure.");
        } else {
            ImGui::TextDisabled("Mesure à la fin du calcul…");
        }
        if (atLeast(level, Level::Etudiant)) ImGui::TextDisabled("Impulsion large de 40 mailles : très basses fréquences, Δx/λ < 0,02.");
    } else {
        const double t = y2_->time() * 1e9;
        ImGui::Text("t = %.3f ns, λ = %.0f mm, f = %.2f GHz", t, kLambda2D * 1e3, fdtd::lightSpeed() / kLambda2D * 1e-9);
        ImGui::Text("Dans le bloc : n = %.3f, λ = %.1f mm", n, kLambda2D * 1e3 / n);
        ImGui::Text("Énergie : %.3e J/m", y2_->energy());
        if (atLeast(level, Level::Lycee)) ImGui::Text("Maille Δx = λ/%.0f = %.2f mm", lambdaCells_, kLambda2D / lambdaCells_ * 1e3);
    }
}

void FdtdModule::drawGraphs(const UiContext& ctx) {
    if (!atLeast(ctx.level, Level::College)) {
        wrapped("Regarde la scène : la hauteur est le champ électrique.");
        return;
    }
    if (ImPlot::BeginSubplots("##graphes", 1, 2, ImVec2(-1.0f, -1.0f))) {
        if (scenario_ == kSlab1D) {
            if (ImPlot::BeginPlot("Champ E le long de l'axe (V/m)")) {
                ImPlot::SetupAxes("x (mm)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_None);
                ImPlot::SetupAxisLimits(ImAxis_Y1, -0.6, 0.6, ImPlotCond_Once);
                std::vector<double> xs(profile_.size());
                for (size_t i = 0; i < xs.size(); ++i) xs[i] = i * kDx1D * 1e3;
                ImPlot::PlotLine("E(x)", xs.data(), profile_.data(), static_cast<int>(profile_.size()), lineSpec(kBlue, 0));
                const double xi = interfaceNode_ * kDx1D * 1e3, xe = slabEnd_ * kDx1D * 1e3;
                ImPlot::PlotInfLines("lame", &xi, 1);
                ImPlot::PlotInfLines("fin de la lame", &xe, 1);
                ImPlot::EndPlot();
            }
            if (ImPlot::BeginPlot("Sondes : avant (A) et dans la lame (B)")) {
                ImPlot::SetupAxes("c t / Δx", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                if (probeASeries_.size() > 0) ImPlot::PlotLine("A", probeASeries_.x.data(), probeASeries_.y.data(), probeASeries_.size(), lineSpec(kBlue, probeASeries_.offset));
                if (probeBSeries_.size() > 0) {
                    const float orange[3] = {1.0f, 0.55f, 0.15f};
                    ImPlot::PlotLine("B", probeBSeries_.x.data(), probeBSeries_.y.data(), probeBSeries_.size(), lineSpec(orange, probeBSeries_.offset));
                }
                ImPlot::EndPlot();
            }
        } else {
            if (ImPlot::BeginPlot("Énergie dans la grille (J/m)")) {
                ImPlot::SetupAxes("t (ns)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
                if (energySeries_.size() > 0) ImPlot::PlotLine("W", energySeries_.x.data(), energySeries_.y.data(), energySeries_.size(), lineSpec(kBlue, energySeries_.offset));
                ImPlot::EndPlot();
            }
            if (ImPlot::BeginPlot("Champ E_z à une sonde (V/m)")) {
                ImPlot::SetupAxes("t (ns)", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
                if (probe2Series_.size() > 0) ImPlot::PlotLine("E_z", probe2Series_.x.data(), probe2Series_.y.data(), probe2Series_.size(), lineSpec(kBlue, probe2Series_.offset));
                ImPlot::EndPlot();
            }
        }
        ImPlot::EndSubplots();
    }
}

void FdtdModule::drawScene(Renderer& renderer, const UiContext&) {
    std::vector<Vertex> frame;
    if (scenario_ == kSlab1D) {
        const double sdx = 20.0 / kCells1D;
        renderer.draw(Primitive::LineStrip, makeProfile(profile_, sdx, 8.0f, 0.5f, 0.0f));
        // lame : cadre entre l'interface et la fin
        const float x0 = static_cast<float>((interfaceNode_ - kCells1D / 2.0) * sdx), x1 = static_cast<float>((slabEnd_ - kCells1D / 2.0) * sdx);
        addLine(frame, x0, -3.0f, 0.0f, x0, 3.0f, 0.0f, kBoxColor);
        addLine(frame, x1, -3.0f, 0.0f, x1, 3.0f, 0.0f, kBoxColor);
        addLine(frame, x0, 3.0f, 0.0f, x1, 3.0f, 0.0f, kBoxColor);
        addLine(frame, x0, -3.0f, 0.0f, x1, -3.0f, 0.0f, kBoxColor);
        if (pml_) {
            const float xl = static_cast<float>((20 - kCells1D / 2.0) * sdx), xr = static_cast<float>((kCells1D - 20 - kCells1D / 2.0) * sdx);
            addLine(frame, xl, -3.0f, 0.0f, xl, 3.0f, 0.0f, kPmlColor);
            addLine(frame, xr, -3.0f, 0.0f, xr, 3.0f, 0.0f, kPmlColor);
        }
    } else {
        const double sdx = 14.0 / kNodes2D;
        renderer.draw(Primitive::Lines, makeRelief(field2_, kNodes2D, kNodes2D, sdx, static_cast<float>(3.0 / maxAbs_), static_cast<float>(maxAbs_), 3));
        const auto pos = [&](int i, int j, float y) { return Vertex{static_cast<float>((i - kNodes2D / 2.0) * sdx), y, static_cast<float>((j - kNodes2D / 2.0) * sdx), 0.0f, 0.0f, 0.0f}; };
        const auto rect = [&](int i0, int j0, int i1, int j1, const float* c) {
            const int xs[4] = {i0, i1, i1, i0}, ys[4] = {j0, j0, j1, j1};
            for (int k = 0; k < 4; ++k) {
                Vertex a = pos(xs[k], ys[k], 0.05f), b = pos(xs[(k + 1) % 4], ys[(k + 1) % 4], 0.05f);
                a.r = b.r = c[0]; a.g = b.g = c[1]; a.b = b.b = c[2];
                frame.push_back(a);
                frame.push_back(b);
            }
        };
        rect(115, 55, 165, 145, kBoxColor);
        if (pml_) rect(12, 12, kNodes2D - 13, kNodes2D - 13, kPmlColor);
        // source
        std::vector<Vertex> src{pos(55, kNodes2D / 2, 0.1f)};
        src[0].r = 1.0f; src[0].g = 0.9f; src[0].b = 0.3f;
        renderer.draw(Primitive::Points, src, 9.0f);
    }
    renderer.draw(Primitive::Lines, frame);
}

void FdtdModule::registerQuantities() {
    registry_.onChange([this] { reset(); });
    registry_.number("epsilon_r", "Matériau", "Permittivité ε_r", "Matériau (1 = air)", "", &epsilonR_, 1.0, 12.0, Level::Vulgarisation, 2, false, true);
    registry_.number("courant", "Calcul", "Courant S = cΔt/Δx", "", "", &courant_, 0.2, 1.0, Level::College, 2, false, true);
    registry_.number("steps", "Lecture", "Pas par image", "Vitesse de lecture", "", &stepsPerFrame_, 1.0, 60.0, Level::Vulgarisation, 0, false, false);
    registry_.addScalar({"incident", "Onde incidente", "", [this] { return incident_; }});
    registry_.addScalar({"reflected", "Onde réfléchie", "", [this] { return reflected_; }});
    registry_.addScalar({"transmitted", "Onde transmise", "", [this] { return transmitted_; }});
    registry_.addSeries({"probe_a", "Sonde A (avant la lame)", "V/m", seriesGetter(&probeASeries_)});
    registry_.addSeries({"probe_b", "Sonde B (dans la lame)", "V/m", seriesGetter(&probeBSeries_)});
    registry_.addSeries({"energy", "Énergie", "J", seriesGetter(&energySeries_)});
    registry_.addSeries({"probe2", "Sonde 2D", "V/m", seriesGetter(&probe2Series_)});
    registry_.choice("scenario", "Scénario", "Scénario (0 lame 1D, 1 onde 2D)", 1.0, [this] { return static_cast<double>(scenario_); },
                     [this](double v) { scenario_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
    registry_.choice("pml", "Matériau", "Couche absorbante PML (0 mur conducteur, 1 PML)", 1.0, [this] { return static_cast<double>(pml_); },
                     [this](double v) { pml_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
}

}  // namespace pl
