// Validation d'E2b : charges libres en interaction de Coulomb (CPU double). Troisième loi, force = -gradient de l'énergie, orbite de type
// Bohr (période, énergie), diffusion de Rutherford, grandeurs conservées d'un plasma. Valeurs mesurées affichées.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "physicslab/core/Constants.hpp"
#include "physicslab/core/Solver.hpp"
#include "physicslab/electro/Coulomb.hpp"

namespace {

int g_failures = 0;

void check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::fprintf(stderr, "test_coulomb.cpp:%d : ECHEC : %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_NEAR(a, b, tol) check(std::abs((a) - (b)) <= (tol), #a " ~= " #b, __LINE__)

using namespace pl;
using namespace pl::electro;
using pl::constants::pi;

void testThirdLawAndGradient() {
    const CoulombProblem p = CoulombProblem::plasma(60, 7, 0.3, 0.02);
    const State y = p.initialState();
    const int n = p.count();
    std::vector<double> E(3 * n);
    coulomb::fields(y.data(), p.charge.data(), n, p.k, p.softening, E.data());
    Vec3 total{};
    double scale = 0.0;
    for (int i = 0; i < n; ++i) {
        total += p.charge[i] * Vec3{E[3 * i], E[3 * i + 1], E[3 * i + 2]};
        scale += std::abs(p.charge[i]) * Vec3{E[3 * i], E[3 * i + 1], E[3 * i + 2]}.norm();
    }
    std::printf("troisième loi : somme des forces %.2e (somme des modules %.2e)\n", total.norm(), scale);
    CHECK(total.norm() < 1e-12 * scale);
    // force sur i = -dU/dx_i, différences finies centrées
    double worst = 0.0;
    for (int i : {0, 7, 31}) {
        for (int c = 0; c < 3; ++c) {
            State yp = y, ym = y;
            const double h = 1e-6;
            yp[3 * i + c] += h;
            ym[3 * i + c] -= h;
            const double dU = (p.potentialEnergy(yp) - p.potentialEnergy(ym)) / (2 * h);
            const double f = p.charge[i] * E[3 * i + c];
            worst = std::max(worst, std::abs(-dU - f) / (std::abs(f) + 1e-3));
        }
    }
    std::printf("force = -gradient de U : écart relatif max %.2e\n", worst);
    CHECK(worst < 1e-6);
}

// Période de l'orbite circulaire mesurée par les passages de l'angle de r_1 - r_0 par 2 pi (Verlet des vitesses).
void testBohrOrbit() {
    using namespace pl::constants;
    const double a0 = 5.29177210544e-11;
    const CoulombProblem p = CoulombProblem::circularPair(e, m_p, -e, m_e, a0);
    const double mu = m_p * m_e / (m_p + m_e);
    const double T = 2.0 * pi * std::sqrt(mu * a0 * a0 * a0 / (p.k * e * e));
    const double eExpected = -p.k * e * e / (2.0 * a0);
    State y = p.initialState();
    const double E0 = p.energy(y);
    std::printf("orbite de Bohr : T = %.5e s (formule), E = %.5f eV (formule %.5f eV)\n", T, E0 / e, eExpected / e);
    CHECK_NEAR(E0 / eExpected, 1.0, 1e-12);
    VelocityVerlet verlet;
    const OdeFunction f = p.rhs();
    const int perOrbit = 4000, orbits = 20;
    const double dt = T / perOrbit;
    double t = 0.0, angle = std::atan2(p.relativeVector(y).y, p.relativeVector(y).x), unwrapped = 0.0, rmin = 1e300, rmax = 0.0, tHalf = 0.0;
    double driftMax = 0.0;
    for (int i = 0; i < perOrbit * orbits; ++i) {
        t += verlet.step(f, t, y, dt);
        const Vec3 r = p.relativeVector(y);
        const double aNow = std::atan2(r.y, r.x);
        double d = aNow - angle;
        if (d > pi) d -= 2 * pi;
        if (d < -pi) d += 2 * pi;
        unwrapped += d;
        angle = aNow;
        rmin = std::min(rmin, r.norm());
        rmax = std::max(rmax, r.norm());
        driftMax = std::max(driftMax, std::abs(p.energy(y) / E0 - 1.0));
        if (tHalf == 0.0 && std::abs(unwrapped) >= pi * orbits) tHalf = t;
    }
    const double period = t / (std::abs(unwrapped) / (2.0 * pi));
    std::printf("  mesuré sur %d tours : T = %.5e s (écart %.2e), rayon de %.9f a0 à %.9f a0, dérive d'énergie %.2e\n", orbits, period, period / T - 1.0,
                rmin / a0, rmax / a0, driftMax);
    CHECK(std::abs(period / T - 1.0) < 1e-5);
    CHECK(rmax / rmin - 1.0 < 1e-5);
    CHECK(driftMax < 1e-7);
    (void)tHalf;
}

void testRutherford() {
    // particule alpha (2e, 6,6446573357e-27 kg) de 5 MeV sur un noyau d'or (79e, 196,966569 u) ; le noyau recule : on mesure l'angle du
    // mouvement relatif, qui obéit exactement à la formule avec la masse réduite.
    using namespace pl::constants;
    const double mAlpha = 6.6446573357e-27, mGold = 196.966569 * 1.66053906892e-27;
    const double q1 = 2.0 * e, q0 = 79.0 * e;
    const double ek = 5.0e6 * e;                       // énergie cinétique de l'alpha dans le repère du noyau initial
    const double v = std::sqrt(2.0 * ek / mAlpha);
    const double mu = mAlpha * mGold / (mAlpha + mGold);
    const double kq = coulomb::kCoulomb * q0 * q1;
    const double aR = kq / (mu * v * v);
    std::printf("Rutherford : alpha 5 MeV sur or, a = %.4e m, approche minimale frontale 2a = %.4e m\n", aR, 2 * aR);
    double worst = 0.0;
    for (double bOverA : {0.2, 0.5, 1.0, 3.0, 10.0}) {
        const double b = bOverA * aR;
        const CoulombProblem p = CoulombProblem::scattering(q0, mGold, q1, mAlpha, v, b, 800.0 * (aR + b));
        State y = p.initialState();
        RK45 rk;
        rk.relTol = 1e-11;
        rk.absTol = 1e-30;
        const OdeFunction f = p.rhs();
        const double tEnd = 2.0 * 800.0 * (aR + b) / v * 1.05;
        double t = 0.0;
        // pas plafonné : loin de la cible la force est faible et RK45 enjamberait toute l'interaction d'un seul pas
        const double hCap = (aR + b) / v / 20.0;
        while (t < tEnd) t += rk.step(f, t, y, std::min(tEnd - t, hCap));
        const Vec3 v0 = Vec3{v, 0, 0}, vf = p.relativeVelocity(y);
        // angle de déviation du vecteur vitesse relative initiale (le noyau était au repos, donc v_rel,0 = v)
        const double theta = std::acos(std::clamp(dot(v0, vf) / (v0.norm() * vf.norm()), -1.0, 1.0));
        const double expected = coulomb::rutherfordAngle(kq, mu, v, b);
        const double err = std::abs(theta / expected - 1.0);
        worst = std::max(worst, err);
        std::printf("  b = %4.1f a : angle mesuré %8.4f deg, formule %8.4f deg (écart %.2e)\n", bOverA, theta * 180 / pi, expected * 180 / pi, err);
        CHECK(err < 5e-3);
    }
    CHECK(worst < 5e-3);
}

void testPlasmaInvariants() {
    const CoulombProblem p = CoulombProblem::plasma(100, 3, 0.4, 0.05);
    State y = p.initialState();
    VelocityVerlet verlet;
    const OdeFunction f = p.rhs();
    const double e0 = p.energy(y);
    const Vec3 p0 = p.momentum(y), l0 = p.angularMomentum(y);
    double dE = 0.0, dP = 0.0, dL = 0.0, t = 0.0;
    const double dt = 2e-4;
    for (int i = 0; i < 10000; ++i) {
        t += verlet.step(f, t, y, dt);
        dE = std::max(dE, std::abs(p.energy(y) - e0));
        dP = std::max(dP, (p.momentum(y) - p0).norm());
        dL = std::max(dL, (p.angularMomentum(y) - l0).norm());
    }
    std::printf("plasma de 100 charges, 10000 pas : énergie %+.4f (écart max %.2e), impulsion %.2e, moment cinétique %.2e (|L0| = %.3f)\n", e0, dE, dP, dL, l0.norm());
    CHECK(dE < 1e-3 * std::abs(e0));
    CHECK(dP < 1e-12);
    CHECK(dL < 1e-10);
}

}  // namespace

int main() {
    testThirdLawAndGradient();
    testBohrOrbit();
    testRutherford();
    testPlasmaInvariants();
    if (g_failures == 0) {
        std::printf("test_coulomb : tout passe\n");
        return 0;
    }
    std::fprintf(stderr, "test_coulomb : %d échec(s)\n", g_failures);
    return 1;
}
