// E3 : champ magnétique d'un courant (loi de Biot et Savart), boucles, bobines de Helmholtz, solénoïde.
//
// Théorie. Un courant I dans un fil crée en P le champ  B(P) = (mu0 I / 4 pi) integral dl' x (P - r') / |P - r'|^3.
//   - Segment droit de a à b (exact, Hanson et Hirshman 2002) : avec u = (b - a) / L, s = (P - a) . u, d = distance de P à la droite,
//         B = (mu0 I / 4 pi d) [ (L - s) / sqrt((L - s)^2 + d^2) + s / sqrt(s^2 + d^2) ]  u_hat x rho_hat   (rho : perpendiculaire de P à la droite).
//     Fil infini : B = mu0 I / (2 pi d) ; loi d'Ampère : circulation de B sur un contour fermé = mu0 I_enlacé.
//   - Une boucle circulaire est un polygone de M segments droits. Sommets sur la boucle : erreur d'ordre 2 en 1 / M ; sommets repoussés
//     vers l'extérieur de  alpha = kappa L^2 / 12  (kappa = 1 / R, L : longueur d'un segment) : ordre 4 (McGreivy, Zhu, Gunderson, Hudson,
//     arXiv:2105.12522, vérifié ici). Le champ d'un polygone fermé est à rotationnel nul à l'arrondi près hors du fil.
//   - Boucle exacte (intégrales elliptiques complètes K, E ; Jackson, Simpson 2001), sur l'axe : B_z = mu0 I R^2 / (2 (R^2 + z^2)^(3/2)).
//   - Paire de Helmholtz (deux boucles de rayon R, N tours, I, écartées de R) : au centre B = (4/5)^(3/2) mu0 N I / R ~ 0,7155 mu0 N I / R ; les dérivées
//     première, deuxième et troisième de B_z s'annulent au centre, le premier écart est en -(144 / 125) (z / R)^4. Si l'écart d est
//     inférieur à R le centre est un maximum de B_z, s'il est supérieur un minimum.
//   - Solénoïde de longueur L, rayon R, n spires par mètre, au centre : B = mu0 n I (L / 2) / sqrt(R^2 + L^2 / 4) -> mu0 n I si L >> R.
#pragma once

#include <vector>

#include "physicslab/core/Vec3.hpp"

namespace pl::electro::biot {

double mu0();   // 1,25663706127e-6 N/A^2 (CODATA 2022)

// Champ [T] en P d'un courant I [A] dans le segment droit de a à b.
Vec3 segmentField(const Vec3& a, const Vec3& b, const Vec3& P, double current);

// Un circuit fermé : sommets (le dernier est relié au premier) et courant [A] (déjà multiplié par le nombre de tours).
struct Circuit {
    std::vector<Vec3> points;
    double current = 0.0;
};

Vec3 fieldOfCircuit(const Circuit& c, const Vec3& P);
Vec3 fieldOfCircuits(const std::vector<Circuit>& cs, const Vec3& P);

// Boucle circulaire d'axe z, centre (0, 0, z0), rayon R, M segments ; `shifted` : sommets décalés de L^2 / (12 R) vers l'extérieur.
std::vector<Vec3> circlePolygon(double z0, double R, int segments, bool shifted);

// Intégrales elliptiques complètes de paramètre m = k^2 (0 <= m < 1), par la moyenne arithmético-géométrique.
double ellipticK(double m);
double ellipticE(double m);

// Boucle circulaire exacte : champ en (rho, z) (rho >= 0), boucle de rayon R dans le plan z = 0. Renvoie (B_rho, B_z) [T].
void loopFieldExact(double R, double current, double rho, double z, double& bRho, double& bZ);
double loopAxisField(double R, double current, double z);

double helmholtzCenterField(double turns, double current, double R);
double solenoidCenterField(double turnsPerMeter, double current, double length, double R);

}  // namespace pl::electro::biot
