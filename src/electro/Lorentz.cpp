#include "physicslab/electro/Lorentz.hpp"

#include <cmath>

#include "physicslab/core/Constants.hpp"

namespace pl::electro {

double cyclotronPeriod(double charge, double mass, double B) {
    return 2.0 * constants::pi * mass / (std::abs(charge) * B);
}

double gyroRadius(double charge, double mass, double B, double vPerp) {
    return mass * vPerp / (std::abs(charge) * B);
}

Vec3 driftVelocity(const Vec3& E, const Vec3& B) { return cross(E, B) / B.norm2(); }

double borisOmega(double wc, double dt) { return 2.0 * std::atan(0.5 * wc * dt) / dt; }

void exactUniform(const Particle& p0, const Vec3& E, const Vec3& B, double t, Vec3& x, Vec3& v) {
    const double qm = p0.charge / p0.mass;
    const double Bn = B.norm();
    if (Bn < 1e-300) {  // pas de champ magnétique : mouvement uniformément accéléré
        const Vec3 a = qm * E;
        x = p0.x + p0.v * t + a * (0.5 * t * t);
        v = p0.v + a * t;
        return;
    }
    const Vec3 b = B / Bn;
    const double wc = qm * Bn;
    const Vec3 vd = cross(E, B) / B.norm2();
    const double Epar = dot(E, b);
    const double vpar0 = dot(p0.v, b);
    const Vec3 w0 = p0.v - vpar0 * b - vd;  // vitesse perpendiculaire dans le repère de dérive
    const double c = std::cos(wc * t), s = std::sin(wc * t);
    // dv/dt = wc v x b = -wc b x v : rotation d'angle -wc t autour de b.
    const Vec3 bxw0 = cross(b, w0);
    const Vec3 w = w0 * c - bxw0 * s;
    v = vd + w + b * (vpar0 + qm * Epar * t);
    const Vec3 xPerp0 = p0.x - dot(p0.x, b) * b;
    const double xPar0 = dot(p0.x, b);
    const Vec3 xPerp = xPerp0 + vd * t + w0 * (s / wc) - bxw0 * ((1.0 - c) / wc);
    const double xPar = xPar0 + vpar0 * t + 0.5 * qm * Epar * t * t;
    x = xPerp + b * xPar;
}

void borisStep(Particle& p, const FieldFunction& fields, double t, double dt) {
    p.x += p.v * (0.5 * dt);
    const Fields f = fields(p.x, t + 0.5 * dt);
    const double h = 0.5 * dt * p.charge / p.mass;
    const Vec3 vMinus = p.v + h * f.E;
    const Vec3 tv = h * f.B;
    const Vec3 sv = tv * (2.0 / (1.0 + tv.norm2()));
    const Vec3 vPrime = vMinus + cross(vMinus, tv);
    const Vec3 vPlus = vMinus + cross(vPrime, sv);
    p.v = vPlus + h * f.E;
    p.x += p.v * (0.5 * dt);
}

OdeFunction lorentzRhs(double charge, double mass, const FieldFunction& fields) {
    const double qm = charge / mass;
    return [qm, fields](double t, const State& y, State& dydt) {
        const Vec3 x{y[0], y[1], y[2]}, v{y[3], y[4], y[5]};
        const Fields f = fields(x, t);
        const Vec3 a = qm * (f.E + cross(v, f.B));
        dydt[0] = v.x; dydt[1] = v.y; dydt[2] = v.z;
        dydt[3] = a.x; dydt[4] = a.y; dydt[5] = a.z;
    };
}

State toState(const Particle& p) { return {p.x.x, p.x.y, p.x.z, p.v.x, p.v.y, p.v.z}; }

void fromState(const State& y, Particle& p) {
    p.x = {y[0], y[1], y[2]};
    p.v = {y[3], y[4], y[5]};
}

namespace {
UniformRunResult compare(const Particle& p0, const Particle& p, const Vec3& E, const Vec3& B, double tEnd) {
    Vec3 xe, ve;
    exactUniform(p0, E, B, tEnd, xe, ve);
    UniformRunResult r;
    r.positionError = (p.x - xe).norm();
    r.speedError = (p.v - ve).norm() / p0.v.norm();
    r.energyDrift = (0.5 * p0.mass * (p.v.norm2() - ve.norm2())) / kineticEnergy(p0);
    return r;
}
}  // namespace

UniformRunResult runBoris(const Particle& p0, const Vec3& E, const Vec3& B, double tEnd, int steps) {
    Particle p = p0;
    const FieldFunction f = uniformFields(E, B);
    const double dt = tEnd / steps;
    for (int i = 0; i < steps; ++i) borisStep(p, f, i * dt, dt);
    return compare(p0, p, E, B, tEnd);
}

UniformRunResult runSolver(Solver& solver, const Particle& p0, const Vec3& E, const Vec3& B, double tEnd, int steps) {
    const OdeFunction f = lorentzRhs(p0.charge, p0.mass, uniformFields(E, B));
    State y = toState(p0);
    const double dt = tEnd / steps;
    double t = 0.0;
    for (int i = 0; i < steps; ++i) t += solver.step(f, t, y, dt);
    Particle p = p0;
    fromState(y, p);
    return compare(p0, p, E, B, tEnd);
}

}  // namespace pl::electro
