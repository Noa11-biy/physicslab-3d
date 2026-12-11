#include "CoilsModule.hpp"

#include <algorithm>
#include <cmath>

#include <implot.h>

#include "physicslab/core/Constants.hpp"
#include "physicslab/electro/BiotSavart.hpp"

namespace pl {
namespace {

namespace biot = electro::biot;

constexpr float kCoilColor[3] = {0.95f, 0.65f, 0.25f};

// Rampe de couleur pour |B| / B_ref dans [0, 1] : bleu foncé -> cyan -> jaune.
void rampColor(double t, float c[3]) {
    t = std::clamp(t, 0.0, 1.0);
    c[0] = static_cast<float>(0.25 + 0.75 * t);
    c[1] = static_cast<float>(0.45 + 0.50 * std::sqrt(t));
    c[2] = static_cast<float>(1.0 - 0.8 * t);
}

}  // namespace

CoilsModule::CoilsModule() {
    registerQuantities(); reset(); }

const char* CoilsModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Un fil parcouru par un courant crée un champ magnétique qui tourne autour de lui. En enroulant le fil en cercle, "
                   "on concentre ce champ au milieu de la boucle. Deux boucles bien placées, à une distance égale à leur rayon, donnent "
                   "entre elles une zone où le champ est presque partout le même : ce sont les bobines de Helmholtz, utilisées pour "
                   "annuler le champ de la Terre ou faire voyager des particules sans les dévier. Un long ressort de fil, le solénoïde, "
                   "fabrique un champ uniforme à l'intérieur et presque nul dehors. Les lignes jaunes suivent le champ.";
        case Level::Interesse:
            return "Le champ d'une boucle est le plus fort en son centre et s'affaiblit vite quand on s'éloigne. En plaçant deux boucles face à "
                   "face, leurs champs s'additionnent : si elles sont trop proches, le champ est plus fort au milieu et décroît ; si elles sont "
                   "trop loin, il y a un creux au milieu ; à la distance de Helmholtz, creux et bosse se compensent. Avec des courants opposés, "
                   "les champs s'annulent au centre, et c'est le piège magnétique des atomes froids. Augmenter le courant ou le nombre de tours "
                   "multiplie le champ, mais ne change pas la forme des lignes.";
        case Level::College:
            return "Au centre d'une boucle de rayon R parcourue par I : B = μ0 I / 2R, avec μ0 = 4π × 10⁻⁷ T·m/A. Avec N tours, le champ est multiplié "
                   "par N. Paire de Helmholtz (écart = R) : B = 0,7155 μ0 N I / R. Exemple : R = 10 cm, N = 100, I = 1 A donne 0,899 mT, "
                   "soit environ 18 fois le champ magnétique de la Terre (50 µT). Dans un long solénoïde, B = μ0 n I, où n est le nombre "
                   "de tours par mètre. Les valeurs sont mesurées dans le logiciel.";
        case Level::Lycee:
            return "Loi de Biot et Savart : chaque bout de fil dl crée dB = (μ0 I / 4π) dl × r / r³. Sur l'axe d'une boucle : B(z) = μ0 I R² / 2(R² + z²)^(3/2). "
                   "Deux boucles de Helmholtz (écart R, N tours) : au centre B = (4/5)^(3/2) μ0 N I / R, et les dérivées première, deuxième et troisième "
                   "de B s'annulent : le champ varie de moins de 1 % tant qu'on reste à 0,3 R du centre. Solénoïde : B = μ0 n I (L/2) / √(R² + L²/4) au "
                   "centre, tend vers μ0 n I si L ≫ R. Loi d'Ampère : la circulation de B sur un contour vaut μ0 fois le courant enlacé.";
        case Level::Etudiant:
            return "Le champ du segment droit est exact (Hanson et Hirshman) ; une boucle est un polygone de segments. Le champ circulaire exact fait intervenir "
                   "les intégrales elliptiques complètes K et E (calculées par la moyenne arithmético-géométrique), c'est lui qu'utilise ce module. "
                   "Développement en z/R de Helmholtz : B(z) = B0 [1 − (144/125)(z/R)⁴ + …] ; pour d < R le centre est un maximum, pour d > R un minimum. "
                   "Mesures du test : B_centre = 0,715542 μ0 N I / R ; écart relatif en z = 0,1 R : −1,139 × 10⁻⁴ contre −1,152 × 10⁻⁴ ; solénoïde à "
                   "400 spires : rapport mesure/formule 1,000000 ; ∇·B et ∇×B nuls à 10⁻⁹ près.";
        case Level::Chercheur:
            return "Un polygone dont les sommets sont sur la boucle donne un champ d'ordre 2 en 1/M ; en repoussant les sommets de κL²/12 vers l'extérieur on "
                   "obtient l'ordre 4 (McGreivy, Zhu, Gunderson, Hudson, arXiv:2105.12522) : mesures ici, pentes 2,02 et 2,00 contre 3,99 et 4,00, "
                   "erreur 1,2 × 10⁻⁶ à M = 64. Le champ d'un polygone fermé est à rotationnel nul à l'arrondi près hors du fil. Il diverge en 1/d près du fil "
                   "(les lignes de champ s'arrêtent à 0,05 R des spires). Anti-Helmholtz d'écart √3 R : gradient axial uniforme, B_z ≈ G z (piège de Maxwell, "
                   "piège magnéto-optique). Limites : spires filiformes (pas de section), pas de matériau magnétique, régime statique.";
    }
    return "";
}

