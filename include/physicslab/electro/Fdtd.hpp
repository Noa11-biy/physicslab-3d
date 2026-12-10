// E4 : ondes électromagnétiques par différences finies dans le domaine temporel (FDTD, grille de Yee), couche absorbante parfaitement adaptée (PML).
//
// Équations de Maxwell sans charges, milieu de permittivité eps = eps0 eps_r (non magnétique, mu = mu0) :
//     eps dE/dt = rot H - sigma E,      mu0 dH/dt = -rot E.
// Schéma de Yee : E et H décalés d'un demi-pas en espace et en temps (saute-mouton). Vitesse c0 = 1 / sqrt(eps0 mu0).
//   * 1D (E_z(x), H_y(x)) : eps dE/dt = dH/dx, mu0 dH/dt = dE/dx ; nombre de Courant S = c0 dt / dx <= 1 ; S = 1 : propagation exacte (« pas magique »).
//   * 2D TM_z (E_z, H_x, H_y) : S = c0 dt sqrt(1/dx^2 + 1/dy^2) <= 1, soit dt <= dx / (c0 sqrt 2) en maillage carré.
//   * Dispersion de la grille (même loi que pour les ondes de la grille en O2) : sin(omega dt / 2) = S sin(k dx / 2) en 1D (S = c0 dt / dx),
//         sin^2(omega dt / 2) = (c0 dt / dx)^2 [sin^2(kx dx / 2) + sin^2(ky dx / 2)] en 2D ; vitesse de phase inférieure à c0, anisotrope en 2D.
//   * Énergie discrète conservée à l'arrondi près (cavité à parois conductrices parfaites) : W = sum [eps E_n^2 / 2 + mu0 H_{n+1/2} H_{n-1/2} / 2] dV
//     (E à l'instant n, les deux H qui l'encadrent ; `energy()` après un pas donne W à l'instant n, celui d'avant l'avance de E).
//   * Interface (incidence normale, indices n1 -> n2) : amplitude réfléchie r = (n1 - n2) / (n1 + n2), transmise t = 2 n1 / (n1 + n2) pour E ; énergie R = r^2,
//     T = (n2 / n1) t^2, R + T = 1. Sur la grille de Yee l'écart à Fresnel est d'ordre 2 en dx / lambda (Makarov et Shcheglov, arXiv:2512.14863).
//   * PML (Berenger, 1994), polynomiale : sigma(rho) = sigma_max (rho / delta)^m dans la couche d'épaisseur delta, avec la conductivité magnétique
//     sigma* = sigma mu0 / eps0 qui adapte l'impédance. Coefficient de réflexion visé en incidence normale (aller-retour, fond conducteur) :
//         R(0) = exp(-2 eta sigma_max delta / (m + 1)),   donc  sigma_max = -(m + 1) ln R(0) / (2 eta delta),   eta = sqrt(mu0 / eps0)
//     (Taflove et Hagness ; Saima et Intisar, arXiv:2607.17360, éq. 37 et 38). En 2D, PML à champs séparés (E_z = E_zx + E_zy).
#pragma once

#include <vector>

namespace pl::electro::fdtd {

double lightSpeed();                                      // 1 / sqrt(eps0 mu0) [m/s]
double vacuumImpedance();                                 // sqrt(mu0 / eps0) [ohm]
double pmlSigmaMax(double reflection, int order, double thickness);   // [S/m], dans le vide

class Yee1D {
public:
    // cells : nombre de mailles ; E aux noeuds 0..cells (E = 0 aux deux bouts : conducteur parfait), H aux demi-noeuds.
    Yee1D(int cells, double dx, double courant);

    int cells() const { return n_; }
    double dx() const { return dx_; }
    double dt() const { return dt_; }
    double courant() const { return s_; }
    double time() const { return time_; }

    void setRelativePermittivity(int firstNode, int lastNode, double epsilonR);   // pas de dispersion en fréquence
    // PML dans le vide : `left` et `right` mailles aux deux bouts (0 = aucune), ordre m, réflexion visée R(0).
    void setPml(int left, int right, int order, double reflection);

    void step();                                       // avance de dt : H puis E
    void addToE(int node, double value) { ez[node] += value; }
    double energy() const;                             // [J/m^2] (par unité de surface perpendiculaire)

    std::vector<double> ez, hy;

private:
    void rebuild();
    int n_;
    double dx_, dt_, s_, time_ = 0.0;
    std::vector<double> epsR_, sigmaE_, sigmaH_;
    std::vector<double> ca_, cb_, da_, db_, hyPrev_, ezPrev_;
    bool dirty_ = true;
};

class Yee2D {
public:
    // nx x ny noeuds E_z, maille carrée dx, courant S (fraction de la limite 2D, 0 < S <= 1 : dt = S dx / (c0 sqrt 2)). Bord : conducteur parfait.
    Yee2D(int nx, int ny, double dx, double courant);

    int nx() const { return nx_; }
    int ny() const { return ny_; }
    double dx() const { return dx_; }
    double dt() const { return dt_; }
    double time() const { return time_; }

