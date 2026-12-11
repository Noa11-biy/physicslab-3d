// Interface commune des simulations : chaque module de physique la réalise et l'application
// n'a plus qu'à héberger le module actif (fenêtre, panneaux, caméra, niveau pédagogique).
#pragma once

#include "physicslab/core/Level.hpp"
#include "physicslab/core/Registry.hpp"
#include "physicslab/core/BlockDiagram.hpp"
#include "physicslab/core/Scene.hpp"
#include "physicslab/render/Camera.hpp"
#include "physicslab/render/Renderer.hpp"

namespace pl {

// Pointeur dans la vue 3D (clic gauche), pour les modules qui laissent manipuler la scène à la souris.
struct ViewPointer {
    const Camera* camera = nullptr;
    float aspect = 1.0f;
    float ndcX = 0.0f, ndcY = 0.0f;   // position dans la vue, de -1 à 1, y vers le haut
    float pixelsPerNdcY = 1.0f;       // pour convertir une distance d'écran en pixels
    bool pressed = false;             // le bouton vient d'être enfoncé
    bool down = false;                // le bouton est enfoncé
    bool released = false;            // le bouton vient d'être relâché
    bool shift = false;
};

struct UiContext {
    Level level;
    float uiScale;
};

class SimulationModule {
public:
    virtual ~SimulationModule() = default;

    virtual const char* domain() const { return "Mécanique"; }  // titre de section dans le menu Simulation
    virtual const char* title() const = 0;                // entrée de menu et en-tête du panneau Explication
    virtual const char* explanation(Level level) const = 0;

    // Grandeurs réglables et mesurables (V0 de l'éditeur) ; nullptr tant que le module n'est pas migré.
    virtual Registry* registry() { return nullptr; }
    // V3 : modules dont l'utilisateur édite les particules (éditeur de scène) ; nullptr pour les autres.
    virtual Scene* scene() { return nullptr; }
    virtual void sceneEdited() {}
    // V4 : modules à diagramme de blocs ; drawExtraWindows ouvre les fenêtres propres du module (éditeur de diagramme).
    virtual BlockDiagram* diagram() { return nullptr; }
    virtual void diagramEdited() {}
    virtual void drawExtraWindows(const UiContext&) {}
    // V2.5 : liste des objets de la scène (particules, blocs) dans le panneau Outliner ; absent pour les autres simulations.
    virtual bool hasOutliner() const { return false; }
    virtual void drawOutliner(const UiContext&) {}   // à appeler après une modification de *scene() faite hors du module (ouverture d'un projet)

    virtual void reset() = 0;
    virtual void update(double frameSeconds) = 0;         // avance la simulation de la durée d'une image

    // Contenu des panneaux : l'application ouvre la fenêtre ImGui, le module la remplit.
    virtual void drawControls(const UiContext& ctx) = 0;    // "Simulation"
    virtual void drawInvariants(const UiContext& ctx) = 0;  // "Invariants"
    virtual void drawGraphs(const UiContext& ctx) = 0;      // "Graphes"
    virtual bool hasAnalysis(const UiContext&) const { return false; }
    virtual void drawAnalysis(const UiContext&) {}          // "Analyse" (affiché si hasAnalysis)

    // Dessin 3D, appelé après Renderer::beginFrame.
    virtual void drawScene(Renderer& renderer, const UiContext& ctx) = 0;
    virtual void frameCamera(Camera& camera) const = 0;
    // Renvoie vrai si le module prend la main sur ce geste (la caméra ne tourne pas) : à l'appui sur une particule, puis jusqu'au relâchement.
    virtual bool viewPointer(const ViewPointer&) { return false; }     // cadrage initial de la scène
};

}  // namespace pl
