#include "physicslab/waves/Wave.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace pl::waves {

double spongeSigmaMax(double speed, double depth, double reflection, int order) {
    assert(speed > 0.0 && depth > 0.0 && reflection > 0.0 && reflection < 1.0 && order >= 1);
    return (order + 1) * speed * std::log(1.0 / reflection) / (2.0 * depth);
}

namespace {

// Profil de l'éponge : sigma_max s^order, s = 1 contre le mur, 0 à l'entrée de la couche. Les premières dérivées de sigma sont
// nulles à l'entrée jusqu'à l'ordre order - 1 : plus l'ordre est grand, moins l'entrée réfléchit.
double spongeProfile(int distanceFromWall, int layer, double sigmaMax, int order) {
    if (distanceFromWall >= layer) return 0.0;
    const double s = static_cast<double>(layer - distanceFromWall) / static_cast<double>(layer);
    return sigmaMax * std::pow(s, order);
}

}  // namespace

// ------------------------------------------------------------------ 1D ------

Wave1D::Wave1D(const Wave1DParams& params) : p_(params) {
    assert(p_.cells >= 2 && p_.length > 0.0 && p_.speed > 0.0 && p_.cfl > 0.0);
    p_.spongeCells = std::clamp(p_.spongeCells, 1, p_.cells / 2);
    dx_ = p_.length / p_.cells;
    dt_ = p_.cfl * dx_ / p_.speed;

    const std::size_t n = static_cast<std::size_t>(p_.cells) + 1;
    prev_.assign(n, 0.0);
    cur_.assign(n, 0.0);
    next_.assign(n, 0.0);
    sigma_.assign(n, 0.0);

    const double sigmaMax = spongeSigmaMax(p_.speed, p_.spongeCells * dx_, p_.spongeReflection, p_.spongeOrder);
    for (int i = 0; i <= p_.cells; ++i) {
        if (p_.left == Edge::Absorbing) sigma_[i] += spongeProfile(i, p_.spongeCells, sigmaMax, p_.spongeOrder);
        if (p_.right == Edge::Absorbing) sigma_[i] += spongeProfile(p_.cells - i, p_.spongeCells, sigmaMax, p_.spongeOrder);
    }
}

void Wave1D::setInitial(const std::function<double(double)>& u0, const std::function<double(double)>& v0) {
    const int n = p_.cells;
    const double c2 = p_.cfl * p_.cfl;
    const bool leftFixed = p_.left != Edge::Free, rightFixed = p_.right != Edge::Free;

    std::vector<double> v(n + 1, 0.0);
    for (int i = 0; i <= n; ++i) {
        cur_[i] = u0 ? u0(x(i)) : 0.0;
        if (v0) v[i] = v0(x(i));
    }
    if (leftFixed) { cur_[0] = 0.0; v[0] = 0.0; }
    if (rightFixed) { cur_[n] = 0.0; v[n] = 0.0; }

    // u^{-1} = u^0 - dt v0 + ½ dt² a0, avec a0 = c² u_xx - 2 sigma v0 (Taylor d'ordre 2 en arrière)
    for (int i = 0; i <= n; ++i) {
        double lap;
        if (i == 0) lap = leftFixed ? 0.0 : 2.0 * (cur_[1] - cur_[0]);
        else if (i == n) lap = rightFixed ? 0.0 : 2.0 * (cur_[n - 1] - cur_[n]);
        else lap = cur_[i - 1] - 2.0 * cur_[i] + cur_[i + 1];
        prev_[i] = cur_[i] - dt_ * v[i] + 0.5 * c2 * lap - sigma_[i] * dt_ * dt_ * v[i];
    }
    if (leftFixed) prev_[0] = 0.0;
    if (rightFixed) prev_[n] = 0.0;
    steps_ = 0;
}

void Wave1D::setStates(const std::function<double(double)>& previous, const std::function<double(double)>& current) {
    const int n = p_.cells;
    for (int i = 0; i <= n; ++i) {
        prev_[i] = previous(x(i));
        cur_[i] = current(x(i));
    }
    if (p_.left != Edge::Free) { prev_[0] = 0.0; cur_[0] = 0.0; }
    if (p_.right != Edge::Free) { prev_[n] = 0.0; cur_[n] = 0.0; }
    steps_ = 0;
}

