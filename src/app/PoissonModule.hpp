// E2 : électrostatique sur une grille. Des fils chargés (coupe 2D) créent un potentiel V qu'on calcule en résolvant l'équation de Poisson
// par quatre méthodes : Jacobi, Gauss-Seidel, SOR et multigrille. On voit le relief du potentiel se construire itération après itération, avec le
// champ E (flèches), et on compare le nombre d'itérations nécessaires, que la théorie prédit.
#pragma once

#include <array>
#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/electro/Poisson.hpp"

namespace pl {

class PoissonModule final : public SimulationModule {
public:
    PoissonModule();

    const char* domain() const override { return "Électrodynamique"; }
    const char* title() const override { return "E2 - Électrostatique sur grille : l'équation de Poisson et ses solveurs"; }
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
    struct Comparison {
        bool valid = false;
        std::array<long long, 4> iterations{};   // pour réduire le résidu d'un facteur 10^6
        std::array<double, 4> factor{};          // facteur de réduction par itération mesuré
    };

    void buildCharges();
    void runComparison();
    static const char* methodName(int m);
    static const float* methodColor(int m);

    // paramètres
    int preset_ = 1;                // 0 fil, 1 dipôle, 2 condensateur, 3 quadrupôle
    int gridIndex_ = 1;             // 0 : 31, 1 : 63, 2 : 127
    double lambdaNano_ = 1.0;       // charge linéique (nC/m) ou densité (nC/m²)
    int method_ = 3;                // PoissonMethod
    double sweepsPerFrame_ = 4.0;

    // simulation
    std::vector<electro::LineCharge> charges_;
    electro::Poisson2D solver_{63, 1.0};
    std::vector<double> exact_;             // solution convergée (multigrille à 10^-13), pour l'erreur
    double maxExact_ = 1.0, maxField_ = 1.0;
    long long iteration_ = 0;
    long long frame_ = 0;
    double residual0_ = 1.0;
    Series residualSeries_, errorSeries_;
    Comparison comparison_;
    bool running_ = true;
};

}  // namespace pl
