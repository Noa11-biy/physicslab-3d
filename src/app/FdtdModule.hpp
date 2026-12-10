// E4 : ondes électromagnétiques en FDTD (grille de Yee). Deux scénarios : (1) une impulsion plane qui arrive sur une lame de diélectrique, en 1D, avec
// mesure des amplitudes réfléchie et transmise contre les coefficients de Fresnel ; (2) une onde entretenue dans un plan (TM_z, 2D) qui traverse un bloc de
// diélectrique, avec au choix des murs conducteurs (l'onde rebondit) ou une couche absorbante PML (l'onde sort comme dans l'espace libre).
#pragma once

#include <memory>
#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/electro/Fdtd.hpp"

namespace pl {

class FdtdModule final : public SimulationModule {
public:
    FdtdModule();

    const char* domain() const override { return "Électrodynamique"; }
    const char* title() const override { return "E4 - Onde électromagnétique en FDTD : Fresnel, PML"; }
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
    enum Scenario { kSlab1D = 0, kWave2D };

    void step1D();
    void step2D();
    void measure1D();

    // paramètres
    int scenario_ = kSlab1D;
    double epsilonR_ = 4.0;
    bool pml_ = true;
    double courant_ = 0.5;
    double stepsPerFrame_ = 12.0;

    // 1D
    std::unique_ptr<electro::fdtd::Yee1D> y1_;
    int srcNode_ = 300, interfaceNode_ = 900, slabEnd_ = 1380, probeA_ = 600, probeB_ = 1000;
    std::vector<double> trA_, trB_, trT_;    // traces aux sondes et temps (c t / dx)
    double incident_ = 0.0, reflected_ = 0.0, transmitted_ = 0.0;
    bool measured_ = false;
    int steps1D_ = 0;
    Series probeASeries_, probeBSeries_;
    std::vector<double> profile_;
    // 2D
    std::unique_ptr<electro::fdtd::Yee2D> y2_;
    int steps2D_ = 0;
    double maxAbs_ = 1e-3;
    Series energySeries_, probe2Series_;
    std::vector<double> field2_;
    double lambdaCells_ = 20.0;
};

}  // namespace pl
