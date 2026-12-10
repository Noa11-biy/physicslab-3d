// Données des figures du cours « L'électrodynamique par la simulation » : exécute les vrais solveurs du projet (physicslab_core) et écrit des CSV.
// Mêmes montages que tests/test_electro.cpp, test_poisson.cpp, test_coulomb.cpp, test_biot.cpp, test_fdtd.cpp, test_rlc.cpp, test_dipole.cpp.
// Usage : figdata_electro <dossier de sortie>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "physicslab/core/Constants.hpp"
#include "physicslab/core/Solver.hpp"
#include "physicslab/electro/BiotSavart.hpp"
#include "physicslab/electro/Bottle.hpp"
#include "physicslab/electro/Coulomb.hpp"
#include "physicslab/electro/Fdtd.hpp"
#include "physicslab/electro/Lorentz.hpp"
#include "physicslab/electro/Poisson.hpp"
#include "physicslab/electro/Rlc.hpp"

using namespace pl;
using namespace pl::electro;
namespace fd = pl::electro::fdtd;
using constants::pi;
static std::string g_dir = ".";

static std::FILE* open(const char* name) {
    std::FILE* f = std::fopen((g_dir + "/" + name).c_str(), "w");
    if (!f) std::exit(1);
    return f;
}

static Particle unit(const Vec3& x, const Vec3& v) {
    Particle p;
    p.charge = 1.0; p.mass = 1.0; p.x = x; p.v = v;
    return p;
}

// ------------------------------------------------------------------ chapitre 1 : Boris
static void boris() {
    const Vec3 B{0, 0, 1.0};
    const double T = 2.0 * pi;
    const int perPeriod = 20, periods = 200;
    const double dt = T / perPeriod;
    // énergie et erreur de position, B pur (pas par période = 20)
    std::FILE* f = open("boris_energie.csv");
    std::fprintf(f, "periode,euler,rk4,boris,err_rk4,err_boris\n");
    Particle p0 = unit({0, 0, 0}, {1.0, 0.0, 0.0});
    Particle pb = p0;
    State yr = toState(p0), ye = toState(p0);
    const OdeFunction rhs = lorentzRhs(1.0, 1.0, uniformFields({0, 0, 0}, B));
    RK4 rk;
    ExplicitEuler eu;
    double t = 0.0;
    const FieldFunction ff = uniformFields({0, 0, 0}, B);
    for (int n = 0; n <= periods * perPeriod; ++n) {
        if (n % perPeriod == 0) {
            Vec3 xe, ve;
            exactUniform(p0, {0, 0, 0}, B, t, xe, ve);
            Particle pr = p0;
            fromState(yr, pr);
            Particle pe = p0;
            fromState(ye, pe);
            const double rL = 1.0;
            std::fprintf(f, "%d,%.6e,%.6e,%.6e,%.6e,%.6e\n", n / perPeriod, std::abs(0.5 * pe.v.norm2() / 0.5 - 1.0) + 1e-17, std::abs(0.5 * pr.v.norm2() / 0.5 - 1.0) + 1e-17,
                         std::abs(0.5 * pb.v.norm2() / 0.5 - 1.0) + 1e-17, (pr.x - xe).norm() / rL + 1e-17, (pb.x - xe).norm() / rL + 1e-17);
        }
        t += rk.step(rhs, t, yr, dt);
        double tdummy = t - dt;
        eu.step(rhs, tdummy, ye, dt);
        borisStep(pb, ff, n * dt, dt);
    }
    std::fclose(f);
    // ordre de convergence (hélice avec E)
    f = open("boris_ordre.csv");
    std::fprintf(f, "pas,boris,rk4\n");
    const Particle ph = unit({0.1, 0.2, 0.0}, {1.0, 0.3, 0.4});
    const Vec3 E{0.2, -0.1, 0.3}, Bh{0.1, 0.2, 1.0};
    for (int n : {50, 100, 200, 400, 800, 1600}) {
        RK4 r2;
        std::fprintf(f, "%d,%.6e,%.6e\n", n, runBoris(ph, E, Bh, 7.3, n).positionError, runSolver(r2, ph, E, Bh, 7.3, n / 5).positionError);
    }
    std::fclose(f);
    // trajectoire hélicoïdale : exacte contre Boris à 10 pas par période (E x B)
    f = open("boris_helice.csv");
    std::fprintf(f, "t,x_ex,y_ex,x_b,y_b,x_e,y_e\n");
    {
        const Vec3 Ed{0, 0.4, 0}, Bd{0, 0, 1.0};
        Particle q0 = unit({0, 0, 0}, {1.0, 0.0, 0.0});
        Particle qb = q0, qe = q0;
        const double h = T / 12.0;
        State ys = toState(q0);
        const OdeFunction r3 = lorentzRhs(1.0, 1.0, uniformFields(Ed, Bd));
        double tt = 0.0;
        for (int n = 0; n <= 12 * 8; ++n) {
            Vec3 xe, ve;
            exactUniform(q0, Ed, Bd, tt, xe, ve);
            fromState(ys, qe);
            std::fprintf(f, "%.6f,%.6e,%.6e,%.6e,%.6e,%.6e,%.6e\n", tt / T, xe.x, xe.y, qb.x.x, qb.x.y, qe.x.x, qe.x.y);
            borisStep(qb, uniformFields(Ed, Bd), tt, h);
            ExplicitEuler e2;
            e2.step(r3, tt, ys, h);
            tt += h;
        }
    }
    std::fclose(f);
}

