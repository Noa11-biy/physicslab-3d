#include "PoissonModule.hpp"

#include <algorithm>
#include <cmath>

#include <implot.h>

#include "physicslab/core/Constants.hpp"
#include "physicslab/render/FieldPlot.hpp"

namespace pl {
namespace {

constexpr int kGrid[3] = {31, 63, 127};
constexpr float kSceneSide = 12.0f;
constexpr float kJacobiColor[3] = {1.0f, 0.55f, 0.15f};
constexpr float kGsColor[3] = {0.95f, 0.85f, 0.25f};
constexpr float kSorColor[3] = {0.75f, 0.50f, 0.95f};
constexpr float kMgColor[3] = {0.30f, 0.95f, 0.85f};
constexpr float kPlusColor[3] = {1.0f, 0.35f, 0.35f};
constexpr float kMinusColor[3] = {0.35f, 0.55f, 1.0f};
constexpr float kArrowColor[3] = {1.0f, 0.9f, 0.3f};

}  // namespace

const char* PoissonModule::methodName(int m) {
    static const char* names[4] = {"Jacobi", "Gauss-Seidel", "SOR optimal", "Multigrille"};
    return names[m];
}
const float* PoissonModule::methodColor(int m) {
    return m == 0 ? kJacobiColor : m == 1 ? kGsColor : m == 2 ? kSorColor : kMgColor;
}

PoissonModule::PoissonModule() {
    registerQuantities(); reset(); }

const char* PoissonModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Une charge électrique crée autour d'elle une « colline » ou un « creux » invisible : le potentiel. Les charges positives "
                   "font des collines (rouge), les négatives des creux (bleu), et une particule chargée est poussée dans la pente. "
                   "L'ordinateur ne connaît pas la forme de ce relief : il la devine en la corrigeant, case après case, jusqu'à ce que "
                   "tout colle. Regarde le relief se construire. Les flèches jaunes montrent dans quel sens la force pousserait une charge positive.";
        case Level::Interesse:
            return "Pour trouver le relief du potentiel, l'ordinateur découpe l'espace en cases et remplace la valeur de chaque case par la "
                   "moyenne de ses quatre voisines, en tenant compte des charges. Il répète jusqu'à ce que plus rien ne bouge. Cette "
                   "méthode simple est lente : l'information avance d'une case par répétition. La multigrille résout d'abord une version "
                   "grossière du problème, puis l'affine : elle est des centaines de fois plus rapide sur une grande grille. "
                   "Le bord de la boîte est relié à la terre (potentiel nul).";
        case Level::College:
            return "Le champ électrique est la pente du potentiel : E = −ΔV/Δx, dirigé du haut vers le bas du relief. Pour un fil chargé de charge "
                   "linéique λ, le potentiel baisse comme −λ ln(r) / (2π ε0) : il diminue lentement quand on s'éloigne. Loi de Gauss : "
                   "le flux du champ à travers un contour entier vaut la charge à l'intérieur divisée par ε0, quelle que soit la taille du "
                   "contour : le logiciel le mesure et trouve 1,000. Entre deux plaques proches, le champ est presque uniforme, E = σ/ε0.";
        case Level::Lycee:
            return "Équation de Poisson : −ΔV = ρ/ε0, où Δ est le laplacien V_xx + V_yy. Sur une grille de pas h, on approche "
                   "ΔV par (V_est + V_ouest + V_nord + V_sud − 4V)/h². L'itération de Jacobi remplace V par la moyenne des voisins "
                   "plus h² ρ/(4 ε0). Le nombre d'itérations nécessaires croît comme N² pour une grille N × N : doubler la finesse "
                   "multiplie le travail par 16. Condensateur plan : entre les plaques E = σ/ε0 et la tension vaut U = E d ; avec des plaques "
                   "de largeur finie w le champ au centre est (2σ/π ε0) arctan(w/d) (mesuré à 3 % près).";
        case Level::Etudiant:
            return "Stencil à 5 points, erreur d'ordre 2 en h (pente mesurée 2,002). L'itération de Jacobi a pour rayon spectral "
                   "ρ_J = cos(πh/L) ; Gauss-Seidel ρ_J² (rouge-noir) ; SOR avec ω_opt = 2/(1+√(1−ρ_J²)) a ρ = ω_opt − 1 ; le cycle en V de la "
                   "multigrille (2 pré-lissages et 1 post-lissage rouge-noir, restriction pondérée, interpolation bilinéaire) réduit le résidu "
                   "d'environ 0,07 par cycle, indépendamment de N. Mesures pour N = 31 : Jacobi 0,99518 (théorie 0,99518), Gauss-Seidel "
                   "0,99039 (0,99039), SOR 0,828 (0,821). Travail total : N⁴ (Jacobi), N⁴ (Gauss-Seidel), N³ (SOR), N² (multigrille) opérations pour N² inconnues.";
        case Level::Chercheur:
            return "Pour Poisson −Δu = f avec conditions de Dirichlet, les valeurs propres de l'itération de Jacobi sont "
                   "(cos(mπh) + cos(nπh))/2 ; ρ_J = cos(πh) = 1 − (πh)²/2 + …, d'où le nombre d'itérations ≈ ln(1/ε) / (π²h²/2). La "
                   "matrice est « consistently ordered » (Young) : ρ_GS = ρ_J² et SOR optimal ρ = ω_opt − 1 ≈ 1 − 2πh. La multigrille atteint "
                   "un taux indépendant de h parce que le lissage amortit les modes oscillants (facteur ≈ 1/4 par itération pour GS rouge-noir, analyse de Fourier locale) et la correction "
                   "grossière traite les modes lisses (Brandt 1977 ; Briggs et al. 2000). Les fils sont déposés par interpolation bilinéaire "
                   "(nuage dans la cellule) : la charge totale est exacte (écart 10⁻¹²) et la loi de Gauss discrète tient à 10⁻⁵. Limites : "
                   "pas de conducteur à l'intérieur du domaine, pas de maillage adaptatif, condition de bord V = 0 seulement.";
    }
    return "";
}

