// O5 : acoustique. Tuyau d'orgue (résonances, correction d'extrémité) et effet Doppler.
//
// Tuyau. La pression acoustique p obéit à p_tt = c² Δp. Un tuyau cylindrique de rayon a et de longueur L, fermé à un bout (paroi rigide : dp/dn = 0) et ouvert à
// l'autre, résonne à f_n = (2n - 1) c / (4 L_eff) (tuyau « bouché ») ; ouvert aux deux bouts, f_n = n c / (2 L_eff). L'extrémité ouverte n'est pas un noeud de pression
// exact : l'onde déborde du tuyau, qui se comporte comme s'il était allongé de la CORRECTION D'EXTRÉMITÉ delta, L_eff = L + delta (par bout ouvert).
//   - tuyau sans bride (paroi mince), ka -> 0 : delta = 0,612701 a. Levine et Schwinger (Phys. Rev. 73, 383, 1948) avaient publié 0,6133 a, trop grand de 0,1 % ;
//     valeur exacte et approximation sur toute la plage 0 < ka < 3,8317 : R. M. Aarts, arXiv:2612.01816 (2026), Eq. (12), écart < 0,002 a.
//   - tuyau débouchant dans une paroi infinie (bride, « flanged ») : delta = 0,8216 a (Norris et Sheng, J. Sound Vib. 135, 85, 1989) ; Rayleigh 8 / (3 pi) = 0,849 a
//     (piston uniforme, borne supérieure).
// Le calcul est AXISYMÉTRIQUE (coordonnées z le long du tuyau, r autour de l'axe) : c'est un vrai tuyau 3D, avec la même équation en coordonnées cylindriques
//     p_tt = c² [ (1/r) d/dr (r dp/dr) + d²p/dz² ],
// discrétisée en volumes finis (cellules centrées en r_j = (j + 1/2) h, faces radiales en r = j h : la face de l'axe a une aire nulle, aucune condition spéciale),
// saute-mouton comme Wave2D. Énergie discrète conservée exactement (poids r_j) ; stable pour C = c dt / h <= 1/sqrt(2) comme en 2D (même diagonale 4 C²).
#pragma once

#include <functional>
#include <vector>

namespace pl::waves::acoustics {

constexpr double kEndCorrectionUnflanged0 = 0.612701035929805;  // delta / a, tuyau sans bride, ka -> 0 (Aarts 2026, arXiv:2612.01816, Eq. 8)
constexpr double kEndCorrectionLevineSchwinger = 0.6133;          // valeur publiée en 1948, trop grande de 0,1 %
constexpr double kEndCorrectionFlanged0 = 0.8216;                 // delta / a, tuyau à bride, ka -> 0 (Norris et Sheng 1989)

// delta / a du tuyau sans bride pour 0 <= ka < 3,8317 (Aarts 2026, Eq. 12 et table I ; écart à la solution exacte < 0,002).
double endCorrectionUnflanged(double ka);

// ---------------------------------------------------------------- solveur axisymétrique ------

struct AxiParams {
    int cellsZ = 200, cellsR = 100;      // cellules (i = 0 .. cellsZ - 1 le long de z, j = 0 .. cellsR - 1 depuis l'axe)
    double h = 0.005;                    // côté d'une cellule [m]
    double speed = 343.0;                // c [m/s]
    double cfl = 0.6;                    // C = c dt / h <= 1/sqrt(2)
    std::vector<unsigned char> solid;    // 1 = cellule pleine (paroi rigide) ; rangé j * cellsZ + i ; vide = tout est fluide
    // Parois INFINIMENT minces : faces fermées (même rangement, vide = aucune). closedZ[k] ferme la face entre (i, j) et (i + 1, j), closedR[k] celle entre (i, j) et (i, j + 1).
    // C'est la géométrie de Levine et Schwinger (tuyau à paroi mince) ; une paroi d'une cellule d'épaisseur (a / 6) change déjà la correction d'extrémité.
    std::vector<unsigned char> closedZ, closedR;
    bool spongeZMin = false, spongeZMax = true, spongeRMax = true;   // couches absorbantes ; tous les bords sont rigides derrière
    int spongeCells = 30;
    double spongeReflection = 0.03;
};

class AxisymmetricWave {
public:
    explicit AxisymmetricWave(const AxiParams& params);

