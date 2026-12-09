#include "physicslab/waves/Acoustics.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>

#include "physicslab/waves/Wave.hpp"

namespace pl::waves::acoustics {
namespace {

constexpr double kPi = 3.14159265358979323846;

double spongeAt(int distance, int layer, double sigmaMax) {
    if (distance >= layer) return 0.0;
    return sigmaMax * static_cast<double>(layer - distance) / static_cast<double>(layer);  // profil linéaire (le meilleur mesuré en O0)
}

// k h = 2 asin(sin(w dt / 2) / C) : nombre d'onde de la grille le long d'un axe ; NaN au-delà de la coupure.
double gridWavenumber(double omega, double dt, double h, double cfl) { return 2.0 * std::asin(std::sin(0.5 * omega * dt) / cfl) / h; }

}  // namespace

double endCorrectionUnflanged(double ka) {
    constexpr double q1 = -0.31706, q2 = 1.0914, q3 = 0.28302, q4 = 0.33439, j11 = 3.831705970;
    ka = std::clamp(ka, 0.0, j11);
    const double rational = kEndCorrectionUnflanged0 * (1.0 + q1 * ka * ka / (1.0 + q2 * ka + q3 * ka * ka));
    return rational + q4 * (std::sqrt(1.0 - ka / j11) - 1.0 + ka / (2.0 * j11));
}

// ---------------------------------------------------------------- solveur axisymétrique ------

AxisymmetricWave::AxisymmetricWave(const AxiParams& params) : p_(params) {
    assert(p_.cellsZ >= 2 && p_.cellsR >= 2 && p_.h > 0.0 && p_.speed > 0.0 && p_.cfl > 0.0);
    const int nz = p_.cellsZ, nr = p_.cellsR;
    const std::size_t count = static_cast<std::size_t>(nz) * static_cast<std::size_t>(nr);
    assert(p_.solid.empty() || p_.solid.size() == count);
    prev_.assign(count, 0.0);
    cur_.assign(count, 0.0);
    next_.assign(count, 0.0);
    sigma_.assign(count, 0.0);
    kz_.assign(count, 0.0);
    kr_.assign(count, 0.0);
    weight_.resize(static_cast<std::size_t>(nr));
    dt_ = p_.cfl * p_.h / p_.speed;
    const double c2 = p_.cfl * p_.cfl;
    for (int j = 0; j < nr; ++j) weight_[static_cast<std::size_t>(j)] = j + 0.5;  // r_j / h
    // Coefficients des faces : face z d'aire ∝ r_j, face radiale d'aire ∝ r = (j + 1) h ; nuls si une des deux cellules est pleine ou hors du domaine (bord rigide).
    for (int j = 0; j < nr; ++j)
        for (int i = 0; i < nz; ++i) {
            const int k = index(i, j);
            if (isSolid(i, j)) continue;
            if (i + 1 < nz && !isSolid(i + 1, j)) kz_[k] = c2 * (j + 0.5);
            if (j + 1 < nr && !isSolid(i, j + 1)) kr_[k] = c2 * (j + 1.0);
            if (!p_.closedZ.empty() && p_.closedZ[k]) kz_[k] = 0.0;
            if (!p_.closedR.empty() && p_.closedR[k]) kr_[k] = 0.0;
        }
    const int layer = std::max(1, p_.spongeCells);
    const double sigmaMax = spongeSigmaMax(p_.speed, layer * p_.h, p_.spongeReflection, 1);
    for (int j = 0; j < nr; ++j)
        for (int i = 0; i < nz; ++i) {
            double s = 0.0;
            if (p_.spongeZMin) s += spongeAt(i, layer, sigmaMax);
            if (p_.spongeZMax) s += spongeAt(nz - 1 - i, layer, sigmaMax);
            if (p_.spongeRMax) s += spongeAt(nr - 1 - j, layer, sigmaMax);
            sigma_[index(i, j)] = s;
        }
}

double AxisymmetricWave::flux(const std::vector<double>& f, int i, int j) const {
    const int nz = p_.cellsZ, k = index(i, j);
    const double c = f[k];
    double sum = 0.0;
    if (i > 0) sum += kz_[k - 1] * (f[k - 1] - c);
    if (i + 1 < nz) sum += kz_[k] * (f[k + 1] - c);
    if (j > 0) sum += kr_[k - nz] * (f[k - nz] - c);
    if (j + 1 < p_.cellsR) sum += kr_[k] * (f[k + nz] - c);
    return sum;
}

void AxisymmetricWave::setInitial(const std::function<double(double, double)>& p0) {
    for (int j = 0; j < p_.cellsR; ++j)
        for (int i = 0; i < p_.cellsZ; ++i) cur_[index(i, j)] = isSolid(i, j) ? 0.0 : p0(z(i), r(j));
    for (int j = 0; j < p_.cellsR; ++j)
        for (int i = 0; i < p_.cellsZ; ++i) {
            const int k = index(i, j);
            prev_[k] = isSolid(i, j) ? 0.0 : cur_[k] + 0.5 * flux(cur_, i, j) / weight_[static_cast<std::size_t>(j)];
        }
    steps_ = 0;
}

void AxisymmetricWave::step() {
    for (int j = 0; j < p_.cellsR; ++j) {
        const double w = weight_[static_cast<std::size_t>(j)];
        for (int i = 0; i < p_.cellsZ; ++i) {
            const int k = index(i, j);
            const double s = sigma_[k] * dt_;
            next_[k] = (2.0 * cur_[k] - (1.0 - s) * prev_[k] + flux(cur_, i, j) / w) / (1.0 + s);
        }
    }
    prev_.swap(next_);
    prev_.swap(cur_);
    ++steps_;
}

double AxisymmetricWave::energy() const {
    const int nz = p_.cellsZ, nr = p_.cellsR;
    double kinetic = 0.0, potential = 0.0;
    for (int j = 0; j < nr; ++j)
        for (int i = 0; i < nz; ++i) {
            const int k = index(i, j);
            const double v = (cur_[k] - prev_[k]) / dt_;
            kinetic += weight_[static_cast<std::size_t>(j)] * v * v;
            if (i + 1 < nz) potential += kz_[k] * (cur_[k + 1] - cur_[k]) * (prev_[k + 1] - prev_[k]);
            if (j + 1 < nr) potential += kr_[k] * (cur_[k + nz] - cur_[k]) * (prev_[k + nz] - prev_[k]);
        }
    return 0.5 * kinetic + 0.5 * potential / (dt_ * dt_);
}

// ---------------------------------------------------------------- tuyau d'orgue ------

Pipe makePipe(const PipeSpec& s) {
    Pipe out;
    const int ja = std::max(1, s.cellsPerRadius);
    const double h = s.radius / ja;
    const int n = std::max(1, static_cast<int>(std::lround(s.length / h)));
    const int w = std::max(0, s.wallCells);  // 0 : paroi mince
    const int outside = static_cast<int>(std::lround(s.outside / h)), sponge = std::max(1, static_cast<int>(std::lround(s.sponge / h)));
    // à gauche : rien si le tuyau est bouché par une bride (le bord du domaine est le fond), sinon de l'espace libre (et le bouchon d'un tuyau sans bride)
    const int back = (s.closed && s.flanged) ? 0 : outside + sponge;
    const int i0 = back + ((s.closed && !s.flanged) ? w : 0);
    AxiParams& p = out.params;
    p.h = h;
    p.speed = s.speed;
    p.cfl = s.cfl;
    p.cellsZ = i0 + n + outside + sponge;
    p.cellsR = ja + (s.flanged ? 0 : w) + outside + sponge;
    p.spongeCells = sponge;
    p.spongeZMin = back > 0;
    p.spongeZMax = p.spongeRMax = true;
    const std::size_t count = static_cast<std::size_t>(p.cellsZ) * static_cast<std::size_t>(p.cellsR);
    p.solid.assign(count, 0);
    auto solid = [&](int i, int j) { p.solid[static_cast<std::size_t>(j) * p.cellsZ + i] = 1; };
    if (!s.flanged && w == 0) {  // paroi mince : faces radiales fermées en r = a le long du tuyau, faces z fermées au fond (tuyau bouché)
        p.closedR.assign(count, 0);
        p.closedZ.assign(count, 0);
        for (int i = i0; i < i0 + n; ++i) p.closedR[static_cast<std::size_t>(ja - 1) * p.cellsZ + i] = 1;
        if (s.closed)
            for (int j = 0; j < ja; ++j) p.closedZ[static_cast<std::size_t>(j) * p.cellsZ + i0 - 1] = 1;
    }
    for (int i = i0; i < i0 + n; ++i)
        for (int j = ja; j < (s.flanged ? p.cellsR : ja + w); ++j) solid(i, j);
    if (s.closed && !s.flanged)
        for (int i = i0 - w; i < i0; ++i)
            for (int j = 0; j < ja + w; ++j) solid(i, j);
    out.h = h;
    out.firstCell = i0;
    out.cells = n;
    out.radiusCells = ja;
    out.mouthZ = (i0 + n) * h;
    out.probeI = s.closed ? i0 : i0 + n / 7;
    out.probeJ = 0;
    return out;
}

double pipeFrequency(int n, double length, double delta, double speed, bool closed) {
    return closed ? (2 * n - 1) * speed / (4.0 * (length + delta)) : n * speed / (2.0 * (length + 2.0 * delta));
}

double effectiveLength(int n, double frequency, double dt, double h, double cfl, bool closed) {
    const double k = gridWavenumber(2.0 * kPi * frequency, dt, h, cfl);
    return closed ? (2 * n - 1) * kPi / (2.0 * k) : n * kPi / k;
}

// ---------------------------------------------------------------- effet Doppler ------

double dopplerFrequency(double f0, double v, double c, bool ahead) { return f0 / (1.0 + (ahead ? -v : v) / c); }

double dopplerFrequencyGrid(double f0, double v, double dt, double dx, double cfl, bool ahead) {
    const double w0 = 2.0 * kPi * f0;
    const double wMax = 2.0 * std::asin(std::min(1.0, cfl)) / dt;  // au-delà, pas d'onde propagée sur la grille
    // g(w) = w - w0 -+ v k(w) ; derrière, racine entre 0 et w0. Devant, g n'est croissante que tant que v est inférieure à la vitesse de groupe de la grille
    // (elle s'annule à la coupure) : on prend la PREMIÈRE racine au-dessus de w0, cherchée par pas puis par bissection.
    auto g = [&](double w) { return w - w0 + (ahead ? -v : v) * gridWavenumber(w, dt, dx, cfl); };
    double lo = ahead ? w0 : 0.0, hi = w0;
    if (ahead) {
        constexpr int scan = 2000;
        bool found = false;
        for (int s = 1; s <= scan && !found; ++s) {
            const double w = w0 + (wMax * (1.0 - 1e-12) - w0) * s / scan;
            if (g(w) >= 0.0) {
                hi = w;
                found = true;
            } else {
                lo = w;
            }
        }
        if (!found) return std::nan("");  // source trop rapide pour la grille : pas d'onde devant
    }
    for (int it = 0; it < 200; ++it) {
        const double m = 0.5 * (lo + hi);
        if (g(m) < 0.0) lo = m;
        else hi = m;
    }
    return 0.5 * (lo + hi) / (2.0 * kPi);
}

}  // namespace pl::waves::acoustics