void PoissonModule::frameCamera(Camera& camera) const {
    camera.target[0] = camera.target[1] = camera.target[2] = 0.0f;
    camera.distance = 17.0f;
    camera.yaw = 0.45f;
    camera.pitch = 0.75f;
}

void PoissonModule::buildCharges() {
    const double lam = lambdaNano_ * 1e-9;
    charges_.clear();
    switch (preset_) {
        case 0: charges_ = {{0.5, 0.5, lam}}; break;
        case 1: charges_ = {{0.35, 0.5, lam}, {0.65, 0.5, -lam}}; break;
        case 2: {
            const int count = 500;
            for (int k = 0; k < count; ++k) {
                const double x = 0.2 + 0.6 * (k + 0.5) / count;
                charges_.push_back({x, 0.55, lam * 0.6 / count});   // lam joue ici le rôle de sigma (C/m^2)
                charges_.push_back({x, 0.45, -lam * 0.6 / count});
            }
            break;
        }
        default: charges_ = {{0.4, 0.4, lam}, {0.6, 0.6, lam}, {0.6, 0.4, -lam}, {0.4, 0.6, -lam}}; break;
    }
}

void PoissonModule::reset() {
    buildCharges();
    solver_ = electro::Poisson2D(kGrid[gridIndex_], 1.0);
    solver_.setCharges(charges_, constants::epsilon0);
    // solution de référence : multigrille poussée à la précision machine
    electro::Poisson2D ref = solver_;
    const double r0 = ref.residualNorm();
    for (int k = 0; k < 40 && ref.residualNorm() > 1e-13 * r0; ++k) ref.iterate(electro::PoissonMethod::Multigrid);
    exact_ = ref.potential();
    maxExact_ = 1e-300;
    maxField_ = 1e-300;
    for (double v : exact_) maxExact_ = std::max(maxExact_, std::abs(v));
    for (int j = 1; j <= solver_.n(); ++j)
        for (int i = 1; i <= solver_.n(); ++i) {
            double ex, ey;
            ref.field(i, j, ex, ey);
            maxField_ = std::max(maxField_, std::hypot(ex, ey));
        }
    iteration_ = 0;
    residual0_ = solver_.residualNorm();
    residualSeries_.clear();
    errorSeries_.clear();
    residualSeries_.add(0.0, 1.0);
    errorSeries_.add(0.0, 1.0);
    comparison_.valid = false;
}

