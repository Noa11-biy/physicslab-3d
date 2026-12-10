#include "AcousticsModule.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

#include <implot.h>

#include "physicslab/core/Constants.hpp"
#include "physicslab/render/FieldPlot.hpp"
#include "physicslab/waves/Fft.hpp"

namespace pl {
namespace {

namespace ac = waves::acoustics;

constexpr double kPi = constants::pi;
constexpr float kCpuColor[3] = {0.35f, 0.85f, 0.45f};
constexpr float kGuideGrey[3] = {0.55f, 0.57f, 0.62f};
constexpr float kGuideWhite[3] = {0.95f, 0.95f, 0.98f};
constexpr float kWallColor[3] = {0.95f, 0.70f, 0.25f};
constexpr float kSpongeColor[3] = {0.55f, 0.50f, 0.25f};
constexpr float kMicColor[3] = {0.45f, 0.90f, 0.85f};
constexpr int kHarmonics = 6;

void addSegment(std::vector<Vertex>& v, float x0, float y0, float z0, float x1, float y1, float z1, const float* c) {
    v.push_back({x0, y0, z0, c[0], c[1], c[2]});
    v.push_back({x1, y1, z1, c[0], c[1], c[2]});
}

void addCircle(std::vector<Vertex>& v, float cx, float cz, float r, const float* c) {
    for (int i = 0; i < 16; ++i) {
        const double a0 = 2.0 * kPi * i / 16, a1 = 2.0 * kPi * (i + 1) / 16;
        addSegment(v, cx + r * static_cast<float>(std::cos(a0)), 0.05f, cz + r * static_cast<float>(std::sin(a0)), cx + r * static_cast<float>(std::cos(a1)), 0.05f,
                   cz + r * static_cast<float>(std::sin(a1)), c);
    }
}

}  // namespace

AcousticsModule::AcousticsModule(std::string shaderDir) : shaderDir_(std::move(shaderDir)) {
    registerQuantities();
    gpuOk_ = gpu_.init(shaderDir_);
    reset();
}

AcousticsModule::~AcousticsModule() { gpu_.shutdown(); }

void AcousticsModule::reset() {
    if (mode_ == kPipe) resetPipe();
    else resetDoppler();
}

void AcousticsModule::update(double frameSeconds) {
    if (!running_) return;
    if (mode_ == kPipe) updatePipe();
    else {
        accumulator_ += std::min(frameSeconds, 0.1) * timeScale_;
        updateDoppler();
    }
}

// ------------------------------ tuyau -----------------------------------

double AcousticsModule::pipeDelta0() const { return (flanged_ ? ac::kEndCorrectionFlanged0 : ac::kEndCorrectionUnflanged0) * pipe_.radiusCells * pipe_.h; }

double AcousticsModule::pipeDeltaAt(double frequency) const {
    const double a = pipe_.radiusCells * pipe_.h;
    if (flanged_) return ac::kEndCorrectionFlanged0 * a;  // shortcut: valeur statique (ka -> 0) ; la dépendance en ka du tuyau à bride n'est pas codée
    return ac::endCorrectionUnflanged(2.0 * kPi * frequency / 343.0 * a) * a;
}

void AcousticsModule::resetPipe() {
    ac::PipeSpec s;
    s.length = length_;
    s.radius = radius_;
    s.cellsPerRadius = 6;
    s.closed = closed_;
    s.flanged = flanged_;
    s.wallCells = 0;
    pipe_ = ac::makePipe(s);
    axi_ = std::make_unique<ac::AxisymmetricWave>(pipe_.params);
    const double h = pipe_.h, a = pipe_.radiusCells * h, z0 = pipe_.firstCell * h, L = pipe_.cells * h;
    const double zc = z0 + (closed_ ? 0.25 : 0.3) * L;
    axi_->setInitial([&](double z, double r) { return (z > z0 && z < pipe_.mouthZ && r < a) ? std::exp(-0.5 * (z - zc) * (z - zc) / (a * a)) : 0.0; });
    record_.clear();
    recordTime_.clear();
    spectrum_.clear();
    spectrumFreq_.clear();
    measured_.assign(kHarmonics, 0.0);
    pipeDone_ = false;
    lastAnalysis_ = 0;
}

void AcousticsModule::updatePipe() {
    if (pipeDone_) return;
    const int probe = axi_->index(pipe_.probeI, pipe_.probeJ);
    const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < pipeStepsPerFrame_; ++k) {
        axi_->step();
        record_.push_back(axi_->u()[probe]);
        recordTime_.push_back(axi_->time());
        if (axi_->time() >= kRecordSeconds) {
            pipeDone_ = true;
            break;
        }
    }
    msPerStep_ = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / pipeStepsPerFrame_;
    if (pipeDone_ || axi_->steps() - lastAnalysis_ >= 1500) {
        analysePipe();
        lastAnalysis_ = axi_->steps();
    }
}