    const AxiParams& params() const { return p_; }
    int index(int i, int j) const { return j * p_.cellsZ + i; }
    double z(int i) const { return (i + 0.5) * p_.h; }
    double r(int j) const { return (j + 0.5) * p_.h; }
    double dt() const { return dt_; }
    long long steps() const { return steps_; }
    double time() const { return steps_ * dt_; }
    bool isSolid(int i, int j) const { return !p_.solid.empty() && p_.solid[index(i, j)] != 0; }
    const std::vector<double>& u() const { return cur_; }

    // Pression initiale p0(z, r) au repos (u^{-1} par Taylor d'ordre 2, comme Wave2D) ; les cellules pleines restent à 0.
    void setInitial(const std::function<double(double, double)>& p0);
    void step();
    void advance(long long n) { for (long long k = 0; k < n; ++k) step(); }
    // ½ Σ w (dp/dt)² + ½ Σ K (Dp^n)(Dp^{n-1}) / dt², w_j = r_j / h, avec les coefficients K du schéma : conservée exactement sans éponge (par radian, à un facteur près).
    double energy() const;

private:
    AxiParams p_;
    double dt_ = 0.0;
    long long steps_ = 0;
    std::vector<double> prev_, cur_, next_, sigma_, kz_, kr_, weight_;   // kz_ : face (i, i+1) ; kr_ : face (j, j+1) ; weight_ : r_j / h par ligne j
    double flux(const std::vector<double>& f, int i, int j) const;      // Σ K (f_voisin - f)
};

// ---------------------------------------------------------------- tuyau d'orgue ------

struct PipeSpec {
    double length = 0.3;          // L [m] (nombre entier de cellules)
    double radius = 0.03;         // a [m] (nombre entier de cellules)
    int cellsPerRadius = 6;       // h = a / cellsPerRadius
    bool closed = true;           // bouché (fermé à gauche) ou ouvert aux deux bouts
    bool flanged = true;          // bride (paroi infinie) à chaque bout ouvert, sinon paroi mince
    int wallCells = 0;            // épaisseur de la paroi d'un tuyau sans bride en cellules ; 0 = paroi infiniment mince (faces fermées)
    double outside = 0.3;         // fluide libre au-delà des bouts ouverts et autour du tuyau [m]
    double sponge = 0.15;         // épaisseur des éponges [m]
    double speed = 343.0;
    double cfl = 0.6;
};

struct Pipe {
    AxiParams params;
    double h = 0.0;
    int firstCell = 0, cells = 0;      // cellules du tuyau en z : firstCell .. firstCell + cells - 1
    int radiusCells = 0;
    double mouthZ = 0.0;               // plan de la bouche (droite) [m]
    int probeI = 0, probeJ = 0;        // micro : sur l'axe, au fond (bouché) ou à L/7 (ouvert)
};

Pipe makePipe(const PipeSpec& spec);

// Fréquence de résonance n (n >= 1) avec la correction delta par bout ouvert.
double pipeFrequency(int n, double length, double delta, double speed, bool closed);

// Longueur effective déduite d'une fréquence mesurée, avec le nombre d'onde de la GRILLE le long de z (k h = 2 asin(sin(w dt / 2) / C)) : bouché L_eff = (2n - 1) pi / (2 k),
// ouvert L_eff = n pi / k. La correction par bout ouvert est (L_eff - L) (bouché) ou (L_eff - L) / 2 (ouvert).
double effectiveLength(int n, double frequency, double dt, double h, double cfl, bool closed);

// ---------------------------------------------------------------- effet Doppler ------

// Source de fréquence f0 en mouvement à la vitesse v (vers l'observateur si ahead) dans un milieu au repos, observateur fixe : f' = f0 / (1 -+ v / c).
double dopplerFrequency(double f0, double v, double c, bool ahead);
// La même sur la grille 2D le long d'un axe : w' = w0 +- v k(w'), k(w) donné par sin(w dt / 2) = C sin(k dx / 2) (dispersion du saute-mouton, O2). Résolu par bissection.
double dopplerFrequencyGrid(double f0, double v, double dt, double dx, double cfl, bool ahead);

}  // namespace pl::waves::acoustics
