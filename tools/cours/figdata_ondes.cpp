// Données des figures du cours « Les ondes par la simulation » : exécute les vrais solveurs du projet (physicslab_core) et écrit des CSV.
// Mêmes montages que tests/test_waves.cpp (c'est eux qui fixent les valeurs de référence). Usage : figdata_ondes <dossier de sortie>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "physicslab/waves/Acoustics.hpp"
#include "physicslab/waves/Diffraction.hpp"
#include "physicslab/waves/Dispersion.hpp"
#include "physicslab/waves/Fft.hpp"
#include "physicslab/waves/String.hpp"
#include "physicslab/waves/Wave.hpp"

using namespace pl::waves;
namespace dif = pl::waves::diffraction;
namespace dsp = pl::waves::dispersion;
namespace ac = pl::waves::acoustics;
static const double pi = 3.14159265358979323846;
static std::string g_dir = ".";

static std::FILE* open(const char* name) {
    std::FILE* f = std::fopen((g_dir + "/" + name).c_str(), "w");
    if (!f) std::exit(1);
    return f;
}

// 1. d'Alembert : une bosse se coupe en deux, se réfléchit sur un mur fixe (inversée)
static void dalembert() {
    Wave1DParams p;
    p.cells = 400;
    p.length = 2.0;
    p.speed = 1.0;
    p.cfl = 0.5;
    p.left = p.right = Edge::Fixed;
    Wave1D w(p);
    w.setInitial([](double x) { return std::exp(-0.5 * (x - 0.7) * (x - 0.7) / (0.08 * 0.08)); });
    const double times[] = {0.0, 0.4, 0.9, 1.5, 2.1};
    std::FILE* f = open("dalembert.csv");
    std::fprintf(f, "x");
    for (double t : times) std::fprintf(f, ",t%.1f", t);
    std::fprintf(f, "\n");
    std::vector<std::vector<double>> snaps;
    for (double t : times) {
        w.advance(std::lround(t / w.dt()) - w.steps());
        snaps.push_back(w.u());
    }
    for (int i = 0; i < w.points(); ++i) {
        std::fprintf(f, "%.5f", w.x(i));
        for (const auto& s : snaps) std::fprintf(f, ",%.6e", s[i]);
        std::fprintf(f, "\n");
    }
    std::fclose(f);
}

// 2. ordre 2 : erreur d'une bosse (d'Alembert exact) à C = 0,5, t = 0,8
static void order2() {
    std::FILE* f = open("order2.csv");
    std::fprintf(f, "cells,error\n");
    const double width = 0.1, L = 4.0;
    for (int cells : {100, 200, 400, 800, 1600}) {
        Wave1DParams p;
        p.cells = cells;
        p.length = L;
        p.speed = 1.0;
        p.cfl = 0.5;
        p.left = p.right = Edge::Fixed;
        Wave1D w(p);
        auto bump = [&](double x) { return std::exp(-0.5 * (x - 2.0) * (x - 2.0) / (width * width)); };
        w.setInitial(bump);
        w.advance(std::lround(0.8 / w.dt()));
        double err = 0.0;
        for (int i = 0; i < w.points(); ++i) {
            const double x = w.x(i), t = w.time();
            err = std::max(err, std::abs(w.u()[i] - 0.5 * (bump(x - t) + bump(x + t))));
        }
        std::fprintf(f, "%d,%.6e\n", cells, err);
    }
    std::fclose(f);
}

