// V3 : éditeur de scène. L'utilisateur compose des particules (masse, charge, position, vitesse), choisit les lois (gravitation, Coulomb)
// et regarde ce qui se passe. Les scénarios classiques (orbite, atome, diffusion, huit) ne sont plus que des préréglages.
#pragma once

#include <memory>
#include <vector>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/core/Scene.hpp"
#include "physicslab/mechanics/SceneSystem.hpp"

namespace pl {

class SceneModule final : public SimulationModule {
public:
    SceneModule();

    const char* domain() const override { return "Éditeur"; }
    const char* title() const override { return "V3 - Éditeur de scène : particules, gravitation et Coulomb"; }
    const char* explanation(Level level) const override;

    Registry* registry() override { return &registry_; }
    Scene* scene() override { return &scene_; }
    void sceneEdited() override;

    void reset() override;
    void update(double frameSeconds) override;

    void drawControls(const UiContext& ctx) override;
    bool hasOutliner() const override;
    void drawOutliner(const UiContext& ctx) override;
    void drawInvariants(const UiContext& ctx) override;
    void drawGraphs(const UiContext& ctx) override;

    void drawScene(Renderer& renderer, const UiContext& ctx) override;
    void frameCamera(Camera& camera) const override;
    bool viewPointer(const ViewPointer& p) override;

private:
    void registerQuantities();
    void rebuild();                     // recrée le calcul à partir des conditions initiales de la scène
    void sample();
    void loadPreset(int index);
    void addParticle(const SceneParticle& base);

    Registry registry_;
    Scene scene_;
    int selected_ = 0;
    enum class Drag { None, Move, Velocity } drag_ = Drag::None;   // geste en cours dans la vue 3D
    double dragPlane_[3] = {0, 0, 0};                               // point du plan de glissement (position de la particule saisie)

    // calcul
    std::unique_ptr<SceneSystem> system_;
    std::unique_ptr<Solver> solver_;
    OdeFunction rhs_;
    State y_;
    int solverIndex_ = 0;               // 0 Verlet, 1 RK4, 2 Euler explicite
    double dt_ = 0.005;
    double speed_ = 1.0;                // temps simulé par seconde réelle
    double time_ = 0.0, accumulator_ = 0.0, lastSample_ = 0.0;
    double e0_ = 1.0, l0_ = 1.0;
    bool running_ = true;
    Series drift_, kinetic_, potential_;
    std::vector<std::vector<Vertex>> trails_;
};

}  // namespace pl