void Wave1D::step() {
    const int n = p_.cells;
    const double c2 = p_.cfl * p_.cfl;
    for (int i = 0; i <= n; ++i) {
        double lap;
        if (i == 0) {
            if (p_.left != Edge::Free) { next_[0] = 0.0; continue; }
            lap = 2.0 * (cur_[1] - cur_[0]);  // point fantôme u_{-1} = u_1 : dérivée nulle
        } else if (i == n) {
            if (p_.right != Edge::Free) { next_[n] = 0.0; continue; }
            lap = 2.0 * (cur_[n - 1] - cur_[n]);
        } else {
            lap = cur_[i - 1] - 2.0 * cur_[i] + cur_[i + 1];
        }
        const double s = sigma_[i] * dt_;
        next_[i] = (2.0 * cur_[i] - (1.0 - s) * prev_[i] + c2 * lap) / (1.0 + s);
    }
    prev_.swap(next_);  // prev = u^{n+1}, next = ancien u^{n-1} (tampon libre)
    prev_.swap(cur_);   // prev = u^n, cur = u^{n+1}
    ++steps_;
}

double Wave1D::energy() const {
    const int n = p_.cells;
    double kinetic = 0.0;
    for (int i = 0; i <= n; ++i) {
        const double w = (i == 0 || i == n) ? 0.5 : 1.0;
        const double v = (cur_[i] - prev_[i]) / dt_;
        kinetic += w * dx_ * v * v;
    }
    double potential = 0.0;
    for (int j = 0; j < n; ++j) potential += (cur_[j + 1] - cur_[j]) * (prev_[j + 1] - prev_[j]) / dx_;
    return 0.5 * kinetic + 0.5 * p_.speed * p_.speed * potential;
}

double Wave1D::maxAbs() const {
    double m = 0.0;
    for (double v : cur_) {
        const double a = std::abs(v);
        if (!(a <= m)) m = a;  // contrairement à std::max, un NaN se propage : un calcul qui a explosé ne passe pas pour un calcul calme
    }
    return m;
}

// ------------------------------------------------------------------ 2D ------

Wave2D::Wave2D(const Wave2DParams& params) : p_(params) {
    assert(p_.cellsX >= 2 && p_.cellsY >= 2 && p_.dx > 0.0 && p_.speed > 0.0 && p_.cfl > 0.0);
    p_.spongeCells = std::clamp(p_.spongeCells, 1, std::min(p_.cellsX, p_.cellsY) / 2);

    const std::size_t count = static_cast<std::size_t>(pointsX()) * static_cast<std::size_t>(pointsY());
    prev_.assign(count, 0.0);
    cur_.assign(count, 0.0);
    next_.assign(count, 0.0);
    sigma_.assign(count, 0.0);

    // Vitesse en chaque noeud ; dt est fixé par la vitesse maximale.
    assert(p_.speedField.empty() || p_.speedField.size() == count);
    std::vector<double> speed(count, p_.speed);
    if (!p_.speedField.empty()) speed = p_.speedField;
    cMax_ = *std::max_element(speed.begin(), speed.end());
    assert(cMax_ > 0.0);
    dt_ = p_.cfl * p_.dx / cMax_;
    ratio_ = dt_ * dt_ / (p_.dx * p_.dx);

    // Coefficients des faces : (dt² / dx²) fois la moyenne arithmétique des c² des deux noeuds (c = vitesse uniforme : C²).
    kx_.assign(count, 0.0);
    ky_.assign(count, 0.0);
    const int stride = p_.cellsX + 1;
    for (int j = 0; j <= p_.cellsY; ++j)
        for (int i = 0; i <= p_.cellsX; ++i) {
            const int k = index(i, j);
            const double c2 = speed[k] * speed[k];
            if (i < p_.cellsX) kx_[k] = ratio_ * 0.5 * (c2 + speed[k + 1] * speed[k + 1]);
            if (j < p_.cellsY) ky_[k] = ratio_ * 0.5 * (c2 + speed[k + stride] * speed[k + stride]);
        }

    // Écran (O4) : une face qui touche un noeud de l'écran ne transmet rien.
    assert(p_.wall.empty() || p_.wall.size() == count);
    if (!p_.wall.empty()) {
        for (int j = 0; j <= p_.cellsY; ++j)
            for (int i = 0; i <= p_.cellsX; ++i) {
                const int k = index(i, j);
                if (i < p_.cellsX && (p_.wall[k] || p_.wall[k + 1])) kx_[k] = 0.0;
                if (j < p_.cellsY && (p_.wall[k] || p_.wall[k + stride])) ky_[k] = 0.0;
            }
    }

    // Amortissement additif : sigma(x, y) = sigma_x(x) + sigma_y(y). Aux coins les deux couches se cumulent.
    const double sigmaMax = spongeSigmaMax(cMax_, p_.spongeCells * p_.dx, p_.spongeReflection, p_.spongeOrder);
    const int order = p_.spongeOrder;
    for (int j = 0; j <= p_.cellsY; ++j) {
        for (int i = 0; i <= p_.cellsX; ++i) {
            double s = 0.0;
            if (p_.left == Edge::Absorbing) s += spongeProfile(i, p_.spongeCells, sigmaMax, order);
            if (p_.right == Edge::Absorbing) s += spongeProfile(p_.cellsX - i, p_.spongeCells, sigmaMax, order);
            if (p_.bottom == Edge::Absorbing) s += spongeProfile(j, p_.spongeCells, sigmaMax, order);
            if (p_.top == Edge::Absorbing) s += spongeProfile(p_.cellsY - j, p_.spongeCells, sigmaMax, order);
            sigma_[index(i, j)] = s;
        }
    }
}

