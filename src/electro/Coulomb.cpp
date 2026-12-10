#include "physicslab/electro/Coulomb.hpp"

#include <cmath>

namespace pl::electro {

namespace coulomb {

void fields(const double* pos, const double* q, int n, double k, double eps, double* E) {
    const double eps2 = eps * eps;
    for (int i = 0; i < 3 * n; ++i) E[i] = 0.0;
    // paires i < j : chaque terme sert aux deux particules (E_i += k q_j d / r^3, E_j -= k q_i d / r^3, d = r_i - r_j)
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) {
            const double dx = pos[3 * i] - pos[3 * j], dy = pos[3 * i + 1] - pos[3 * j + 1], dz = pos[3 * i + 2] - pos[3 * j + 2];
            const double r2 = dx * dx + dy * dy + dz * dz + eps2;
            if (r2 <= 0.0) continue;
            const double inv3 = k / (r2 * std::sqrt(r2));
            const double ci = q[j] * inv3, cj = q[i] * inv3;
            E[3 * i] += ci * dx; E[3 * i + 1] += ci * dy; E[3 * i + 2] += ci * dz;
            E[3 * j] -= cj * dx; E[3 * j + 1] -= cj * dy; E[3 * j + 2] -= cj * dz;
        }
}

double potentialEnergy(const double* pos, const double* q, int n, double k, double eps) {
    const double eps2 = eps * eps;
    double u = 0.0;
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) {
            const double dx = pos[3 * i] - pos[3 * j], dy = pos[3 * i + 1] - pos[3 * j + 1], dz = pos[3 * i + 2] - pos[3 * j + 2];
            const double r2 = dx * dx + dy * dy + dz * dz + eps2;
            if (r2 > 0.0) u += q[i] * q[j] / std::sqrt(r2);
        }
    return k * u;
}

double rutherfordAngle(double kq1q2, double mu, double v, double b) { return 2.0 * std::atan(kq1q2 / (mu * v * v * b)); }

}  // namespace coulomb

State CoulombProblem::initialState() const {
    State y(6 * count());
    for (int i = 0; i < count(); ++i) {
        y[3 * i] = position[i].x; y[3 * i + 1] = position[i].y; y[3 * i + 2] = position[i].z;
        y[3 * count() + 3 * i] = velocity[i].x; y[3 * count() + 3 * i + 1] = velocity[i].y; y[3 * count() + 3 * i + 2] = velocity[i].z;
    }
    return y;
}

OdeFunction CoulombProblem::rhs() const {
    const CoulombProblem p = *this;
    return [p](double, const State& y, State& dydt) {
        const int n = p.count();
        std::vector<double> E(3 * n);
        coulomb::fields(y.data(), p.charge.data(), n, p.k, p.softening, E.data());
        for (int i = 0; i < 3 * n; ++i) dydt[i] = y[3 * n + i];
        for (int i = 0; i < n; ++i) {
            const double qm = p.charge[i] / p.mass[i];
            for (int c = 0; c < 3; ++c) dydt[3 * n + 3 * i + c] = qm * E[3 * i + c];
        }
    };
}

double CoulombProblem::kineticEnergy(const State& y) const {
    const int n = count();
    double t = 0.0;
    for (int i = 0; i < n; ++i) {
        const double vx = y[3 * n + 3 * i], vy = y[3 * n + 3 * i + 1], vz = y[3 * n + 3 * i + 2];
        t += 0.5 * mass[i] * (vx * vx + vy * vy + vz * vz);
    }
    return t;
}

double CoulombProblem::potentialEnergy(const State& y) const { return coulomb::potentialEnergy(y.data(), charge.data(), count(), k, softening); }

Vec3 CoulombProblem::momentum(const State& y) const {
    const int n = count();
    Vec3 p{};
    for (int i = 0; i < n; ++i) p += mass[i] * Vec3{y[3 * n + 3 * i], y[3 * n + 3 * i + 1], y[3 * n + 3 * i + 2]};
    return p;
}

Vec3 CoulombProblem::angularMomentum(const State& y) const {
    const int n = count();
    Vec3 l{};
    for (int i = 0; i < n; ++i)
        l += mass[i] * cross(Vec3{y[3 * i], y[3 * i + 1], y[3 * i + 2]}, Vec3{y[3 * n + 3 * i], y[3 * n + 3 * i + 1], y[3 * n + 3 * i + 2]});
    return l;
}

Vec3 CoulombProblem::relativeVector(const State& y) const { return Vec3{y[3], y[4], y[5]} - Vec3{y[0], y[1], y[2]}; }
Vec3 CoulombProblem::relativeVelocity(const State& y) const {
    const int n = count();
    return Vec3{y[3 * n + 3], y[3 * n + 4], y[3 * n + 5]} - Vec3{y[3 * n], y[3 * n + 1], y[3 * n + 2]};
}

CoulombProblem CoulombProblem::circularPair(double q0, double m0, double q1, double m1, double a) {
    CoulombProblem p;
    const double M = m0 + m1, mu = m0 * m1 / M;
    const double vrel = std::sqrt(p.k * std::abs(q0 * q1) / (mu * a));
    p.mass = {m0, m1};
    p.charge = {q0, q1};
    p.position = {{-m1 / M * a, 0, 0}, {m0 / M * a, 0, 0}};
    p.velocity = {{0, -m1 / M * vrel, 0}, {0, m0 / M * vrel, 0}};
    return p;
}

CoulombProblem CoulombProblem::scattering(double q0, double m0, double q1, double m1, double speed, double b, double startDistance) {
    CoulombProblem p;
    p.mass = {m0, m1};
    p.charge = {q0, q1};
    p.position = {{0, 0, 0}, {-startDistance, b, 0}};
    p.velocity = {{0, 0, 0}, {speed, 0, 0}};
    return p;
}

CoulombProblem CoulombProblem::plasma(int n, unsigned long long seed, double speed, double softening) {
    CoulombProblem p;
    p.k = 1.0;
    p.softening = softening;
    p.mass.assign(n, 1.0);
    p.charge.resize(n);
    p.position.resize(n);
    p.velocity.resize(n);
    unsigned long long s = seed * 2654435761ULL + 88172645463325252ULL;
    const auto next = [&s]() {  // uniforme dans [0, 1[
        s ^= s << 13; s ^= s >> 7; s ^= s << 17;
        return static_cast<double>(s >> 11) / 9007199254740992.0;
    };
    Vec3 mean{};
    for (int i = 0; i < n; ++i) {
        p.charge[i] = (i % 2 == 0) ? 1.0 : -1.0;
        // point uniforme dans la boule unité (rejet)
        Vec3 x;
        do { x = {2 * next() - 1, 2 * next() - 1, 2 * next() - 1}; } while (x.norm2() > 1.0);
        p.position[i] = x;
        // gaussienne par somme de 12 uniformes (écart-type 1)
        auto gauss = [&]() { double g = -6.0; for (int k = 0; k < 12; ++k) g += next(); return g; };
        p.velocity[i] = speed * Vec3{gauss(), gauss(), gauss()};
        mean += p.velocity[i];
    }
    mean /= n;
    for (Vec3& v : p.velocity) v -= mean;
    return p;
}

}  // namespace pl::electro
