// O5 : acoustique. Deux expériences.
//   - Tuyau d'orgue : un vrai tuyau cylindrique (calcul axisymétrique r, z, dans l'air, c = 343 m/s), bouché ou ouvert, avec ou sans bride. On le « frappe »
//     (impulsion de pression), un micro enregistre, le spectre montre les résonances, comparées à f_n = (2n - 1) c / 4L (bouché) ou n c / 2L (ouvert) avec et sans
//     la correction d'extrémité (Levine-Schwinger, valeur exacte d'Aarts 2026 ; bride : Norris et Sheng 1989).
//   - Effet Doppler : une source qui avance dans une cuve à ondes (c = 1 m/s, f0 = 1 Hz), plus ou moins vite que les ondes (cône de Mach) ; deux micros lisent la
//     fréquence devant et derrière, comparée à f0 / (1 -+ v / c) et à la même formule avec la dispersion de la grille. CPU, GPU ou les deux, comme O3 et O4.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/render/GpuWave2D.hpp"
#include "physicslab/waves/Acoustics.hpp"
#include "physicslab/waves/Wave.hpp"

namespace pl {

class AcousticsModule final : public SimulationModule {
public:
    explicit AcousticsModule(std::string shaderDir);
    ~AcousticsModule() override;

    const char* domain() const override { return "Ondes"; }
    const char* title() const override { return "O5 - Acoustique : tuyau d'orgue et effet Doppler"; }
    const char* explanation(Level level) const override;

    Registry* registry() override { return &registry_; }

    void reset() override;
    void update(double frameSeconds) override;

    void drawControls(const UiContext& ctx) override;
    void drawInvariants(const UiContext& ctx) override;
    void drawGraphs(const UiContext& ctx) override;
    bool hasAnalysis(const UiContext&) const override { return false; }
    void drawAnalysis(const UiContext&) override {}

    void drawScene(Renderer& renderer, const UiContext& ctx) override;
    void frameCamera(Camera& camera) const override;

private:
    void registerQuantities();
    Registry registry_;
    enum Mode { kPipe = 0, kDoppler };
    enum Backend { kCpu = 0, kGpu, kBoth };

    // ---- tuyau
    static constexpr double kRecordSeconds = 0.08;   // durée d'un enregistrement (une frappe)
    void resetPipe();
    void updatePipe();
    void analysePipe();
    double pipeDelta0() const;                        // correction d'extrémité théorique (ka -> 0), en m
    double pipeDeltaAt(double frequency) const;       // à la fréquence donnée (sans bride : Aarts Eq. 12 ; bride : valeur statique)

    // ---- Doppler (cuve 30 x 12 m, dx = 0,05 m, éponge de 2 m)
    static constexpr double kTankWidth = 30.0, kTankHeight = 12.0, kTankDx = 0.05, kSourceStart = 6.0, kSourceY = 6.0;
    static constexpr double kMicAhead = 27.0, kMicBehind = 3.0, kF0 = 1.0;
    void resetDoppler();
    void updateDoppler();
    void analyseDoppler();
    double sourceX() const { return kSourceStart + speed_ * dopplerTime(); }
    double dopplerTime() const { return backend_ == kGpu ? gpu_.time() : tank_->time(); }
    int tankIndex(double x, double y) const;

    // paramètres
    int mode_ = kPipe;
    double length_ = 0.3, radius_ = 0.03;   // tuyau [m]
    bool closed_ = true, flanged_ = false;
    int pipeStepsPerFrame_ = 80;
    double speed_ = 0.5;                     // v / c de la source
    int backend_ = kCpu;
    double timeScale_ = 2.0;
    bool running_ = true;

    // tuyau
    waves::acoustics::Pipe pipe_;
    std::unique_ptr<waves::acoustics::AxisymmetricWave> axi_;
    std::vector<double> record_, recordTime_;
    std::vector<double> spectrum_, spectrumFreq_;
    std::vector<double> measured_;            // fréquences des résonances lues (n = 1 ..), 0 : pas trouvée
    bool pipeDone_ = false;
    long long lastAnalysis_ = 0;

    // Doppler
    std::string shaderDir_;
    GpuWave2D gpu_;
    bool gpuOk_ = false;
    std::unique_ptr<waves::Wave2D> tank_;
    std::vector<float> gpuField_;
    std::vector<double> gpuFieldD_;
    double gpuVsCpuMax_ = 0.0, gpuVsCpuL2_ = 0.0;
    double accumulator_ = 0.0;
    int maxStepsPerFrame_ = 20;
    double msPerStep_ = 0.0;
    bool dopplerDone_ = false;
    std::vector<double> ahead_, behind_, aheadTime_, behindTime_;
    double fAhead_ = 0.0, fBehind_ = 0.0;
    double lastDopplerAnalysis_ = 0.0;

    std::vector<double> display_;
};

}  // namespace pl
