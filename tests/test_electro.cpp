// Validation du domaine Électrodynamique (E0) : force de Lorentz, solution exacte en champs uniformes, intégrateur de Boris.
// Même esprit que test_core.cpp : pas de framework, un CHECK minimal, valeurs mesurées affichées.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "physicslab/core/Constants.hpp"
#include "physicslab/core/Solver.hpp"
#include "physicslab/electro/Bottle.hpp"
#include "physicslab/electro/Lorentz.hpp"

namespace {

int g_failures = 0;

void check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::fprintf(stderr, "test_electro.cpp:%d : ECHEC : %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)
#define CHECK_NEAR(a, b, tol) check(std::abs((a) - (b)) <= (tol), #a " ~= " #b, __LINE__)

using namespace pl;
using namespace pl::electro;
using pl::constants::pi;

Particle unitParticle(const Vec3& x, const Vec3& v) {
    Particle p;
    p.charge = 1.0;
    p.mass = 1.0;
    p.x = x;
    p.v = v;
    return p;
}

// Pente de log(erreur) en fonction de log(pas) entre deux nombres de pas.
double slope(double e1, int n1, double e2, int n2) { return std::log(e1 / e2) / std::log(static_cast<double>(n2) / n1); }

// ---------------------------------------------------------------- grandeurs de référence
void testCyclotronValues() {
    using namespace pl::constants;
    // proton dans 1 T : wc = e B / m_p = 9,5788e7 rad/s, T = 65,6 ns ; rayon à 1e6 m/s : 1,044 cm
    const double wc = cyclotronOmega(e, m_p, 1.0);
    const double T = cyclotronPeriod(e, m_p, 1.0);
    const double r = gyroRadius(e, m_p, 1.0, 1.0e6);
    std::printf("proton, 1 T : wc = %.5e rad/s, T = %.4e s, rayon (1e6 m/s) = %.5e m\n", wc, T, r);
    CHECK_NEAR(wc / 9.5788e7, 1.0, 1e-4);
    CHECK_NEAR(T * wc, 2.0 * pi, 1e-12);
    CHECK_NEAR(r, 1.0e6 / wc, 1e-15);
    // électron dans 1 T : 1,7588e11 rad/s (e / m_e)
    CHECK_NEAR(cyclotronOmega(e, m_e, 1.0) / 1.75882e11, 1.0, 1e-5);
    // dérive E x B = E / B si E perpendiculaire à B, quels que soient la charge et la masse
    const Vec3 vd = driftVelocity({0, 100.0, 0}, {0, 0, 0.5});
    CHECK_NEAR(vd.x, 200.0, 1e-9);  // y x z = +x
    CHECK_NEAR(vd.y, 0.0, 1e-12);
    CHECK_NEAR(vd.z, 0.0, 1e-12);
}

// ---------------------------------------------------------------- solution exacte
void testExactSolutionResidual() {
    // E et B quelconques : x' = v et v' = (q/m)(E + v x B) vérifiés par différences finies centrées.
    Particle p;
    p.charge = -2.0; p.mass = 3.0; p.x = {0.3, -0.2, 0.5}; p.v = {1.1, -0.7, 0.4};
    const Vec3 E{0.6, -0.3, 0.9}, B{0.4, 0.7, -0.5};
    double worst = 0.0;
    for (double t : {0.0, 0.7, 2.3, 9.1}) {
        const double h = 1e-5;
        Vec3 xp, vp, xm, vm, x, v;
        exactUniform(p, E, B, t + h, xp, vp);
        exactUniform(p, E, B, t - h, xm, vm);
        exactUniform(p, E, B, t, x, v);
        const Vec3 dx = (xp - xm) / (2 * h), dv = (vp - vm) / (2 * h);
        const Vec3 a = (p.charge / p.mass) * (E + cross(v, B));
        worst = std::max({worst, (dx - v).norm(), (dv - a).norm()});
    }
    std::printf("solution exacte : plus grand résidu de l'EDO (E et B obliques) = %.3e\n", worst);
    CHECK(worst < 1e-8);
    Vec3 x0, v0;
    exactUniform(p, E, B, 0.0, x0, v0);
    CHECK((x0 - p.x).norm() < 1e-15 && (v0 - p.v).norm() < 1e-15);
}

void testExactPureB() {
    // B pur : |v| constante, rayon r = m v_perp / (|q| B), le centre du cercle ne bouge pas
    Particle p = unitParticle({1.0, 0.0, 0.0}, {0.0, 2.0, 0.5});
    const Vec3 B{0, 0, 1.5};
    const double r = gyroRadius(1.0, 1.0, 1.5, 2.0);
    // q > 0, B selon +z : la vitesse tourne dans le sens horaire vu du dessus ; centre = x0 + r (v x b)/|v| ... on le déduit
    // de la mesure : distance à un centre fixe constante.
    Vec3 x, v;
    exactUniform(p, {0, 0, 0}, B, 0.0, x, v);
    const Vec3 centre = p.x + cross(p.v, B) * (p.mass / (p.charge * B.norm2()));  // x0 + m v x B / (q B^2)
    double dmax = 0.0, smax = 0.0;
    for (int i = 0; i <= 200; ++i) {
        exactUniform(p, {0, 0, 0}, B, 0.1 * i, x, v);
        const Vec3 d = x - centre;
        dmax = std::max(dmax, std::abs(std::sqrt(d.x * d.x + d.y * d.y) - r));
        smax = std::max(smax, std::abs(v.norm() - p.v.norm()));
    }
    std::printf("B pur exact : écart du rayon %.2e, écart de |v| %.2e (r = %.4f m)\n", dmax, smax, r);
    CHECK(dmax < 1e-12);
    CHECK(smax < 1e-12);
    // après une période : retour dans le plan, avancée le long de z
    const double T = 2.0 * pi / 1.5;
    exactUniform(p, {0, 0, 0}, B, T, x, v);
    CHECK_NEAR(x.x, p.x.x, 1e-12);
    CHECK_NEAR(x.y, p.x.y, 1e-12);
    CHECK_NEAR(x.z, 0.5 * T, 1e-12);
}

void testExactDrift() {
    // E perpendiculaire à B : sur une période, le déplacement moyen est v_d T, pour une charge négative aussi
    for (double q : {1.0, -1.0, 7.0}) {
        Particle p;
        p.charge = q; p.mass = 2.0; p.x = {0, 0, 0}; p.v = {0.3, -0.2, 0.0};
        const Vec3 E{0.0, 2.0, 0.0}, B{0.0, 0.0, 0.8};
        const double T = cyclotronPeriod(q, p.mass, 0.8);
        Vec3 x, v;
        exactUniform(p, E, B, T, x, v);
        const Vec3 vd = driftVelocity(E, B);
        std::printf("dérive E x B (q = %+.0f) : déplacement / T = (%.6f, %.6f), v_d = (%.6f, %.6f)\n", q, x.x / T, x.y / T, vd.x, vd.y);
        CHECK_NEAR(x.x / T, vd.x, 1e-12);
        CHECK_NEAR(x.y / T, vd.y, 1e-12);
    }
}

// ---------------------------------------------------------------- Boris
void testBorisNormConserved() {
    // B pur : |v| conservée à l'arrondi, même avec un pas énorme (wc dt jusqu'à 20)
    for (double wcdt : {0.1, 1.0, 5.0, 20.0}) {
        Particle p = unitParticle({0, 0, 0}, {1.0, 0.5, -0.3});
        const double v0 = p.v.norm();
        const FieldFunction f = uniformFields({0, 0, 0}, {0.3, 0.1, 1.0});
        const double B = Vec3{0.3, 0.1, 1.0}.norm();
        const double dt = wcdt / B;
        for (int i = 0; i < 100000; ++i) borisStep(p, f, i * dt, dt);
        const double drift = std::abs(p.v.norm() / v0 - 1.0);
        std::printf("Boris, B pur, wc dt = %5.1f : |v|/|v0| - 1 = %.2e après 1e5 pas\n", wcdt, drift);
        CHECK(drift < 1e-9);  // arrondi accumulé sur 1e5 pas, pas une erreur de méthode
    }
}

void testBorisRotationAngle() {
    // la vitesse perpendiculaire tourne d'exactement 2 arctan(wc dt / 2) par pas
    const double wc = 3.0, dt = 0.2;
    Particle p = unitParticle({0, 0, 0}, {1.0, 0.0, 0.0});
    const FieldFunction f = uniformFields({0, 0, 0}, {0, 0, wc});
    const int n = 50;
    for (int i = 0; i < n; ++i) borisStep(p, f, i * dt, dt);
    const double angle = std::atan2(p.v.y, p.v.x);              // négatif : sens horaire pour q B_z > 0
    const double expected = -std::remainder(n * 2.0 * std::atan(0.5 * wc * dt), 2.0 * pi);
    std::printf("Boris : angle mesuré %.12f, attendu %.12f ; pulsation numérique/exacte = %.6f\n", angle, expected, borisOmega(wc, dt) / wc);
    CHECK_NEAR(angle, expected, 1e-10);
    CHECK(borisOmega(wc, dt) < wc);
    CHECK_NEAR(borisOmega(wc, 1e-6) / wc, 1.0, 1e-12);
}

void testBorisConvergence() {
    // cas hélicoïdal avec E : t final non multiple de la période ; Boris d'ordre 2, RK4 d'ordre 4
    const Particle p = unitParticle({0.1, 0.2, 0.0}, {1.0, 0.3, 0.4});
    const Vec3 E{0.2, -0.1, 0.3}, B{0.1, 0.2, 1.0};
    const double tEnd = 7.3;
    const double eb1 = runBoris(p, E, B, tEnd, 200).positionError;
    const double eb2 = runBoris(p, E, B, tEnd, 400).positionError;
    RK4 rk;
    const double er1 = runSolver(rk, p, E, B, tEnd, 40).positionError;
    const double er2 = runSolver(rk, p, E, B, tEnd, 80).positionError;
    const double sb = slope(eb1, 200, eb2, 400), sr = slope(er1, 40, er2, 80);
    std::printf("convergence : Boris pente %.3f (erreurs %.2e, %.2e) ; RK4 pente %.3f (%.2e, %.2e)\n", -sb, eb1, eb2, -sr, er1, er2);
    CHECK(std::abs(sb - 2.0) < 0.1);
    CHECK(std::abs(sr - 4.0) < 0.3);
}

void testBorisVersusRK4EnergyLongRun() {
    // 200 périodes avec 20 pas par période : Boris garde |v| exactement, RK4 perd de l'énergie (dérive monotone), Euler en gagne
    const Particle p = unitParticle({0, 0, 0}, {1.0, 0.0, 0.0});
    const Vec3 B{0, 0, 1.0};
    const double T = 2.0 * pi, tEnd = 200.0 * T;
    const int steps = 200 * 20;
    const double db = runBoris(p, {0, 0, 0}, B, tEnd, steps).energyDrift;
    RK4 rk;
    const double dr = runSolver(rk, p, {0, 0, 0}, B, tEnd, steps).energyDrift;
    ExplicitEuler eu;
    const double de = runSolver(eu, p, {0, 0, 0}, B, tEnd, steps).energyDrift;
    std::printf("énergie après 200 périodes à 20 pas/période : Boris %.2e, RK4 %.2e, Euler %.2e\n", db, dr, de);
    CHECK(std::abs(db) < 1e-12);
    CHECK(dr < -1e-4);   // RK4 amortit : pente négative
    CHECK(de > 1.0);     // Euler explicite amplifie la rotation
}

void testBorisTimeReversible() {
    // champs non uniformes : un pas dt puis un pas -dt ramène à l'état initial (dérive - kick - dérive est symétrique)
    const FieldFunction f = [](const Vec3& x, double t) {
        Fields r;
        r.E = {0.3 * std::sin(x.y + t), 0.1 * x.x, -0.2};
        r.B = {0.2 * x.z, 0.1, 1.0 + 0.3 * x.x + 0.1 * std::cos(t)};
        return r;
    };
    // les champs dépendent du temps : le pas retour lit les champs aux mêmes instants, donc on le fait avec t + dt et dt négatif
    Particle p = unitParticle({0.2, -0.1, 0.3}, {0.8, 0.4, -0.5});
    const Particle p0 = p;
    const double dt = 0.05;
    const int n = 400;
    for (int i = 0; i < n; ++i) borisStep(p, f, i * dt, dt);
    for (int i = n; i > 0; --i) borisStep(p, f, i * dt, -dt);
    const double err = std::max((p.x - p0.x).norm(), (p.v - p0.v).norm());
    std::printf("réversibilité de Boris (400 pas aller-retour, champs variables) : écart %.2e\n", err);
    CHECK(err < 1e-10);
}

void testBorisDriftNumerical() {
    // dérive E x B vue par Boris avec un grand pas (wc dt = 1) : la dérive moyenne reste v_d = E / B
    Particle p;
    p.charge = 1.0; p.mass = 1.0; p.x = {0, 0, 0}; p.v = {0, 0, 0};
    const Vec3 E{0, 1.0, 0}, B{0, 0, 2.0};
    const FieldFunction f = uniformFields(E, B);
    const double dt = 0.5;  // wc dt = 1
    const int n = 20000;
    for (int i = 0; i < n; ++i) borisStep(p, f, i * dt, dt);
    const double vdx = p.x.x / (n * dt);
    std::printf("Boris, dérive E x B (wc dt = 1) : vitesse moyenne %.5f (E/B = 0.5)\n", vdx);
    CHECK_NEAR(vdx, 0.5, 1e-3);
}

// ---------------------------------------------------------------- E1 : bouteille magnétique
// Unités q = m = 1, B0 = 1, |v| = 1, demi-longueur L = 60 : rayon de Larmor <= 1, soit L_B >> r_L.
MagneticBottle testBottle(double R) {
    MagneticBottle b;
    b.B0 = 1.0;
    b.R = R;
    b.length = 60.0;
    return b;
}
double bottleDt(const MagneticBottle& b) { return 2.0 * pi / (b.B0 * b.R * 24.0); }  // 24 pas par période au miroir

void testBottleDivergence() {
    const MagneticBottle b = testBottle(3.0);
    double worst = 0.0;
    const Vec3 pts[] = {{0.3, -0.2, 10.0}, {-0.5, 0.4, -33.0}, {0.1, 0.1, 55.0}};
    for (const Vec3& x : pts) {
        const double h = 1e-4;
        const double div = (b.fields({x.x + h, x.y, x.z}).B.x - b.fields({x.x - h, x.y, x.z}).B.x) / (2 * h) +
                           (b.fields({x.x, x.y + h, x.z}).B.y - b.fields({x.x, x.y - h, x.z}).B.y) / (2 * h) +
                           (b.fields({x.x, x.y, x.z + h}).B.z - b.fields({x.x, x.y, x.z - h}).B.z) / (2 * h);
        worst = std::max(worst, std::abs(div));
    }
    std::printf("bouteille : |div B| maximal = %.2e (B ~ 1)\n", worst);
    CHECK(worst < 1e-8);
    CHECK_NEAR(b.Bz(0.0), 1.0, 1e-15);
    CHECK_NEAR(b.Bz(60.0), 3.0, 1e-15);
    CHECK_NEAR(b.trappedFraction(), std::sqrt(2.0 / 3.0), 1e-15);
}

void testBottleBounce() {
    // alpha = 60 degres, R = 2 : point de rebroussement, période de rebond et invariance de mu
    const MagneticBottle b = testBottle(2.0);
    const double alpha = 60.0 * pi / 180.0;
    Particle p = unitParticle({0, 0, 0}, {std::sin(alpha), 0.0, std::cos(alpha)});
    const FieldFunction f = b.fieldFunction();
    const double dt = bottleDt(b);
    const double tb = b.bouncePeriod(1.0, alpha), zm = b.mirrorPoint(alpha);
    const double mu0 = magneticMoment(p, f(p.x, 0.0).B);
    double zmax = 0.0, muMin = mu0, muMax = mu0, vdrift = 0.0;
    std::vector<double> crossings;  // passages de z = 0 vers le haut
    double zPrev = p.x.z;
    const int n = static_cast<int>(4.0 * tb / dt);
    for (int i = 0; i < n; ++i) {
        borisStep(p, f, i * dt, dt);
        zmax = std::max(zmax, std::abs(p.x.z));
        const double mu = magneticMoment(p, f(p.x, 0.0).B);
        muMin = std::min(muMin, mu);
        muMax = std::max(muMax, mu);
        vdrift = std::max(vdrift, std::abs(p.v.norm() - 1.0));
        if (zPrev < 0.0 && p.x.z >= 0.0) crossings.push_back((i + 1) * dt);
        zPrev = p.x.z;
    }
    std::printf("bouteille, alpha = 60 deg, R = 2 : z_m mesuré %.3f (prévu %.3f) ; rayon de Larmor max %.3f ; mu varie de %.2f %% a %.2f %% ; |v| %.1e\n",
                zmax, zm, 1.0 * std::sin(alpha) / 1.0, 100 * (muMin / mu0 - 1), 100 * (muMax / mu0 - 1), vdrift);
    CHECK(std::abs(zmax / zm - 1.0) < 0.03);
    CHECK((muMax - muMin) / mu0 < 0.02);
    CHECK(vdrift < 1e-9);
    CHECK(crossings.size() >= 3);
    if (crossings.size() >= 3) {
        const double period = (crossings.back() - crossings.front()) / static_cast<double>(crossings.size() - 1);
        std::printf("  période de rebond mesurée %.2f, prévue %.2f (écart %.2f %%)\n", period, tb, 100 * (period / tb - 1));
        CHECK(std::abs(period / tb - 1.0) < 0.02);
    }
}

void testBottleLossCone() {
    // distribution isotrope : |cos alpha| uniforme (échantillonnage régulier), fraction perdue = 1 - sqrt((R-1)/R)
    for (double R : {2.0, 4.0}) {
        const MagneticBottle b = testBottle(R);
        const FieldFunction f = b.fieldFunction();
        const double dt = bottleDt(b);
        const double alphaC = b.lossConeAngle();
        const int n = 300;
        int lost = 0, wrong = 0;
        for (int k = 0; k < n; ++k) {
            const double ca = (k + 0.5) / n;  // |cos alpha|
            const double sa = std::sqrt(1.0 - ca * ca);
            Particle p = unitParticle({0, 0, 0}, {sa, 0.0, ca});
            const bool predictedLost = std::asin(sa) < alphaC;
            const double tEnd = 4.0 * b.bouncePeriod(1.0, std::max(alphaC, std::asin(sa)));
            bool out = false;
            const int steps = static_cast<int>(tEnd / dt);
            for (int i = 0; i < steps && !out; ++i) {
                borisStep(p, f, i * dt, dt);
                out = std::abs(p.x.z) > b.length;
            }
            lost += out;
            wrong += (out != predictedLost);
        }
        const double frac = static_cast<double>(lost) / n, theory = 1.0 - b.trappedFraction();
        std::printf("cône de perte, R = %.0f : angle critique %.2f deg, fraction perdue %.4f (théorie %.4f), %d particules mal classées sur %d\n",
                    R, alphaC * 180.0 / pi, frac, theory, wrong, n);
        CHECK(std::abs(frac - theory) < 0.02);
        CHECK(wrong <= n / 25);
    }
}

}  // namespace

int main() {
    testCyclotronValues();
    testExactSolutionResidual();
    testExactPureB();
    testExactDrift();
    testBorisNormConserved();
    testBorisRotationAngle();
    testBorisConvergence();
    testBorisVersusRK4EnergyLongRun();
    testBorisTimeReversible();
    testBorisDriftNumerical();
    testBottleDivergence();
    testBottleBounce();
    testBottleLossCone();
    if (g_failures == 0) {
        std::printf("test_electro : tout passe\n");
        return 0;
    }
    std::fprintf(stderr, "test_electro : %d échec(s)\n", g_failures);
    return 1;
}
