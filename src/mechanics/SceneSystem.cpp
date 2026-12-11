#include "physicslab/mechanics/SceneSystem.hpp"

#include "physicslab/electro/Coulomb.hpp"
#include "physicslab/mechanics/NBody.hpp"

namespace pl {

SceneSystem::SceneSystem(const Scene& s) : gravity_(s.gravity), coulomb_(s.coulomb), G_(s.G), k_(s.k), softening_(s.softening) {
    for (const SceneParticle& p : s.particles) {
        mass_.push_back(p.mass);
        charge_.push_back(p.charge);
        for (int c = 0; c < 3; ++c) { x0_.push_back(p.position[c]); }
        for (int c = 0; c < 3; ++c) { v0_.push_back(p.velocity[c]); }
    }
}

State SceneSystem::initialState() const {
    State y(x0_);
    y.insert(y.end(), v0_.begin(), v0_.end());
    return y;
}

OdeFunction SceneSystem::rhs() const {
    const SceneSystem sys = *this;
    return [sys](double, const State& y, State& dydt) {
        const int n = sys.count();
        std::vector<double> a(3 * n, 0.0), e(3 * n, 0.0);
        if (sys.gravity_) nbody::accelerations(y.data(), sys.mass_.data(), n, sys.G_, sys.softening_, a.data());
        if (sys.coulomb_) electro::coulomb::fields(y.data(), sys.charge_.data(), n, sys.k_, sys.softening_, e.data());
        for (int i = 0; i < 3 * n; ++i) dydt[i] = y[3 * n + i];
        for (int i = 0; i < n; ++i) {
            const double qm = sys.charge_[i] / sys.mass_[i];
            for (int c = 0; c < 3; ++c) dydt[3 * n + 3 * i + c] = a[3 * i + c] + (sys.coulomb_ ? qm * e[3 * i + c] : 0.0);
        }
    };
}

double SceneSystem::kineticEnergy(const State& y) const {
    const int n = count();
    double t = 0.0;
    for (int i = 0; i < n; ++i) {
        const double* v = &y[3 * n + 3 * i];
        t += 0.5 * mass_[i] * (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    }
    return t;
}

double SceneSystem::potentialEnergy(const State& y) const {
    const int n = count();
    double u = 0.0;
    if (gravity_) u += nbody::potentialEnergy(y.data(), mass_.data(), n, G_, softening_);
    if (coulomb_) u += electro::coulomb::potentialEnergy(y.data(), charge_.data(), n, k_, softening_);
    return u;
}

Vec3 SceneSystem::momentum(const State& y) const {
    const int n = count();
    Vec3 p{0, 0, 0};
    for (int i = 0; i < n; ++i) {
        p.x += mass_[i] * y[3 * n + 3 * i];
        p.y += mass_[i] * y[3 * n + 3 * i + 1];
        p.z += mass_[i] * y[3 * n + 3 * i + 2];
    }
    return p;
}

Vec3 SceneSystem::angularMomentum(const State& y) const {
    const int n = count();
    Vec3 l{0, 0, 0};
    for (int i = 0; i < n; ++i) {
        const double* r = &y[3 * i];
        const double* v = &y[3 * n + 3 * i];
        l.x += mass_[i] * (r[1] * v[2] - r[2] * v[1]);
        l.y += mass_[i] * (r[2] * v[0] - r[0] * v[2]);
        l.z += mass_[i] * (r[0] * v[1] - r[1] * v[0]);
    }
    return l;
}

}  // namespace pl