// 3. corde pincée au tiers : spectre du mouvement d'une masse (chaîne de 47 masses, solution exacte), harmoniques 3, 6, 9 absents
static void stringSpectrum() {
    StringProblem sp;
    sp.beads = 47;
    StringModes modes(sp);
    const std::vector<double> u0 = sp.pluck(1.0 / 3.0, 0.1), v0(47, 0.0);
    const int samples = 16384, bead = 14;
    std::vector<double> series(samples);
    for (int k = 0; k < samples; ++k) series[k] = modes.exact(u0, v0, k / 200.0)[bead - 1];
    double bin = 0.0;
    const std::vector<double> spec = windowedSpectrum(series, 200.0, 4, &bin);
    std::FILE* f = open("string_spectrum.csv");
    std::fprintf(f, "f,amp\n");
    double top = 0.0;
    for (std::size_t k = 0; k < spec.size() && k * bin <= 12.5; ++k) top = std::max(top, spec[k]);
    for (std::size_t k = 0; k < spec.size() && k * bin <= 12.5; ++k) std::fprintf(f, "%.5f,%.6e\n", k * bin, spec[k] / top);
    std::fclose(f);
    f = open("string_peaks.csv");
    std::fprintf(f, "n,f_measured,f_chain,f_continuum,amp_rel\n");
    for (int n = 1; n <= 9; ++n) {
        const double fc = sp.chainOmega(n) / (2.0 * pi);
        const double fm = peakFromSpectrum(spec, bin, fc, 0.1);
        const std::size_t idx = static_cast<std::size_t>(std::lround(fm / bin));
        std::fprintf(f, "%d,%.6f,%.6f,%.6f,%.6e\n", n, fm, fc, n * sp.fundamental(), spec[idx] / top);
    }
    std::fclose(f);
}

// 4. vitesse de phase du saute-mouton : formule pour quatre C, points mesurés (200 cases, C = 0,5, spectre d'un mode stationnaire)
static void phase() {
    std::FILE* f = open("phase_formula.csv");
    std::fprintf(f, "points_per_wavelength,c0.2,c0.5,c0.9,c1.0\n");
    for (double ppw = 3.2; ppw <= 60.0; ppw *= 1.04) {
        const double x = 2.0 * pi / ppw;
        std::fprintf(f, "%.5f,%.8f,%.8f,%.8f,%.8f\n", ppw, dsp::phaseRatio1D(x, 0.2), dsp::phaseRatio1D(x, 0.5), dsp::phaseRatio1D(x, 0.9), dsp::phaseRatio1D(x, 1.0));
    }
    std::fclose(f);
    f = open("phase_measured.csv");
    std::fprintf(f, "n,points_per_wavelength,measured,formula\n");
    for (int n : {10, 20, 40, 60, 80, 100, 120}) {
        Wave1DParams p;
        p.cells = 200;
        p.length = 1.0;
        p.speed = 1.0;
        p.cfl = 0.5;
        p.left = p.right = Edge::Fixed;
        Wave1D w(p);
        w.setInitial([&](double x) { return std::sin(n * pi * x); });
        std::vector<double> series;
        for (int k = 0; k < 8192; ++k) {
            w.step();
            series.push_back(w.u()[73]);  // pas un noeud d'un des modes testés (74 est un noeud de n = 100)
        }
        const double fCont = n * 1.0 / 2.0, fm = peakFrequency(series, 1.0 / w.dt(), fCont * dsp::phaseRatio1D(n * pi / 200.0, 0.5), 0.05);
        std::fprintf(f, "%d,%.5f,%.8f,%.8f\n", n, 400.0 / n, fm / fCont, dsp::phaseRatio1D(n * pi / 200.0, 0.5));
    }
    std::fclose(f);
}

// 5. anisotropie 2D : v_phase / c en fonction de la direction
static void anisotropy() {
    std::FILE* f = open("anisotropy.csv");
    std::fprintf(f, "theta_deg,x0.5,x1.0,x1.5\n");
    for (int d = 0; d <= 90; ++d) {
        const double th = d * pi / 180.0;
        std::fprintf(f, "%d,%.8f,%.8f,%.8f\n", d, dsp::phaseRatio2D(0.5, th, 0.6), dsp::phaseRatio2D(1.0, th, 0.6), dsp::phaseRatio2D(1.5, th, 0.6));
    }
    std::fclose(f);
}

