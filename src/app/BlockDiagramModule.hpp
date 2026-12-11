// V4 : éditeur de diagrammes de blocs (façon Simulink). On pose des blocs, on tire des fils entre sorties et entrées, on regarde les oscilloscopes.
// Les préréglages (ressort amorti forcé, circuit RLC, régulation) ne sont que des diagrammes de départ.
#pragma once

#include <memory>
#include <vector>

#include <imgui.h>

#include "SimulationModule.hpp"
#include "UiCommon.hpp"
#include "physicslab/core/BlockDiagram.hpp"

namespace pl {

class BlockDiagramModule final : public SimulationModule {
public:
    BlockDiagramModule();

    const char* domain() const override { return "Éditeur"; }
    const char* title() const override { return "V4 - Diagramme de blocs : ressort, circuit, régulation"; }
    const char* explanation(Level level) const override;

    Registry* registry() override { return &registry_; }
    BlockDiagram* diagram() override { return &diagram_; }
    void diagramEdited() override;

    void reset() override;
    void update(double frameSeconds) override;

    void drawControls(const UiContext& ctx) override;
    bool hasOutliner() const override;
    void drawOutliner(const UiContext& ctx) override;
    void drawInvariants(const UiContext& ctx) override;
    void drawGraphs(const UiContext& ctx) override;
    void drawExtraWindows(const UiContext& ctx) override;

    void drawScene(Renderer& renderer, const UiContext& ctx) override;
    void frameCamera(Camera& camera) const override;

private:
    struct ScopeTrace {
        int blockId;
        Series series;
    };

    void registerQuantities();          // à refaire quand la liste des blocs change
    void rebuildSim();                  // repart des conditions initiales
    void structural();                  // blocs ou fils modifiés : registre et calcul à refaire
    void loadPreset(int index);
    void sample();
    void drawCanvas();

    Registry registry_;
    BlockDiagram diagram_;
    int selected_ = 0;                  // id du bloc sélectionné (0 : aucun)
    std::unique_ptr<BlockSim> sim_;
    std::vector<ScopeTrace> scopes_;
    double dt_ = 0.005;
    double speed_ = 1.0;
    double accumulator_ = 0.0, lastSample_ = 0.0;
    bool running_ = true;

    // éditeur
    ImVec2 scroll_{0.0f, 0.0f};
    int dragging_ = 0;                  // bloc déplacé
    int connectingFrom_ = 0;            // bloc dont on tire un fil
};

}  // namespace pl
