#include "physicslab/electro/Bottle.hpp"

#include <algorithm>
#include <cmath>

#include "physicslab/core/Constants.hpp"

namespace pl::electro {

double MagneticBottle::Bz(double z) const {
    const double s = std::min(std::abs(z), length) / length;
    return B0 * (1.0 + (R - 1.0) * s * s);
}

Fields MagneticBottle::fields(const Vec3& x) const {
    Fields f;
    f.B = {0.0, 0.0, Bz(x.z)};
    if (std::abs(x.z) < length) {
        const double k = -(R - 1.0) * B0 * x.z / (length * length);  // B_r / r
        f.B.x = k * x.x;
        f.B.y = k * x.y;
    }
    return f;
}

FieldFunction MagneticBottle::fieldFunction() const {
    const MagneticBottle b = *this;
    return [b](const Vec3& x, double) { return b.fields(x); };
}

double MagneticBottle::lossConeAngle() const { return std::asin(1.0 / std::sqrt(R)); }
double MagneticBottle::trappedFraction() const { return std::sqrt((R - 1.0) / R); }

double MagneticBottle::mirrorPoint(double alpha) const { return length / (std::tan(alpha) * std::sqrt(R - 1.0)); }
double MagneticBottle::bounceOmega(double speed, double alpha) const { return speed * std::sin(alpha) * std::sqrt(R - 1.0) / length; }
double MagneticBottle::bouncePeriod(double speed, double alpha) const { return 2.0 * constants::pi / bounceOmega(speed, alpha); }

double magneticMoment(const Particle& p, const Vec3& B) {
    const double bn = B.norm();
    const Vec3 b = B / bn;
    const double vpar = dot(p.v, b);
    const double vperp2 = std::max(0.0, p.v.norm2() - vpar * vpar);
    return 0.5 * p.mass * vperp2 / bn;
}

}  // namespace pl::electro