// 6. source ponctuelle : amplitude des rides contre |H0(k r)| et 1 / sqrt(r) (montage de testPointSourceAmplitude)
static void ripples() {
    Wave2DParams p;
    p.cellsX = p.cellsY = 256;
    p.dx = 1.0 / 32.0;
    p.cfl = 0.6;
    p.left = p.right = p.bottom = p.top = Edge::Absorbing;
    p.spongeCells = 38;
    Wave2D w(p);
    const double lambda = 0.5, omega = 2.0 * pi / lambda, k = 2.0 * pi / lambda, period = 2.0 * pi / omega;
    PointSource s;
    s.x = s.y = 4.0;
    s.omega = omega;
    w.addSource(s);
    std::vector<double> radii;
    for (double r = 0.4; r <= 2.6001; r += 0.05) radii.push_back(r);
    std::vector<double> amp(radii.size(), 0.0);
    while (w.time() < 7.0) {
        w.step();
        if (w.time() > 7.0 - 3.0 * period)
            for (std::size_t m = 0; m < radii.size(); ++m) {
                const double x = 4.0 + radii[m];
                const int i = static_cast<int>(std::floor(x / p.dx)), j = 128;
                const double t = x / p.dx - i;
                const double v = (1 - t) * w.u()[w.index(i, j)] + t * w.u()[w.index(i + 1, j)];
                amp[m] = std::max(amp[m], std::abs(v));
            }
    }
    auto h0 = [&](double r) { return std::hypot(std::cyl_bessel_j(0.0, k * r), std::cyl_neumann(0.0, k * r)); };
    std::FILE* f = open("ripples.csv");
    std::fprintf(f, "r,amplitude,hankel,inv_sqrt\n");
    const std::size_t ref = 2;  // r = 0,5
    for (std::size_t m = 0; m < radii.size(); ++m)
        std::fprintf(f, "%.4f,%.6e,%.6e,%.6e\n", radii[m], amp[m], amp[ref] * h0(radii[m]) / h0(radii[ref]), amp[ref] * std::sqrt(radii[ref] / radii[m]));
    std::fclose(f);
}

// 7. réfraction : loi de Snell du continu et loi de la grille (omega et k_y conservés, vitesse de groupe), c2 / c1 = 0,7, 10 cases par lambda dans le milieu 1
static void snell() {
    const double ratio = 0.7, cfl1 = 0.5, cfl2 = cfl1 * ratio, kdx = 2.0 * pi / 10.0;
    std::FILE* f = open("snell.csv");
    std::fprintf(f, "theta1_deg,continuum,grid\n");
    for (double d = 1.0; d <= 44.0; d += 1.0) {
        const double th1 = d * pi / 180.0, kx = kdx * std::cos(th1), ky = kdx * std::sin(th1);
        const double wdt = dsp::omegaDt2D(kx, ky, cfl1);
        const double sy = std::sin(0.5 * ky), s2 = std::pow(std::sin(0.5 * wdt) / cfl2, 2.0) - sy * sy;
        double grid = std::nan("");
        if (s2 > 0.0 && s2 < 1.0) {
            double vx, vy;
            dsp::groupVelocity2D(2.0 * std::asin(std::sqrt(s2)), ky, cfl2, vx, vy);
            grid = std::atan2(vy, vx) * 180.0 / pi;
        }
        std::fprintf(f, "%.1f,%.5f,%.5f\n", d, std::asin(ratio * std::sin(th1)) * 180.0 / pi, grid);
    }
    std::fclose(f);
}