double sourceRamp(double t, double omega, double periods) {
    const double pi = 3.14159265358979323846;
    const double r = periods > 0.0 ? std::min(1.0, t / (periods * 2.0 * pi / omega)) : 1.0;
    const double s = std::sin(0.5 * pi * r);
    return s * s;
}

int pointSourceStencil(const PointSource& s, const Wave2DParams& p, double t, int* nodeI, int* nodeJ, double* weight) {
    const int nx = p.cellsX, ny = p.cellsY;
    auto fixedNode = [&](int i, int j) {
        return (i == 0 && p.left != Edge::Free) || (i == nx && p.right != Edge::Free) || (j == 0 && p.bottom != Edge::Free) || (j == ny && p.top != Edge::Free);
    };
    int count = 0;
    if (s.vx == 0.0 && s.vy == 0.0) {
        const int i = std::clamp(static_cast<int>(std::lround(s.x / p.dx)), 0, nx), j = std::clamp(static_cast<int>(std::lround(s.y / p.dx)), 0, ny);
        if (!fixedNode(i, j)) {
            nodeI[0] = i;
            nodeJ[0] = j;
            weight[0] = 1.0;
            count = 1;
        }
        return count;
    }
    const double fx = std::clamp((s.x + s.vx * t) / p.dx, 0.0, static_cast<double>(nx)), fy = std::clamp((s.y + s.vy * t) / p.dx, 0.0, static_cast<double>(ny));
    const int i0 = std::min(static_cast<int>(fx), nx - 1), j0 = std::min(static_cast<int>(fy), ny - 1);
    const double tx = fx - i0, ty = fy - j0;
    const double w[4] = {(1 - tx) * (1 - ty), tx * (1 - ty), (1 - tx) * ty, tx * ty};
    for (int m = 0; m < 4; ++m) {
        const int i = i0 + (m & 1), j = j0 + (m >> 1);
        if (w[m] == 0.0 || fixedNode(i, j)) continue;
        nodeI[count] = i;
        nodeJ[count] = j;
        weight[count] = w[m];
        ++count;
    }
    return count;
}

int lineSourceColumns(const LineSource& s, const Wave2DParams& p, double t, int* column, double* weight, int& j0, int& j1) {
    j0 = std::clamp(static_cast<int>(std::lround(std::min(s.y0, s.y1) / p.dx)), 0, p.cellsY);
    j1 = std::clamp(static_cast<int>(std::lround(std::max(s.y0, s.y1) / p.dx)), 0, p.cellsY);
    j0 = std::max(j0, p.bottom != Edge::Free ? 1 : 0);
    j1 = std::min(j1, p.top != Edge::Free ? p.cellsY - 1 : p.cellsY);
    if (j0 > j1) return 0;
    auto fixedColumn = [&](int i) { return (i == 0 && p.left != Edge::Free) || (i == p.cellsX && p.right != Edge::Free); };
    int count = 0;
    if (s.vx == 0.0) {
        const int i = std::clamp(static_cast<int>(std::lround(s.x / p.dx)), 0, p.cellsX);
        if (!fixedColumn(i)) {
            column[0] = i;
            weight[0] = 1.0;
            count = 1;
        }
        return count;
    }
    const double fx = std::clamp((s.x + s.vx * t) / p.dx, 0.0, static_cast<double>(p.cellsX));
    const int i0 = std::min(static_cast<int>(fx), p.cellsX - 1);
    const double tx = fx - i0;
    const double w[2] = {1.0 - tx, tx};
    for (int m = 0; m < 2; ++m) {
        if (w[m] == 0.0 || fixedColumn(i0 + m)) continue;
        column[count] = i0 + m;
        weight[count] = w[m];
        ++count;
    }
    return count;
}

