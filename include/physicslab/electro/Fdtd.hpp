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

}  // namespace pl::electro::fdtd