// 8. Young : arc de 22 m derrière l'écran (b = 2 m, a = 4 m, lambda = 1 m, 10 cases par lambda) et fente simple
static void young() {
    for (int slits : {2, 1}) {
        dif::SlitScreenSpec spec;
        spec.slits = slits;
        const double radius = 22.0;
        const dif::SlitScreen e = dif::makeSlitScreen(spec);
        Wave2D w(e.params);
        w.addLineSource(e.source);
        const double dt = w.dt();
        const long long window = std::lround(8.0 * 2.0 * pi / e.omega / dt), start = std::lround((spec.screenX - spec.sourceX + radius + 6.0) / dt);
        dif::LockIn lock(w.u().size(), e.omega, dt, window);
        for (long long n = 0; n < start + window; ++n) {
            w.step();
            if (n >= start) lock.add(w.u(), n + 1);
        }
        const std::vector<double> amp = lock.amplitude();
        const dsp::RayPhase2D ray(e.omega * dt, spec.cfl, spec.dx, 91);
        const double k = 2.0 * pi / dif::gridWavelength(e.omega, dt, spec.dx, spec.cfl);
        std::vector<double> sinTh, meas, grid, cont, frau;
        for (double deg = -55.0; deg <= 55.0001; deg += 0.25) {
            const double th = deg * pi / 180.0, px = e.centerX + radius * std::cos(th), py = e.centerY + radius * std::sin(th);
            sinTh.push_back(std::sin(th));
            const double a = dif::sampleField(amp, e.params.cellsX, e.params.cellsY, spec.dx, px, py);
            meas.push_back(a * a);
            const double g = dif::apertureAmplitudeGrid(e.aperture, spec.dx, ray, e.centerX, px, py);
            grid.push_back(g * g);
            const double c = dif::apertureAmplitude(e.aperture, spec.dx, k, e.centerX, px, py);
            cont.push_back(c * c);
            frau.push_back(dif::slitIntensity(e.slitWidth, e.pitch, slits, spec.lambda, std::sin(th)));
        }
        for (auto* v : {&meas, &grid, &cont}) {
            const double top = *std::max_element(v->begin(), v->end());
            for (double& x : *v) x /= top;
        }
        std::FILE* f = open(slits == 2 ? "young2.csv" : "young1.csv");
        std::fprintf(f, "sin_theta,measured,grid_rs,continuum_rs,fraunhofer\n");
        for (std::size_t i = 0; i < sinTh.size(); ++i) std::fprintf(f, "%.6f,%.6e,%.6e,%.6e,%.6e\n", sinTh[i], meas[i], grid[i], cont[i], frau[i]);
        std::fclose(f);
    }
}

