// E0 : particule chargée dans des champs E et B, force de Lorentz, intégrateur de Boris.
//
// Théorie. Charge q, masse m, champs électrique E(x, t) et magnétique B(x, t) :
//     m dv/dt = q (E + v x B),      dx/dt = v.
// Le champ magnétique ne travaille pas (la force est perpendiculaire à v) : en B pur, |v| est constante.
// Champs uniformes (cas de référence, solution exacte) : avec  wc = q B / m  (pulsation cyclotron), b = B / |B|,
//   - le long de b : mouvement uniformément accéléré, a = q E_par / m ;
//   - perpendiculairement : cercle de rayon  r = m |v_perp| / (|q| B)  parcouru à la pulsation wc, dont le centre dérive à
//     la vitesse  v_d = E x B / B^2  (indépendante de q et de m) ; la vitesse dans le repère de dérive tourne autour de b.
//
// Intégrateur de Boris (kick - rotation - kick). Il sépare l'effet de E (deux demi-impulsions) de celui de B (une rotation) :
//     v- = v + (q dt / 2m) E ;   v+ = R v-  avec  tan(theta / 2) = wc dt / 2 ;   v' = v+ + (q dt / 2m) E.
// La rotation est exactement une rotation (matrice orthogonale, déterminant 1) : |v| est conservée à l'arrondi près, en B pur,
// quel que soit le pas. Seule la phase est fausse : la pulsation numérique est 2 arctan(wc dt / 2) / dt < wc.
// Ici la position avance par demi-pas : x -> x + v dt / 2, champs lus à cet instant, kick de Boris, x -> x + v' dt / 2
// (dérive - kick - dérive : symétrique, ordre 2, état toujours synchronisé).
// Référence : Wang, Zhang, Ye, Xu, arXiv:2503.18482 (Boris : angle 2 arctan(B dt / 2), norme conservée, ordre 2) ; Qin et al.,
// Phys. Plasmas 20, 084503 (2013) (conservation du volume de l'espace des phases).
#pragma once

#include <functional>

#include "physicslab/core/Solver.hpp"
#include "physicslab/core/Vec3.hpp"

namespace pl::electro {

struct Fields {
    Vec3 E{};  // champ électrique [V/m]
    Vec3 B{};  // champ magnétique [T]
};

// Champs en (x, t). Pour des champs uniformes, voir uniformFields().
using FieldFunction = std::function<Fields(const Vec3& x, double t)>;

struct Particle {
    double charge = 1.602176634e-19;   // q [C]
    double mass = 9.1093837139e-31;    // m [kg]
    Vec3 x{};                          // position [m]
    Vec3 v{};                          // vitesse [m/s]
};

inline FieldFunction uniformFields(const Vec3& E, const Vec3& B) {
    return [E, B](const Vec3&, double) { return Fields{E, B}; };
}

inline double kineticEnergy(const Particle& p) { return 0.5 * p.mass * p.v.norm2(); }

// --- grandeurs caractéristiques (champs uniformes) ---
inline double cyclotronOmega(double charge, double mass, double B) { return charge * B / mass; }  // signée
double cyclotronPeriod(double charge, double mass, double B);                                      // 2 pi / |wc|
double gyroRadius(double charge, double mass, double B, double vPerp);                             // m v_perp / (|q| B)
Vec3 driftVelocity(const Vec3& E, const Vec3& B);                                                  // E x B / B^2
// Pulsation de rotation de Boris pour le pas dt : 2 arctan(wc dt / 2) / dt.
double borisOmega(double wc, double dt);

// --- solution exacte en champs uniformes ---
void exactUniform(const Particle& p0, const Vec3& E, const Vec3& B, double t, Vec3& x, Vec3& v);

// --- intégrateurs ---
// Un pas de Boris (voir en-tête). Les champs sont lus à la position de mi-pas.
void borisStep(Particle& p, const FieldFunction& fields, double t, double dt);
// Mouvement équivalent pour les solveurs génériques de pl::Solver : y = [x | v] (6 nombres).
OdeFunction lorentzRhs(double charge, double mass, const FieldFunction& fields);
State toState(const Particle& p);
void fromState(const State& y, Particle& p);

// Écart à la solution exacte (champs uniformes) après `steps` pas jusqu'à tEnd, avec Boris ou avec un Solver.
// Mesure : |x - x_exact| / r_ref avec r_ref = rayon de Larmor (ou 1 m si v_perp = 0) ; renvoie aussi la dérive relative d'énergie.
struct UniformRunResult {
    double positionError = 0.0;   // |x - x_exact| [m]
    double speedError = 0.0;      // |v - v_exact| / |v0|
    double energyDrift = 0.0;     // (E_cin - E_cin0) / E_cin0 en B pur ; sinon écart au travail exact
};
UniformRunResult runBoris(const Particle& p0, const Vec3& E, const Vec3& B, double tEnd, int steps);
UniformRunResult runSolver(Solver& solver, const Particle& p0, const Vec3& E, const Vec3& B, double tEnd, int steps);

}  // namespace pl::electro