// ------------------------------------------------------------------ chapitre 2 : bouteille magnétique
static void bottle() {
    MagneticBottle b;
    b.B0 = 1.0; b.R = 2.0; b.length = 60.0;
    const FieldFunction f = b.fieldFunction();
    const double dt = 2.0 * pi / (b.B0 * b.R * 24.0);
    const double alpha = 60.0 * pi / 180.0;
    Particle p = unit({0, 0, 0}, {std::sin(alpha), 0.0, std::cos(alpha)});
    const double tb = b.bouncePeriod(1.0, alpha);
    const double mu0 = magneticMoment(p, f(p.x, 0.0).B);
    std::FILE* o = open("bottle_orbit.csv");
    std::fprintf(o, "t_sur_Tb,z_sur_L,mu,zth\n");
    const int n = static_cast<int>(3.0 * tb / dt);
    const double zm = b.mirrorPoint(alpha);
    for (int i = 0; i < n; ++i) {
        borisStep(p, f, i * dt, dt);
        if (i % 20 == 0) {
            const double t = (i + 1) * dt;
            std::fprintf(o, "%.6f,%.6e,%.6e,%.6e\n", t / tb, p.x.z / b.length, magneticMoment(p, f(p.x, t).B) / mu0 - 1.0, zm / b.length * std::sin(2.0 * pi * t / tb));
        }
    }
    std::fclose(o);
    // fraction perdue en fonction du rapport de miroir
    o = open("bottle_loss.csv");
    std::fprintf(o, "R,perdue,theorie\n");
    for (double R : {1.5, 2.0, 3.0, 4.0, 6.0, 8.0}) {
        MagneticBottle bb = b;
        bb.R = R;
        const FieldFunction ft = bb.fieldFunction();
        const double dtt = 2.0 * pi / (bb.B0 * bb.R * 24.0), alphaC = bb.lossConeAngle();
        const int count = 200;
        int lost = 0;
        for (int k = 0; k < count; ++k) {
            const double ca = (k + 0.5) / count, sa = std::sqrt(1.0 - ca * ca);
            Particle q = unit({0, 0, 0}, {sa, 0.0, ca});
            const double tEnd = 4.0 * bb.bouncePeriod(1.0, std::max(alphaC, std::asin(sa)));
            const int steps = static_cast<int>(tEnd / dtt);
            bool out = false;
            for (int i = 0; i < steps && !out; ++i) {
                borisStep(q, ft, i * dtt, dtt);
                out = std::abs(q.x.z) > bb.length;
            }
            lost += out;
        }
        std::fprintf(o, "%.3f,%.6f,%.6f\n", R, static_cast<double>(lost) / count, 1.0 - bb.trappedFraction());
    }
    std::fclose(o);
    // profil de champ de la bouteille (lignes de flux) : B_z(z) pour trois rapports de miroir
    o = open("bottle_profil.csv");
    std::fprintf(o, "z_sur_L,R2,R4,R8\n");
    for (int i = -60; i <= 60; ++i) {
        const double z = i / 60.0 * 60.0;
        MagneticBottle b2 = b, b4 = b, b8 = b;
        b2.R = 2; b4.R = 4; b8.R = 8;
        std::fprintf(o, "%.4f,%.5f,%.5f,%.5f\n", z / 60.0, b2.Bz(z), b4.Bz(z), b8.Bz(z));
    }
    std::fclose(o);
}