void AcousticsModule::analysePipe() {
    if (record_.size() < 512) return;
    double bin = 0.0;
    const std::vector<double> full = waves::windowedSpectrum(record_, 1.0 / axi_->dt(), 4, &bin);
    spectrum_.clear();
    spectrumFreq_.clear();
    double top = 0.0;
    for (std::size_t k = 0; k < full.size() && k * bin <= 5000.0; ++k) {
        spectrumFreq_.push_back(k * bin);
        spectrum_.push_back(full[k]);
        if (k * bin > 100.0) top = std::max(top, full[k]);
    }
    if (top > 0.0)
        for (double& v : spectrum_) v /= top;
    const double L = pipe_.cells * pipe_.h;
    for (int n = 1; n <= kHarmonics; ++n) {
        const double guess = ac::pipeFrequency(n, L, pipeDelta0(), 343.0, closed_);
        measured_[n - 1] = waves::peakFromSpectrum(full, bin, guess, 0.08);
    }
}

// ------------------------------ Doppler ---------------------------------

int AcousticsModule::tankIndex(double x, double y) const {
    return tank_->index(static_cast<int>(std::lround(x / kTankDx)), static_cast<int>(std::lround(y / kTankDx)));
}

void AcousticsModule::resetDoppler() {
    if (!gpuOk_ && backend_ != kCpu) backend_ = kCpu;
    waves::Wave2DParams p;
    p.cellsX = static_cast<int>(std::lround(kTankWidth / kTankDx));
    p.cellsY = static_cast<int>(std::lround(kTankHeight / kTankDx));
    p.dx = kTankDx;
    p.cfl = 0.6;
    p.left = p.right = p.bottom = p.top = waves::Edge::Absorbing;
    p.spongeCells = 40;  // 2 m : une éponge de 1 m renvoie trop d'onde longue (mesuré : fréquence faussée de 2 % derrière la source)
    tank_ = std::make_unique<waves::Wave2D>(p);
    waves::PointSource s;
    s.x = kSourceStart;
    s.y = kSourceY;
    s.vx = speed_;
    s.omega = 2.0 * kPi * kF0;
    s.amplitude = 2.0;
    tank_->addSource(s);
    if (gpuOk_ && backend_ != kCpu) gpu_.upload(*tank_);
    accumulator_ = 0.0;
    dopplerDone_ = false;
    ahead_.clear();
    behind_.clear();
    aheadTime_.clear();
    behindTime_.clear();
    fAhead_ = fBehind_ = 0.0;
    lastDopplerAnalysis_ = 0.0;
    gpuVsCpuMax_ = gpuVsCpuL2_ = 0.0;
}

void AcousticsModule::updateDoppler() {
    if (dopplerDone_) return;
    const double dt = tank_->dt();
    const int cap = backend_ == kCpu ? maxStepsPerFrame_ : std::min(maxStepsPerFrame_, 60);  // le GPU relit les deux micros à chaque pas
    const int n = std::min(cap, static_cast<int>(accumulator_ / dt));
    accumulator_ = std::min(accumulator_ - n * dt, 2.0 * dt * cap);
    if (n <= 0) return;
    const int ia = tankIndex(kMicAhead, kSourceY), ib = tankIndex(kMicBehind, kSourceY);
    const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < n; ++k) {
        if (backend_ != kGpu) tank_->step();
        if (backend_ != kCpu) gpu_.step(1);
        const bool cpu = backend_ != kGpu;
        ahead_.push_back(cpu ? tank_->u()[ia] : gpu_.readValue(ia));
        behind_.push_back(cpu ? tank_->u()[ib] : gpu_.readValue(ib));
        aheadTime_.push_back(dopplerTime());
        behindTime_.push_back(dopplerTime());
    }
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    msPerStep_ = ms / n;
    if (ms > 18.0) maxStepsPerFrame_ = std::max(2, static_cast<int>(maxStepsPerFrame_ * 0.8));
    else if (ms < 8.0) maxStepsPerFrame_ = std::min(200, maxStepsPerFrame_ + 2);

    if (backend_ != kCpu) {
        gpu_.readField(gpuField_);
        gpuFieldD_.assign(gpuField_.begin(), gpuField_.end());
        if (backend_ == kBoth) {
            double num = 0.0, den = 0.0, maxDiff = 0.0, maxCpu = 0.0;
            for (std::size_t i = 0; i < gpuFieldD_.size(); ++i) {
                const double d = gpuFieldD_[i] - tank_->u()[i];
                maxDiff = std::max(maxDiff, std::abs(d));
                maxCpu = std::max(maxCpu, std::abs(tank_->u()[i]));
                num += d * d;
                den += tank_->u()[i] * tank_->u()[i];
            }
            gpuVsCpuMax_ = maxCpu > 0.0 ? maxDiff / maxCpu : 0.0;
            gpuVsCpuL2_ = den > 0.0 ? std::sqrt(num / den) : 0.0;
        }
    }
    if (dopplerTime() - lastDopplerAnalysis_ >= 1.0) {
        analyseDoppler();
        lastDopplerAnalysis_ = dopplerTime();
    }
    // fin : subsonique, la source arrive à 1 m du micro de devant ; supersonique, le micro de derrière a reçu 8 périodes (la source finit dans l'éponge) ; 90 s au plus
    const double behindStart = 3.0 + (kSourceStart + 3.0 * speed_ - kMicBehind) + 1.0;
    const bool enough = speed_ < 1.0 ? sourceX() >= kMicAhead - 1.0 : dopplerTime() >= behindStart + 8.0 / ac::dopplerFrequency(kF0, speed_, 1.0, false);
    if (enough || dopplerTime() >= 90.0) {
        analyseDoppler();
        dopplerDone_ = true;
    }
}

