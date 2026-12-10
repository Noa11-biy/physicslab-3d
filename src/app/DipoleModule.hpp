// E6 : rayonnement d'un dipôle électrique oscillant, FDTD à symétrie de révolution (r, z) avec PML. On voit les ondes quitter le dipôle, on mesure la puissance
// rayonnée (flux de l'énergie à travers un cylindre) contre P = mu0 p0^2 w^4 / (12 pi c), le diagramme en sin^2(theta) et, par un balayage de fréquence, la loi en w^4.
#pragma once

#include <memory>
#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/electro/Fdtd.hpp"

namespace pl {

class DipoleModule final : public SimulationModule {
public:
    DipoleModule();

    const char* domain() const override { return "Électrodynamique"; }
    const char* title() const override { return "E6 - Rayonnement d'un dipôle oscillant"; }
    const char* explanation(Level level) const override;

    Registry* registry() override { return &registry_; }

    void reset() override;
    void update(double frameSeconds) override;

    void drawControls(const UiContext& ctx) override;
    void drawInvariants(const UiContext& ctx) override;
    void drawGraphs(const UiContext& ctx) override;

    void drawScene(Renderer& renderer, const UiContext& ctx) override;
    void frameCamera(Camera& camera) const override;

private:
    void registerQuantities();
    Registry registry_;
    static constexpr int kNr = 110, kNz = 181, kPml = 14;
    static constexpr int kPatternCount = 6;
    void stepOnce();
    void finishWindow();
    void runSweep();
    double omega() const;

    // paramètres
    double lambdaCells_ = 24.0;     // longueur d'onde en mailles (d = 1 mm)
    double p0_ = 1e-12;             // moment dipolaire [C m]
    bool pml_ = true;
    double stepsPerFrame_ = 8.0;

    // simulation
    std::unique_ptr<electro::fdtd::Yee2DAxi> y_;
    long long step_ = 0;
    int periodSteps_ = 1;
    double windowFlux_ = 0.0;
    int windowCount_ = 0;
    double measuredPower_ = 0.0;
    bool measured_ = false;
    std::vector<double> windowPattern_, pattern_;
    std::vector<double> field_;
    double maxAbs_ = 1.0;
    Series powerSeries_;
    // balayage
    std::vector<double> sweepOmega_, sweepPower_, sweepTheory_;
    double sweepSlope_ = 0.0;
};

}  // namespace pl
