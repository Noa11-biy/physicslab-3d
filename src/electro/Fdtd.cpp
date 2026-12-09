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

}  // namespace pl::electro::fdtd
