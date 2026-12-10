// E1 : bouteille magnétique. Un ensemble de particules (angles v-B répartis de façon isotrope) part du centre ; celles dont l'angle est
// sous le cône de perte s'échappent, les autres rebondissent entre les miroirs. Une particule suivie permet de lire le point de
// rebroussement, la période de rebond et l'invariance du moment magnétique. Champs en SI ; la scène dilate l'échelle radiale
// (le rayon de Larmor est minuscule devant la longueur de la bouteille) et le dit à l'écran.
#pragma once

#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/electro/Bottle.hpp"

namespace pl {

class BottleModule final : public SimulationModule {
public:
    BottleModule();

    const char* domain() const override { return "Électrodynamique"; }
    const char* title() const override { return "E1 - Bouteille magnétique : miroir, moment magnétique, cône de perte"; }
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
    struct Tracer {
        electro::Particle p;
        bool lost = false;
    };

    void stepAll();
    void sample();
    Vertex toScene(const Vec3& x, const float* color) const;

    // paramètres
    int species_ = 0;               // 0 proton, 1 électron
    double B0_ = 0.1;               // champ au centre [T]
    double mirrorRatio_ = 2.0;      // B_max / B_min
    double length_ = 4.0;           // demi-longueur [m]
    double speedKms_ = 1000.0;      // vitesse [km/s]
    double trackedDeg_ = 60.0;      // angle v-B de la particule suivie [deg]
    int count_ = 150;               // nombre de particules de l'ensemble
    double stepsPerFrame_ = 60.0;   // vitesse de lecture

    // simulation
    electro::MagneticBottle bottle_;
    electro::FieldFunction field_;
    electro::Particle p0_;
    std::vector<Tracer> ensemble_;
    Tracer tracked_;
    std::vector<Vertex> trail_;
    double dt_ = 0.0, larmor_ = 0.0, radialScale_ = 1.0;
    long long step_ = 0, totalSteps_ = 0;
    double mu0_ = 0.0, zmaxSeen_ = 0.0, muMin_ = 0.0, muMax_ = 0.0;
    std::vector<double> crossings_;     // passages de z = 0 vers le haut de la particule suivie [s]
    double prevZ_ = 0.0;
    int lostCount_ = 0;
    Series zSeries_, muSeries_, lostSeries_, theorySeries_;
    bool running_ = true;
};

}  // namespace pl