void CoilsModule::frameCamera(Camera& camera) const {
    camera.target[0] = camera.target[1] = camera.target[2] = 0.0f;
    camera.distance = 22.0f;
    camera.yaw = 0.45f;
    camera.pitch = 0.35f;
}

void CoilsModule::field(double x, double z, double& bx, double& bz) const {
    bx = bz = 0.0;
    const double rho = std::abs(x);
    for (const Loop& l : loops_) {
        double br, bzz;
        biot::loopFieldExact(radius_, l.current, rho, z - l.z, br, bzz);
        bx += x < 0 ? -br : br;
        bz += bzz;
    }
}

double CoilsModule::centerFormula() const {
    const double I = current_, N = turns_, R = radius_;
    switch (preset_) {
        case 0: return biot::mu0() * N * I / (2.0 * R);
        case 1: return std::abs(spacing_ - 1.0) < 1e-9 ? biot::helmholtzCenterField(N, I, R) : 0.0;
        case 2: return 0.0;
        default: return biot::solenoidCenterField(N / (solenoidLength_ * R), I, solenoidLength_ * R, R);
    }
}

void CoilsModule::reset() {
    loops_.clear();
    const double R = radius_;
    if (preset_ == 0) {
        loops_.push_back({0.0, turns_ * current_});
    } else if (preset_ == 1 || preset_ == 2) {
        const double sign = preset_ == 1 ? 1.0 : -1.0;
        loops_.push_back({-0.5 * spacing_ * R, turns_ * current_});
        loops_.push_back({0.5 * spacing_ * R, sign * turns_ * current_});
    } else {
        const int k = static_cast<int>(std::clamp(turns_, 10.0, 40.0));   // au plus 40 spires dessinées, courant réparti
        for (int i = 0; i < k; ++i)
            loops_.push_back({(-0.5 + (i + 0.5) / k) * solenoidLength_ * R, turns_ * current_ / k});
    }
    halfZ_ = (preset_ == 3 ? 0.5 * solenoidLength_ : 0.5 * (preset_ == 0 ? 0.0 : spacing_)) * R + 2.2 * R;
    halfX_ = 1.8 * R;
    bRef_ = std::max(std::abs(axisField(0.0)), 1e-30);
    if (preset_ == 2) bRef_ = std::max(bRef_, std::abs(axisField(0.5 * spacing_ * R)));
    buildFieldLines();
    buildGraphs();
}

