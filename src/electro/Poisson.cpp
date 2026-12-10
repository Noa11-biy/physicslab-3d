#include "physicslab/electro/Poisson.hpp"

#include <algorithm>
#include <cmath>

#include "physicslab/core/Constants.hpp"

namespace pl::electro {

namespace {

int at(int i, int j, int n) { return j * (n + 2) + i; }

// Lissage rouge-noir (omega = 1 : Gauss-Seidel ; omega > 1 : SOR). (i + j) pair puis impair.
void redBlack(std::vector<double>& u, const std::vector<double>& f, int n, double h, double omega) {
    const double h2 = h * h;
    for (int color = 0; color < 2; ++color)
        for (int j = 1; j <= n; ++j)
            for (int i = 1 + ((j + color) & 1); i <= n; i += 2) {
                const double gs = 0.25 * (u[at(i + 1, j, n)] + u[at(i - 1, j, n)] + u[at(i, j + 1, n)] + u[at(i, j - 1, n)] + h2 * f[at(i, j, n)]);
                u[at(i, j, n)] += omega * (gs - u[at(i, j, n)]);
            }
}

void residual(const std::vector<double>& u, const std::vector<double>& f, int n, double h, std::vector<double>& r) {
    const double ih2 = 1.0 / (h * h);
    r.assign(u.size(), 0.0);
    for (int j = 1; j <= n; ++j)
        for (int i = 1; i <= n; ++i)
            r[at(i, j, n)] = f[at(i, j, n)] - ih2 * (4.0 * u[at(i, j, n)] - u[at(i + 1, j, n)] - u[at(i - 1, j, n)] - u[at(i, j + 1, n)] - u[at(i, j - 1, n)]);
}

}  // namespace

void vCycle(std::vector<double>& u, const std::vector<double>& f, int n, double h, int pre, int post) {
    if (n == 1) {  // grille la plus grossière : un seul noeud, solution exacte
        u[at(1, 1, 1)] = 0.25 * h * h * f[at(1, 1, 1)];
        return;
    }
    for (int s = 0; s < pre; ++s) redBlack(u, f, n, h, 1.0);
    std::vector<double> r;
    residual(u, f, n, h, r);
    const int nc = (n - 1) / 2;
    std::vector<double> fc((nc + 2) * (nc + 2), 0.0), ec((nc + 2) * (nc + 2), 0.0);
    for (int J = 1; J <= nc; ++J)  // restriction par pondération complète
        for (int I = 1; I <= nc; ++I) {
            const int i = 2 * I, j = 2 * J;
            fc[at(I, J, nc)] = (4.0 * r[at(i, j, n)] + 2.0 * (r[at(i + 1, j, n)] + r[at(i - 1, j, n)] + r[at(i, j + 1, n)] + r[at(i, j - 1, n)]) +
                                r[at(i + 1, j + 1, n)] + r[at(i - 1, j + 1, n)] + r[at(i + 1, j - 1, n)] + r[at(i - 1, j - 1, n)]) / 16.0;
        }
    vCycle(ec, fc, nc, 2.0 * h, pre, post);
    for (int j = 1; j <= n; ++j)  // interpolation bilinéaire de la correction
        for (int i = 1; i <= n; ++i) {
            const int I = i / 2, J = j / 2;
            double c;
            if ((i & 1) == 0 && (j & 1) == 0) c = ec[at(I, J, nc)];
            else if ((i & 1) == 1 && (j & 1) == 0) c = 0.5 * (ec[at(I, J, nc)] + ec[at(I + 1, J, nc)]);
            else if ((i & 1) == 0 && (j & 1) == 1) c = 0.5 * (ec[at(I, J, nc)] + ec[at(I, J + 1, nc)]);
            else c = 0.25 * (ec[at(I, J, nc)] + ec[at(I + 1, J, nc)] + ec[at(I, J + 1, nc)] + ec[at(I + 1, J + 1, nc)]);
            u[at(i, j, n)] += c;
        }
    for (int s = 0; s < post; ++s) redBlack(u, f, n, h, 1.0);
}

Poisson2D::Poisson2D(int n, double length) : n_(n), length_(length), h_(length / (n + 1)) {
    u_.assign((n + 2) * (n + 2), 0.0);
    f_ = u_;
    scratch_ = u_;
}

void Poisson2D::clearPotential() { std::fill(u_.begin(), u_.end(), 0.0); }

void Poisson2D::setSource(const std::vector<double>& f) { f_ = f; }

void Poisson2D::setCharges(const std::vector<LineCharge>& charges, double eps0) {
    std::fill(f_.begin(), f_.end(), 0.0);
    for (const LineCharge& c : charges) {
        const double gx = c.x / h_, gy = c.y / h_;
        const int i0 = static_cast<int>(std::floor(gx)), j0 = static_cast<int>(std::floor(gy));
        const double fx = gx - i0, fy = gy - j0;
        const double w[4] = {(1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy};
        const int di[4] = {0, 1, 0, 1}, dj[4] = {0, 0, 1, 1};
        for (int k = 0; k < 4; ++k) {
            const int i = i0 + di[k], j = j0 + dj[k];
            if (i < 1 || i > n_ || j < 1 || j > n_) continue;  // sur le bord relié à la terre : sans effet
            f_[idx(i, j)] += w[k] * c.lambda / (eps0 * h_ * h_);
        }
    }
}

double Poisson2D::totalSource() const {
    double s = 0.0;
    for (int j = 1; j <= n_; ++j)
        for (int i = 1; i <= n_; ++i) s += f_[idx(i, j)];
    return s * h_ * h_;  // = Q / eps0
}

void Poisson2D::jacobiSweep() {
    const double h2 = h_ * h_;
    scratch_ = u_;
    for (int j = 1; j <= n_; ++j)
        for (int i = 1; i <= n_; ++i)
            scratch_[idx(i, j)] = 0.25 * (u_[idx(i + 1, j)] + u_[idx(i - 1, j)] + u_[idx(i, j + 1)] + u_[idx(i, j - 1)] + h2 * f_[idx(i, j)]);
    u_.swap(scratch_);
}

void Poisson2D::redBlackSweep(double omega) { redBlack(u_, f_, n_, h_, omega); }

double Poisson2D::jacobiRadius() const { return std::cos(3.14159265358979323846 * h_ / length_); }

double Poisson2D::optimalOmega() const {
    const double rj = jacobiRadius();
    return 2.0 / (1.0 + std::sqrt(1.0 - rj * rj));
}

void Poisson2D::iterate(PoissonMethod method) {
    switch (method) {
        case PoissonMethod::Jacobi: jacobiSweep(); break;
        case PoissonMethod::GaussSeidel: redBlackSweep(1.0); break;
        case PoissonMethod::SOR: redBlackSweep(optimalOmega()); break;
        case PoissonMethod::Multigrid: vCycle(u_, f_, n_, h_, 2, 1); break;
    }
}

double Poisson2D::residualNorm() const {
    std::vector<double> r;
    residual(u_, f_, n_, h_, r);
    double s = 0.0;
    for (double v : r) s += v * v;
    return std::sqrt(s) * h_;
}

void Poisson2D::field(int i, int j, double& ex, double& ey) const {
    ex = -(u_[idx(i + 1, j)] - u_[idx(i - 1, j)]) / (2.0 * h_);
    ey = -(u_[idx(i, j + 1)] - u_[idx(i, j - 1)]) / (2.0 * h_);
}

double Poisson2D::fluxThroughSquare(int ci, int cj, int half) const {
    // contour du carré : côtés est et ouest (normale ±x), nord et sud (normale ±y), règle des trapèzes
    double flux = 0.0;
    const int i0 = ci - half, i1 = ci + half, j0 = cj - half, j1 = cj + half;
    for (int j = j0; j <= j1; ++j) {
        const double w = (j == j0 || j == j1) ? 0.5 : 1.0;
        double ex, ey;
        field(i1, j, ex, ey);
        flux += w * ex * h_;
        field(i0, j, ex, ey);
        flux -= w * ex * h_;
    }
    for (int i = i0; i <= i1; ++i) {
        const double w = (i == i0 || i == i1) ? 0.5 : 1.0;
        double ex, ey;
        field(i, j1, ex, ey);
        flux += w * ey * h_;
        field(i, j0, ex, ey);
        flux -= w * ey * h_;
    }
    return flux;
}

}  // namespace pl::electro
