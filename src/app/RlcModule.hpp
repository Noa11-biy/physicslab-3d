// E5 : circuit RLC série. Régime libre (une capacité chargée qu'on referme sur L et R) ou forcé (source sinusoïdale). La solution exacte du ressort amorti de M2
// donne q(t) et i(t) ; on montre les tensions aux bornes de chaque élément (loi des mailles), le portrait de phase, la courbe de résonance et le déphasage.
#pragma once

#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/electro/Rlc.hpp"

namespace pl {

class RlcModule final : public SimulationModule {
public:
    RlcModule();

    const char* domain() const override { return "Électrodynamique"; }
    const char* title() const override { return "E5 - Circuit RLC : oscillations et résonance"; }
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
    void sample();
    electro::SeriesRlc circuit() const;
    void state(double t, double& q, double& i, double& vSource, double& vL) const;

    Registry registry_;

    // paramètres
    double inductanceMilli_ = 10.0;    // mH
    double capacitanceNano_ = 100.0;   // nF
    double resistance_ = 10.0;         // ohm
    bool forced_ = false;
    double ratio_ = 1.0;               // w / w0 de la source
    double sourceVolts_ = 1.0;
    double periodsPerSecond_ = 5.0;    // lecture : périodes propres par seconde

    // simulation
    OscillatorProblem problem_;
    double time_ = 0.0;
    double qScale_ = 1.0, iScale_ = 1.0, vScale_ = 1.0;
    Series qSeries_, iSeries_, vcSeries_, vrSeries_, vlSeries_, vsSeries_, energySeries_;
    std::vector<Vertex> trail_;
    std::vector<double> sweepW_, sweepI_, sweepPhase_;
    double kirchhoffResidual_ = 0.0;
};

}  // namespace pl
