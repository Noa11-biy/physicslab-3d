// Validation d'E5 : circuit RLC série (correspondance avec le ressort de M2), résonance, facteur de qualité, bande passante, déphasage, bilan d'énergie.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "physicslab/core/Constants.hpp"
#include "physicslab/core/Solver.hpp"
#include "physicslab/electro/Rlc.hpp"

namespace {

int g_failures = 0;

void check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::fprintf(stderr, "test_rlc.cpp:%d : ECHEC : %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_NEAR(a, b, tol) check(std::abs((a) - (b)) <= (tol), #a " ~= " #b, __LINE__)

using namespace pl;
using namespace pl::electro;
using pl::constants::pi;

SeriesRlc reference() {
    SeriesRlc c;   // L = 10 mH, C = 100 nF, R = 10 ohm : w0 = 31623 rad/s (5,03 kHz), Q = 31,6
    return c;
}

void testValues() {
    const SeriesRlc c = reference();
    std::printf("RLC (10 mH, 100 nF, 10 ohm) : w0 = %.5f rad/s, f0 = %.4f Hz, Q = %.5f, gamma = %.1f /s, bande passante R/L = %.1f rad/s\n", c.omega0(), c.frequency0(), c.quality(), c.gamma(), c.bandwidth());
    CHECK_NEAR(c.omega0(), 31622.7766, 1e-3);
    CHECK_NEAR(c.quality(), 31.622776601683793, 1e-9);   // (1 / R) sqrt(L / C) = 0,1 x 316,2
    // expérience de Torriente-García et al. : L = 10,37 mH, C = 1 uF, R_T = 250 ohm -> f0 = 1562,9 Hz (ajusté : 1560,5 +- 5,9 Hz)
    SeriesRlc e;
    e.inductance = 10.37e-3; e.capacitance = 1e-6; e.resistance = 250.0;
    std::printf("  expérience arXiv:2308.03315 : f0 = %.2f Hz (ajusté dans l'article : 1560,5 +- 5,9 Hz), Q = %.4f, courant maximal V0 / R = %.4f V0 / ohm\n", e.frequency0(), e.quality(), 1.0 / 250.0);
    CHECK_NEAR(e.frequency0(), 1562.9, 0.1);
    CHECK(std::abs(e.frequency0() - 1560.5) < 5.9);
}

void testMapsToOscillator() {
    // la solution exacte de M2 est celle du circuit : L q'' + R q' + q / C = V0 cos(w t)
    const SeriesRlc c = reference();
    const double v0 = 2.0, w = 0.8 * c.omega0();
    const OscillatorProblem p = c.toOscillator(v0, w, 1e-7, 0.01);
    double worst = 0.0;
    for (double t : {0.0, 1e-4, 3.3e-4, 1e-3}) {
        const double h = 1e-9;
        double q, i, qp, ip, qm, im;
        p.exact(t, q, i);
        p.exact(t + h, qp, ip);
        p.exact(t - h, qm, im);
        const double di = (ip - im) / (2 * h);
        const double residual = c.inductance * di + c.resistance * i + q / c.capacitance - v0 * std::cos(w * t);
        worst = std::max(worst, std::abs(residual) / v0);
        CHECK_NEAR((qp - qm) / (2 * h) / (i + 1e-30), 1.0, 1e-5);   // i = dq/dt
    }
    std::printf("correspondance avec M2 : résidu de L q'' + R q' + q/C - V0 cos(w t) = %.2e V0\n", worst);
    CHECK(worst < 1e-5);
}

void testResonance() {
    const SeriesRlc c = reference();
    const double v0 = 1.0, w0 = c.omega0();
    // balayage fin : maximum du courant, bande à demi-puissance
    double bestW = 0.0, bestI = 0.0;
    for (double w = 0.5 * w0; w < 1.5 * w0; w += w0 * 1e-6) {
        const double i = c.currentAmplitude(w, v0);
        if (i > bestI) { bestI = i; bestW = w; }
    }
    double low, high;
    c.halfPower(low, high);
    const double iHalf = bestI / std::sqrt(2.0);
    std::printf("résonance : courant maximal %.6f A à w = %.4f (w0 = %.4f), V0 / R = %.6f\n", bestI, bestW, w0, v0 / c.resistance);
    CHECK_NEAR(bestW / w0, 1.0, 2e-6);
    CHECK_NEAR(bestI * c.resistance, v0, 1e-9);
    CHECK_NEAR(c.currentAmplitude(low, v0) / iHalf, 1.0, 1e-9);
    CHECK_NEAR(c.currentAmplitude(high, v0) / iHalf, 1.0, 1e-9);
    std::printf("  points à demi-puissance : %.3f et %.3f rad/s ; largeur %.4f (R/L = %.4f) ; produit / w0² = %.12f ; w0 / largeur = %.5f (Q = %.5f)\n", low, high, high - low, c.bandwidth(),
                low * high / (w0 * w0), w0 / (high - low), c.quality());
    CHECK_NEAR((high - low) / c.bandwidth(), 1.0, 1e-12);
    CHECK_NEAR(low * high / (w0 * w0), 1.0, 1e-12);
    // déphasage : 0 à la résonance, ±45° aux points à demi-puissance
    std::printf("  déphasage : %.2e° à w0, %.4f° à w-, %.4f° à w+\n", c.phase(w0) * 180 / pi, c.phase(low) * 180 / pi, c.phase(high) * 180 / pi);
    CHECK_NEAR(c.phase(w0), 0.0, 1e-12);
    CHECK_NEAR(c.phase(low), -pi / 4, 1e-9);
    CHECK_NEAR(c.phase(high), pi / 4, 1e-9);
}

void testChargeResonance() {
    // circuit peu qualitatif : la charge (tension de la capacité) culmine à sqrt(w0^2 - R^2 / 2 L^2), sous w0
    SeriesRlc c;
    c.resistance = 200.0;      // Q = 1,58
    const double w0 = c.omega0();
    double bestW = 0.0, bestQ = 0.0;
    for (double w = 0.05 * w0; w < 1.5 * w0; w += w0 * 1e-6) {
        const double q = c.chargeAmplitude(w, 1.0);
        if (q > bestQ) { bestQ = q; bestW = w; }
    }
    const OscillatorProblem p = c.toOscillator(1.0, 1.0, 0, 0);
    std::printf("résonance de la charge (Q = %.3f) : maximum à %.5f w0, formule %.5f w0, résonance de M2 %.5f w0\n", c.quality(), bestW / w0, c.chargeResonanceOmega() / w0, p.resonanceOmega() / w0);
    CHECK_NEAR(bestW / c.chargeResonanceOmega(), 1.0, 3e-6);
    CHECK_NEAR(c.chargeResonanceOmega(), p.resonanceOmega(), 1e-6 * w0);
    CHECK(bestW < w0);
}

void testFreeDecayAndEnergy() {
    const SeriesRlc c = reference();
    const OscillatorProblem p = c.toOscillator(0.0, 0.0, 1e-6, 0.0);     // capacité chargée à q0 / C = 10 V, on ferme
    const double wd = c.dampedOmega(), gam = c.gamma(), q = c.quality();
    std::printf("décroissance libre : w_d = %.4f rad/s, w_d / gamma = %.4f, sqrt(4 Q² - 1) = %.4f\n", wd, wd / gam, std::sqrt(4 * q * q - 1));
    CHECK_NEAR(wd / gam, std::sqrt(4.0 * q * q - 1.0), 1e-9);
    // bilan d'énergie : W(0) - W(T) = intégrale de R i² dt (règle de Simpson sur 20 pseudo-périodes)
    const double T = 2.0 * pi / wd, tEnd = 20.0 * T;
    const int n = 200000;
    const double h = tEnd / n;
    double joule = 0.0;
    for (int k = 0; k <= n; ++k) {
        double x, v;
        p.exact(k * h, x, v);
        const double wgt = (k == 0 || k == n) ? 1.0 : (k % 2 ? 4.0 : 2.0);
        joule += wgt * c.resistance * v * v;
    }
    joule *= h / 3.0;
    double x, v;
    p.exact(tEnd, x, v);
    const double w0 = c.storedEnergy(1e-6, 0.0), w1 = c.storedEnergy(x, v);
    std::printf("  énergie initiale %.6e J, après 20 pseudo-périodes %.6e J (enveloppe e^(-2 gamma t) = %.6e) ; chaleur dissipée %.6e J, bilan %.6e J\n", w0, w1, w0 * std::exp(-2.0 * gam * tEnd), joule, w0 - w1);
    CHECK_NEAR(joule / (w0 - w1), 1.0, 1e-6);
    // enveloppe : le rapport de deux maxima successifs de la charge vaut exp(-gamma T) (décrément logarithmique delta = gamma T = pi / Q approx.)
    double x1, v1, x2, v2;
    p.exact(0.0, x1, v1);
    p.exact(T, x2, v2);
    std::printf("  rapport de deux maxima successifs : %.6f, exp(-gamma T) = %.6f\n", x2 / x1, std::exp(-gam * T));
    CHECK_NEAR(x2 / x1, std::exp(-gam * T), 1e-3);
}

}  // namespace

int main() {
    testValues();
    testMapsToOscillator();
    testResonance();
    testChargeResonance();
    testFreeDecayAndEnergy();
    if (g_failures == 0) {
        std::printf("test_rlc : tout passe\n");
        return 0;
    }
    std::fprintf(stderr, "test_rlc : %d échec(s)\n", g_failures);
    return 1;
}