// ------------------------------------------------------------------ chapitre 3 : Poisson
static void poisson() {
    const int n = 63;
    std::FILE* f = open("poisson_residu.csv");
    std::fprintf(f, "iteration,jacobi,gs,sor,mg\n");
    {
        std::vector<Poisson2D> p;
        for (int m = 0; m < 4; ++m) {
            p.emplace_back(n, 1.0);
            p.back().setCharges({{0.35, 0.5, 1e-9}, {0.65, 0.5, -1e-9}}, constants::epsilon0);
        }
        double r0[4];
        for (int m = 0; m < 4; ++m) r0[m] = p[m].residualNorm();
        for (int it = 0; it <= 4000; ++it) {
            if (it % 20 == 0) std::fprintf(f, "%d,%.6e,%.6e,%.6e,%.6e\n", it, p[0].residualNorm() / r0[0] + 1e-17, p[1].residualNorm() / r0[1] + 1e-17, p[2].residualNorm() / r0[2] + 1e-17, p[3].residualNorm() / r0[3] + 1e-17);
            p[0].iterate(PoissonMethod::Jacobi);
            p[1].iterate(PoissonMethod::GaussSeidel);
            p[2].iterate(PoissonMethod::SOR);
            if (it < 40) p[3].iterate(PoissonMethod::Multigrid);
        }
    }
    std::fclose(f);
    // cartes : dipôle et condensateur plan
    for (int c = 0; c < 2; ++c) {
        const int m = c == 0 ? 127 : 127;
        Poisson2D p(m, 1.0);
        if (c == 0) {
            p.setCharges({{0.35, 0.5, 1e-9}, {0.65, 0.5, -1e-9}}, constants::epsilon0);
        } else {
            std::vector<LineCharge> plates;
            for (int k = 0; k < 600; ++k) {
                const double x = 0.2 + 0.6 * (k + 0.5) / 600;
                plates.push_back({x, 0.54, 1e-9 * 0.6 / 600});
                plates.push_back({x, 0.46, -1e-9 * 0.6 / 600});
            }
            p.setCharges(plates, constants::epsilon0);
        }
        const double r0 = p.residualNorm();
        for (int k = 0; k < 60 && p.residualNorm() > 1e-13 * r0; ++k) p.iterate(PoissonMethod::Multigrid);
        f = open(c == 0 ? "poisson_dipole.csv" : "poisson_condensateur.csv");
        std::fprintf(f, "%d\n", m + 2);
        for (int j = 0; j < m + 2; ++j) {
            for (int i = 0; i < m + 2; ++i) std::fprintf(f, "%.6e%c", p.V(i, j), i == m + 1 ? '\n' : ',');
        }
        std::fclose(f);
    }
    // convergence en h de la solution fabriquée
    f = open("poisson_ordre.csv");
    std::fprintf(f, "n,erreur\n");
    for (int m : {7, 15, 31, 63, 127}) {
        Poisson2D p(m, 1.0);
        std::vector<double> src((m + 2) * (m + 2), 0.0);
        const double h = p.h();
        for (int j = 1; j <= m; ++j)
            for (int i = 1; i <= m; ++i) src[j * (m + 2) + i] = 2.0 * pi * pi * std::sin(pi * i * h) * std::sin(pi * j * h);
        p.setSource(src);
        const double r0 = p.residualNorm();
        for (int k = 0; k < 60 && p.residualNorm() > 1e-13 * r0; ++k) p.iterate(PoissonMethod::Multigrid);
        double err = 0.0;
        for (int j = 1; j <= m; ++j)
            for (int i = 1; i <= m; ++i) err = std::max(err, std::abs(p.V(i, j) - std::sin(pi * i * h) * std::sin(pi * j * h)));
        std::fprintf(f, "%d,%.6e\n", m, err);
    }
    std::fclose(f);
}

