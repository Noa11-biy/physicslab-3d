// Validation d'E4 : FDTD de Yee en 1D et 2D (TM_z). Pas magique S = 1, cavité (période numérique, énergie conservée), interface de Fresnel,
// couche absorbante PML (réflexion mesurée contre la formule de Taflove), isotropie 2D. Valeurs mesurées affichées.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "physicslab/core/Constants.hpp"
#include "physicslab/electro/Fdtd.hpp"

namespace {

int g_failures = 0;

void check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::fprintf(stderr, "test_fdtd.cpp:%d : ECHEC : %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_NEAR(a, b, tol) check(std::abs((a) - (b)) <= (tol), #a " ~= " #b, __LINE__)

using namespace pl::electro::fdtd;
using pl::constants::pi;

double gaussian(double x, double c, double w) { return std::exp(-((x - c) / w) * ((x - c) / w)); }

void testMagicStep() {
    const double dx = 1e-3;
    Yee1D y(600, dx, 1.0);
    const double eta = vacuumImpedance();
    for (int i = 0; i <= 600; ++i) y.ez[i] = gaussian(i, 150, 8);
    for (int i = 0; i < 600; ++i) y.hy[i] = -gaussian(i + 1, 150, 8) / eta;   // H^{-1/2} d'une onde qui va vers +x (voir Fdtd.hpp)
    for (int n = 0; n < 200; ++n) y.step();
    double err = 0.0;
    for (int i = 1; i < 600; ++i) err = std::max(err, std::abs(y.ez[i] - gaussian(i - 200, 150, 8)));
    std::printf("pas magique S = 1 : écart à la translation exacte après 200 pas = %.2e (pic 1)\n", err);
    CHECK(err < 1e-12);
}

// Période numérique d'un mode de cavité 1D mesurée aux passages par zéro, contre sin(omega dt / 2) = S sin(k dx / 2).
void testCavity1D() {
    const double dx = 1e-3;
    const int n = 200, mode = 5;
    for (double S : {0.5, 0.9}) {
        Yee1D y(n, dx, S);
        const double L = n * dx, k = mode * pi / L, c = lightSpeed();
        for (int i = 0; i <= n; ++i) y.ez[i] = std::sin(k * i * dx);
        const double omegaNum = 2.0 / y.dt() * std::asin(S * std::sin(0.5 * k * dx)), omegaExact = c * k;
        const int steps = 4000;
        std::vector<double> crossings;
        double prev = y.ez[30], w0 = 0.0, wMax = 0.0;
        for (int s = 0; s < steps; ++s) {
            y.step();
            const double now = y.ez[30];
            if (prev * now < 0.0) crossings.push_back((s + (prev / (prev - now))) * y.dt());   // interpolation linéaire
            prev = now;
            if (s == 1) w0 = y.energy();
            if (s > 1) wMax = std::max(wMax, std::abs(y.energy() / w0 - 1.0));
        }
        const double halfPeriod = (crossings.back() - crossings.front()) / static_cast<double>(crossings.size() - 1);
        const double omegaMeasured = pi / halfPeriod;
        std::printf("cavité 1D, S = %.1f : omega mesurée %.8e, formule de la grille %.8e (écart %.1e), exacte c k %.8e (la grille est %.1e plus lente) ; dérive d'énergie %.1e\n", S, omegaMeasured,
                    omegaNum, omegaMeasured / omegaNum - 1.0, omegaExact, 1.0 - omegaNum / omegaExact, wMax);
        CHECK_NEAR(omegaMeasured / omegaNum, 1.0, 2e-6);
        CHECK(omegaNum < omegaExact);
        CHECK(wMax < 1e-11);
    }
}

struct Trace {
    std::vector<double> t, e;   // t en « mailles » c t / dx
};

void testFresnel() {
    const double dx = 1e-3;
    const int n = 1500;
    Yee1D y(n, dx, 0.5);
    y.setPml(20, 20, 3, 1e-6);
    const double er = 4.0, n2 = std::sqrt(er);
    y.setRelativePermittivity(900, 1380, er);   // lame de 480 mailles, puis 100 mailles de vide avant la PML
    const int src = 300, probeA = 600, probeB = 1000;
    Trace a, b;
    const double w = 40.0, t0 = 160.0;           // largeur et retard du Gaussien en mailles c t / dx
    const int steps = 3600;
    for (int s = 0; s < steps; ++s) {
        const double tc = lightSpeed() * y.time() / dx;
        y.addToE(src, std::exp(-((tc - t0) / w) * ((tc - t0) / w)));
        y.step();
        const double tcn = lightSpeed() * y.time() / dx;
        a.t.push_back(tcn); a.e.push_back(y.ez[probeA]);
        b.t.push_back(tcn); b.e.push_back(y.ez[probeB]);
    }
    // incident en probeA : avant c t / dx = 650 ; réfléchi : entre 700 et 1500 ; transmis en probeB : avant 1500
    auto extreme = [](const Trace& tr, double lo, double hi, bool maximum) {
        double best = maximum ? -1e300 : 1e300;
        for (size_t i = 0; i < tr.t.size(); ++i)
            if (tr.t[i] >= lo && tr.t[i] <= hi) best = maximum ? std::max(best, tr.e[i]) : std::min(best, tr.e[i]);
        return best;
    };
    const double inc = extreme(a, 0.0, 700.0, true);
    const double refl = extreme(a, 700.0, 1400.0, false);
    const double trans = extreme(b, 0.0, 1500.0, true);
    const double r = refl / inc, t = trans / inc;
    const double rExact = (1.0 - n2) / (1.0 + n2), tExact = 2.0 / (1.0 + n2);
    std::printf("Fresnel (n = 1 -> %.0f) : r = %.5f (exact %.5f), t = %.5f (exact %.5f), R + T = %.5f\n", n2, r, rExact, t, tExact, r * r + n2 * t * t);
    CHECK_NEAR(r / rExact, 1.0, 0.02);
    CHECK_NEAR(t / tExact, 1.0, 0.02);
    CHECK_NEAR(r * r + n2 * t * t, 1.0, 0.03);
}

void testPml1D() {
    const double dx = 1e-3;
    std::printf("PML 1D (10 mailles, ordre 3, fond conducteur) : réflexion aller-retour mesurée contre la cible R(0)\n");
    for (double r0 : {1e-2, 1e-3, 1e-4}) {
        Yee1D y(400, dx, 0.5);
        y.setPml(10, 10, 3, r0);
        const int src = 100, probe = 200;
        Trace a;
        const double w = 12.0, t0 = 60.0;
        for (int s = 0; s < 2200; ++s) {
            const double tc = lightSpeed() * y.time() / dx;
            y.addToE(src, std::exp(-((tc - t0) / w) * ((tc - t0) / w)));
            y.step();
            a.t.push_back(lightSpeed() * y.time() / dx);
            a.e.push_back(y.ez[probe]);
        }
        double inc = 0.0, back = 0.0;
        for (size_t i = 0; i < a.t.size(); ++i) {
            if (a.t[i] < 220.0) inc = std::max(inc, std::abs(a.e[i]));
            if (a.t[i] > 420.0 && a.t[i] < 560.0) back = std::max(back, std::abs(a.e[i]));   // retour de la PML de droite (fond conducteur)
        }
        const double ratio = back / inc;
        std::printf("  R(0) visée %.0e : mesurée %.3e (rapport %.2f)\n", r0, ratio, ratio / r0);
        CHECK(ratio < 3.0 * r0 + 1e-4);
        if (r0 >= 1e-3) CHECK(ratio > 0.3 * r0);
    }
}

void testCavity2D() {
    const double dx = 1e-3;
    const int n = 65, mx = 3, my = 2;     // 64 mailles : L = 64 dx
    Yee2D y(n, n, dx, 0.9);
    const double L = (n - 1) * dx, kx = mx * pi / L, ky = my * pi / L, c = lightSpeed();
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) y.addToEz(i, j, std::sin(kx * i * dx) * std::sin(ky * j * dx));
    const double s2 = c * y.dt() / dx;
    const double arg = s2 * std::sqrt(std::sin(0.5 * kx * dx) * std::sin(0.5 * kx * dx) + std::sin(0.5 * ky * dx) * std::sin(0.5 * ky * dx));
    const double omegaNum = 2.0 / y.dt() * std::asin(arg), omegaExact = c * std::hypot(kx, ky);
    const int pi0 = 20, pj0 = 25;   // sonde
    std::vector<double> crossings;
    double prev = y.ez(pi0, pj0), w0 = 0.0, wMax = 0.0;
    for (int s = 0; s < 6000; ++s) {
        y.step();
        const double now = y.ez(pi0, pj0);
        if (prev * now < 0.0) crossings.push_back((s + prev / (prev - now)) * y.dt());
        prev = now;
        if (s == 1) w0 = y.energy();
        if (s > 1) wMax = std::max(wMax, std::abs(y.energy() / w0 - 1.0));
    }
    const double omegaMeasured = pi / ((crossings.back() - crossings.front()) / static_cast<double>(crossings.size() - 1));
    std::printf("cavité 2D, mode (%d, %d), 64 x 64 : omega mesurée %.8e, grille %.8e (écart %.1e), exacte %.8e (grille %.1e plus lente) ; dérive d'énergie %.1e\n", mx, my, omegaMeasured,
                omegaNum, omegaMeasured / omegaNum - 1.0, omegaExact, 1.0 - omegaNum / omegaExact, wMax);
    CHECK_NEAR(omegaMeasured / omegaNum, 1.0, 5e-6);
    CHECK(omegaNum < omegaExact);
    CHECK(wMax < 1e-11);
}

void testPml2D() {
    const double lambda = 0.03, dx = lambda / 20.0;
    const int n = 160;
    double ratio[2];
    for (int pml = 0; pml < 2; ++pml) {
        Yee2D y(n, n, dx, 0.95);
        if (pml) y.setPml(12, 3, 1e-6);
        double wRef = 0.0, wEnd = 0.0;
        for (int s = 0; s < 900; ++s) {
            const double tc = static_cast<double>(s);
            y.addToEz(n / 2, n / 2, std::exp(-((tc - 60.0) / 18.0) * ((tc - 60.0) / 18.0)));
            y.step();
            if (s == 140) wRef = y.energy();   // source éteinte, l'impulsion est encore dans la zone utile
            wEnd = y.energy();
        }
        ratio[pml] = wEnd / wRef;
    }
    std::printf("2D, impulsion au centre, 900 pas : énergie à 900 pas / énergie à 140 pas : parois conductrices %.3f, PML (12 mailles, ordre 3, R0 = 1e-6) %.3e\n", ratio[0], ratio[1]);
    CHECK(ratio[0] > 0.9);
    CHECK(ratio[1] < 5e-3);
}

}  // namespace

int main() {
    testMagicStep();
    testCavity1D();
    testFresnel();
    testPml1D();
    testCavity2D();
    testPml2D();
    if (g_failures == 0) {
        std::printf("test_fdtd : tout passe\n");
        return 0;
    }
    std::fprintf(stderr, "test_fdtd : %d échec(s)\n", g_failures);
    return 1;
}