std::vector<double> Wave2D::makeSpeedField(const Wave2DParams& g, const std::function<double(double, double)>& c) {
    std::vector<double> field(static_cast<std::size_t>(g.cellsX + 1) * static_cast<std::size_t>(g.cellsY + 1));
    for (int j = 0; j <= g.cellsY; ++j)
        for (int i = 0; i <= g.cellsX; ++i) field[static_cast<std::size_t>(j) * (g.cellsX + 1) + i] = c(i * g.dx, j * g.dx);
    return field;
}

double Wave2D::weightedLaplacian(const std::vector<double>& f, int i, int j) const {
    const int nx = p_.cellsX, ny = p_.cellsY, stride = nx + 1;
    const int k = index(i, j);
    const double c = f[k];
    // Flux de chaque face. Au-delà d'un bord libre : point fantôme symétrique, donc face symétrique (même coefficient, valeur opposée) ;
    // sur un bord fixe le noeud n'est jamais mis à jour (flux inutilisé).
    const double west = i > 0 ? kx_[k - 1] * (f[k - 1] - c) : (p_.left == Edge::Free ? kx_[k] * (f[k + 1] - c) : 0.0);
    const double east = i < nx ? kx_[k] * (f[k + 1] - c) : (p_.right == Edge::Free ? kx_[k - 1] * (f[k - 1] - c) : 0.0);
    const double south = j > 0 ? ky_[k - stride] * (f[k - stride] - c) : (p_.bottom == Edge::Free ? ky_[k] * (f[k + stride] - c) : 0.0);
    const double north = j < ny ? ky_[k] * (f[k + stride] - c) : (p_.top == Edge::Free ? ky_[k - stride] * (f[k - stride] - c) : 0.0);
    return west + east + south + north;
}

void Wave2D::clampBoundaries(std::vector<double>& f) const {
    const int nx = p_.cellsX, ny = p_.cellsY;
    for (int j = 0; j <= ny; ++j) {
        if (p_.left != Edge::Free) f[index(0, j)] = 0.0;
        if (p_.right != Edge::Free) f[index(nx, j)] = 0.0;
    }
    for (int i = 0; i <= nx; ++i) {
        if (p_.bottom != Edge::Free) f[index(i, 0)] = 0.0;
        if (p_.top != Edge::Free) f[index(i, ny)] = 0.0;
    }
    if (!p_.wall.empty())
        for (std::size_t k = 0; k < f.size(); ++k)
            if (p_.wall[k]) f[k] = 0.0;
}

void Wave2D::setInitial(const std::function<double(double, double)>& u0, const std::function<double(double, double)>& v0) {
    const int nx = p_.cellsX, ny = p_.cellsY;
    std::vector<double> v(cur_.size(), 0.0);
    for (int j = 0; j <= ny; ++j) {
        for (int i = 0; i <= nx; ++i) {
            const double x = i * p_.dx, y = j * p_.dx;
            cur_[index(i, j)] = u0 ? u0(x, y) : 0.0;
            if (v0) v[index(i, j)] = v0(x, y);
        }
    }
    clampBoundaries(cur_);
    clampBoundaries(v);

    for (int j = 0; j <= ny; ++j) {
        for (int i = 0; i <= nx; ++i) {
            const int k = index(i, j);
            prev_[k] = cur_[k] - dt_ * v[k] + 0.5 * weightedLaplacian(cur_, i, j) - sigma_[k] * dt_ * dt_ * v[k];
        }
    }
    clampBoundaries(prev_);
    steps_ = 0;
}