// ------------------------------------------------------------------ chapitre 4 : Coulomb
static void coulombData() {
    using namespace pl::constants;
    // Rutherford
    const double mAlpha = 6.6446573357e-27, mGold = 196.966569 * 1.66053906892e-27;
    const double q1 = 2.0 * e, q0 = 79.0 * e;
    const double v = std::sqrt(2.0 * 5.0e6 * e / mAlpha), mu = mAlpha * mGold / (mAlpha + mGold);
    const double kq = coulomb::kCoulomb * q0 * q1, aR = kq / (mu * v * v);
    std::FILE* f = open("rutherford.csv");
    std::fprintf(f, "b_sur_a,mesure,formule\n");
    for (double ba : {0.1, 0.2, 0.35, 0.5, 0.75, 1.0, 1.5, 2.0, 3.0, 5.0, 8.0, 12.0}) {
        const double b = ba * aR;
        const CoulombProblem p = CoulombProblem::scattering(q0, mGold, q1, mAlpha, v, b, 800.0 * (aR + b));
        State y = p.initialState();
        RK45 rk;
        rk.relTol = 1e-11;
        rk.absTol = 1e-30;
        const OdeFunction rhs = p.rhs();
        const double tEnd = 2.0 * 800.0 * (aR + b) / v * 1.05, hCap = (aR + b) / v / 20.0;
        double t = 0.0;
        while (t < tEnd) t += rk.step(rhs, t, y, std::min(tEnd - t, hCap));
        const Vec3 v0{v, 0, 0}, vf = p.relativeVelocity(y);
        const double th = std::acos(std::clamp(dot(v0, vf) / (v0.norm() * vf.norm()), -1.0, 1.0));
        std::fprintf(f, "%.4f,%.6f,%.6f\n", ba, th * 180 / pi, coulomb::rutherfordAngle(kq, mu, v, b) * 180 / pi);
    }
    std::fclose(f);
    // trajectoires de Rutherford (quatre paramètres d'impact), en unités de a
    f = open("rutherford_traj.csv");
    std::fprintf(f, "b_sur_a,x,y\n");
    for (double ba : {0.25, 0.5, 1.0, 2.0}) {
        const double b = ba * aR;
        const CoulombProblem p = CoulombProblem::scattering(q0, mGold, q1, mAlpha, v, b, 40.0 * (aR + b));
        State y = p.initialState();
        RK45 rk;
        rk.relTol = 1e-10;
        rk.absTol = 1e-30;
        const OdeFunction rhs = p.rhs();
        const double tEnd = 2.0 * 40.0 * (aR + b) / v, hCap = (aR + b) / v / 30.0;
        double t = 0.0;
        int k = 0;
        while (t < tEnd) {
            t += rk.step(rhs, t, y, std::min(tEnd - t, hCap));
            if (++k % 3 == 0) {
                const Vec3 r = p.relativeVector(y);
                if (std::abs(r.x) < 12 * aR && std::abs(r.y) < 12 * aR) std::fprintf(f, "%.3f,%.6f,%.6f\n", ba, r.x / aR, r.y / aR);
            }
        }
    }
    std::fclose(f);
    // orbite de Bohr : rayon et énergie sur 20 tours
    const double a0 = 5.29177210544e-11;
    const CoulombProblem p = CoulombProblem::circularPair(e, m_p, -e, m_e, a0);
    const double muB = m_p * m_e / (m_p + m_e), T = 2.0 * pi * std::sqrt(muB * a0 * a0 * a0 / (p.k * e * e));
    State y = p.initialState();
    VelocityVerlet vv;
    const OdeFunction rhs = p.rhs();
    const int per = 400;
    const double dt = T / per, E0 = p.energy(y);
    f = open("bohr.csv");
    std::fprintf(f, "tours,rayon,derive_energie\n");
    double t = 0.0;
    for (int i = 0; i <= 20 * per; ++i) {
        if (i % 10 == 0) std::fprintf(f, "%.5f,%.9f,%.4e\n", t / T, p.relativeVector(y).norm() / a0, std::abs(p.energy(y) / E0 - 1.0) + 1e-17);
        t += vv.step(rhs, t, y, dt);
    }
    std::fclose(f);
    // plasma : énergie conservée (dt différents)
    f = open("plasma_energie.csv");
    std::fprintf(f, "dt,ecart_max\n");
    for (double h : {2e-3, 1e-3, 5e-4, 2.5e-4}) {
        const CoulombProblem pl = CoulombProblem::plasma(100, 3, 0.4, 0.05);
        State ys = pl.initialState();
        VelocityVerlet v2;
        const OdeFunction r2 = pl.rhs();
        const double e0 = pl.energy(ys);
        double worst = 0.0, tt = 0.0;
        const int steps = static_cast<int>(2.0 / h);
        for (int i = 0; i < steps; ++i) {
            tt += v2.step(r2, tt, ys, h);
            worst = std::max(worst, std::abs(pl.energy(ys) - e0) / std::abs(e0));
        }
        std::fprintf(f, "%.3e,%.6e\n", h, worst);
    }
    std::fclose(f);
}

