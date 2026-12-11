// E2b : charges libres en interaction de Coulomb. Trois scénarios : un atome (proton et électron, ou positronium) sur son orbite de type Bohr ;
// la diffusion de Rutherford (une particule alpha sur un noyau d'or) ; un plasma de charges de signes opposés (N jusqu'à 4000) dont le champ
// est calculé au choix sur CPU (double) ou GPU (float, le shader de gravitation de M7 avec des charges signées). Atome et Rutherford en SI,
// le plasma en unités normalisées (k = 1, |q| = 1, m = 1).
#pragma once

#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/electro/Coulomb.hpp"
#include "physicslab/render/GpuNBody.hpp"

namespace pl {

class CoulombModule final : public SimulationModule {
public:
    explicit CoulombModule(const std::string& shaderDir);
    ~CoulombModule() override;

    const char* domain() const override { return "Électrodynamique"; }
    const char* title() const override { return "E2b - Charges libres : Coulomb, atome, Rutherford, plasma (CPU / GPU)"; }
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
    enum Scenario { kAtom = 0, kRutherford, kPlasma };

    void updateTwoBody(double frameSeconds);
    void updatePlasma();
    void computeField();                 // E dans field_ pour y_ (CPU ou GPU)
    void sample();
    Vertex toScene(const Vec3& x, const float* color) const;

    // paramètres
    int scenario_ = kAtom;
    int atomKind_ = 0;                 // 0 hydrogène, 1 positronium
    double atomRadius_ = 1.0;          // rayon relatif [a0]
    double impact_ = 1.0;              // b / a
    double alphaMeV_ = 5.0;            // énergie cinétique de l'alpha [MeV]
    int plasmaN_ = 400;
    double plasmaSpeed_ = 0.25;
    double plasmaSoftening_ = 0.05;
    double plasmaDt_ = 4e-4;
    double stepsPerFrame_ = 12.0;
    double playback_ = 1.0;
    bool useGpu_ = false;

    // simulation
    electro::CoulombProblem problem_;
    OdeFunction rhs_;
    State y_;
    VelocityVerlet verlet_;
    RK45 rk45_;
    double t_ = 0.0, tEnd_ = 0.0, dtAtom_ = 0.0, sceneScale_ = 1.0, hCap_ = 0.0;
    double scaleA_ = 0.0, period_ = 0.0, energy0_ = 0.0;     // a de Rutherford, période de l'atome
    double rMin_ = 1e300, measuredAngle_ = -1.0, expectedAngle_ = 0.0, expectedRMin_ = 0.0, vRel0_ = 0.0;
    bool finished_ = false;
    std::vector<std::vector<Vertex>> trails_;
    Series energySeries_, momentumSeries_, kernelSeries_, radiusSeries_;
    // plasma
    std::vector<double> field_;
    Vec3 p0_{};
    double lastStepMs_ = 0.0;
    GpuNBody gpu_;
    std::string shaderDir_;
    bool gpuOk_ = false, gpuTried_ = false;
    bool running_ = true;
};

}  // namespace pl
