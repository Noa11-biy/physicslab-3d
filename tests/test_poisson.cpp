// Validation d'E2 : équation de Poisson 2D (solution fabriquée, ordre 2, facteurs de convergence de Jacobi / Gauss-Seidel / SOR /
// multigrille contre la théorie, loi de Gauss, superposition, condensateur plan). Valeurs mesurées affichées.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "physicslab/core/Constants.hpp"
#include "physicslab/electro/Poisson.hpp"

namespace {

int g_failures = 0;

void check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::fprintf(stderr, "test_poisson.cpp:%d : ECHEC : %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_NEAR(a, b, tol) check(std::abs((a) - (b)) <= (tol), #a " ~= " #b, __LINE__)

using namespace pl::electro;
using pl::constants::pi;

void solveMultigrid(Poisson2D& p, double tol = 1e-13) {
    const double r0 = p.residualNorm();
    for (int k = 0; k < 60 && p.residualNorm() > tol * r0; ++k) p.iterate(PoissonMethod::Multigrid);
}

// Solution fabriquée : V = sin(pi x) sin(pi y) sur le carré unité, f = 2 pi^2 V.
double manufacturedError(int n) {
    Poisson2D p(n, 1.0);
    std::vector<double> f((n + 2) * (n + 2), 0.0);
    const double h = p.h();
    for (int j = 1; j <= n; ++j)
        for (int i = 1; i <= n; ++i) f[j * (n + 2) + i] = 2.0 * pi * pi * std::sin(pi * i * h) * std::sin(pi * j * h);
    p.setSource(f);
    solveMultigrid(p);
    double err = 0.0;
    for (int j = 1; j <= n; ++j)
        for (int i = 1; i <= n; ++i) err = std::max(err, std::abs(p.V(i, j) - std::sin(pi * i * h) * std::sin(pi * j * h)));
    return err;
}

void testManufacturedOrder() {
    const double e1 = manufacturedError(15), e2 = manufacturedError(31), e3 = manufacturedError(63);
    const double s1 = std::log(e1 / e2) / std::log(2.0), s2 = std::log(e2 / e3) / std::log(2.0);
    std::printf("solution fabriquée : erreur max %.3e (15), %.3e (31), %.3e (63) ; pentes %.3f, %.3f\n", e1, e2, e3, s1, s2);
    CHECK(std::abs(s1 - 2.0) < 0.05 && std::abs(s2 - 2.0) < 0.05);
}

// Facteur de réduction moyen du résidu par itération, mesuré sur [k0, k1] à partir d'un potentiel initial quelconque.
double measuredFactor(PoissonMethod m, int n, int k0, int k1) {
    Poisson2D p(n, 1.0);
    std::vector<double> f((n + 2) * (n + 2), 0.0);
    unsigned long long s = 987654321ULL;  // source quelconque mais reproductible
    for (int j = 1; j <= n; ++j)
        for (int i = 1; i <= n; ++i) {
            s = s * 6364136223846793005ULL + 1442695040888963407ULL;
            f[j * (n + 2) + i] = static_cast<double>(s >> 11) / 4503599627370496.0 - 1.0;
        }
    p.setSource(f);
    double rA = 0.0;
    for (int k = 1; k <= k1; ++k) {
        p.iterate(m);
        if (k == k0) rA = p.residualNorm();
    }
    return std::pow(p.residualNorm() / rA, 1.0 / (k1 - k0));
}

void testConvergenceFactors() {
    const int n = 31;
    Poisson2D ref(n, 1.0);
    const double rj = ref.jacobiRadius(), omega = ref.optimalOmega();
    const double fj = measuredFactor(PoissonMethod::Jacobi, n, 1500, 2500);
    const double fg = measuredFactor(PoissonMethod::GaussSeidel, n, 700, 1200);
    const double fs = measuredFactor(PoissonMethod::SOR, n, 100, 160);
    std::printf("facteurs de convergence (n = 31) : Jacobi %.5f (théorie %.5f) ; Gauss-Seidel %.5f (%.5f) ; SOR %.5f (omega - 1 = %.5f, omega = %.4f)\n",
                fj, rj, fg, rj * rj, fs, omega - 1.0, omega);
    CHECK_NEAR(fj, rj, 5e-4);
    CHECK_NEAR(fg, rj * rj, 1e-3);
    CHECK_NEAR(fs, omega - 1.0, 0.02);
    // multigrille : facteur par cycle ~ 0,1 et indépendant de la taille
    double worst = 0.0;
    for (int m : {15, 31, 63, 127}) {
        const double f = measuredFactor(PoissonMethod::Multigrid, m, 3, 8);
        std::printf("  multigrille V(2,1), n = %3d : facteur par cycle %.4f\n", m, f);
        worst = std::max(worst, f);
    }
    CHECK(worst < 0.2);
}

void testGaussLaw() {
    // un fil de charge linéique lambda au centre : le flux de E à travers un contour vaut lambda / eps0, quelle que soit la taille du contour
    const double eps0 = pl::constants::epsilon0, lambda = 1e-9;
    const int n = 127;
    Poisson2D p(n, 1.0);
    p.setCharges({{0.5, 0.5, lambda}}, eps0);
    solveMultigrid(p);
    const int c = (n + 1) / 2;
    std::printf("loi de Gauss, lambda = 1 nC/m : charge déposée %.6e (vrai %.6e) ; flux / (lambda/eps0) =", p.totalSource() * eps0, lambda);
    for (int half : {6, 12, 24, 40}) {
        const double ratio = p.fluxThroughSquare(c, c, half) / (lambda / eps0);
        std::printf(" %.5f", ratio);
        CHECK_NEAR(ratio, 1.0, 0.01);
    }
    std::printf("\n");
    CHECK_NEAR(p.totalSource() * eps0 / lambda, 1.0, 1e-12);
    // champ du fil en espace libre : E ~ lambda / (2 pi eps0 r) tant qu'on reste près du fil devant la taille de la boîte
    double ex, ey;
    const int off = 6;
    p.field(c + off, c, ex, ey);
    const double r = off * p.h(), eFree = lambda / (2.0 * pi * eps0 * r);
    std::printf("  champ à r = %.3f m : %.4f V/m, fil seul en espace libre %.4f V/m (le bord relié à la terre le modifie)\n", r, ex, eFree);
    CHECK(std::abs(ex / eFree - 1.0) < 0.06);
}

void testSuperposition() {
    const double eps0 = 1.0;
    const int n = 63;
    Poisson2D a(n, 1.0), b(n, 1.0), ab(n, 1.0);
    const LineCharge q1{0.3, 0.4, 1.0}, q2{0.65, 0.55, -1.0};
    a.setCharges({q1}, eps0);
    b.setCharges({q2}, eps0);
    ab.setCharges({q1, q2}, eps0);
    solveMultigrid(a);
    solveMultigrid(b);
    solveMultigrid(ab);
    double worst = 0.0;
    for (int j = 1; j <= n; ++j)
        for (int i = 1; i <= n; ++i) worst = std::max(worst, std::abs(ab.V(i, j) - a.V(i, j) - b.V(i, j)));
    // dipôle symétrique : V est antisymétrique par rapport au plan médian
    Poisson2D d(n, 1.0);
    d.setCharges({{0.3, 0.5, 1.0}, {0.7, 0.5, -1.0}}, eps0);
    solveMultigrid(d);
    double asym = 0.0;
    for (int j = 1; j <= n; ++j)
        for (int i = 1; i <= n; ++i) asym = std::max(asym, std::abs(d.V(i, j) + d.V(n + 1 - i, j)));
    std::printf("superposition : écart max %.2e ; dipôle : antisymétrie à %.2e (V max %.3f)\n", worst, asym, d.V(19, 32));
    CHECK(worst < 1e-10);
    CHECK(asym < 1e-10);
}

void testParallelPlateCapacitor() {
    // deux plaques de longueur w = 0,6 m, écart d = 0,08 m, densité +-sigma : deux bandes infinies donnent au centre
    // E = (2 sigma / (pi eps0)) arctan(w / d) (-> sigma / eps0 pour des plaques infinies) ; la boîte reliée à la terre l'écrase de 2 à 3 %
    const double eps0 = pl::constants::epsilon0, sigma = 1e-9;  // C/m^2 dans la coupe
    const int n = 127;
    Poisson2D p(n, 1.0);
    const double h = p.h();
    std::vector<LineCharge> plates;
    const double yTop = 0.5 + 0.04, yBot = 0.5 - 0.04;
    const int count = 600;
    for (int k = 0; k < count; ++k) {
        const double x = 0.2 + 0.6 * (k + 0.5) / count;
        plates.push_back({x, yTop, sigma * 0.6 / count});
        plates.push_back({x, yBot, -sigma * 0.6 / count});
    }
    p.setCharges(plates, eps0);
    solveMultigrid(p);
    const int c = (n + 1) / 2;
    double ex, ey;
    p.field(c, c, ex, ey);
    const double e0 = sigma / eps0;
    std::printf("condensateur plan : E au centre %.2f V/m, sigma/eps0 = %.2f V/m (rapport %.4f), tension %.3f V, E x écart = %.3f V (h = %.4f)\n",
                std::abs(ey), e0, std::abs(ey) / e0, p.V(c, static_cast<int>(yTop / h)) - p.V(c, static_cast<int>(yBot / h)), std::abs(ey) * 0.08, h);
    const double eStrip = 2.0 * sigma / (pi * eps0) * std::atan(0.6 / 0.08);
    std::printf("  bandes de largeur finie : %.2f V/m (rapport mesure / formule %.4f)\n", eStrip, std::abs(ey) / eStrip);
    CHECK(std::abs(std::abs(ey) / eStrip - 1.0) < 0.05);
    CHECK(std::abs(ex) < 0.02 * e0);
}

}  // namespace

int main() {
    testManufacturedOrder();
    testConvergenceFactors();
    testGaussLaw();
    testSuperposition();
    testParallelPlateCapacitor();
    if (g_failures == 0) {
        std::printf("test_poisson : tout passe\n");
        return 0;
    }
    std::fprintf(stderr, "test_poisson : %d échec(s)\n", g_failures);
    return 1;
}