// ------------------------------------------------------------------ chapitre 5 : Biot-Savart
static void biotData() {
    using namespace biot;
    // champ sur l'axe pour une paire de boucles, écart d/R
    std::FILE* f = open("helmholtz_axe.csv");
    std::fprintf(f, "z_sur_R,d06,d08,d10,d12,d15\n");
    const double R = 1.0;
    for (int i = -150; i <= 150; ++i) {
        const double z = i / 100.0;
        std::fprintf(f, "%.3f", z);
        double ref = 0.0;
        for (double d : {0.6, 0.8, 1.0, 1.2, 1.5}) {
            const double bz = loopAxisField(R, 1.0, z - 0.5 * d) + loopAxisField(R, 1.0, z + 0.5 * d);
            if (d == 1.0 && i == 0) ref = bz;
            std::fprintf(f, ",%.6e", bz);
        }
        (void)ref;
        std::fprintf(f, "\n");
    }
    std::fclose(f);
    // convergence des polygones
    f = open("biot_polygone.csv");
    std::fprintf(f, "M,sur_la_boucle,decale\n");
    double exRho, exZ;
    loopFieldExact(0.1, 1.0, 0.06, 0.05, exRho, exZ);
    for (int M : {8, 16, 32, 64, 128, 256}) {
        double err[2];
        for (int pass = 0; pass < 2; ++pass) {
            const Vec3 B = fieldOfCircuit({circlePolygon(0.0, 0.1, M, pass == 1), 1.0}, {0.06, 0.0, 0.05});
            err[pass] = std::hypot(B.x - exRho, B.z - exZ) / std::hypot(exRho, exZ);
        }
        std::fprintf(f, "%d,%.6e,%.6e\n", M, err[0] + 1e-17, err[1] + 1e-17);
    }
    std::fclose(f);
    // lignes de champ de Helmholtz et de la paire de courants opposés (plan contenant l'axe) : RK4 sur la direction du champ exact
    for (int c = 0; c < 2; ++c) {
        const double d = c == 0 ? 1.0 : std::sqrt(3.0), sgn = c == 0 ? 1.0 : -1.0;
        const auto field = [&](double x, double z, double& bx, double& bz) {
            bx = bz = 0.0;
            for (int k = 0; k < 2; ++k) {
                double br, bzz;
                const double cur = k == 0 ? 1.0 : sgn;
                loopFieldExact(1.0, cur, std::abs(x), z - (k == 0 ? -0.5 * d : 0.5 * d), br, bzz);
                bx += x < 0 ? -br : br;
                bz += bzz;
            }
        };
        f = open(c == 0 ? "lignes_helmholtz.csv" : "lignes_maxwell.csv");
        std::fprintf(f, "ligne,x,z\n");
        int id = 0;
        std::vector<std::pair<double, double>> seeds;
        if (c == 0) { for (double x0 : {0.0, 0.2, 0.45, 0.7, 1.35, 1.7, 2.1}) seeds.push_back({x0, 0.0}); }
        else { for (double x0 : {0.0, 0.1, 0.3, 0.6, 1.1, 1.5, 2.0}) { seeds.push_back({x0, 0.3}); seeds.push_back({x0, 1.1}); } }
        for (const auto& sd : seeds) {
            for (int dir = -1; dir <= 1; dir += 2) {
                double x = sd.first, z = sd.second;
                const double h = 0.03;
                for (int s = 0; s < 4000; ++s) {
                    const auto dirAt = [&](double px, double pz, double& ux, double& uz) {
                        double bx, bz;
                        field(px, pz, bx, bz);
                        const double b = std::hypot(bx, bz);
                        ux = b > 0 ? dir * bx / b : 0.0;
                        uz = b > 0 ? dir * bz / b : 0.0;
                    };
                    double k1x, k1z, k2x, k2z, k3x, k3z, k4x, k4z;
                    dirAt(x, z, k1x, k1z);
                    dirAt(x + 0.5 * h * k1x, z + 0.5 * h * k1z, k2x, k2z);
                    dirAt(x + 0.5 * h * k2x, z + 0.5 * h * k2z, k3x, k3z);
                    dirAt(x + h * k3x, z + h * k3z, k4x, k4z);
                    x += h / 6.0 * (k1x + 2 * k2x + 2 * k3x + k4x);
                    z += h / 6.0 * (k1z + 2 * k2z + 2 * k3z + k4z);
                    bool near = false;
                    for (int k = 0; k < 2; ++k) if (std::hypot(std::abs(x) - 1.0, z - (k == 0 ? -0.5 * d : 0.5 * d)) < 0.06) near = true;
                    if (near || std::abs(z) > 2.6 || std::abs(x) > 2.2) break;
                    std::fprintf(f, "%d,%.5f,%.5f\n", id, x, z);
                }
                ++id;
            }
        }
        std::fclose(f);
    }
    // solénoïde : B_z(z) sur l'axe pour 3 longueurs (40 spires)
    f = open("solenoide_axe.csv");
    std::fprintf(f, "z_sur_R,L4,L10,L30\n");
    for (int i = -250; i <= 250; ++i) {
        const double z = i / 10.0;
        std::fprintf(f, "%.2f", z);
        for (double L : {4.0, 10.0, 30.0}) {
            double s = 0.0;
            const int K = 200;
            for (int k = 0; k < K; ++k) s += loopAxisField(1.0, L / K, z - (-0.5 * L + (k + 0.5) * L / K));   // n I = 1 : chaque spire porte L / K
            std::fprintf(f, ",%.6e", s);
        }
        std::fprintf(f, "\n");
    }
    std::fclose(f);
}