// 9. tuyau : spectre (6 cellules par rayon, bouché, sans bride, paroi mince) et correction d'extrémité pour 6 et 12 cellules
static void pipe() {
    std::vector<std::vector<double>> delta;
    std::vector<double> kas;
    for (int cells : {6, 12}) {
        ac::PipeSpec s;
        s.cellsPerRadius = cells;
        s.flanged = false;
        s.closed = true;
        const ac::Pipe p = ac::makePipe(s);
        ac::AxisymmetricWave w(p.params);
        const double L = p.cells * p.h, a = p.radiusCells * p.h, zc = (p.firstCell + 0.25 * p.cells) * p.h;
        w.setInitial([&](double z, double r) { return (z > p.firstCell * p.h && z < p.mouthZ && r < a) ? std::exp(-0.5 * (z - zc) * (z - zc) / (a * a)) : 0.0; });
        const long long n = std::lround(0.06 / w.dt());
        std::vector<double> rec(static_cast<std::size_t>(n));
        for (long long k = 0; k < n; ++k) {
            w.step();
            rec[static_cast<std::size_t>(k)] = w.u()[w.index(p.probeI, p.probeJ)];
        }
        if (cells == 6) {
            double bin = 0.0;
            const std::vector<double> spec = windowedSpectrum(rec, 1.0 / w.dt(), 4, &bin);
            std::FILE* f = open("pipe_spectrum.csv");
            std::fprintf(f, "f,amp\n");
            double top = 0.0;
            for (std::size_t k = 0; k < spec.size() && k * bin <= 4500.0; ++k)
                if (k * bin > 100.0) top = std::max(top, spec[k]);
            for (std::size_t k = 0; k < spec.size() && k * bin <= 4500.0; ++k) std::fprintf(f, "%.3f,%.6e\n", k * bin, spec[k] / top);
            std::fclose(f);
            std::fprintf(stdout, "tuyau 6 cellules : L = %.4f m, a = %.4f m, f1 sans correction %.2f Hz\n", L, a, ac::pipeFrequency(1, L, 0.0, 343.0, true));
        }
        std::vector<double> d;
        kas.clear();
        for (int m = 1; m <= 8; ++m) {
            const double guess = ac::pipeFrequency(m, L, ac::kEndCorrectionUnflanged0 * a, 343.0, true);
            const double f = peakFrequency(rec, 1.0 / w.dt(), guess, 0.08);
            d.push_back((ac::effectiveLength(m, f, w.dt(), p.h, p.params.cfl, true) - L) / a);
            kas.push_back(2.0 * pi * f / 343.0 * a);
        }
        delta.push_back(d);
    }
    std::FILE* f = open("pipe_delta.csv");
    std::fprintf(f, "n,ka,delta6,delta12,extrapolated,exact\n");
    for (int m = 0; m < 8; ++m)
        std::fprintf(f, "%d,%.5f,%.5f,%.5f,%.5f,%.5f\n", m + 1, kas[m], delta[0][m], delta[1][m], 2.0 * delta[1][m] - delta[0][m], ac::endCorrectionUnflanged(kas[m]));
    std::fclose(f);
    f = open("pipe_curve.csv");
    std::fprintf(f, "ka,delta_over_a\n");
    for (double ka = 0.0; ka <= 3.8; ka += 0.02) std::fprintf(f, "%.3f,%.6f\n", ka, ac::endCorrectionUnflanged(ka));
    std::fclose(f);
}

// 10. Doppler en ondes planes (ligne source mobile dans un couloir de 160 m à bords libres) : fréquences devant et derrière
static void doppler() {
    Wave2DParams q;
    q.cellsX = 3200;
    q.cellsY = 8;
    q.dx = 0.05;
    q.cfl = 0.6;
    q.left = q.right = Edge::Absorbing;
    q.bottom = q.top = Edge::Free;
    q.spongeCells = 80;
    std::FILE* f = open("doppler.csv");
    std::fprintf(f, "v,side,measured,continuum,grid\n");
    for (double v : {0.1, 0.2, 0.3, 0.4, 0.5, 0.6}) {
        Wave2D w(q);
        LineSource s;
        s.x = 50.0;
        s.y0 = 0.0;
        s.y1 = 0.4;
        s.vx = v;
        s.omega = 2.0 * pi;
        w.addLineSource(s);
        std::vector<double> ahead, behind;
        while (w.time() < 150.0) {
            w.step();
            if (w.time() >= 110.0) ahead.push_back(w.u()[w.index(3000, 4)]);
            if (w.time() >= 70.0) behind.push_back(w.u()[w.index(200, 4)]);
        }
        for (int side = 0; side < 2; ++side) {
            const bool front = side == 0;
            const double fc = ac::dopplerFrequency(1.0, v, 1.0, front), fg = ac::dopplerFrequencyGrid(1.0, v, w.dt(), q.dx, q.cfl, front);
            std::fprintf(f, "%.1f,%s,%.6f,%.6f,%.6f\n", v, front ? "ahead" : "behind", peakFrequency(front ? ahead : behind, 1.0 / w.dt(), fc, 0.1), fc, fg);
        }
    }
    std::fclose(f);
}

int main(int argc, char** argv) {
    if (argc > 1) g_dir = argv[1];
    dalembert();
    order2();
    stringSpectrum();
    phase();
    anisotropy();
    snell();
    ripples();
    young();
    pipe();
    doppler();
    std::printf("figdata_ondes : OK\n");
}
