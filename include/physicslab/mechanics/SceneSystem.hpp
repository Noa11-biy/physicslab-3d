// V3 : calcul d'une scène de particules. Accélération de i = gravitation (G, softening) + (q_i / m_i) E_i de Coulomb (k, softening),
// en réutilisant nbody::accelerations et coulomb::fields. Convention des solveurs : y = [positions | vitesses].
#pragma once

#include <vector>

#include "physicslab/core/Scene.hpp"
#include "physicslab/core/Solver.hpp"
#include "physicslab/core/Vec3.hpp"

namespace pl {

class SceneSystem {
public:
    explicit SceneSystem(const Scene& scene);

    int count() const { return static_cast<int>(mass_.size()); }
    State initialState() const;
    OdeFunction rhs() const;

    double kineticEnergy(const State& y) const;
    double potentialEnergy(const State& y) const;
    double energy(const State& y) const { return kineticEnergy(y) + potentialEnergy(y); }
    Vec3 momentum(const State& y) const;
    Vec3 angularMomentum(const State& y) const;   // par rapport à l'origine

private:
    std::vector<double> mass_, charge_;
    std::vector<double> x0_, v0_;
    bool gravity_, coulomb_;
    double G_, k_, softening_;
};

}  // namespace pl
