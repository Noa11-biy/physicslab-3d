#include "physicslab/electro/BiotSavart.hpp"

#include <cmath>

#include "physicslab/core/Constants.hpp"

namespace pl::electro::biot {

double mu0() { return constants::mu0; }

Vec3 segmentField(const Vec3& a, const Vec3& b, const Vec3& P, double current) {
    const Vec3 l = b - a;
    const double L = l.norm();
    if (L < 1e-300) return {};
    const Vec3 u = l / L;
    const Vec3 r = P - a;
    const double s = dot(r, u);
    const Vec3 rho = r - s * u;
    const double d2 = rho.norm2();
    if (d2 < 1e-24 * L * L) return {};  // sur le fil : singulier, champ non défini
    const double d = std::sqrt(d2);
    const double geometry = (L - s) / std::sqrt((L - s) * (L - s) + d2) + s / std::sqrt(s * s + d2);
    return cross(u, rho / d) * (constants::mu0 * current / (4.0 * constants::pi * d) * geometry);
}

Vec3 fieldOfCircuit(const Circuit& c, const Vec3& P) {
    Vec3 b{};
    const size_t n = c.points.size();
    for (size_t i = 0; i < n; ++i) b += segmentField(c.points[i], c.points[(i + 1) % n], P, c.current);
    return b;
}

Vec3 fieldOfCircuits(const std::vector<Circuit>& cs, const Vec3& P) {
    Vec3 b{};
    for (const Circuit& c : cs) b += fieldOfCircuit(c, P);
    return b;
}

std::vector<Vec3> circlePolygon(double z0, double R, int segments, bool shifted) {
    const double L = 2.0 * R * std::sin(constants::pi / segments);  // longueur d'une corde
    const double radius = shifted ? R + L * L / (12.0 * R) : R;
    std::vector<Vec3> pts(segments);
    for (int i = 0; i < segments; ++i) {
        const double a = 2.0 * constants::pi * i / segments;
        pts[i] = {radius * std::cos(a), radius * std::sin(a), z0};
    }
    return pts;
}

double ellipticK(double m) {
    double a = 1.0, b = std::sqrt(1.0 - m);
    for (int i = 0; i < 40 && std::abs(a - b) > 1e-16 * a; ++i) {
        const double an = 0.5 * (a + b);
        b = std::sqrt(a * b);
        a = an;
    }
    return constants::pi / (2.0 * a);
}

double ellipticE(double m) {
    double a = 1.0, b = std::sqrt(1.0 - m), c2 = m;
    double sum = 0.5 * c2;  // n = 0 : 2^(n-1) c_n^2
    double pow2 = 0.5;
    for (int i = 1; i < 40; ++i) {
        const double c = 0.5 * (a - b);
        const double an = 0.5 * (a + b);
        b = std::sqrt(a * b);
        a = an;
        pow2 *= 2.0;
        sum += pow2 * c * c;
        if (std::abs(c) < 1e-17) break;
    }
    return ellipticK(m) * (1.0 - sum);
}

double loopAxisField(double R, double current, double z) {
    return constants::mu0 * current * R * R / (2.0 * std::pow(R * R + z * z, 1.5));
}

void loopFieldExact(double R, double current, double rho, double z, double& bRho, double& bZ) {
    if (rho < 1e-12 * R) {
        bRho = 0.0;
        bZ = loopAxisField(R, current, z);
        return;
    }
    const double s = R * R + rho * rho + z * z;
    const double alpha2 = s - 2.0 * R * rho, beta2 = s + 2.0 * R * rho;
    const double beta = std::sqrt(beta2);
    const double m = 1.0 - alpha2 / beta2;
    const double K = ellipticK(m), E = ellipticE(m);
    const double c = constants::mu0 * current / (2.0 * constants::pi);
    bZ = c / (alpha2 * beta) * ((R * R - rho * rho - z * z) * E + alpha2 * K);
    bRho = c * z / (alpha2 * beta * rho) * (s * E - alpha2 * K);
}

double helmholtzCenterField(double turns, double current, double R) {
    return std::pow(0.8, 1.5) * constants::mu0 * turns * current / R;
}

double solenoidCenterField(double n, double current, double length, double R) {
    return constants::mu0 * n * current * (0.5 * length) / std::sqrt(R * R + 0.25 * length * length);
}

}  // namespace pl::electro::biot
