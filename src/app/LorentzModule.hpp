// E0 : particule chargée dans un champ magnétique (et électrique) uniforme. Trois méthodes (Euler, RK4, Boris) face à la
// solution exacte, en unités SI réelles (proton ou électron). La scène est mise à l'échelle pour tenir à l'écran : la longueur de
// référence est le rayon de Larmor, le temps de référence la période cyclotron.
#pragma once

#include <array>
#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/electro/Lorentz.hpp"

namespace pl {

class LorentzModule final : public SimulationModule {
public:
    LorentzModule();

    const char* domain() const override { return "Électrodynamique"; }
    const char* title() const override { return "E0 - Particule chargée : champ magnétique et méthode de Boris"; }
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
    enum Method { kEuler = 0, kRK4, kBoris, kMethodCount };
    struct Run {
        State y;                       // [x | v] en mètres et m/s
        Series drift, error;           // |dE/E0| et |x - x_exact| / L, en fonction du temps en périodes
        std::vector<Vertex> trail;
        double relEnergy = 0.0;        // (v² - v_exact²) / v0² courant, signé
        double relError = 0.0;         // |x - x_exact| / L
        bool diverged = false;
    };

    void sample();
    void advance(double hNorm);
    Vertex toScene(const Vec3& x, const float* color) const;
    bool isShown(Level level, int m) const;
    std::string label(Level level, int m) const;

    // paramètres
    int species_ = 0;               // 0 proton, 1 électron
    double B_ = 0.1;                // module de B [T]
    double speedKms_ = 1000.0;      // vitesse initiale [km/s]
    double pitchDeg_ = 60.0;        // angle entre v et B [deg]
    double Eperp_ = 0.0;            // champ électrique perpendiculaire à B [V/m] (axe y)
    double Epar_ = 0.0;             // champ électrique parallèle à B [V/m] (axe z)
    double stepsPerPeriod_ = 20.0;  // pas par période cyclotron
    double periods_ = 20.0;         // durée simulée [périodes]
    double periodsPerSecond_ = 1.5; // vitesse de lecture
    std::array<bool, kMethodCount> show_{true, true, true};

    // simulation
    electro::Particle p0_;
    Vec3 E_{}, Bvec_{};
    double wc_ = 0.0, period_ = 0.0, larmor_ = 0.0, dtPhys_ = 0.0;
    double sceneScale_ = 1.0;
    Vec3 sceneCentre_{};
    OdeFunction rhs_;
    RK4 rk4_;
    ExplicitEuler euler_;
    std::array<Run, kMethodCount> runs_;
    std::vector<Vertex> exactPath_;
    StepClock clock_;
    bool running_ = true;
};

}  // namespace pl