// ------------------------------------------------------------------ chapitre 6 : FDTD
static void fdtdData() {
    const double dx = 1e-3;
    // Fresnel : traces aux sondes A et B
    {
        fd::Yee1D y(1500, dx, 0.5);
        y.setPml(20, 20, 3, 1e-6);
        y.setRelativePermittivity(900, 1380, 4.0);
        std::FILE* f = open("fdtd_fresnel.csv");
        std::fprintf(f, "t,A,B\n");
        for (int s = 0; s < 3600; ++s) {
            const double tc = fd::lightSpeed() * y.time() / dx;
            y.addToE(300, std::exp(-((tc - 160.0) / 40.0) * ((tc - 160.0) / 40.0)));
            y.step();
            if (s % 4 == 0) std::fprintf(f, "%.3f,%.6e,%.6e\n", fd::lightSpeed() * y.time() / dx, y.ez[600], y.ez[1000]);
        }
        std::fclose(f);
        // profil de E à trois instants
        f = open("fdtd_profil.csv");
        std::fprintf(f, "x_mm,t1,t2,t3\n");
        fd::Yee1D z(1500, dx, 0.5);
        z.setPml(20, 20, 3, 1e-6);
        z.setRelativePermittivity(900, 1380, 4.0);
        std::vector<std::vector<double>> snaps;
        for (int s = 0; s <= 3000; ++s) {
            const double tc = fd::lightSpeed() * z.time() / dx;
            z.addToE(300, std::exp(-((tc - 160.0) / 40.0) * ((tc - 160.0) / 40.0)));
            z.step();
            if (s == 1000 || s == 1800 || s == 2600) snaps.push_back(z.ez);
        }
        for (int i = 0; i <= 1500; i += 2) std::fprintf(f, "%d,%.6e,%.6e,%.6e\n", i, snaps[0][i], snaps[1][i], snaps[2][i]);
        std::fclose(f);
    }
    // PML 1D : réflexion mesurée contre cible, pour plusieurs épaisseurs
    std::FILE* f = open("fdtd_pml.csv");
    std::fprintf(f, "cellules,cible,mesure\n");
    for (int cells : {6, 10, 16}) {
        for (double r0 : {1e-2, 1e-3, 1e-4, 1e-5}) {
            fd::Yee1D y(400, dx, 0.5);
            y.setPml(cells, cells, 3, r0);
            double inc = 0.0, back = 0.0;
            for (int s = 0; s < 2200; ++s) {
                const double tc = fd::lightSpeed() * y.time() / dx;
                y.addToE(100, std::exp(-((tc - 60.0) / 12.0) * ((tc - 60.0) / 12.0)));
                y.step();
                const double t = fd::lightSpeed() * y.time() / dx;
                if (t < 220.0) inc = std::max(inc, std::abs(y.ez[200]));
                if (t > 420.0 && t < 560.0) back = std::max(back, std::abs(y.ez[200]));
            }
            std::fprintf(f, "%d,%.3e,%.6e\n", cells, r0, back / inc);
        }
    }
    std::fclose(f);
    // 2D : instantané du champ avec PML et avec murs (même instant)
    for (int pml = 0; pml < 2; ++pml) {
        const double lambda = 0.03, d2 = lambda / 20.0;
        const int n = 160;
        fd::Yee2D y(n, n, d2, 0.95);
        if (pml) y.setPml(12, 3, 1e-6);
        for (int s = 0; s < 200; ++s) {
            const double u = (s - 25.0) / 5.0;
            y.addToEz(n / 2, n / 2, -2.0 * u * std::exp(-u * u));   // dérivée d'une gaussienne : pas de composante continue
            y.step();
        }
        f = open(pml ? "fdtd_2d_pml.csv" : "fdtd_2d_murs.csv");
        std::fprintf(f, "%d\n", n);
        for (int j = 0; j < n; ++j)
            for (int i = 0; i < n; ++i) std::fprintf(f, "%.5e%c", y.ez(i, j), i == n - 1 ? '\n' : ',');
        std::fclose(f);
    }
    // énergie 2D au cours du temps, murs contre PML
    f = open("fdtd_2d_energie.csv");
    std::fprintf(f, "pas,murs,pml\n");
    {
        const double lambda = 0.03, d2 = lambda / 20.0;
        const int n = 160;
        fd::Yee2D a(n, n, d2, 0.95), b(n, n, d2, 0.95);
        b.setPml(12, 3, 1e-6);
        double wref[2] = {0, 0};
        for (int s = 0; s < 900; ++s) {
            const double g = std::exp(-((s - 60.0) / 18.0) * ((s - 60.0) / 18.0));
            a.addToEz(n / 2, n / 2, g);
            b.addToEz(n / 2, n / 2, g);
            a.step();
            b.step();
            if (s == 140) { wref[0] = a.energy(); wref[1] = b.energy(); }
            if (s % 10 == 0 && s >= 140) std::fprintf(f, "%d,%.6e,%.6e\n", s, a.energy() / wref[0] + 1e-12, b.energy() / wref[1] + 1e-12);
        }
    }
    std::fclose(f);
}

