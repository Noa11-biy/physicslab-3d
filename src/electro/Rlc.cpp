#include "physicslab/electro/Rlc.hpp"

#include <algorithm>
#include <cmath>

#include "physicslab/core/Constants.hpp"

namespace pl::electro {

double SeriesRlc::omega0() const { return 1.0 / std::sqrt(inductance * capacitance); }
double SeriesRlc::frequency0() const { return omega0() / (2.0 * constants::pi); }
double SeriesRlc::gamma() const { return resistance / (2.0 * inductance); }
double SeriesRlc::quality() const { return std::sqrt(inductance / capacitance) / resistance; }
double SeriesRlc::dampedOmega() const {
    const double d = omega0() * omega0() - gamma() * gamma();
    return d > 0.0 ? std::sqrt(d) : 0.0;
}
double SeriesRlc::bandwidth() const { return resistance / inductance; }

void SeriesRlc::halfPower(double& low, double& high) const {
    const double q = quality(), w0 = omega0();
    const double root = std::sqrt(1.0 + 1.0 / (4.0 * q * q));
    low = w0 * (root - 0.5 / q);
    high = w0 * (root + 0.5 / q);
}

double SeriesRlc::impedance(double w) const {
    const double x = inductance * w - 1.0 / (capacitance * w);
    return std::sqrt(resistance * resistance + x * x);
}

double SeriesRlc::phase(double w) const { return std::atan2(inductance * w - 1.0 / (capacitance * w), resistance); }
double SeriesRlc::currentAmplitude(double w, double v0) const { return v0 / impedance(w); }
double SeriesRlc::chargeAmplitude(double w, double v0) const { return currentAmplitude(w, v0) / w; }

double SeriesRlc::chargeResonanceOmega() const {
    const double d = omega0() * omega0() - 0.5 * resistance * resistance / (inductance * inductance);
    return d > 0.0 ? std::sqrt(d) : 0.0;
}

OscillatorProblem SeriesRlc::toOscillator(double v0, double omega, double q0, double i0) const {
    OscillatorProblem p;
    p.mass = inductance;
    p.stiffness = 1.0 / capacitance;
    p.damping = resistance;
    p.forceAmplitude = v0;
    p.forceFrequency = omega;
    p.x0 = q0;
    p.v0 = i0;
    return p;
}

}  // namespace pl::electro