void CoilsModule::buildFieldLines() {
    lines_.clear();
    arrows_.clear();
    rings_.clear();
    const double R = radius_;
    const double sz = 8.0 / halfZ_;           // axe -> scène (horizontal)
    const double sx = sz;                      // même échelle en x
    const auto toScene = [&](double x, double z, const float* c) { return Vertex{static_cast<float>(z * sz), static_cast<float>(x * sx), 0.0f, c[0], c[1], c[2]}; };

    // spires : cercles en 3D (z sur l'axe, rayon R)
    for (const Loop& l : loops_) {
        for (int i = 0; i < 48; ++i) {
            const double a0 = 2.0 * constants::pi * i / 48, a1 = 2.0 * constants::pi * (i + 1) / 48;
            rings_.push_back({static_cast<float>(l.z * sz), static_cast<float>(R * std::cos(a0) * sx), static_cast<float>(R * std::sin(a0) * sx), kCoilColor[0], kCoilColor[1], kCoilColor[2]});
            rings_.push_back({static_cast<float>(l.z * sz), static_cast<float>(R * std::cos(a1) * sx), static_cast<float>(R * std::sin(a1) * sx), kCoilColor[0], kCoilColor[1], kCoilColor[2]});
        }
    }

    // flèches : grille régulière dans le plan y = 0, direction du champ, couleur selon |B|
    const int nz = 17, nx = 7;
    for (int iz = 0; iz < nz; ++iz)
        for (int ix = 0; ix < nx; ++ix) {
            const double z = -halfZ_ + 2.0 * halfZ_ * (iz + 0.5) / nz, x = -halfX_ + 2.0 * halfX_ * (ix + 0.5) / nx;
            double bx, bz;
            field(x, z, bx, bz);
            const double b = std::hypot(bx, bz);
            if (b < 1e-30) continue;
            float c[3];
            rampColor(std::sqrt(b / (2.0 * bRef_)), c);
            const double len = 0.7 * 2.0 * halfZ_ / nz;
            const double ux = bx / b, uz = bz / b;
            arrows_.push_back(toScene(x - 0.5 * len * ux, z - 0.5 * len * uz, c));
            const Vertex tip = toScene(x + 0.5 * len * ux, z + 0.5 * len * uz, c);
            arrows_.push_back(tip);
            for (int s = -1; s <= 1; s += 2) {
                arrows_.push_back(tip);
                arrows_.push_back(toScene(x + 0.5 * len * ux - 0.35 * len * (ux + s * 0.45 * (-uz)), z + 0.5 * len * uz - 0.35 * len * (uz + s * 0.45 * ux), c));
            }
        }

    // lignes de champ : RK4 sur la direction du champ, dans les deux sens, à partir de points du plan z = 0 et de l'axe
    std::vector<std::pair<double, double>> seeds;
    for (double f : {0.0, 0.2, 0.45, 0.7, 1.35, 1.7, -0.2, -0.45, -0.7, -1.35, -1.7}) seeds.push_back({f * R, 0.0});
    if (preset_ == 3 || preset_ == 0) for (double f : {0.3, 0.6, 0.9}) { seeds.push_back({f * R, 0.35 * halfZ_}); seeds.push_back({-f * R, -0.35 * halfZ_}); }
    const double h = 0.03 * R;
    for (const auto& seed : seeds) {
        for (int dir = -1; dir <= 1; dir += 2) {
            std::vector<Vertex> line;
            double x = seed.first, z = seed.second;
            for (int step = 0; step < 4000; ++step) {
                const auto dirAt = [&](double px, double pz, double& ux, double& uz) {
                    double bx, bz;
                    field(px, pz, bx, bz);
                    const double b = std::hypot(bx, bz);
                    ux = b > 0 ? dir * bx / b : 0.0;
                    uz = b > 0 ? dir * bz / b : 0.0;
                    return b;
                };
                double k1x, k1z, k2x, k2z, k3x, k3z, k4x, k4z;
                const double b = dirAt(x, z, k1x, k1z);
                dirAt(x + 0.5 * h * k1x, z + 0.5 * h * k1z, k2x, k2z);
                dirAt(x + 0.5 * h * k2x, z + 0.5 * h * k2z, k3x, k3z);
                dirAt(x + h * k3x, z + h * k3z, k4x, k4z);
                x += h / 6.0 * (k1x + 2 * k2x + 2 * k3x + k4x);
                z += h / 6.0 * (k1z + 2 * k2z + 2 * k3z + k4z);
                bool nearWire = false;
                for (const Loop& l : loops_) if (std::hypot(std::abs(x) - R, z - l.z) < 0.05 * R) nearWire = true;
                if (nearWire || std::abs(z) > halfZ_ || std::abs(x) > 1.6 * halfX_ || b < 1e-3 * bRef_ * 0.0) break;
                float c[3];
                rampColor(std::sqrt(b / (2.0 * bRef_)), c);
                line.push_back(toScene(x, z, c));
            }
            if (line.size() > 2) lines_.push_back(std::move(line));
        }
    }
}