// Fréquence lue sur chaque micro, sur les échantillons qui ne contiennent que des ondes émises après la montée de la source (3 s).
void AcousticsModule::analyseDoppler() {
    const double v = speed_, tau = 3.0;
    auto read = [&](const std::vector<double>& u, const std::vector<double>& t, double start, double guess) {
        std::vector<double> part;
        for (std::size_t k = 0; k < u.size(); ++k)
            if (t[k] >= start) part.push_back(u[k]);
        if (part.size() * tank_->dt() * guess < 5.0) return 0.0;  // au moins 5 périodes
        return waves::peakFrequency(part, 1.0 / tank_->dt(), guess, 0.25);
    };
    if (v < 1.0) fAhead_ = read(ahead_, aheadTime_, tau + (kMicAhead - kSourceStart - v * tau) + 1.0, ac::dopplerFrequency(kF0, v, 1.0, true));
    else fAhead_ = 0.0;  // supersonique : la source arrive avant ses ondes
    fBehind_ = read(behind_, behindTime_, tau + (kSourceStart + v * tau - kMicBehind) + 1.0, ac::dopplerFrequency(kF0, v, 1.0, false));
}

// --------------------------------- UI ----------------------------------

void AcousticsModule::drawControls(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool interesse = atLeast(level, Level::Interesse);
    const bool college = atLeast(level, Level::College);
    const bool lycee = atLeast(level, Level::Lycee);
    const bool etudiant = atLeast(level, Level::Etudiant);
    bool changed = false;

    ImGui::SeparatorText("Expérience");
    int m = mode_;
    changed |= ImGui::RadioButton("Tuyau d'orgue", &m, kPipe);
    changed |= ImGui::RadioButton(college ? "Effet Doppler (source en mouvement)" : "Une source qui roule (effet Doppler)", &m, kDoppler);
    mode_ = m;

    pushSliderWidth();
    if (mode_ == kPipe) {
        ImGui::SeparatorText("Tuyau");
        changed |= ImGui::Checkbox(college ? "Bouché d'un côté (sinon ouvert aux deux bouts)" : "Fond fermé", &closed_);
        if (interesse) changed |= sliderD(college ? "Longueur L (m)" : "Longueur", &length_, 0.15, 0.6, college ? "%.2f" : "");
        if (college) changed |= sliderD("Rayon a (cm)", &radius_, 0.01, 0.05, "%.3f");
        if (lycee) changed |= ImGui::Checkbox("Bride (le tuyau débouche dans un mur)", &flanged_);
        if (ImGui::Button("Frapper (recommencer)")) changed = true;
        if (etudiant) ImGui::SliderInt("Pas de calcul par image", &pipeStepsPerFrame_, 5, 600);
    } else {
        ImGui::SeparatorText("Source");
        changed |= sliderD(college ? "Vitesse de la source v / c" : "Vitesse de la source", &speed_, 0.0, 1.6, college ? "%.2f" : "");
        if (interesse) sliderD("Vitesse du temps", &timeScale_, 0.1, 8.0, "x%.2f", ImGuiSliderFlags_Logarithmic);
        if (etudiant) {
            if (gpuOk_) {
                ImGui::TextDisabled("Processeur de calcul");
                int b = backend_;
                changed |= ImGui::RadioButton("CPU (double)", &b, kCpu);
                changed |= ImGui::RadioButton("GPU (float)", &b, kGpu);
                changed |= ImGui::RadioButton("Les deux (le CPU vérifie le GPU)", &b, kBoth);
                backend_ = b;
            } else {
                wrapped("Pas de compute shader disponible : calcul sur le CPU.", true);
            }
        }
        if (ImGui::Button(running_ ? "Pause" : "Lecture")) running_ = !running_;
        ImGui::SameLine();
        if (ImGui::Button("Recommencer")) changed = true;
    }
    popSliderWidth();
    if (changed) reset();

    if (college) {
        ImGui::SeparatorText("Grandeurs");
        if (mode_ == kPipe) {
            ImGui::Text("t = %.2f ms (enregistrement de %.0f ms)", 1e3 * axi_->time(), 1e3 * kRecordSeconds);
            ImGui::Text("vitesse du son c = 343 m/s");
            const double L = pipe_.cells * pipe_.h;
            ImGui::Text("L = %.3f m, a = %.1f mm", L, 1e3 * pipe_.radiusCells * pipe_.h);
            ImGui::Text("f1 sans correction : %.1f Hz", ac::pipeFrequency(1, L, 0.0, 343.0, closed_));
        } else {
            ImGui::Text("t = %.1f s", dopplerTime());
            ImGui::Text("ondes : c = 1 m/s, f0 = %.1f Hz, λ0 = %.2f m", kF0, 1.0 / kF0);
            ImGui::Text("source : v = %.2f m/s, en x = %.1f m", speed_, sourceX());
        }
    }
}