// ------------------------------------------------------------------ chapitre 7 : RLC
static void rlcData() {
    SeriesRlc c;
    std::FILE* f = open("rlc_resonance.csv");
    std::fprintf(f, "w_sur_w0,Q1,Q3,Q10,Q30,ph1,ph3,ph10,ph30\n");
    const double w0 = c.omega0();
    const double Rs[4] = {std::sqrt(c.inductance / c.capacitance) / 1.0, std::sqrt(c.inductance / c.capacitance) / 3.0, std::sqrt(c.inductance / c.capacitance) / 10.0, std::sqrt(c.inductance / c.capacitance) / 30.0};
    for (int i = 0; i <= 600; ++i) {
        const double r = 0.4 + 1.2 * i / 600.0;
        std::fprintf(f, "%.5f", r);
        double ph[4];
        for (int k = 0; k < 4; ++k) {
            SeriesRlc cc = c;
            cc.resistance = Rs[k];
            std::fprintf(f, ",%.6e", cc.currentAmplitude(r * w0, 1.0) * cc.resistance);
            ph[k] = cc.phase(r * w0) * 180.0 / pi;
        }
        std::fprintf(f, ",%.5f,%.5f,%.5f,%.5f\n", ph[0], ph[1], ph[2], ph[3]);
    }
    std::fclose(f);
    // décroissance libre : Q = 10, trois régimes
    f = open("rlc_libre.csv");
    std::fprintf(f, "periodes,q_Q10,env,q_crit,q_sur,energie\n");
    SeriesRlc q10 = c;
    q10.resistance = std::sqrt(c.inductance / c.capacitance) / 10.0;
    SeriesRlc crit = c;
    crit.resistance = 2.0 * std::sqrt(c.inductance / c.capacitance);
    SeriesRlc over = c;
    over.resistance = 6.0 * std::sqrt(c.inductance / c.capacitance);
    const OdeFunction dummy;
    (void)dummy;
    const OscillatorProblem a = q10.toOscillator(0, 0, 1.0, 0), b = crit.toOscillator(0, 0, 1.0, 0), d = over.toOscillator(0, 0, 1.0, 0);
    const double T0 = 2.0 * pi / w0;
    for (int i = 0; i <= 600; ++i) {
        const double t = i / 600.0 * 8.0 * T0, tp = t / T0;
        double qa, ia, qb, ib, qd, id;
        a.exact(t, qa, ia);
        b.exact(t, qb, ib);
        d.exact(t, qd, id);
        std::fprintf(f, "%.5f,%.6e,%.6e,%.6e,%.6e,%.6e\n", tp, qa, std::exp(-q10.gamma() * t), qb, qd, q10.storedEnergy(qa, ia) / q10.storedEnergy(1.0, 0.0));
    }
    std::fclose(f);
    // bande passante : largeur / w0 en fonction de 1/Q
    f = open("rlc_bande.csv");
    std::fprintf(f, "Q,largeur_sur_w0,un_sur_Q\n");
    for (double Q : {0.7, 1.0, 2.0, 5.0, 10.0, 30.0, 100.0}) {
        SeriesRlc cc = c;
        cc.resistance = std::sqrt(c.inductance / c.capacitance) / Q;
        double lo, hi;
        cc.halfPower(lo, hi);
        std::fprintf(f, "%.2f,%.6f,%.6f\n", Q, (hi - lo) / w0, 1.0 / Q);
    }
    std::fclose(f);
}

