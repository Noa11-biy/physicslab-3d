// Validation d'E6 : rayonnement d'un dipôle oscillant en FDTD à symétrie de révolution (r, z) avec PML. Puissance rayonnée P = mu0 p0^2 w^4 / (12 pi c),
// loi en w^4, diagramme sin^2(theta), champ à l'équateur avec les termes de champ proche et le retard. Valeurs mesurées affichées.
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
        std::fprintf(stderr, "test_dipole.cpp:%d : ECHEC : %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_NEAR(a, b, tol) check(std::abs((a) - (b)) <= (tol), #a " ~= " #b, __LINE__)

using namespace pl::electro::fdtd;
using pl::constants::pi;

constexpr double kP0 = 1e-12;   // C m

struct Result {
    double omega = 0.0;
    double powerFlux = 0.0;
    std::vector<double> pattern;     // <S . r_hat> aux angles theta_k = (k + 1) * 90 / 6 degrés, k = 0..5
    double ezAmp = 0.0, ezPhase = 0.0;   // amplitude et phase (cos) de E_z à l'équateur, r = 48 cellules
};

Result run(double lambdaCells, double d = 1.0e-3) {
    const int nr = 110, nz = 181, pml = 14;
    Yee2DAxi y(nr, nz, d, 0.95);
    y.setPml(pml, 3, 1e-6);
    const double c = lightSpeed(), lambda = lambdaCells * d, omega = 2.0 * pi * c / lambda, T = 2.0 * pi / omega;
    const int j0 = y.dipoleIndex(), iR = 60, jLo = j0 - 59, jHi = j0 + 60, iProbe = 48;
    const double rProbe = iProbe * d;
    Result res;
    res.omega = omega;
    const double ramp = 4.0 * T;
    const int nWarm = static_cast<int>(8.0 * T / y.dt()), nMeasure = static_cast<int>(4.0 * T / y.dt());
    std::vector<double> sums(6, 0.0);
    double sumFlux = 0.0, a = 0.0, b = 0.0;
    for (int n = 0; n < nWarm + nMeasure; ++n) {
        const double t = (n + 0.5) * y.dt();    // le courant agit entre n dt et (n + 1) dt
        const double r = t < ramp ? std::pow(std::sin(0.5 * pi * t / ramp), 2) : 1.0;
        const double rd = t < ramp ? 2.0 * std::sin(0.5 * pi * t / ramp) * std::cos(0.5 * pi * t / ramp) * 0.5 * pi / ramp : 0.0;
        y.setDipoleCurrent(kP0 * (rd * std::cos(omega * t) - r * omega * std::sin(omega * t)));
        y.step();
        if (n >= nWarm) {
            sumFlux += y.cylinderFlux(iR, jLo, jHi);
            for (int k = 0; k < 6; ++k) {
                const double th = (k + 1) * 90.0 / 6.0 * pi / 180.0, rr = iR * d;
                sums[k] += y.radialFluxDensity(rr * std::sin(th) / std::sin(th) * std::sin(th), rr * std::cos(th));
            }
            // verrouillage en phase de E_z (équateur) : E_z(t) = a cos(w t) + b sin(w t), t = temps de E^{n+1}
            const double ez = y.ez(iProbe, j0), tt = y.time();
            a += 2.0 * ez * std::cos(omega * tt);
            b += 2.0 * ez * std::sin(omega * tt);
        }
    }
    res.powerFlux = sumFlux / nMeasure;
    for (int k = 0; k < 6; ++k) res.pattern.push_back(sums[k] / nMeasure);
    a /= nMeasure; b /= nMeasure;
    res.ezAmp = std::hypot(a, b);
    res.ezPhase = std::atan2(b, a);
    (void)rProbe;
    return res;
}

void testPowerAndPattern() {
    const Result r = run(24.0);
    const double pTheory = dipoleRadiatedPower(kP0, r.omega);
    std::printf("dipôle, lambda = 24 d : puissance théorique %.5e W ; flux à travers le cylindre %.5e W (rapport %.4f)\n", pTheory, r.powerFlux, r.powerFlux / pTheory);
    CHECK_NEAR(r.powerFlux / pTheory, 1.0, 0.03);
    // diagramme : <S . r_hat>(theta) / <S . r_hat>(90 deg) = sin^2(theta) (champ lointain ; ici r = 2,5 lambda : écart du champ proche en (1 / k r)^2)
    const double eq = r.pattern[5];
    double worst = 0.0;
    std::printf("  diagramme <S>(theta) / <S>(90°) :");
    for (int k = 0; k < 6; ++k) {
        const double th = (k + 1) * 90.0 / 6.0 * pi / 180.0, expected = std::pow(std::sin(th), 2), got = r.pattern[k] / eq;
        std::printf(" %.0f° : %.4f (sin² = %.4f)", (k + 1) * 15.0, got, expected);
        worst = std::max(worst, std::abs(got - expected));
    }
    std::printf("\n  écart maximal %.4f\n", worst);
    CHECK(worst < 0.03);
}

void testOmegaFourth() {
    const double lambdas[4] = {40.0, 30.0, 24.0, 18.0};
    double lx[4], ly[4];
    std::printf("loi en w^4 (p0 fixé) : lambda / d, w, P mesurée, P / P_théorique\n");
    for (int k = 0; k < 4; ++k) {
        const Result r = run(lambdas[k]);
        const double pt = dipoleRadiatedPower(kP0, r.omega);
        lx[k] = std::log(r.omega);
        ly[k] = std::log(r.powerFlux);
        std::printf("  %4.0f  %.4e  %.5e W  %.4f\n", lambdas[k], r.omega, r.powerFlux, r.powerFlux / pt);
        CHECK_NEAR(r.powerFlux / pt, 1.0, 0.05);
    }
    // pente de la droite des moindres carrés de ln P en fonction de ln w
    double mx = 0.0, my = 0.0;
    for (int k = 0; k < 4; ++k) { mx += lx[k] / 4; my += ly[k] / 4; }
    double sxy = 0.0, sxx = 0.0;
    for (int k = 0; k < 4; ++k) { sxy += (lx[k] - mx) * (ly[k] - my); sxx += (lx[k] - mx) * (lx[k] - mx); }
    const double slope = sxy / sxx;
    std::printf("  pente de ln P en fonction de ln w : %.4f (théorie 4)\n", slope);
    CHECK_NEAR(slope, 4.0, 0.08);
}

void testEquatorialField() {
    const double d = 1.0e-3;
    const Result r = run(24.0, d);
    const double rProbe = 48 * d;
    // analytique : E_z(t) = A cos(w t + phi) : on le décompose de la même façon
    double a = 0.0, b = 0.0;
    const int n = 4000;
    const double T = 2.0 * pi / r.omega;
    for (int k = 0; k < n; ++k) {
        const double t = T * k / n;
        const double e = dipoleEquatorialEz(kP0, r.omega, rProbe, t);
        a += 2.0 * e * std::cos(r.omega * t) / n;
        b += 2.0 * e * std::sin(r.omega * t) / n;
    }
    const double ampTheory = std::hypot(a, b), phaseTheory = std::atan2(b, a);
    double dphi = r.ezPhase - phaseTheory;
    dphi = std::remainder(dphi, 2.0 * pi);
    std::printf("champ à l'équateur (r = 48 d = 2 lambda) : amplitude mesurée %.5e V/m, exacte %.5e (rapport %.4f) ; phase mesurée %.4f rad, exacte %.4f (écart %.4f rad)\n", r.ezAmp, ampTheory,
                r.ezAmp / ampTheory, r.ezPhase, phaseTheory, dphi);
    CHECK_NEAR(r.ezAmp / ampTheory, 1.0, 0.04);
    CHECK(std::abs(dphi) < 0.06);
}

}  // namespace

int main() {
    testPowerAndPattern();
    testOmegaFourth();
    testEquatorialField();
    if (g_failures == 0) {
        std::printf("test_dipole : tout passe\n");
        return 0;
    }
    std::fprintf(stderr, "test_dipole : %d échec(s)\n", g_failures);
    return 1;
}
