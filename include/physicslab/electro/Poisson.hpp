// E2 : électrostatique sur une grille, équation de Poisson en 2D et ses quatre solveurs.
//
// Théorie. Le potentiel V d'une distribution de charges rho vérifie  -div grad V = rho / eps0  (E = -grad V). Dans une coupe 2D
// (charges = fils infinis, rho en C/m^2 de coupe), un fil de densité linéique lambda donne V = -(lambda / (2 pi eps0)) ln r. Ici le
// carré [0, L]^2 est entouré d'un métal relié à la terre (V = 0 sur le bord, condition de Dirichlet).
// Discrétisation : stencil à 5 points sur N x N points intérieurs, h = L / (N + 1) :
//     (4 V_ij - V_i+1,j - V_i-1,j - V_i,j+1 - V_i,j-1) / h^2 = f_ij,   f = rho / eps0.
// L'erreur est d'ordre 2 en h. Le système est résolu par itération ; en notant rho_J = cos(pi h / L) le plus grand module des valeurs
// propres de l'itération de Jacobi (exact pour ce problème) :
//     Jacobi        facteur de réduction du résidu par itération   rho_J
//     Gauss-Seidel  (rouge-noir)                                   rho_J^2
//     SOR optimal   omega = 2 / (1 + sqrt(1 - rho_J^2))            omega - 1
//     multigrille   cycle en V (2 pré-lissages, 1 post-lissage, restriction pondérée, interpolation bilinéaire) : ~0,1, indépendant de N.
// Jacobi et Gauss-Seidel ont besoin de ~N^2 itérations, SOR de ~N, la multigrille de O(1) cycles : le nombre d'opérations total est
// O(N^4), O(N^4), O(N^3), O(N^2) pour N^2 inconnues (Jacobi et Gauss-Seidel : N^2 itérations de N^2 opérations). (Briggs, Henson, McCormick, « A Multigrid Tutorial » ; Press et al., Numerical Recipes § 19.5.)
#pragma once

#include <vector>

namespace pl::electro {

struct LineCharge {
    double x = 0.0;       // position dans le carré [m]
    double y = 0.0;
    double lambda = 0.0;  // charge linéique [C/m]
};

enum class PoissonMethod { Jacobi, GaussSeidel, SOR, Multigrid };

class Poisson2D {
public:
    // n points intérieurs par côté (n = 2^k - 1 pour la multigrille), côté `length` [m].
    Poisson2D(int n, double length);

    int n() const { return n_; }
    double h() const { return h_; }
    double length() const { return length_; }

    // Source f = rho / eps0 [V/m^2] ; dépôt « nuage dans la cellule » (bilinéaire) de fils linéiques sur la grille.
    void setCharges(const std::vector<LineCharge>& charges, double eps0);
    void setSource(const std::vector<double>& f);   // (n+2)^2 valeurs, seul l'intérieur compte
    void clearPotential();

    // Une itération de la méthode (un cycle en V pour la multigrille). Pour SOR, omega = optimalOmega().
    void iterate(PoissonMethod method);
    double optimalOmega() const;
    double jacobiRadius() const;                    // cos(pi h / L)

    // Norme L2 du résidu f + laplacien(V) sur l'intérieur [V/m^2 x m].
    double residualNorm() const;

    // Accès : V(i, j), i, j de 0 à n + 1 (le bord vaut 0).
    double V(int i, int j) const { return u_[idx(i, j)]; }
    const std::vector<double>& potential() const { return u_; }
    std::vector<double>& potentialMutable() { return u_; }
    const std::vector<double>& source() const { return f_; }
    // Champ E = -grad V par différences centrées (à l'intérieur) [V/m].
    void field(int i, int j, double& ex, double& ey) const;
    // Flux de E à travers le carré centré sur le noeud (ci, cj), de demi-côté `half` noeuds : vaut Q_interne / eps0 (loi de Gauss).
    double fluxThroughSquare(int ci, int cj, int half) const;
    // Charge linéique totale déposée [C/m] (somme de f h^2 eps0 ; passer eps0).
    double totalSource() const;

private:
    int idx(int i, int j) const { return j * (n_ + 2) + i; }
    void redBlackSweep(double omega);
    void jacobiSweep();

    int n_;
    double length_, h_;
    std::vector<double> u_, f_, scratch_;
};

// Un cycle en V sur une grille de n points (u, f de taille (n+2)^2, h le pas). Fonction libre : la récursion en a besoin.
void vCycle(std::vector<double>& u, const std::vector<double>& f, int n, double h, int pre, int post);

}  // namespace pl::electro