// ------------------------------------------------------------------ chapitre 8 : dipôle
static void dipoleData() {
    const int nr = 110, nz = 181, pml = 14;
    const double d = 1e-3, p0 = 1e-12;
    auto run = [&](double lambdaCells, bool snapshot, std::vector<double>* pattern, std::vector<double>* eqTrace, double* powerOut) {
        fd::Yee2DAxi y(nr, nz, d, 0.95);
        y.setPml(pml, 3, 1e-6);
        const double c = fd::lightSpeed(), omega = 2.0 * pi * c / (lambdaCells * d), T = 2.0 * pi / omega, ramp = 4.0 * T;
        const int j0 = y.dipoleIndex(), nWarm = static_cast<int>(8.0 * T / y.dt()), nMeas = static_cast<int>(4.0 * T / y.dt());
        double sum = 0.0;
        std::vector<double> sums(6, 0.0);
        for (int n = 0; n < nWarm + nMeas; ++n) {
            const double t = (n + 0.5) * y.dt();
            const double r = t < ramp ? std::pow(std::sin(0.5 * pi * t / ramp), 2) : 1.0;
            const double rd = t < ramp ? std::sin(pi * t / ramp) * 0.5 * pi / ramp : 0.0;
            y.setDipoleCurrent(p0 * (rd * std::cos(omega * t) - r * omega * std::sin(omega * t)));
            y.step();
            if (n >= nWarm) {
                sum += y.cylinderFlux(60, j0 - 59, j0 + 60);
                if (pattern)
                    for (int k = 0; k < 6; ++k) {
                        const double th = (k + 1) * 15.0 * pi / 180.0, rr = 60 * d;
                        sums[k] += y.radialFluxDensity(rr * std::sin(th), rr * std::cos(th));
                    }
                if (eqTrace) eqTrace->push_back(y.ez(48, j0));
            }
        }
        if (powerOut) *powerOut = sum / nMeas;
        if (pattern) for (int k = 0; k < 6; ++k) pattern->push_back(sums[k] / nMeas);
        if (snapshot) {
            std::FILE* f = open("dipole_instantane.csv");
            std::fprintf(f, "%d,%d\n", nr + 1, nz);
            for (int j = 0; j < nz; ++j)
                for (int i = 0; i <= nr; ++i) std::fprintf(f, "%.5e%c", y.ez(i, j), i == nr ? '\n' : ',');
            std::fclose(f);
        }
        return omega;
    };
    std::vector<double> pat, trace;
    double pw = 0.0;
    run(24.0, true, &pat, &trace, &pw);
    std::FILE* f = open("dipole_diagramme.csv");
    std::fprintf(f, "theta,mesure,sin2\n");
    for (int k = 0; k < 6; ++k) std::fprintf(f, "%d,%.6f,%.6f\n", (k + 1) * 15, pat[k] / pat[5], std::pow(std::sin((k + 1) * 15.0 * pi / 180.0), 2));
    std::fclose(f);
    f = open("dipole_puissance.csv");
    std::fprintf(f, "lambda,omega,mesure,theorie\n");
    for (double lc : {48.0, 40.0, 32.0, 26.0, 21.0, 17.0, 14.0}) {
        double p = 0.0;
        const double w = run(lc, false, nullptr, nullptr, &p);
        std::fprintf(f, "%.1f,%.6e,%.6e,%.6e\n", lc, w, p, fd::dipoleRadiatedPower(p0, w));
    }
    std::fclose(f);
    // champ à l'équateur : trois dernières périodes simulées, contre l'exact
    {
        const double omega = 2.0 * pi * fd::lightSpeed() / (24.0 * d);
        fd::Yee2DAxi y(nr, nz, d, 0.95);
        const double dtt = y.dt(), T = 2.0 * pi / omega;
        const int nWarm = static_cast<int>(8.0 * T / dtt);
        f = open("dipole_equateur.csv");
        std::fprintf(f, "t_sur_T,simule,exact\n");
        const size_t first = trace.size() - static_cast<size_t>(2.0 * T / dtt);
        for (size_t k = first; k < trace.size(); k += 2) {
            const double t = (nWarm + static_cast<double>(k) + 1.0) * dtt;
            std::fprintf(f, "%.5f,%.6e,%.6e\n", t / T, trace[k], fd::dipoleEquatorialEz(p0, omega, 48 * d, t));
        }
        std::fclose(f);
    }
}

int main(int argc, char** argv) {
    if (argc > 1) g_dir = argv[1];
    std::printf("boris...\n"); boris();
    std::printf("bouteille...\n"); bottle();
    std::printf("poisson...\n"); poisson();
    std::printf("coulomb...\n"); coulombData();
    std::printf("biot...\n"); biotData();
    std::printf("fdtd...\n"); fdtdData();
    std::printf("rlc...\n"); rlcData();
    std::printf("dipole...\n"); dipoleData();
    std::printf("terminé\n");
    return 0;
}
