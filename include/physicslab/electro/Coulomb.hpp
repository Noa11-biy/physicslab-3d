// E2b : charges libres en interaction de Coulomb (N corps, CPU double ; le GPU reprend le calcul du champ, voir CoulombModule).
//
// N particules de charges q_i (signées) et de masses m_i. Force de Coulomb sur i (adoucissement de Plummer eps >= 0) :
//     F_i = q_i E_i,    E_i = k sum_{j != i} q_j (r_i - r_j) / (|r_i - r_j|^2 + eps^2)^(3/2),    k = 1 / (4 pi eps0).
// Elle dérive de l'énergie potentielle (adoucie) U = k sum_{i<j} q_i q_j / sqrt(|r_i - r_j|^2 + eps^2) : l'énergie totale se conserve, et
// la force sur i par j est l'opposée de la force sur j par i (impulsion et moment cinétique conservés).
// Même forme que la gravitation (M4b) : la charge joue le rôle de la masse et le signe de la force est inversé pour des charges de même signe
// (répulsion). La différence qui compte : l'accélération est (q_i / m_i) E_i, pas E_i seul. Le champ E_i est donc la quantité que le GPU
// calcule (shader de gravitation de M7 avec G = -k et les charges à la place des masses), et l'hôte en tire l'accélération.
//
// Cas de référence avec solution connue :
//   * deux charges de signes opposés : le mouvement relatif est le problème de Kepler de GM -> k |q1 q2| / mu (mu : masse réduite) ;
//     orbite circulaire de rayon a : v_rel = sqrt(k |q1 q2| / (mu a)), période T = 2 pi sqrt(mu a^3 / (k |q1 q2|)), énergie -k |q1 q2| / (2 a).
//     (Proton et électron avec a = rayon de Bohr : T = 1,52e-16 s, E = -13,6 eV.)
//   * deux charges de même signe, diffusion de Rutherford : l'angle de déviation du mouvement relatif est
//         theta = 2 arctan(a / b),   a = k q1 q2 / (mu v^2),
//     b : paramètre d'impact, v : vitesse relative à l'infini ; approche minimale (b = 0) : 2 a.
#pragma once

#include <vector>

#include "physicslab/core/Constants.hpp"
#include "physicslab/core/Solver.hpp"
#include "physicslab/core/Vec3.hpp"

namespace pl::electro {

namespace coulomb {

inline constexpr double kCoulomb = 1.0 / (4.0 * constants::pi * constants::epsilon0);  // [N m^2 / C^2] ~ 8,98755e9

// Champ électrique en chaque particule. positions : 3N doubles, charges : N, E : 3N doubles écrasés.
void fields(const double* positions, const double* charges, int n, double k, double softening, double* E);

// Énergie potentielle (adoucie) du système.
double potentialEnergy(const double* positions, const double* charges, int n, double k, double softening);

// Angle de diffusion de Rutherford du mouvement relatif.
double rutherfordAngle(double kq1q2, double reducedMass, double relativeSpeed, double impactParameter);

}  // namespace coulomb

struct CoulombProblem {
    double k = coulomb::kCoulomb;
    double softening = 0.0;
    std::vector<double> mass, charge;
    std::vector<Vec3> position, velocity;

    int count() const { return static_cast<int>(mass.size()); }
    State initialState() const;       // [x0 y0 z0 x1 ... | vx0 vy0 vz0 ...]
    OdeFunction rhs() const;          // seconde moitié : (q_i / m_i) E_i

    double kineticEnergy(const State& y) const;
    double potentialEnergy(const State& y) const;
    double energy(const State& y) const { return kineticEnergy(y) + potentialEnergy(y); }
    Vec3 momentum(const State& y) const;
    Vec3 angularMomentum(const State& y) const;   // par rapport à l'origine
    Vec3 relativeVector(const State& y) const;    // r_1 - r_0 (problèmes à deux corps)
    Vec3 relativeVelocity(const State& y) const;  // v_1 - v_0

    // Deux charges de signes opposés sur une orbite circulaire de rayon relatif a, centre de masse au repos à l'origine, plan (x, y).
    static CoulombProblem circularPair(double q0, double m0, double q1, double m1, double a);
    // Une particule 1 (q1, m1) arrive le long de +x sur une particule 0 (q0, m0) au repos à l'origine, avec le paramètre d'impact b
    // (décalage en y) et part de x = -startDistance. Le mouvement relatif est comparé à rutherfordAngle.
    static CoulombProblem scattering(double q0, double m0, double q1, double m1, double speed, double b, double startDistance);
    // Plasma d'essai en unités normalisées (k = 1, |q| = 1, m = 1) : n/2 charges + et n/2 charges -, dans une boule de rayon 1, vitesses
    // gaussiennes d'écart-type `speed`, impulsion totale nulle. Graine fixe : mêmes valeurs à chaque exécution.
    static CoulombProblem plasma(int n, unsigned long long seed, double speed, double softening);
};

}  // namespace pl::electro