void CoilsModule::buildGraphs() {
    axisSeries_.clear();
    axisUniform_.clear();
    radialSeries_.clear();
    const double R = radius_;
    const double b0 = axisField(0.0);
    centerMeasured_ = b0;
    for (int i = 0; i <= 400; ++i) {
        const double z = -halfZ_ + 2.0 * halfZ_ * i / 400;
        axisSeries_.add(z / R, axisField(z) * 1e3);
    }
    for (int i = 0; i <= 200; ++i) {
        const double rho = 1.6 * R * i / 200;
        double bx, bz;
        field(rho, 0.0, bx, bz);
        radialSeries_.add(rho / R, b0 != 0.0 ? bz / b0 : 0.0);
    }
    // demi-largeur de la zone où B_z sur l'axe reste à 1 % du centre
    uniformHalf_ = 0.0;
    if (std::abs(b0) > 0.0) {
        const double step = 0.005 * R;
        for (double z = step; z < halfZ_; z += step) {
            if (std::abs(axisField(z) / b0 - 1.0) > 0.01) break;
            uniformHalf_ = z;
        }
    }
}

void CoilsModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    bool changed = false;

    ImGui::SeparatorText("Bobines");
    const char* names[4] = {"Une boucle", "Helmholtz", "Courants opposés", "Solénoïde"};
    for (int i = 0; i < 4; ++i) {
        if (i % 2 == 1) ImGui::SameLine();
        if (ImGui::RadioButton(names[i], preset_ == i)) { preset_ = i; changed = true; }
    }
    pushSliderWidth();
    changed |= sliderD(college ? "Courant I (A)" : "Courant", &current_, 0.1, 10.0, college ? "%.2f" : "", ImGuiSliderFlags_Logarithmic);
    changed |= sliderD(college ? "Nombre de tours N" : "Tours de fil", &turns_, 1.0, 500.0, college ? "%.0f" : "", ImGuiSliderFlags_Logarithmic);
    if (atLeast(level, Level::Interesse)) {
        if (preset_ == 1 || preset_ == 2) changed |= sliderD(college ? "Écart d / R" : "Écart entre les boucles", &spacing_, 0.3, 2.2, college ? "%.2f" : "");
        if (preset_ == 3) changed |= sliderD(college ? "Longueur L / R" : "Longueur", &solenoidLength_, 2.0, 24.0, college ? "%.1f" : "");
    }
    if (college) changed |= sliderD("Rayon R (m)", &radius_, 0.02, 0.30, "%.3f");
    popSliderWidth();
    if (college && (preset_ == 1)) {
        if (ImGui::Button("Écart de Helmholtz (d = R)")) { spacing_ = 1.0; changed = true; }
    }
    if (preset_ == 2 && college) {
        if (ImGui::Button("Écart de Maxwell (d = √3 R)")) { spacing_ = std::sqrt(3.0); changed = true; }
    }
    if (changed) reset();
}