void AcousticsModule::drawInvariants(const UiContext& ctx) {
    const Level level = ctx.level;
    const bool college = atLeast(level, Level::College);
    const bool lycee = atLeast(level, Level::Lycee);
    const bool etudiant = atLeast(level, Level::Etudiant);
    const bool chercheur = atLeast(level, Level::Chercheur);

    if (mode_ == kPipe) {
        if (!college) {
            wrapped("On a frappé le tuyau : le son fait des allers-retours dedans. Seules certaines notes tiennent, celles dont les ondes « rentrent » juste dans le tuyau. "
                    "Le graphe de droite montre ces notes (les pics). Un tuyau plus long donne des notes plus graves.",
                    true);
            if (closed_) wrapped("Fond fermé : la note la plus grave est deux fois plus grave qu'avec un tuyau ouvert de même longueur.", true);
            return;
        }
        const double L = pipe_.cells * pipe_.h, a = pipe_.radiusCells * pipe_.h;
        ImGui::SeparatorText(closed_ ? "Tuyau bouché : f_n = (2n - 1) c / 4L" : "Tuyau ouvert : f_n = n c / 2L");
        if (!pipeDone_) ImGui::TextDisabled("Enregistrement en cours : les pics s'affinent à mesure que le son dure.");
        const int cols = etudiant ? 5 : 3;
        if (ImGui::BeginTable("##pipe", cols, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("n");
            ImGui::TableSetupColumn("mesurée");
            ImGui::TableSetupColumn(lycee ? "sans corr." : "formule");
            if (etudiant) {
                ImGui::TableSetupColumn("corrigée");
                ImGui::TableSetupColumn("δ/a (théorie)");
            }
            ImGui::TableHeadersRow();
            for (int n = 1; n <= kHarmonics; ++n) {
                const double f = measured_[n - 1];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%d", closed_ ? 2 * n - 1 : n);
                ImGui::TableNextColumn();
                ImGui::Text(f > 0.0 ? "%.1f" : "-", f);
                ImGui::TableNextColumn();
                ImGui::Text("%.1f", ac::pipeFrequency(n, L, 0.0, 343.0, closed_));
                if (etudiant) {
                    ImGui::TableNextColumn();
                    ImGui::Text("%.1f", ac::pipeFrequency(n, L, pipeDeltaAt(f > 0.0 ? f : ac::pipeFrequency(n, L, 0.0, 343.0, closed_)), 343.0, closed_));
                    ImGui::TableNextColumn();
                    if (f > 0.0) {
                        const double leff = ac::effectiveLength(n, f, axi_->dt(), pipe_.h, pipe_.params.cfl, closed_);
                        const double delta = closed_ ? leff - L : 0.5 * (leff - L);
                        ImGui::Text("%.2f (%.2f)", delta / a, pipeDeltaAt(f) / a);
                    } else {
                        ImGui::Text("-");
                    }
                }
            }
            ImGui::EndTable();
        }
        if (lycee)
            wrapped(strf("Les notes mesurées sont un peu plus graves que la formule : le tuyau « paraît » plus long de δ ≈ %.2f a = %.1f mm à chaque bout ouvert (correction d'extrémité).",
                         pipeDelta0() / a, 1e3 * pipeDelta0()),
                    true);
        if (etudiant) wrapped("Entre parenthèses : δ / a théorique (sans bride : Levine-Schwinger exact, Aarts 2026 ; bride : 0,8216, Norris et Sheng 1989, valeur statique).", true);
        if (chercheur)
            wrapped("La grille (6 cellules par rayon) surestime δ d'environ 0,06 a, à l'ordre 1 (arête vive) ; le fondamental est en plus faussé par l'éponge, en champ proche (λ = 1,3 m pour 0,3 m de "
                    "domaine). Les tests extrapolent 6 et 12 cellules : écart au plus 0,009 a pour ka de 0,74 à 2,26.",
                    true);
        if (etudiant) ImGui::Text("CPU : %.3f ms par pas, %d x %d cellules", msPerStep_, pipe_.params.cellsZ, pipe_.params.cellsR);
        return;
    }

    // Doppler
    const double v = speed_;
    if (!college) {
        wrapped(v < 1.0 ? "Devant la source les vagues sont serrées (son plus aigu), derrière elles sont étirées (son plus grave). C'est le bruit d'une ambulance qui passe : aigu quand elle arrive, grave quand elle s'éloigne."
                        : "La source va plus vite que ses propres vagues : elles s'empilent derrière elle en forme de V, comme le sillage d'un bateau ou le « bang » d'un avion supersonique.",
                true);
        return;
    }
    ImGui::SeparatorText("Effet Doppler");
    if (v < 1.0) {
        ImGui::Text("devant : f' = f0 / (1 - v/c) = %.3f Hz", ac::dopplerFrequency(kF0, v, 1.0, true));
        ImGui::Text("   mesurée : %s", fAhead_ > 0.0 ? strf("%.3f Hz", fAhead_).c_str() : "(en attente)");
    } else {
        ImGui::Text("devant : rien, la source arrive avant ses ondes");
    }
    ImGui::Text("derrière : f' = f0 / (1 + v/c) = %.3f Hz", ac::dopplerFrequency(kF0, v, 1.0, false));
    ImGui::Text("   mesurée : %s", fBehind_ > 0.0 ? strf("%.3f Hz", fBehind_).c_str() : "(en attente)");
    if (lycee && v > 1.0) ImGui::Text("cône de Mach : sin α = c / v, α = %.1f°", std::asin(1.0 / v) * 180.0 / kPi);
    if (lycee && v < 1.0) wrapped("La fréquence de la source ne change pas : c'est l'écart entre deux crêtes qui change, car la source avance pendant une période.", true);
    if (etudiant) {
        ImGui::SeparatorText("Sur la grille");
        const double ga = ac::dopplerFrequencyGrid(kF0, v, tank_->dt(), kTankDx, 0.6, true), gb = ac::dopplerFrequencyGrid(kF0, v, tank_->dt(), kTankDx, 0.6, false);
        if (v < 1.0) wrapped(strf("devant : %.4f Hz (ω' = ω0 + v k(ω'), dispersion de la grille)", ga));
        ImGui::Text("derrière : %.4f Hz", gb);
        wrapped("Les ondes courtes vont moins vite sur la grille (O2) : devant la source, où elles sont serrées, la fréquence monte un peu plus que dans le continu. Derrière, la lecture est moins "
                "propre : une source ponctuelle en 2D laisse un sillage, et l'éponge renvoie un peu des ondes longues (au pourcent).",
                true);
        ImGui::Text("%s : %.3f ms par pas", backend_ == kCpu ? "CPU" : (backend_ == kGpu ? "GPU" : "CPU + GPU"), msPerStep_);
        if (backend_ == kBoth) ImGui::Text("écart GPU / CPU : max %.1e, L2 %.1e", gpuVsCpuMax_, gpuVsCpuL2_);
    }
}

void AcousticsModule::drawGraphs(const UiContext& ctx) {
    const bool theory = atLeast(ctx.level, Level::College);
    const bool lycee = atLeast(ctx.level, Level::Lycee);
    if (!ImPlot::BeginSubplots("##graphes", 1, 2, ImVec2(-1.0f, -1.0f))) return;
    if (mode_ == kPipe) {
        if (ImPlot::BeginPlot("Pression au micro p(t)")) {
            ImPlot::SetupAxes("t (ms)", "p", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            const int count = static_cast<int>(record_.size()), start = std::max(0, count - 6000);
            std::vector<double> t, p;
            for (int k = start; k < count; ++k) {
                t.push_back(1e3 * recordTime_[k]);
                p.push_back(record_[k]);
            }
            if (!t.empty()) ImPlot::PlotLine("micro", t.data(), p.data(), static_cast<int>(t.size()), lineSpec(kCpuColor));
            ImPlot::EndPlot();
        }
        if (ImPlot::BeginPlot("Spectre : les notes du tuyau")) {
            ImPlot::SetupAxes("f (Hz)", "amplitude (échelle log)", 0, 0);
            ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);  // les harmoniques sont 10 à 1000 fois plus faibles que le fondamental
            ImPlot::SetupAxisLimits(ImAxis_X1, 0.0, 5000.0, ImPlotCond_Always);
            ImPlot::SetupAxisLimits(ImAxis_Y1, 1e-5, 2.0, ImPlotCond_Always);
            if (!spectrum_.empty()) ImPlot::PlotLine("calcul", spectrumFreq_.data(), spectrum_.data(), static_cast<int>(spectrum_.size()), lineSpec(kCpuColor));
            if (theory) {
                const double L = pipe_.cells * pipe_.h;
                std::vector<double> ideal, corrected;
                for (int n = 1; n <= 12; ++n) {
                    const double f = ac::pipeFrequency(n, L, 0.0, 343.0, closed_);
                    if (f > 5000.0) break;
                    ideal.push_back(f);
                    corrected.push_back(ac::pipeFrequency(n, L, pipeDeltaAt(f), 343.0, closed_));
                }
                ImPlot::PlotInfLines(lycee ? "sans correction" : "formule", ideal.data(), static_cast<int>(ideal.size()), ImPlotSpec(ImPlotProp_LineColor, toImVec4(kBlue, 0.7f)));
                if (lycee)
                    ImPlot::PlotInfLines("avec correction d'extrémité", corrected.data(), static_cast<int>(corrected.size()), ImPlotSpec(ImPlotProp_LineColor, toImVec4(kWallColor, 0.8f)));
            }
            ImPlot::EndPlot();
        }
    } else {
        if (ImPlot::BeginPlot("Micros : devant et derrière")) {
            ImPlot::SetupAxes("t (s)", "u", ImPlotAxisFlags_AutoFit, ImPlotAxisFlags_AutoFit);
            const int count = static_cast<int>(ahead_.size()), start = std::max(0, count - 400);
            if (count > start) {
                ImPlot::PlotLine("devant", aheadTime_.data() + start, ahead_.data() + start, count - start, lineSpec(kMicColor));
                ImPlot::PlotLine("derrière", behindTime_.data() + start, behind_.data() + start, count - start, lineSpec(kWallColor));
            }
            ImPlot::EndPlot();
        }
        if (ImPlot::BeginPlot("Fréquences (Hz)")) {
            ImPlot::SetupAxes("vitesse de la source v / c", "f (Hz)", 0, 0);
            ImPlot::SetupAxisLimits(ImAxis_X1, 0.0, 1.6, ImPlotCond_Always);
            ImPlot::SetupAxisLimits(ImAxis_Y1, 0.0, 4.0, ImPlotCond_Always);
            std::vector<double> vs, fa, fb;  // devant jusqu'à 0,95 c (la formule diverge en v = c), derrière jusqu'à 1,6 c
            for (int k = 0; k <= 160; ++k) {
                vs.push_back(k / 100.0);
                fa.push_back(k <= 95 ? ac::dopplerFrequency(kF0, k / 100.0, 1.0, true) : std::nan(""));
                fb.push_back(ac::dopplerFrequency(kF0, k / 100.0, 1.0, false));
            }
            if (theory) {
                ImPlot::PlotLine("devant : f0 / (1 - v/c)", vs.data(), fa.data(), static_cast<int>(vs.size()), lineSpec(kMicColor));
                ImPlot::PlotLine("derrière : f0 / (1 + v/c)", vs.data(), fb.data(), static_cast<int>(vs.size()), lineSpec(kWallColor));
            }
            if (fAhead_ > 0.0) ImPlot::PlotScatter("mesuré devant", &speed_, &fAhead_, 1);
            if (fBehind_ > 0.0) ImPlot::PlotScatter("mesuré derrière", &speed_, &fBehind_, 1);
            const double f0 = kF0;
            ImPlot::PlotInfLines("f0", &f0, 1, ImPlotSpec(ImPlotProp_LineColor, toImVec4(kGuideGrey), ImPlotProp_Flags, ImPlotInfLinesFlags_Horizontal));
            ImPlot::EndPlot();
        }
    }
    ImPlot::EndSubplots();
}

void AcousticsModule::drawScene(Renderer& renderer, const UiContext& ctx) {
    std::vector<Vertex> lines;
    if (mode_ == kPipe) {
        // vue recadrée sur le tuyau : de 10 cm avant le fond (ou la bouche gauche) à 25 cm après la bouche, r <= 5 a, en miroir (r < 0 en bas)
        const ac::AxiParams& p = pipe_.params;
        const int nz = p.cellsZ, nr = p.cellsR;
        const double h = pipe_.h, a = pipe_.radiusCells * h, z0 = pipe_.firstCell * h, zm = pipe_.mouthZ;
        const int i0 = std::max(0, static_cast<int>((z0 - 0.1) / h)), i1 = std::min(nz, static_cast<int>((zm + 0.25) / h));
        const int nrc = std::min(nr, 5 * pipe_.radiusCells);
        const int cz = i1 - i0;
        const double scale = 10.0 / (cz * h);
        const double zc = 0.5 * (i0 + i1) * h;
        auto X = [&](double z) { return static_cast<float>((z - zc) * scale); };
        auto Z = [&](double r) { return static_cast<float>(r * scale); };
        const double rv = nrc * h;
        addSegment(lines, X(i0 * h), 0, Z(-rv), X(i1 * h), 0, Z(-rv), kGuideGrey);
        addSegment(lines, X(i0 * h), 0, Z(rv), X(i1 * h), 0, Z(rv), kGuideGrey);
        for (double sgn : {-1.0, 1.0}) {
            addSegment(lines, X(z0), 0.06f, Z(sgn * a), X(zm), 0.06f, Z(sgn * a), kWallColor);
            if (flanged_) {
                addSegment(lines, X(zm), 0.06f, Z(sgn * a), X(zm), 0.06f, Z(sgn * rv), kWallColor);
                if (!closed_) addSegment(lines, X(z0), 0.06f, Z(sgn * a), X(z0), 0.06f, Z(sgn * rv), kWallColor);
            }
        }
        if (closed_) addSegment(lines, X(z0), 0.06f, Z(-a), X(z0), 0.06f, Z(a), kWallColor);
        addCircle(lines, X((pipe_.probeI + 0.5) * h), Z(0.0), 0.12f, kMicColor);
        renderer.draw(Primitive::Lines, lines);
        display_.assign(static_cast<std::size_t>(cz) * 2 * nrc, 0.0);
        const std::vector<double>& u = axi_->u();
        for (int jj = 0; jj < 2 * nrc; ++jj) {
            const int j = jj < nrc ? nrc - 1 - jj : jj - nrc;
            for (int i = 0; i < cz; ++i) display_[static_cast<std::size_t>(jj) * cz + i] = std::clamp(u[static_cast<std::size_t>(j) * nz + i0 + i], -1.0, 1.0);
        }
        // makeRelief centre le champ : son centre (cellules i0 .. i1, r = 0) tombe sur zc ; décalage d'une demi-cellule négligeable à l'écran
        renderer.draw(Primitive::Lines, makeRelief(display_, cz, 2 * nrc, h * scale, 0.8f, 0.4f, std::max(1, cz / 90)));
        return;
    }

    const float kScene = 0.32f;
    auto X = [&](double x) { return static_cast<float>((x - 0.5 * kTankWidth) * kScene); };
    auto Z = [&](double y) { return static_cast<float>((y - 0.5 * kTankHeight) * kScene); };
    addSegment(lines, X(0), 0, Z(0), X(kTankWidth), 0, Z(0), kGuideWhite);
    addSegment(lines, X(kTankWidth), 0, Z(0), X(kTankWidth), 0, Z(kTankHeight), kGuideWhite);
    addSegment(lines, X(kTankWidth), 0, Z(kTankHeight), X(0), 0, Z(kTankHeight), kGuideWhite);
    addSegment(lines, X(0), 0, Z(kTankHeight), X(0), 0, Z(0), kGuideWhite);
    const double sp = 2.0;
    addSegment(lines, X(sp), 0, Z(sp), X(kTankWidth - sp), 0, Z(sp), kSpongeColor);
    addSegment(lines, X(kTankWidth - sp), 0, Z(sp), X(kTankWidth - sp), 0, Z(kTankHeight - sp), kSpongeColor);
    addSegment(lines, X(kTankWidth - sp), 0, Z(kTankHeight - sp), X(sp), 0, Z(kTankHeight - sp), kSpongeColor);
    addSegment(lines, X(sp), 0, Z(kTankHeight - sp), X(sp), 0, Z(sp), kSpongeColor);
    const double xs = std::min(sourceX(), kTankWidth);  // au-delà, la source est sortie de la cuve
    addCircle(lines, X(xs), Z(kSourceY), 0.12f, kGuideWhite);
    addCircle(lines, X(kMicAhead), Z(kSourceY), 0.08f, kMicColor);
    addCircle(lines, X(kMicBehind), Z(kSourceY), 0.08f, kWallColor);
    if (atLeast(ctx.level, Level::Lycee) && speed_ > 1.0) {  // cône de Mach prévu : demi-angle asin(c / v), sommet sur la source
        const double alpha = std::asin(1.0 / speed_);
        const double len = std::min((xs - kSourceStart) / std::cos(alpha), (0.5 * kTankHeight - 0.5) / std::sin(alpha));
        for (double sgn : {-1.0, 1.0})
            addSegment(lines, X(xs), 0.06f, Z(kSourceY), X(xs - len * std::cos(alpha)), 0.06f, Z(kSourceY + sgn * len * std::sin(alpha)), kBlue);
    }
    renderer.draw(Primitive::Lines, lines);
    const std::vector<double>& u = backend_ == kGpu ? gpuFieldD_ : tank_->u();
    if (u.empty()) return;
    display_.resize(u.size());
    for (std::size_t i = 0; i < u.size(); ++i) display_[i] = std::clamp(u[i], -0.25, 0.25);
    renderer.draw(Primitive::Lines, makeRelief(display_, tank_->pointsX(), tank_->pointsY(), kTankDx * kScene, 4.0f, 0.15f, std::max(1, tank_->pointsX() / 90)));
}

void AcousticsModule::frameCamera(Camera& camera) const {
    camera.target[0] = 0.0f;
    camera.target[1] = 0.0f;
    camera.target[2] = 0.0f;
    camera.distance = 11.0f;
    camera.yaw = 0.0f;
    camera.pitch = 1.05f;
}

// ------------------------------- textes --------------------------------

const char* AcousticsModule::explanation(Level level) const {
    switch (level) {
        case Level::Vulgarisation:
            return "Le son est une onde de pression : l'air est un peu comprimé puis détendu, très vite.\n\n"
                   "Tuyau d'orgue : on frappe l'air dans un tuyau. Le son fait des allers-retours et seules certaines notes « tiennent » dans le tuyau. Un tuyau long chante grave, "
                   "un tuyau court chante aigu. Fermer un bout rend la note encore plus grave.\n\n"
                   "Effet Doppler : quand une ambulance arrive, sa sirène paraît plus aiguë ; quand elle s'éloigne, plus grave. Ici une source avance dans une cuve à vagues : "
                   "les vagues sont serrées devant elle et étirées derrière. Si elle va plus vite que les vagues, elle laisse un sillage en V, comme un bateau.";
        case Level::Interesse:
            return "Dans un tuyau, le son rebondit aux deux bouts. Une note tient si un nombre entier de demi-ondes (tuyau ouvert) ou un nombre impair de quarts d'onde (tuyau bouché) "
                   "rentre dans la longueur. D'où une série de notes : la fondamentale et ses harmoniques, visibles comme des pics sur le spectre.\n\n"
                   "Surprise : le bout ouvert n'est pas exactement là où le son s'arrête. L'air vibre encore un peu au-delà, comme si le tuyau était plus long d'environ 0,6 fois son rayon.\n\n"
                   "Effet Doppler : la source émet toujours au même rythme, mais elle avance pendant ce temps. Devant, deux crêtes sont plus proches (plus aigu) ; derrière, plus éloignées (plus grave). "
                   "Au-delà de la vitesse des ondes, plus rien n'arrive devant avant la source : c'est le « mur du son ».";
        case Level::College:
            return "Fréquence f (en hertz, Hz), vitesse du son c (343 m/s dans l'air à 20 °C), longueur d'onde λ = c / f.\n\n"
                   "Tuyau ouvert aux deux bouts, de longueur L : f_n = n × c / (2L) (n = 1, 2, 3...). Tuyau bouché d'un côté : f_n = (2n − 1) × c / (4L), seulement les harmoniques impairs. "
                   "Exemple : L = 0,3 m bouché donne f1 = 343 / 1,2 ≈ 286 Hz.\n\n"
                   "Effet Doppler pour une source qui avance à la vitesse v : devant, f' = f0 / (1 − v/c) ; derrière, f' = f0 / (1 + v/c). Le panneau Invariants compare ces formules à la mesure.";
        case Level::Lycee:
            return "Dans le tuyau, la pression obéit à l'équation d'onde. Un fond fermé est un ventre de pression (l'air ne peut pas sortir), un bout ouvert est à peu près un noeud (p ≈ 0). "
                   "Ondes stationnaires : L = (2n − 1) λ / 4 (bouché), L = n λ / 2 (ouvert).\n\n"
                   "Le bout ouvert rayonne : le noeud de pression est un peu à l'extérieur, à la distance δ (correction d'extrémité). Pour un tuyau mince sans bride, δ = 0,6127 a ; "
                   "s'il débouche dans un mur (bride), δ = 0,8216 a. On remplace L par L + δ par bout ouvert : les notes mesurées tombent sur la courbe orange du spectre.\n\n"
                   "Doppler : pendant une période T0 la source avance de v T0, donc la longueur d'onde devant vaut λ' = (c − v) T0, d'où f' = c / λ' = f0 / (1 − v/c). "
                   "Si v > c, les fronts s'empilent sur un cône (Mach) de demi-angle α tel que sin α = c / v.";
        case Level::Etudiant:
            return "Le tuyau est calculé en vrai 3D grâce à la symétrie de révolution : ∂²p/∂t² = c² [ (1/r) ∂/∂r (r ∂p/∂r) + ∂²p/∂z² ], en volumes finis (cellules centrées en r = (j + 1/2) h, "
                   "la face de l'axe a une aire nulle), saute-mouton. Énergie discrète conservée à 1e-14, mode radial J0 d'un cylindre retrouvé à l'ordre 2 (rapports d'erreur 3,99 et 4,00). "
                   "La paroi du tuyau est infiniment mince (faces fermées), comme dans la solution de Levine et Schwinger (1948).\n\n"
                   "Les fréquences sont lues par FFT (fenêtre de Hann, parabole) ; la longueur effective se déduit du nombre d'onde de la grille le long de l'axe, k h = 2 asin(sin(ω dt / 2) / C). "
                   "Mesuré, après extrapolation de 6 et 12 cellules par rayon (l'erreur est d'ordre 1 : arête vive) : δ / a à 0,009 près de la solution exacte pour ka de 0,74 à 2,26.\n\n"
                   "Doppler : la source mobile est répartie sur les 4 noeuds voisins (poids bilinéaires, somme 1), pour glisser sans sauts. Le CPU et le GPU donnent le même champ à 2e-6 près.";
        case Level::Chercheur:
            return "Correction d'extrémité exacte (Wiener-Hopf, Levine et Schwinger 1948) : ℓ0 / a = 0,612701..., et non 0,6133 comme publié en 1948 (trop grand de 0,1 %, valeur recopiée depuis) : "
                   "R. M. Aarts, arXiv:2612.01816 (2026), avec une approximation sur 0 < ka < 3,8317 à 0,002 a près, utilisée ici. Bride infinie : 0,8216 a (Norris et Sheng 1989) ; Rayleigh 8 / (3π) = 0,849 a.\n\n"
                   "Pièges mesurés : (1) l'éponge à 0,3 m de la bouche est en champ proche pour le fondamental (λ = 1,3 m) : il est faussé de quelques % (0,66 a au lieu de 0,61, et la bride converge vers 0,85 au lieu de 0,82) ; "
                   "on compare donc sur les harmoniques 3 à 8. (2) Une paroi d'une cellule d'épaisseur (a / 6) donne 0,73 a au lieu de 0,61 : il faut la paroi mince.\n\n"
                   "Doppler sur la grille : ω' = ω0 ± v k(ω') avec la relation de dispersion discrète. Ondes planes (ligne source mobile) : derrière la source la mesure colle à cette formule à 2e-7 près "
                   "(le continu se trompe de 3e-4), devant à 7,5e-4 ; à v = 0,6 c le continu se trompe de 2,9 %. Une source ponctuelle 2D laisse un sillage (la fonction de Green 2D a une queue) : derrière, la lecture n'est bonne qu'au pourcent.";
    }
    return "";
}

void AcousticsModule::registerQuantities() {
    registry_.onChange([this] { reset(); });
    registry_.number("length", "Tuyau", "Longueur L", "Longueur", "m", &length_, 0.15, 0.6, Level::Interesse, 2, false, true);
    registry_.number("radius", "Tuyau", "Rayon a", "", "m", &radius_, 0.01, 0.05, Level::College, 3, false, true);
    registry_.number("speed", "Doppler", "Vitesse de la source v / c", "Vitesse de la source", "", &speed_, 0.0, 1.6, Level::Vulgarisation, 2, false, true);
    registry_.number("timescale", "Temps", "Vitesse du temps", "", "", &timeScale_, 0.05, 8.0, Level::Interesse, 2, true, false);
    registry_.addScalar({"f_ahead", "Fréquence devant la source", "Hz", [this] { return fAhead_; }});
    registry_.addScalar({"f_behind", "Fréquence derrière la source", "Hz", [this] { return fBehind_; }});
    registry_.choice("mode", "Scénario", "Scénario (0 tuyau, 1 Doppler)", 1.0, [this] { return static_cast<double>(mode_); },
                     [this](double v) { mode_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
    registry_.choice("closed", "Tuyau", "Bouché d'un côté", 1.0, [this] { return static_cast<double>(closed_); },
                     [this](double v) { closed_ = static_cast<int>(v); }, true, 0, Level::Vulgarisation);
    registry_.choice("flanged", "Tuyau", "Bride", 1.0, [this] { return static_cast<double>(flanged_); },
                     [this](double v) { flanged_ = static_cast<int>(v); }, true, 0, Level::Lycee);
    registry_.choice("backend", "Calcul", "Calcul (0 CPU, 1 GPU, 2 les deux)", 2.0, [this] { return static_cast<double>(backend_); },
                     [this](double v) { backend_ = static_cast<int>(v); }, true, 0, Level::College);
}

}  // namespace pl
