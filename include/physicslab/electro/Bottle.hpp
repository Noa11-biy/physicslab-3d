// E1 : bouteille magnétique (miroir magnétique), invariant adiabatique et cône de perte.
//
// Champ axisymétrique d'axe z, paraxial : B_z(z) = B0 (1 + (R - 1) (z / L)^2) pour |z| <= L (constant au-delà), et pour que
// div B = 0 on ajoute la composante radiale  B_r = -(r / 2) dB_z/dz = -(R - 1) B0 r z / L^2  (dans |z| < L). R = B_max / B_min est le
// rapport de miroir. Les lignes de champ resserrent vers les extrémités : une particule qui y va ralentit le long de B.
//
// Théorie (Chen, Hazeltine et Meiss ; vérifié : Einkemmer, Guerra, Li, Zepeda-Núñez, arXiv:2607.26479, § 3.2).
//   - Moment magnétique mu = m v_perp^2 / (2 B) : invariant adiabatique tant que le rayon de Larmor reste petit devant L_B = B / |grad B|.
//   - B ne travaille pas : |v| constant. Avec v_perp^2 = v^2 sin^2(alpha) B / B0 (alpha : angle v-B au centre), la vitesse parallèle vaut
//         v_par^2 = v^2 cos^2(alpha) - v^2 sin^2(alpha) (R - 1) (z / L)^2.
//   - Réflexion avant la sortie si sin^2(alpha) >= 1 / R : cône de perte d'angle  alpha_c = arcsin(1 / sqrt R).
//     Fraction piégée pour une distribution isotrope : cos(alpha_c) = sqrt((R - 1) / R).
//   - Dans ce champ parabolique, le mouvement du centre-guide est exactement harmonique :
//         z'' = -w_b^2 z,   w_b = v sin(alpha) sqrt(R - 1) / L,   point de rebroussement z_m = L cot(alpha) / sqrt(R - 1),
//     donc période de rebond T_b = 2 pi L / (v sin(alpha) sqrt(R - 1)), indépendante de l'amplitude.
#pragma once

#include "physicslab/electro/Lorentz.hpp"

namespace pl::electro {

struct MagneticBottle {
    double B0 = 0.1;      // champ au centre [T]
    double R = 2.0;       // rapport de miroir B_max / B_min
    double length = 4.0;  // demi-longueur L entre le centre et les miroirs [m]

    double Bz(double z) const;
    Fields fields(const Vec3& x) const;
    FieldFunction fieldFunction() const;

    double lossConeAngle() const;       // arcsin(1 / sqrt R) [rad]
    double trappedFraction() const;     // cos(alpha_c) = sqrt((R - 1) / R), distribution isotrope
    // Quantités adiabatiques d'une particule de vitesse v partant du centre avec l'angle alpha (v, B). Valides si alpha >= alpha_c.
    double mirrorPoint(double alpha) const;                 // z_m [m]
    double bounceOmega(double speed, double alpha) const;   // w_b [rad/s]
    double bouncePeriod(double speed, double alpha) const;  // 2 pi / w_b [s]
};

// Moment magnétique m v_perp^2 / (2 |B|) en un point (v_perp : composante de v perpendiculaire au champ local) [J/T].
double magneticMoment(const Particle& p, const Vec3& B);

}  // namespace pl::electro