void Wave2D::setStates(const std::function<double(double, double)>& previous, const std::function<double(double, double)>& current) {
    for (int j = 0; j <= p_.cellsY; ++j) {
        for (int i = 0; i <= p_.cellsX; ++i) {
            const double x = i * p_.dx, y = j * p_.dx;
            prev_[index(i, j)] = previous(x, y);
            cur_[index(i, j)] = current(x, y);
        }
    }
    clampBoundaries(prev_);
    clampBoundaries(cur_);
    steps_ = 0;
}

void Wave2D::step() {
    const int nx = p_.cellsX, ny = p_.cellsY;
    for (int j = 0; j <= ny; ++j) {
        const bool rowFixed = (j == 0 && p_.bottom != Edge::Free) || (j == ny && p_.top != Edge::Free);
        for (int i = 0; i <= nx; ++i) {
            const int k = index(i, j);
            if (rowFixed || (i == 0 && p_.left != Edge::Free) || (i == nx && p_.right != Edge::Free)) {
                next_[k] = 0.0;
                continue;
            }
            const double s = sigma_[k] * dt_;
            next_[k] = (2.0 * cur_[k] - (1.0 - s) * prev_[k] + weightedLaplacian(cur_, i, j)) / (1.0 + s);
        }
    }
    // sources : force A sin(w t) ramp(t) au noeud le plus proche (jamais sur un bord fixe)
    const double t = steps_ * dt_;
    for (const PointSource& src : sources_) {
        int si[4], sj[4];
        double sw[4];
        const int count = pointSourceStencil(src, p_, t, si, sj, sw);
        const double value = ratio_ * src.amplitude * sourceRamp(t, src.omega, src.rampPeriods) * std::sin(src.omega * t);
        for (int m = 0; m < count; ++m) next_[index(si[m], sj[m])] += value * sw[m];
    }
    // sources en ligne : chaque noeud reçoit (dt² / dx) A ramp sin
    for (const LineSource& src : lines_) {
        int cols[2], j0, j1;
        double cw[2];
        const int n = lineSourceColumns(src, p_, t, cols, cw, j0, j1);
        const double value = ratio_ * p_.dx * src.amplitude * sourceRamp(t, src.omega, src.rampPeriods) * std::sin(src.omega * t);
        for (int m = 0; m < n; ++m)
            for (int j = j0; j <= j1; ++j) next_[index(cols[m], j)] += value * cw[m];
    }
    prev_.swap(next_);
    prev_.swap(cur_);
    ++steps_;
}

double Wave2D::energy() const {
    const int nx = p_.cellsX, ny = p_.cellsY;
    const double dx = p_.dx;
    auto weight = [](int i, int n) { return (i == 0 || i == n) ? 0.5 : 1.0; };

    double kinetic = 0.0;
    for (int j = 0; j <= ny; ++j) {
        for (int i = 0; i <= nx; ++i) {
            const int k = index(i, j);
            const double v = (cur_[k] - prev_[k]) / dt_;
            kinetic += weight(i, nx) * weight(j, ny) * dx * dx * v * v;
        }
    }
    // Arêtes horizontales (largeur transverse dx w_j) et verticales (dx w_i) : produit des différences nouvelle × ancienne.
    // c²_face = coefficient du schéma / (dt² / dx²) : la même moyenne que dans le schéma, sans quoi l'énergie ne serait plus conservée exactement.
    double potential = 0.0;
    for (int j = 0; j <= ny; ++j)
        for (int i = 0; i < nx; ++i) {
            const int k = index(i, j);
            potential += weight(j, ny) * (kx_[k] / ratio_) * (cur_[k + 1] - cur_[k]) * (prev_[k + 1] - prev_[k]);
        }
    const int stride = nx + 1;
    for (int j = 0; j < ny; ++j)
        for (int i = 0; i <= nx; ++i) {
            const int k = index(i, j);
            potential += weight(i, nx) * (ky_[k] / ratio_) * (cur_[k + stride] - cur_[k]) * (prev_[k + stride] - prev_[k]);
        }
    return 0.5 * kinetic + 0.5 * potential;
}

double Wave2D::maxAbs() const {
    double m = 0.0;
    for (double v : cur_) {
        const double a = std::abs(v);
        if (!(a <= m)) m = a;  // un NaN se propage (voir Wave1D::maxAbs)
    }
    return m;
}

}  // namespace pl::waves
