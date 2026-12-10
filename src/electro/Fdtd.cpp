#include "physicslab/electro/Fdtd.hpp"

#include <algorithm>
#include <cmath>

#include "physicslab/core/Constants.hpp"

namespace pl::electro::fdtd {

namespace {
using constants::epsilon0;
using constants::mu0;

// Conductivité du profil polynomial à la profondeur rho dans une couche d'épaisseur delta (0 hors couche).
double profile(double rho, double delta, double sigmaMax, int m) {
    if (rho <= 0.0 || delta <= 0.0) return 0.0;
    return sigmaMax * std::pow(std::min(rho, delta) / delta, m);
}
}  // namespace

double lightSpeed() { return 1.0 / std::sqrt(epsilon0 * mu0); }
double vacuumImpedance() { return std::sqrt(mu0 / epsilon0); }
double pmlSigmaMax(double reflection, int order, double thickness) {
    return -(order + 1) * std::log(reflection) / (2.0 * vacuumImpedance() * thickness);
}

// ------------------------------------------------------------------ 1D

Yee1D::Yee1D(int cells, double dx, double courant) : n_(cells), dx_(dx), s_(courant) {
    dt_ = courant * dx / lightSpeed();
    ez.assign(cells + 1, 0.0);
    hy.assign(cells, 0.0);
    hyPrev_ = hy;
    epsR_.assign(cells + 1, 1.0);
    sigmaE_.assign(cells + 1, 0.0);
    sigmaH_.assign(cells, 0.0);
}

void Yee1D::setRelativePermittivity(int a, int b, double er) {
    for (int i = std::max(a, 0); i <= std::min(b, n_); ++i) epsR_[i] = er;
    dirty_ = true;
}

void Yee1D::setPml(int left, int right, int order, double reflection) {
    std::fill(sigmaE_.begin(), sigmaE_.end(), 0.0);
    std::fill(sigmaH_.begin(), sigmaH_.end(), 0.0);
    const double mag = mu0 / epsilon0;
    for (int side = 0; side < 2; ++side) {
        const int cells = side == 0 ? left : right;
        if (cells <= 0) continue;
        const double delta = cells * dx_;
        const double smax = pmlSigmaMax(reflection, order, delta);
        for (int i = 0; i <= n_; ++i) {
            const double pos = i * dx_;
            const double rho = side == 0 ? delta - pos : pos - (n_ * dx_ - delta);
            sigmaE_[i] = std::max(sigmaE_[i], profile(rho, delta, smax, order));
        }
        for (int i = 0; i < n_; ++i) {
            const double pos = (i + 0.5) * dx_;
            const double rho = side == 0 ? delta - pos : pos - (n_ * dx_ - delta);
            sigmaH_[i] = std::max(sigmaH_[i], profile(rho, delta, smax, order) * mag);
        }
    }
    dirty_ = true;
}

void Yee1D::rebuild() {
    ca_.resize(n_ + 1); cb_.resize(n_ + 1); da_.resize(n_); db_.resize(n_);
    for (int i = 0; i <= n_; ++i) {
        const double eps = epsilon0 * epsR_[i], loss = sigmaE_[i] * dt_ / (2.0 * eps);
        ca_[i] = (1.0 - loss) / (1.0 + loss);
        cb_[i] = dt_ / (eps * dx_) / (1.0 + loss);
    }
    for (int i = 0; i < n_; ++i) {
        const double loss = sigmaH_[i] * dt_ / (2.0 * mu0);
        da_[i] = (1.0 - loss) / (1.0 + loss);
        db_[i] = dt_ / (mu0 * dx_) / (1.0 + loss);
    }
    dirty_ = false;
}

void Yee1D::step() {
    if (dirty_) rebuild();
    hyPrev_ = hy;
    ezPrev_ = ez;
    for (int i = 0; i < n_; ++i) hy[i] = da_[i] * hy[i] + db_[i] * (ez[i + 1] - ez[i]);
    for (int i = 1; i < n_; ++i) ez[i] = ca_[i] * ez[i] + cb_[i] * (hy[i] - hy[i - 1]);
    ez[0] = ez[n_] = 0.0;
    time_ += dt_;
}

double Yee1D::energy() const {
    double w = 0.0;
    for (int i = 0; i <= n_ && i < static_cast<int>(ezPrev_.size()); ++i) w += 0.5 * epsilon0 * epsR_[i] * ezPrev_[i] * ezPrev_[i];
    for (int i = 0; i < n_; ++i) w += 0.5 * mu0 * hy[i] * hyPrev_[i];
    return w * dx_;
}

// ------------------------------------------------------------------ 2D TMz

Yee2D::Yee2D(int nx, int ny, double dx, double courant) : nx_(nx), ny_(ny), dx_(dx), s_(courant) {
    dt_ = courant * dx / (lightSpeed() * std::sqrt(2.0));
    epsR_.assign(static_cast<size_t>(nx) * ny, 1.0);
    ezx_.assign(epsR_.size(), 0.0);
    ezy_ = ezx_;
    hx_.assign(epsR_.size(), 0.0);
    hy_ = hx_;
    hxPrev_ = hx_;
    hyPrev_ = hx_;
}

void Yee2D::setRelativePermittivity(int i, int j, double er) {
    if (i < 0 || j < 0 || i >= nx_ || j >= ny_) return;
    epsR_[idx(i, j)] = er;
    dirty_ = true;
}

void Yee2D::setRelativePermittivityBox(int i0, int j0, int i1, int j1, double er) {
    for (int j = j0; j <= j1; ++j)
        for (int i = i0; i <= i1; ++i) setRelativePermittivity(i, j, er);
}

void Yee2D::setPml(int cells, int order, double reflection) {
    pml_ = cells;
    order_ = order;
    reflection_ = reflection;
    dirty_ = true;
}

void Yee2D::rebuild() {
    const size_t n = epsR_.size();
    caX_.assign(n, 1.0); cbX_.assign(n, 0.0); caY_ = caX_; cbY_ = cbX_;
    daHx_.assign(n, 1.0); dbHx_.assign(n, 0.0); daHy_ = daHx_; dbHy_ = dbHx_;
    const double delta = pml_ * dx_;
    const double smax = pml_ > 0 ? pmlSigmaMax(reflection_, order_, delta) : 0.0;
    const double mag = mu0 / epsilon0;
    // profondeur dans la couche pour une position x (en m) le long d'un axe de L mailles
    const auto depth = [&](double pos, int cells) {
        const double lo = delta - pos, hi = pos - (cells * dx_ - delta);
        return std::max(lo, hi);
    };
    for (int j = 0; j < ny_; ++j)
        for (int i = 0; i < nx_; ++i) {
            const int k = idx(i, j);
            const double eps = epsilon0 * epsR_[k];
            const double sx = profile(depth(i * dx_, nx_ - 1), delta, smax, order_);
            const double sy = profile(depth(j * dx_, ny_ - 1), delta, smax, order_);
            const double lx = sx * dt_ / (2.0 * eps), ly = sy * dt_ / (2.0 * eps);
            caX_[k] = (1.0 - lx) / (1.0 + lx);
            cbX_[k] = dt_ / eps / (1.0 + lx);
            caY_[k] = (1.0 - ly) / (1.0 + ly);
            cbY_[k] = dt_ / eps / (1.0 + ly);
            // H_y vit en (i + 1/2, j) : conductivité magnétique sigma_x* ; H_x en (i, j + 1/2) : sigma_y*
            const double sxh = profile(depth((i + 0.5) * dx_, nx_ - 1), delta, smax, order_) * mag;
            const double syh = profile(depth((j + 0.5) * dx_, ny_ - 1), delta, smax, order_) * mag;
            const double mx = sxh * dt_ / (2.0 * mu0), my = syh * dt_ / (2.0 * mu0);
            daHy_[k] = (1.0 - mx) / (1.0 + mx);
            dbHy_[k] = dt_ / mu0 / (1.0 + mx);
            daHx_[k] = (1.0 - my) / (1.0 + my);
            dbHx_[k] = dt_ / mu0 / (1.0 + my);
        }
    dirty_ = false;
}

void Yee2D::step() {
    if (dirty_) rebuild();
    hxPrev_ = hx_;
    hyPrev_ = hy_;
    ezxPrev_ = ezx_;
    ezyPrev_ = ezy_;
    const double inv = 1.0 / dx_;
    for (int j = 0; j < ny_ - 1; ++j)
        for (int i = 0; i < nx_; ++i) {
            const int k = idx(i, j);
            hx_[k] = daHx_[k] * hx_[k] - dbHx_[k] * inv * (ez(i, j + 1) - ez(i, j));
        }
    for (int j = 0; j < ny_; ++j)
        for (int i = 0; i < nx_ - 1; ++i) {
            const int k = idx(i, j);
            hy_[k] = daHy_[k] * hy_[k] + dbHy_[k] * inv * (ez(i + 1, j) - ez(i, j));
        }
    for (int j = 1; j < ny_ - 1; ++j)
        for (int i = 1; i < nx_ - 1; ++i) {
            const int k = idx(i, j);
            ezx_[k] = caX_[k] * ezx_[k] + cbX_[k] * inv * (hy_[k] - hy_[idx(i - 1, j)]);
            ezy_[k] = caY_[k] * ezy_[k] - cbY_[k] * inv * (hx_[k] - hx_[idx(i, j - 1)]);
        }
    time_ += dt_;
}

double Yee2D::energy() const {
    double w = 0.0;
    if (ezxPrev_.empty()) return 0.0;
    for (int j = 0; j < ny_; ++j)
        for (int i = 0; i < nx_; ++i) {
            const int k = idx(i, j);
            const double e = ezxPrev_[k] + ezyPrev_[k];
            w += 0.5 * epsilon0 * epsR_[k] * e * e + 0.5 * mu0 * (hx_[k] * hxPrev_[k] + hy_[k] * hyPrev_[k]);
        }
    return w * dx_ * dx_;
}


// ------------------------------------------------------------------ axisymétrique (r, z)

Yee2DAxi::Yee2DAxi(int nr, int nz, double d, double courant) : nr_(nr), nz_(nz), d_(d) {
    dt_ = courant * d / (lightSpeed() * std::sqrt(2.0));
    ez_.assign(static_cast<size_t>(nr + 1) * nz, 0.0);
    ezPrev_ = ez_;
    er_.assign(static_cast<size_t>(nr) * (nz + 1), 0.0);
    erPrev_ = er_;
    hR_.assign(static_cast<size_t>(nr) * nz, 0.0);
    hZ_ = hR_;
    hPrev_ = hR_;
}

void Yee2DAxi::setPml(int cells, int order, double reflection) {
    pml_ = cells;
    order_ = order;
    reflection_ = reflection;
    dirty_ = true;
}

void Yee2DAxi::rebuild() {
    const double delta = pml_ * d_;
    const double smax = pml_ > 0 ? pmlSigmaMax(reflection_, order_, delta) : 0.0;
    const double mag = mu0 / epsilon0;
    const double rMax = nr_ * d_, zMax = nz_ * d_;
    const auto sigR = [&](double r) { return profile(r - (rMax - delta), delta, smax, order_); };
    const auto sigZ = [&](double z) { return profile(std::max(delta - z, z - (zMax - delta)), delta, smax, order_); };
    caEz_.assign(ez_.size(), 1.0); cbEz_.assign(ez_.size(), 0.0);
    for (int j = 0; j < nz_; ++j)
        for (int i = 0; i <= nr_; ++i) {
            const double l = sigR(i * d_) * dt_ / (2.0 * epsilon0);
            caEz_[ezIdx(i, j)] = (1.0 - l) / (1.0 + l);
            cbEz_[ezIdx(i, j)] = dt_ / epsilon0 / (1.0 + l);
        }
    caEr_.assign(er_.size(), 1.0); cbEr_.assign(er_.size(), 0.0);
    for (int j = 0; j <= nz_; ++j)
        for (int i = 0; i < nr_; ++i) {
            const double l = sigZ(j * d_) * dt_ / (2.0 * epsilon0);
            caEr_[erIdx(i, j)] = (1.0 - l) / (1.0 + l);
            cbEr_[erIdx(i, j)] = dt_ / epsilon0 / (1.0 + l);
        }
    daR_.assign(hR_.size(), 1.0); dbR_.assign(hR_.size(), 0.0); daZ_ = daR_; dbZ_ = dbR_;
    for (int j = 0; j < nz_; ++j)
        for (int i = 0; i < nr_; ++i) {
            const double mr = sigR((i + 0.5) * d_) * mag * dt_ / (2.0 * mu0), mz = sigZ((j + 0.5) * d_) * mag * dt_ / (2.0 * mu0);
            daR_[hIdx(i, j)] = (1.0 - mr) / (1.0 + mr);
            dbR_[hIdx(i, j)] = dt_ / mu0 / (1.0 + mr);
            daZ_[hIdx(i, j)] = (1.0 - mz) / (1.0 + mz);
            dbZ_[hIdx(i, j)] = dt_ / mu0 / (1.0 + mz);
        }
    dirty_ = false;
}

void Yee2DAxi::step() {
    if (dirty_) rebuild();
    ezPrev_ = ez_;
    erPrev_ = er_;
    for (size_t k = 0; k < hPrev_.size(); ++k) hPrev_[k] = hR_[k] + hZ_[k];
    const double inv = 1.0 / d_;
    for (int j = 0; j < nz_; ++j)
        for (int i = 0; i < nr_; ++i) {
            const int k = hIdx(i, j);
            hR_[k] = daR_[k] * hR_[k] + dbR_[k] * inv * (ez_[ezIdx(i + 1, j)] - ez_[ezIdx(i, j)]);
            hZ_[k] = daZ_[k] * hZ_[k] - dbZ_[k] * inv * (er_[erIdx(i, j + 1)] - er_[erIdx(i, j)]);
        }
    for (int j = 0; j < nz_; ++j) {
        ez_[ezIdx(0, j)] += dt_ / epsilon0 * 4.0 * inv * (hR_[hIdx(0, j)] + hZ_[hIdx(0, j)]);
        for (int i = 1; i < nr_; ++i) {
            const double curl = ((i + 0.5) * (hR_[hIdx(i, j)] + hZ_[hIdx(i, j)]) - (i - 0.5) * (hR_[hIdx(i - 1, j)] + hZ_[hIdx(i - 1, j)])) / (i * d_);
            ez_[ezIdx(i, j)] = caEz_[ezIdx(i, j)] * ez_[ezIdx(i, j)] + cbEz_[ezIdx(i, j)] * curl;
        }
        ez_[ezIdx(nr_, j)] = 0.0;
    }
    for (int j = 1; j < nz_; ++j)
        for (int i = 0; i < nr_; ++i) {
            const int k = erIdx(i, j);
            er_[k] = caEr_[k] * er_[k] - cbEr_[k] * inv * ((hR_[hIdx(i, j)] + hZ_[hIdx(i, j)]) - (hR_[hIdx(i, j - 1)] + hZ_[hIdx(i, j - 1)]));
        }
    const int j0 = dipoleIndex();
    ez_[ezIdx(0, j0)] -= dt_ / epsilon0 * pDot_ / (constants::pi * 0.25 * d_ * d_ * d_);
    time_ += dt_;
}

double Yee2DAxi::cylinderFlux(int iS, int jLo, int jHi) const {
    const double twoPi = 2.0 * constants::pi;
    double side = 0.0;
    for (int j = jLo; j < jHi; ++j) side -= ezPrev_[ezIdx(iS, j)] * 0.5 * (hMid(iS - 1, j) + hMid(iS, j));
    side *= twoPi * iS * d_ * d_;
    double caps = 0.0;
    for (int i = 0; i < iS; ++i) {
        const double w = twoPi * (i + 0.5) * d_ * d_;
        caps += w * erPrev_[erIdx(i, jHi)] * 0.5 * (hMid(i, jHi - 1) + hMid(i, jHi));
        caps -= w * erPrev_[erIdx(i, jLo)] * 0.5 * (hMid(i, jLo - 1) + hMid(i, jLo));
    }
    return side + caps;
}

double Yee2DAxi::radialFluxDensity(double r, double zc) const {
    const double zAbs = (dipoleIndex() + 0.5) * d_ + zc;
    // interpolation bilinéaire d'un champ rangé sur une grille de `nx` colonnes, au point (gi, gj) en indices
    const auto bilinear = [](const auto& f, int nx, int ny, double gi, double gj) {
        gi = std::clamp(gi, 0.0, nx - 1.0);
        gj = std::clamp(gj, 0.0, ny - 1.0);
        const int i0 = std::min(static_cast<int>(gi), nx - 2), j0 = std::min(static_cast<int>(gj), ny - 2);
        const double fx = gi - i0, fy = gj - j0;
        return (1 - fx) * (1 - fy) * f(i0, j0) + fx * (1 - fy) * f(i0 + 1, j0) + (1 - fx) * fy * f(i0, j0 + 1) + fx * fy * f(i0 + 1, j0 + 1);
    };
    const double ezv = bilinear([&](int i, int j) { return ezPrev_[ezIdx(i, j)]; }, nr_ + 1, nz_, r / d_, zAbs / d_ - 0.5);
    const double erv = bilinear([&](int i, int j) { return erPrev_[erIdx(i, j)]; }, nr_, nz_ + 1, r / d_ - 0.5, zAbs / d_);
    const double hv = bilinear([&](int i, int j) { return hMid(i, j); }, nr_, nz_, r / d_ - 0.5, zAbs / d_ - 0.5);
    const double sR = -ezv * hv, sZ = erv * hv;
    const double rho = std::hypot(r, zc);
    return (r * sR + zc * sZ) / rho;
}

double Yee2DAxi::energy() const {
    double w = 0.0;
    for (int j = 0; j < nz_; ++j)
        for (int i = 0; i <= nr_; ++i) w += 0.5 * epsilon0 * ez_[ezIdx(i, j)] * ez_[ezIdx(i, j)] * (i == 0 ? 0.25 : i) * 2.0 * constants::pi * d_ * d_ * d_;
    for (int j = 0; j <= nz_; ++j)
        for (int i = 0; i < nr_; ++i) w += 0.5 * epsilon0 * er_[erIdx(i, j)] * er_[erIdx(i, j)] * (i + 0.5) * 2.0 * constants::pi * d_ * d_ * d_;
    for (int j = 0; j < nz_; ++j)
        for (int i = 0; i < nr_; ++i) {
            const double h = hR_[hIdx(i, j)] + hZ_[hIdx(i, j)];
            w += 0.5 * mu0 * h * h * (i + 0.5) * 2.0 * constants::pi * d_ * d_ * d_;
        }
    return w;
}

double dipoleRadiatedPower(double p0, double omega) {
    return mu0 * p0 * p0 * std::pow(omega, 4) / (12.0 * constants::pi * lightSpeed());
}

double dipoleEquatorialEz(double p0, double omega, double r, double t) {
    const double c = lightSpeed(), tr = t - r / c;
    const double p = p0 * std::cos(omega * tr), pd = -p0 * omega * std::sin(omega * tr), pdd = -p0 * omega * omega * std::cos(omega * tr);
    return -(p / (r * r * r) + pd / (c * r * r) + pdd / (c * c * r)) / (4.0 * constants::pi * epsilon0);
}

}  // namespace pl::electro::fdtd
