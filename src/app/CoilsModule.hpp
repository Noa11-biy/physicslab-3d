// E3 : champ magnétique de bobines (loi de Biot et Savart). Une boucle, une paire de Helmholtz (écart réglable), une paire de courants opposés
// (anti-Helmholtz) ou un solénoïde. Le champ est calculé avec les intégrales elliptiques exactes de la boucle (axisymétrie), tracé en flèches et en
// lignes de champ dans le plan qui contient l'axe, et comparé aux formules : champ au centre, uniformité, premier écart de Helmholtz.
#pragma once

#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/core/Vec3.hpp"

namespace pl {

class CoilsModule final : public SimulationModule {
public:
    CoilsModule();

    const char* domain() const override { return "Électrodynamique"; }
    const char* title() const override { return "E3 - Champ magnétique des bobines : Biot-Savart, Helmholtz, solénoïde"; }
    const char* explanation(Level level) const override;

    Registry* registry() override { return &registry_; }

    void reset() override;
    void update(double) override {}

    void drawControls(const UiContext& ctx) override;
    void drawInvariants(const UiContext& ctx) override;
    void drawGraphs(const UiContext& ctx) override;

    void drawScene(Renderer& renderer, const UiContext& ctx) override;
    void frameCamera(Camera& camera) const override;

private:
    void registerQuantities();
    Registry registry_;
    struct Loop {
        double z = 0.0;       // position sur l'axe [m]
        double current = 0.0; // courant total (tours comprises) [A]
    };

    void field(double x, double z, double& bx, double& bz) const;   // plan y = 0, x = rho signé
    double axisField(double z) const { double bx, bz; field(0.0, z, bx, bz); return bz; }
    double centerFormula() const;
    void buildFieldLines();
    void buildGraphs();

    // paramètres
    int preset_ = 1;                // 0 boucle, 1 Helmholtz, 2 anti-Helmholtz, 3 solénoïde
    double radius_ = 0.10;          // rayon R [m]
    double current_ = 1.0;          // courant I [A]
    double turns_ = 100.0;          // nombre de tours (par bobine, ou au total pour le solénoïde)
    double spacing_ = 1.0;          // écart d / R de la paire
    double solenoidLength_ = 8.0;   // longueur / R du solénoïde

    // simulation
    std::vector<Loop> loops_;
    double halfZ_ = 0.3, halfX_ = 0.2, bRef_ = 1.0;
    std::vector<std::vector<Vertex>> lines_;
    std::vector<Vertex> arrows_, rings_;
    Series axisSeries_, axisUniform_, radialSeries_;
    double centerMeasured_ = 0.0, uniformHalf_ = 0.0;
};

}  // namespace pl