void PoissonModule::update(double) {
    if (!running_) return;
    if (solver_.residualNorm() < 1e-12 * residual0_) return;
    if (method_ == 3 && (frame_++ % 10) != 0) return;  // un cycle de multigrille toutes les 10 images : sinon tout est fini avant qu'on le voie
    const int k = method_ == 3 ? 1 : std::max(1, static_cast<int>(sweepsPerFrame_));
    for (int i = 0; i < k; ++i) solver_.iterate(static_cast<electro::PoissonMethod>(method_));
    iteration_ += k;
    double err = 0.0;
    const std::vector<double>& u = solver_.potential();
    for (size_t i = 0; i < u.size(); ++i) err = std::max(err, std::abs(u[i] - exact_[i]));
    residualSeries_.add(static_cast<double>(iteration_), std::max(solver_.residualNorm() / residual0_, 1e-16));
    errorSeries_.add(static_cast<double>(iteration_), std::max(err / maxExact_, 1e-16));
}

void PoissonModule::runComparison() {
    for (int m = 0; m < 4; ++m) {
        electro::Poisson2D p(kGrid[gridIndex_], 1.0);
        p.setCharges(charges_, constants::epsilon0);
        const double r0 = p.residualNorm();
        long long it = 0;
        const long long cap = 300000;
        while (p.residualNorm() > 1e-6 * r0 && it < cap) {
            p.iterate(static_cast<electro::PoissonMethod>(m));
            ++it;
        }
        comparison_.iterations[m] = it;
        comparison_.factor[m] = std::pow(p.residualNorm() / r0, 1.0 / std::max<long long>(it, 1));
    }
    comparison_.valid = true;
}

void PoissonModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    bool changed = false;

    ImGui::SeparatorText("Charges");
    const char* names[4] = {"Une charge", "Dipôle", "Condensateur plan", "Quadrupôle"};
    for (int i = 0; i < 4; ++i) {
        if (i % 2 == 1) ImGui::SameLine();
        if (ImGui::RadioButton(names[i], preset_ == i)) { preset_ = i; changed = true; }
    }
    pushSliderWidth();
    changed |= sliderD(preset_ == 2 ? (college ? "σ (nC/m²)" : "Charge des plaques") : (college ? "λ (nC/m)" : "Charge"), &lambdaNano_, 0.1, 5.0, college ? "%.2f" : "");
    popSliderWidth();

    ImGui::SeparatorText("Calcul");
    if (atLeast(level, Level::Interesse)) {
        const char* sizes[3] = {"31 x 31", "63 x 63", "127 x 127"};
        for (int i = 0; i < 3; ++i) {
            if (i > 0) ImGui::SameLine();
            if (ImGui::RadioButton(sizes[i], gridIndex_ == i)) { gridIndex_ = i; changed = true; }
        }
    }
    if (atLeast(level, Level::College)) {
        for (int m = 0; m < 4; ++m) {
            if (!atLeast(level, Level::Etudiant) && (m == 1 || m == 2)) continue;  // niveaux 3-4 : Jacobi contre multigrille
            ImGui::PushStyleColor(ImGuiCol_Text, toImVec4(methodColor(m)));
            if (ImGui::RadioButton(methodName(m), method_ == m)) { method_ = m; changed = true; }
            ImGui::PopStyleColor();
        }
        if (!atLeast(level, Level::Etudiant) && (method_ == 1 || method_ == 2)) { method_ = 3; changed = true; }
    } else {
        method_ = 3;
    }
    pushSliderWidth();
    sliderD(atLeast(level, Level::College) ? "Itérations par image" : "Vitesse", &sweepsPerFrame_, 1.0, 200.0, atLeast(level, Level::College) ? "%.0f" : "", ImGuiSliderFlags_Logarithmic);
    popSliderWidth();

    if (ImGui::Button(running_ ? "Pause" : "Reprendre")) running_ = !running_;
    ImGui::SameLine();
    if (ImGui::Button("Recommencer") || changed) reset();
    if (atLeast(level, Level::College)) {
        ImGui::SameLine();
        if (ImGui::Button("Comparer les 4 méthodes")) runComparison();
    }
}