void CoilsModule::drawInvariants(const UiContext& ctx) {
    const Level level = ctx.level;
    if (!atLeast(level, Level::College)) {
        wrapped("Plus les lignes jaunes sont serrées, plus le champ est fort. Entre les boucles de Helmholtz, elles sont presque parallèles et régulières.");
        return;
    }
    ImGui::Text("B au centre : %.4f mT", centerMeasured_ * 1e3);
    const double f = centerFormula();
    if (f != 0.0) {
        ImGui::Text("Formule : %.4f mT (rapport %.6f)", f * 1e3, centerMeasured_ / f);
    } else if (preset_ == 2) {
        ImGui::Text("Courants opposés : B = 0 au centre.");
    } else if (preset_ == 1) {
        ImGui::TextDisabled("Formule de Helmholtz : écart d = R seulement.");
    }
    if (preset_ == 1 && atLeast(level, Level::Lycee)) {
        const double R = radius_;
        const double bAxis = axisField(0.1 * R), dev = bAxis / centerMeasured_ - 1.0;
        if (std::abs(spacing_ - 1.0) < 1e-9)
            ImGui::Text("Écart à 0,1 R : %+.3e (théorie %+.3e)", dev, -144.0 / 125.0 * 1e-4);
        else
            ImGui::Text("Écart à 0,1 R : %+.3e", dev);
        ImGui::Text("Zone à 1 %% près : ±%.3f R", uniformHalf_ / R);
    } else if (preset_ == 3 && atLeast(level, Level::Lycee)) {
        const double n = turns_ / (solenoidLength_ * radius_);
        ImGui::Text("μ0 n I = %.4f mT (champ d'un solénoïde infini)", biot::mu0() * n * current_ * 1e3);
    }
}

void CoilsModule::drawGraphs(const UiContext& ctx) {
    if (!atLeast(ctx.level, Level::College)) {
        wrapped("Regarde les lignes de champ : elles se resserrent là où le champ est fort.");
        return;
    }
    if (ImPlot::BeginSubplots("##graphes", 1, 2, ImVec2(-1.0f, -1.0f))) {
        if (ImPlot::BeginPlot("Champ sur l'axe B_z(z) (mT)")) {
            ImPlot::SetupAxes("z / R", "mT", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            ImPlot::PlotLine("B_z", axisSeries_.x.data(), axisSeries_.y.data(), axisSeries_.size(), lineSpec(kBlue, 0));
            ImPlot::EndPlot();
        }
        if (ImPlot::BeginPlot("Au centre : B_z(ρ) / B_z(0)")) {
            ImPlot::SetupAxes("ρ / R", "", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            ImPlot::PlotLine("B_z(ρ)/B_z(0)", radialSeries_.x.data(), radialSeries_.y.data(), radialSeries_.size(), lineSpec(kCoilColor, 0));
            ImPlot::EndPlot();
        }
        ImPlot::EndSubplots();
    }
}

void CoilsModule::drawScene(Renderer& renderer, const UiContext&) {
    renderer.draw(Primitive::Lines, rings_);
    renderer.draw(Primitive::Lines, arrows_);
    for (const auto& l : lines_) renderer.draw(Primitive::LineStrip, l);
}

void CoilsModule::registerQuantities() {
    registry_.onChange([this] { reset(); });
    registry_.number("I", "Bobines", "Courant I", "Courant", "A", &current_, 0.1, 10.0, Level::Vulgarisation, 2, true, true);
    registry_.number("N", "Bobines", "Nombre de tours N", "Tours de fil", "", &turns_, 1.0, 500.0, Level::Vulgarisation, 0, true, true);
    registry_.number("spacing", "Bobines", "Écart d / R", "Écart entre les boucles", "", &spacing_, 0.3, 2.2, Level::Lycee, 2, false, true);
    registry_.number("length", "Bobines", "Longueur L / R", "Longueur", "", &solenoidLength_, 2.0, 24.0, Level::Lycee, 1, false, true);
    registry_.number("R", "Bobines", "Rayon R", "", "m", &radius_, 0.02, 0.3, Level::College, 3, false, true);
    registry_.addScalar({"center_measured", "Champ au centre mesuré", "T", [this] { return centerMeasured_; }});
    registry_.addScalar({"center_formula", "Champ au centre (formule)", "T", [this] { return centerFormula(); }});
    registry_.addSeries({"axis", "Champ sur l'axe", "mT", seriesGetter(&axisSeries_)});
    registry_.addSeries({"axis_uniform", "Champ uniforme de référence", "mT", seriesGetter(&axisUniform_)});
    registry_.addSeries({"radial", "Champ en fonction du rayon", "", seriesGetter(&radialSeries_)});
    registry_.choice("preset", "Bobines", "Disposition (0 boucle, 1 Helmholtz, 2 courants opposés, 3 solénoïde)", 3.0, [this] { return static_cast<double>(preset_); },
                     [this](double v) { preset_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
}

}  // namespace pl
