// Validation d'E3 : loi de Biot et Savart (segments droits), fil infini, loi d'Ampère, boucle circulaire (ordres 2 et 4 contre les intégrales
// elliptiques), bobines de Helmholtz, solénoïde, champ dipolaire lointain, divergence et rotationnel nuls. Valeurs mesurées affichées.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "physicslab/core/Constants.hpp"
#include "physicslab/electro/BiotSavart.hpp"

namespace {

int g_failures = 0;

void check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::fprintf(stderr, "test_biot.cpp:%d : ECHEC : %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_NEAR(a, b, tol) check(std::abs((a) - (b)) <= (tol), #a " ~= " #b, __LINE__)

using namespace pl;
using namespace pl::electro::biot;
using pl::constants::pi;

void testEllipticAndAxis() {
    // valeurs de référence : K(m = 0,5) = 1,8540746773013719, E(m = 0,5) = 1,3506438810476755 (Abramowitz et Stegun, tableau 17.1)
    std::printf("elliptiques : K(0,5) = %.15f, E(0,5) = %.15f\n", ellipticK(0.5), ellipticE(0.5));
    CHECK_NEAR(ellipticK(0.5), 1.8540746773013719, 1e-14);
    CHECK_NEAR(ellipticE(0.5), 1.3506438810476755, 1e-14);
    CHECK_NEAR(ellipticK(0.0), pi / 2, 1e-15);
    CHECK_NEAR(ellipticE(0.0), pi / 2, 1e-15);
    // formule exacte hors axe qui retombe sur la formule d'axe quand rho -> 0
    double br, bz;
    loopFieldExact(0.1, 2.0, 1e-6, 0.07, br, bz);
    std::printf("  boucle exacte : B_z(rho = 1e-6) = %.10e, formule d'axe %.10e\n", bz, loopAxisField(0.1, 2.0, 0.07));
    CHECK_NEAR(bz / loopAxisField(0.1, 2.0, 0.07), 1.0, 1e-9);
}

void testInfiniteWireAndAmpere() {
    const double I = 3.0, mu = mu0();
    // fil très long selon z, point à d = 0,05 m
    const Vec3 B = segmentField({0, 0, -1e6}, {0, 0, 1e6}, {0.05, 0, 0.3}, I);
    const double expected = mu * I / (2.0 * pi * 0.05);
    std::printf("fil infini : B = %.8e T (formule %.8e), direction (%.3f, %.3f, %.3f)\n", B.norm(), expected, B.x / B.norm(), B.y / B.norm(), B.z / B.norm());
    CHECK_NEAR(B.norm() / expected, 1.0, 1e-9);
    CHECK_NEAR(B.y / B.norm(), 1.0, 1e-9);   // courant selon +z, point en +x : B selon +y (règle de la main droite)
    // loi d'Ampère : circulation sur un carré non centré enlaçant le fil, puis sur un carré qui ne l'enlace pas
    auto circulation = [&](double cx, double cy, double half) {
        const int n = 4000;
        double sum = 0.0;
        const Vec3 corners[5] = {{cx - half, cy - half, 0}, {cx + half, cy - half, 0}, {cx + half, cy + half, 0}, {cx - half, cy + half, 0}, {cx - half, cy - half, 0}};
        for (int s = 0; s < 4; ++s) {
            const Vec3 d = (corners[s + 1] - corners[s]) / n;
            for (int k = 0; k < n; ++k) {
                const Vec3 p = corners[s] + d * (k + 0.5);
                sum += dot(segmentField({0, 0, -1e6}, {0, 0, 1e6}, p, I), d);
            }
        }
        return sum;
    };
    const double c1 = circulation(0.1, -0.05, 0.3), c2 = circulation(0.8, 0.0, 0.2);
    std::printf("loi d'Ampère : circulation enlaçant le fil %.8e (mu0 I = %.8e), sans l'enlacer %.2e\n", c1, mu * I, c2);
    CHECK_NEAR(c1 / (mu * I), 1.0, 1e-6);
    CHECK(std::abs(c2) < 1e-6 * mu * I);
}

void testLoopConvergence() {
    // boucle R = 0,1 m, I = 1 A : champ en un point hors axe (rho = 0,06, z = 0,05) contre l'expression exacte
    const double R = 0.1, I = 1.0;
    double exRho, exZ;
    loopFieldExact(R, I, 0.06, 0.05, exRho, exZ);
    const Vec3 P{0.06, 0.0, 0.05};
    double errPlain[3], errShift[3];
    const int Ms[3] = {16, 32, 64};
    for (int k = 0; k < 3; ++k) {
        for (int pass = 0; pass < 2; ++pass) {
            const Vec3 B = fieldOfCircuit({circlePolygon(0.0, R, Ms[k], pass == 1), I}, P);
            const double err = std::hypot(B.x - exRho, B.z - exZ) / std::hypot(exRho, exZ);  // en P, rho est selon x (azimut 0)
            (pass == 0 ? errPlain : errShift)[k] = err;
        }
    }
    const double sPlain = std::log(errPlain[0] / errPlain[1]) / std::log(2.0), sPlain2 = std::log(errPlain[1] / errPlain[2]) / std::log(2.0);
    const double sShift = std::log(errShift[0] / errShift[1]) / std::log(2.0), sShift2 = std::log(errShift[1] / errShift[2]) / std::log(2.0);
    std::printf("boucle, polygone M = 16, 32, 64 : sommets sur la boucle %.2e, %.2e, %.2e (pentes %.2f, %.2f) ; décalés %.2e, %.2e, %.2e (pentes %.2f, %.2f)\n",
                errPlain[0], errPlain[1], errPlain[2], sPlain, sPlain2, errShift[0], errShift[1], errShift[2], sShift, sShift2);
    CHECK(std::abs(sPlain - 2.0) < 0.1 && std::abs(sPlain2 - 2.0) < 0.1);
    CHECK(sShift > 3.7 && sShift2 > 3.7);
    CHECK(errShift[2] < 5e-6);
}

void testHelmholtz() {
    const double R = 0.1, I = 1.0, N = 100.0;
    const auto pair = [&](double d) {
        return std::vector<Circuit>{{circlePolygon(-0.5 * d, R, 720, true), N * I}, {circlePolygon(0.5 * d, R, 720, true), N * I}};
    };
    const std::vector<Circuit> h = pair(R);
    const double Bc = fieldOfCircuits(h, {0, 0, 0}).z;
    const double expected = helmholtzCenterField(N, I, R);
    std::printf("Helmholtz (R = 10 cm, N = 100, I = 1 A) : B au centre %.8e T, formule (4/5)^1,5 mu0 N I / R = %.8e T, coefficient %.6f mu0 N I / R\n", Bc, expected,
                Bc / (mu0() * N * I / R));
    CHECK_NEAR(Bc / expected, 1.0, 1e-8);
    CHECK_NEAR(Bc / (mu0() * N * I / R), 0.715541752799933, 1e-7);  // (4/5)^(3/2)
    // premier écart : -(144 / 125) (z / R)^4
    for (double zr : {0.1, 0.2}) {
        const double B = fieldOfCircuits(h, {0, 0, zr * R}).z;
        const double dev = B / Bc - 1.0, predicted = -144.0 / 125.0 * std::pow(zr, 4);
        std::printf("  z = %.1f R : écart relatif %.4e, -(144/125)(z/R)^4 = %.4e (rapport %.4f)\n", zr, dev, predicted, dev / predicted);
        CHECK(std::abs(dev / predicted - 1.0) < 0.05 * (zr / 0.1) * (zr / 0.1));
    }
    // signe de la courbure au centre selon l'écart
    const auto curvature = [&](double d) {
        const std::vector<Circuit> c = pair(d);
        const double h2 = 0.02 * R;
        const double b0 = fieldOfCircuits(c, {0, 0, 0}).z, bp = fieldOfCircuits(c, {0, 0, h2}).z, bm = fieldOfCircuits(c, {0, 0, -h2}).z;
        return (bp - 2.0 * b0 + bm) / (h2 * h2) * R * R / b0;   // B'' R^2 / B
    };
    const double cNear = curvature(0.8 * R), cHelm = curvature(R), cFar = curvature(1.2 * R);
    std::printf("  courbure B'' R^2 / B au centre : d = 0,8 R : %+.4f ; d = R : %+.2e ; d = 1,2 R : %+.4f\n", cNear, cHelm, cFar);
    CHECK(cNear < -0.1);
    CHECK(cFar > 0.1);
    CHECK(std::abs(cHelm) < 1e-3);
}

void testSolenoidAndDipole() {
    // solénoïde : 400 spires sur 2 m, R = 0,1 m ; au centre B = mu0 n I (L/2) / sqrt(R^2 + L^2/4)
    const double R = 0.1, L = 2.0, I = 1.0;
    const int turns = 400;
    std::vector<Circuit> sol;
    for (int k = 0; k < turns; ++k) sol.push_back({circlePolygon(-0.5 * L + (k + 0.5) * L / turns, R, 120, true), I});
    const double n = turns / L;
    const double Bc = fieldOfCircuits(sol, {0, 0, 0}).z, expected = solenoidCenterField(n, I, L, R);
    std::printf("solénoïde (400 spires, 2 m, R = 10 cm) : B au centre %.6e T, formule %.6e T (rapport %.6f), mu0 n I = %.6e T\n", Bc, expected, Bc / expected, mu0() * n * I);
    CHECK_NEAR(Bc / expected, 1.0, 5e-5);
    // loin du centre, dans le solénoïde : toujours uniforme à 1 % près sur la moitié centrale
    const double Bq = fieldOfCircuits(sol, {0.03, 0, 0.5}).z;
    CHECK_NEAR(Bq / Bc, 1.0, 0.01);
    // dipôle lointain : B_z sur l'axe -> mu0 m / (2 pi r^3), m = I pi R^2
    const double Rl = 0.05, rFar = 2.0, m = 1.0 * pi * Rl * Rl;
    const double Bd = fieldOfCircuit({circlePolygon(0.0, Rl, 180, true), 1.0}, {0, 0, rFar}).z;
    const double dip = mu0() * m / (2.0 * pi * rFar * rFar * rFar);
    std::printf("dipôle : B_z à %.1f m = %.6e T, formule dipolaire %.6e T (rapport %.6f)\n", rFar, Bd, dip, Bd / dip);
    CHECK_NEAR(Bd / dip, 1.0, 2e-3);
}

void testDivergenceAndCurl() {
    const std::vector<Circuit> c = {{circlePolygon(-0.05, 0.1, 240, true), 5.0}, {circlePolygon(0.05, 0.1, 240, true), 5.0}};
    const Vec3 P{0.03, -0.02, 0.04};
    const double h = 1e-4;
    const auto B = [&](const Vec3& p) { return fieldOfCircuits(c, p); };
    const auto d = [&](int comp, int axis) {
        Vec3 e{};
        (axis == 0 ? e.x : axis == 1 ? e.y : e.z) = h;
        const Vec3 bp = B(P + e), bm = B(P - e);
        const Vec3 diff = (bp - bm) / (2 * h);
        return comp == 0 ? diff.x : comp == 1 ? diff.y : diff.z;
    };
    const double div = d(0, 0) + d(1, 1) + d(2, 2);
    const Vec3 curl{d(2, 1) - d(1, 2), d(0, 2) - d(2, 0), d(1, 0) - d(0, 1)};
    const double scale = B(P).norm() / 0.05;
    std::printf("divergence %.2e, rotationnel %.2e (échelle |B| / 5 cm = %.2e T/m)\n", div, curl.norm(), scale);
    CHECK(std::abs(div) < 1e-5 * scale);   // différences finies (h = 1e-4) : leur propre erreur de troncature domine
    CHECK(curl.norm() < 1e-5 * scale);
}

void testMaxwellPair() {
    // courants opposés, écart sqrt(3) R : B_z = 0 au centre et gradient uniforme (la dérivée troisième s'annule) : B_z(z) = G z (1 + O(z^4))
    const double R = 0.1, N = 100.0, I = 1.0, d = std::sqrt(3.0) * R;
    const std::vector<Circuit> c = {{circlePolygon(-0.5 * d, R, 720, true), N * I}, {circlePolygon(0.5 * d, R, 720, true), -N * I}};
    const double b0 = fieldOfCircuits(c, {0, 0, 0}).z;
    const double h = 1e-3 * R;
    const double G = (fieldOfCircuits(c, {0, 0, h}).z - fieldOfCircuits(c, {0, 0, -h}).z) / (2 * h);
    double worst = 0.0;
    for (double zr : {0.1, 0.2, 0.3}) worst = std::max(worst, std::abs(fieldOfCircuits(c, {0, 0, zr * R}).z / (G * zr * R) - 1.0));
    std::printf("paire de Maxwell (courants opposés, d = sqrt(3) R) : B_z(0) = %.2e T, gradient %.5f T/m, écart max à G z jusqu'à 0,3 R : %.2e\n", b0, G, worst);
    CHECK(std::abs(b0) < 1e-12);
    CHECK(worst < 0.01);
}

}  // namespace

int main() {
    testEllipticAndAxis();
    testInfiniteWireAndAmpere();
    testLoopConvergence();
    testHelmholtz();
    testSolenoidAndDipole();
    testMaxwellPair();
    testDivergenceAndCurl();
    if (g_failures == 0) {
        std::printf("test_biot : tout passe\n");
        return 0;
    }
    std::fprintf(stderr, "test_biot : %d échec(s)\n", g_failures);
    return 1;
}