    void setRelativePermittivityBox(int i0, int j0, int i1, int j1, double epsilonR);   // [i0, i1] x [j0, j1]
    void setRelativePermittivity(int i, int j, double epsilonR);
    void setPml(int cells, int order, double reflection);            // sur les quatre côtés
    void step();
    void addToEz(int i, int j, double value) { ezx_[idx(i, j)] += value; }
    double ez(int i, int j) const { return ezx_[idx(i, j)] + ezy_[idx(i, j)]; }
    double energy() const;                                           // [J/m]
    double epsilonR(int i, int j) const { return epsR_[idx(i, j)]; }
    int pmlCells() const { return pml_; }

private:
    int idx(int i, int j) const { return j * nx_ + i; }
    void rebuild();
    int nx_, ny_;
    double dx_, dt_, s_, time_ = 0.0;
    int pml_ = 0, order_ = 3;
    double reflection_ = 1e-6;
    std::vector<double> epsR_, ezx_, ezy_, hx_, hy_, hxPrev_, hyPrev_, ezxPrev_, ezyPrev_;
    std::vector<double> caX_, cbX_, caY_, cbY_;                      // coefficients de E_zx, E_zy (par noeud E)
    std::vector<double> daHx_, dbHx_, daHy_, dbHy_;                  // coefficients de H_x (j + 1/2), H_y (i + 1/2)
    bool dirty_ = true;
};

// E6 : FDTD à symétrie de révolution (r, z) pour un dipôle oscillant selon z. Champs E_r, E_z, H_phi ; maille carrée d.
//   eps dE_r/dt = -dH_phi/dz,   eps dE_z/dt = (1 / r) d(r H_phi) / dr - J_z,   mu0 dH_phi/dt = dE_z/dr - dE_r/dz.
//   Positions : E_r (i + 1/2, j), E_z (i, j + 1/2), H_phi (i + 1/2, j + 1/2), r_i = i d. Sur l'axe : eps dE_z/dt = 4 H_phi(1/2) / d - J_z.
//   Dipôle ponctuel p(t) sur l'axe : courant J_z = p'(t) / (pi (d/2)^2 d) dans la maille E_z de l'axe, au milieu du domaine en z.
//   PML (r maximal et deux bouts en z) : H_phi séparé en H_phir + H_phiz (sigma*_r, sigma*_z), E_z amorti par sigma_r, E_r par sigma_z.
//   Théorie (Jackson § 9.2 ; Milonni et Maclay, arXiv:2408.05844) : pour p(t) = p0 cos(w t),
//       puissance rayonnée moyenne  P = mu0 p0^2 w^4 / (12 pi c) = p0^2 w^4 / (12 pi eps0 c^3)   (en w^4), diagramme en sin^2(theta),
//       champ à l'équateur : E_z = -(1 / 4 pi eps0) [ p / r^3 + p' / (c r^2) + p'' / (c^2 r) ] pris au temps retardé t - r / c.
class Yee2DAxi {
public:
    Yee2DAxi(int nr, int nz, double d, double courant);   // nz impair : le dipôle est au centre

    int nr() const { return nr_; }
    int nz() const { return nz_; }
    double d() const { return d_; }
    double dt() const { return dt_; }
    double time() const { return time_; }
    int dipoleIndex() const { return (nz_ - 1) / 2; }       // j de la maille E_z du dipôle

    void setPml(int cells, int order, double reflection);
    void step();
    // Courant du dipôle (p' [A m]) pour le prochain pas ; à appeler avant step().
    void setDipoleCurrent(double pDot) { pDot_ = pDot; }
    // Flux sortant de l'énergie (W) à travers le cylindre r = i_side d, de j_lo d à j_hi d (côté + deux disques), à l'instant du dernier pas.
    double cylinderFlux(int iSide, int jLo, int jHi) const;
    // Densité de flux radial S . r_hat [W/m^2] au point (r, z) (z compté depuis le centre du dipôle), à l'instant du dernier pas (interpolation).
    double radialFluxDensity(double r, double zFromCenter) const;
    double ez(int i, int j) const { return ez_[ezIdx(i, j)]; }                    // r = i d, z = (j + 1/2) d
    double er(int i, int j) const { return er_[erIdx(i, j)]; }
    double hphi(int i, int j) const { return hR_[hIdx(i, j)] + hZ_[hIdx(i, j)]; }
    double energy() const;

private:
    int ezIdx(int i, int j) const { return j * (nr_ + 1) + i; }
    int erIdx(int i, int j) const { return j * nr_ + i; }
    int hIdx(int i, int j) const { return j * nr_ + i; }
    void rebuild();
    double hMid(int i, int j) const { return 0.5 * (hphi(i, j) + hPrev_[hIdx(i, j)]); }
    int nr_, nz_;
    double d_, dt_, time_ = 0.0, pDot_ = 0.0;
    int pml_ = 0, order_ = 3;
    double reflection_ = 1e-6;
    bool dirty_ = true;
    std::vector<double> ez_, ezPrev_, er_, erPrev_, hR_, hZ_, hPrev_;
    std::vector<double> caEz_, cbEz_, caEr_, cbEr_, daR_, dbR_, daZ_, dbZ_;
};

// Dipôle oscillant p(t) = p0 cos(w t) : formules exactes.
double dipoleRadiatedPower(double p0, double omega);                             // moyenne sur une période [W]
double dipoleEquatorialEz(double p0, double omega, double r, double t);          // E_z à l'équateur, à la distance r, au temps t [V/m]

}  // namespace pl::electro::fdtd
