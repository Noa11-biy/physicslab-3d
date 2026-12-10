// Fabrique des simulations : le numéro de `--sim` (1 à 25) donne le module. Partagée par la fenêtre et le mode sans fenêtre.
#pragma once

#include <memory>

#include "SimulationModule.hpp"

namespace pl {

inline constexpr int kModuleCount = 26;

// Les modules qui créent des objets OpenGL dès leur construction (N corps GPU, cuve, Young, acoustique, Coulomb) : pas de mode sans fenêtre.
bool moduleNeedsGl(int sim);

std::unique_ptr<SimulationModule> makeModule(int sim);

}  // namespace pl
