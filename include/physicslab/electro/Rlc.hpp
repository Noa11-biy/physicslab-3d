// E5 : circuit RLC série. C'est exactement le ressort amorti forcé de M2 sous d'autres noms.
//
//   L q'' + R q' + q / C = V0 cos(w t)      <->      m x'' + c x' + k x = F0 cos(w t)
//   (L <-> m, R <-> c, 1/C <-> k, charge q <-> position x, courant i = q' <-> vitesse v, tension V0 <-> force F0)
//
// Grandeurs (tout est exact, à retrouver par la simulation) :
//   w0 = 1 / sqrt(L C)    gamma = R / (2 L)    Q = w0 / (2 gamma) = (1 / R) sqrt(L / C)    zeta = 1 / (2 Q)
//   régime libre sous-amorti : w_d = sqrt(w0^2 - gamma^2), enveloppe exp(-gamma t) ; w_d / gamma = sqrt(4 Q^2 - 1)
//   régime forcé permanent : impédance Z = R + j (L w - 1 / (C w)), |Z| = sqrt(R^2 + (L w - 1 / (C w))^2),
//       amplitude du courant I(w) = V0 / |Z| (maximale à w = w0 exactement : I = V0 / R, Z réel, courant en phase avec la tension),
//       déphasage tan(phi) = (L w - 1 / (C w)) / R  (le courant est en retard sur la tension si phi > 0),
//       amplitude de la charge q(w) = I(w) / w, maximale à w_q = sqrt(w0^2 - R^2 / (2 L^2)) (la tension de la capacité, q / C, aussi),
//       points à demi-puissance (I = I_max / sqrt 2) : w± = w0 (sqrt(1 + 1 / (4 Q^2)) ± 1 / (2 Q)), donc w+ - w- = R / L = w0 / Q et w+ w- = w0^2,
//       à ces points le déphasage vaut ±45°.
//   Énergie W = L i^2 / 2 + q^2 / (2 C) ; puissance dissipée R i^2 : dW/dt = -R i^2 + V i.
//   Vérifié contre l'expérience de Torriente-García et al., arXiv:2308.03315 (I_m = V0 / sqrt(R^2 + (L w - 1 / C w)^2), résonance à X_L = X_C).
#pragma once

#include "physicslab/mechanics/Oscillator.hpp"

namespace pl::electro {

struct SeriesRlc {
    double inductance = 10e-3;     // L [H]
    double resistance = 10.0;      // R [ohm]
    double capacitance = 100e-9;   // C [F]

    double omega0() const;                 // [rad/s]
    double frequency0() const;             // w0 / 2 pi [Hz]
    double gamma() const;                  // R / 2L [1/s]
    double quality() const;                // Q
    double dampedOmega() const;            // 0 si Q <= 1/2
    double bandwidth() const;              // R / L [rad/s]
    void halfPower(double& low, double& high) const;
    double impedance(double omega) const;                   // |Z| [ohm]
    double phase(double omega) const;                       // phi [rad], courant en retard si > 0
    double currentAmplitude(double omega, double v0) const;
    double chargeAmplitude(double omega, double v0) const;
    double chargeResonanceOmega() const;                    // 0 s'il n'y en a pas
    double storedEnergy(double q, double i) const { return 0.5 * inductance * i * i + 0.5 * q * q / capacitance; }

    // le même problème, vu comme le ressort de M2 (exact et intégrable par les solveurs de la Mécanique)
    OscillatorProblem toOscillator(double v0, double omega, double q0, double i0) const;
};

}  // namespace pl::electro