void PoissonModule::drawInvariants(const UiContext& ctx) {
    const Level level = ctx.level;
    const double res = solver_.residualNorm() / residual0_;
    ImGui::Text("Itérations : %lld", iteration_);
    if (!atLeast(level, Level::College)) {
        wrapped(res < 1e-6 ? "Le relief est terminé : il ne bouge plus." : "Le relief est encore en construction.");
        return;
    }
    ImGui::Text("Résidu / initial : %.2e", res);
    ImGui::Text("Potentiel maximal : %.2f V", maxExact_);
    ImGui::Text("Champ maximal : %.1f V/m", maxField_);
    if (preset_ != 2) {
        const int c1 = static_cast<int>(std::lround(charges_[0].x / solver_.h()));
        const int c2 = static_cast<int>(std::lround(charges_[0].y / solver_.h()));
        const double flux = solver_.fluxThroughSquare(c1, c2, std::max(2, solver_.n() / 12));
        const double expected = charges_[0].lambda / constants::epsilon0;
        ImGui::Text("Flux de E autour de la 1re charge : %.4f x (λ/ε0)", flux / expected);
    }
    if (atLeast(level, Level::Lycee) && comparison_.valid) {
        ImGui::Spacing();
        std::vector<TableRow> rows;
        for (int m = 0; m < 4; ++m) {
            if (!atLeast(level, Level::Etudiant) && (m == 1 || m == 2)) continue;
            TableRow row;
            row.name = methodName(m);
            row.color = methodColor(m);
            row.cells = {strf("%lld", comparison_.iterations[m]), strf("%.5f", comparison_.factor[m])};
            rows.push_back(row);
        }
        drawResultTable("##comparaison", {"itérations", "facteur moyen"}, rows);
        if (atLeast(level, Level::Etudiant)) {
            const double rj = solver_.jacobiRadius();
            ImGui::TextDisabled("Itérations pour réduire le résidu de 10⁶.");
            ImGui::TextDisabled("Facteur asymptotique théorique :");
            ImGui::TextDisabled("Jacobi %.5f, Gauss-Seidel %.5f", rj, rj * rj);
            ImGui::TextDisabled("SOR %.5f", solver_.optimalOmega() - 1.0);
        }
    }
}

void PoissonModule::drawGraphs(const UiContext& ctx) {
    if (!atLeast(ctx.level, Level::College)) {
        wrapped("Regarde le relief : il se construit à chaque itération, en commençant par les charges.");
        return;
    }
    if (ImPlot::BeginSubplots("##graphes", 1, 2, ImVec2(-1.0f, -1.0f))) {
        if (ImPlot::BeginPlot("Résidu relatif")) {
            ImPlot::SetupAxes("itération", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
            ImPlot::PlotLine(methodName(method_), residualSeries_.x.data(), residualSeries_.y.data(), residualSeries_.size(), lineSpec(methodColor(method_), residualSeries_.offset));
            ImPlot::EndPlot();
        }
        if (ImPlot::BeginPlot("Écart au potentiel convergé")) {
            ImPlot::SetupAxes("itération", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
            ImPlot::PlotLine(methodName(method_), errorSeries_.x.data(), errorSeries_.y.data(), errorSeries_.size(), lineSpec(methodColor(method_), errorSeries_.offset));
            ImPlot::EndPlot();
        }
        ImPlot::EndSubplots();
    }
}

void PoissonModule::drawScene(Renderer& renderer, const UiContext&) {
    const int n = solver_.n();
    const double dx = kSceneSide / (n + 1);
    const float heightScale = static_cast<float>(3.0 / maxExact_);
    const int stride = n >= 127 ? 4 : 2;
    renderer.draw(Primitive::Lines, makeRelief(solver_.potential(), n + 2, n + 2, dx, heightScale, static_cast<float>(maxExact_), stride));

    // champ E : flèches dans le plan y = 0 (longueur proportionnelle à |E|, plafonnée)
    std::vector<Vertex> arrows;
    const int step = std::max(2, (n + 1) / 16);
    for (int j = step; j <= n; j += step)
        for (int i = step; i <= n; i += step) {
            double ex, ey;
            solver_.field(i, j, ex, ey);
            const double mag = std::hypot(ex, ey);
            if (mag < 0.02 * maxField_) continue;
            const double len = std::min(mag / maxField_, 1.0) * step * dx * 0.9;
            const float x0 = static_cast<float>((i - (n + 1) / 2.0) * dx), z0 = static_cast<float>((j - (n + 1) / 2.0) * dx);
            const float ux = static_cast<float>(ex / mag), uz = static_cast<float>(ey / mag);
            const float x1 = x0 + ux * static_cast<float>(len), z1 = z0 + uz * static_cast<float>(len);
            arrows.push_back({x0, 0.0f, z0, kArrowColor[0], kArrowColor[1], kArrowColor[2]});
            arrows.push_back({x1, 0.0f, z1, kArrowColor[0], kArrowColor[1], kArrowColor[2]});
            const float hl = 0.3f * static_cast<float>(len);
            for (int s = -1; s <= 1; s += 2) {
                arrows.push_back({x1, 0.0f, z1, kArrowColor[0], kArrowColor[1], kArrowColor[2]});
                arrows.push_back({x1 - ux * hl - s * uz * hl * 0.5f, 0.0f, z1 - uz * hl + s * ux * hl * 0.5f, kArrowColor[0], kArrowColor[1], kArrowColor[2]});
            }
        }
    renderer.draw(Primitive::Lines, arrows);

    // charges : un point rouge (+) ou bleu (−) au-dessus du relief
    std::vector<Vertex> dots;
    for (const electro::LineCharge& c : charges_) {
        const float x = static_cast<float>((c.x / solver_.length() - 0.5) * kSceneSide), z = static_cast<float>((c.y / solver_.length() - 0.5) * kSceneSide);
        const float* col = c.lambda > 0 ? kPlusColor : kMinusColor;
        dots.push_back({x, 0.05f, z, col[0], col[1], col[2]});
    }
    renderer.draw(Primitive::Points, dots, preset_ == 2 ? 3.0f : 10.0f);
}

void PoissonModule::registerQuantities() {
    registry_.onChange([this] { reset(); });
    registry_.number("charge", "Charges", "Charge (nC/m ou nC/m²)", "Charge", "", &lambdaNano_, 0.1, 5.0, Level::Vulgarisation, 2, false, true);
    registry_.number("sweeps", "Calcul", "Itérations par image", "Vitesse", "", &sweepsPerFrame_, 1.0, 200.0, Level::Vulgarisation, 0, true, false);
    registry_.addSeries({"residual", "Résidu relatif", "", seriesGetter(&residualSeries_)});
    registry_.addSeries({"error", "Écart au potentiel convergé", "", seriesGetter(&errorSeries_)});
    registry_.choice("preset", "Charges", "Charges (0 fil, 1 dipôle, 2 condensateur, 3 quadrupôle)", 3.0, [this] { return static_cast<double>(preset_); },
                     [this](double v) { preset_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
    registry_.choice("grid", "Calcul", "Grille (0 31, 1 63, 2 127)", 2.0, [this] { return static_cast<double>(gridIndex_); },
                     [this](double v) { gridIndex_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
    registry_.choice("method", "Calcul", "Méthode (0 Jacobi, 1 Gauss-Seidel, 2 SOR, 3 multigrille)", 3.0, [this] { return static_cast<double>(method_); },
                     [this](double v) { method_ = static_cast<int>(v); }, true, 0, Level::College);
}

}  // namespace pl
