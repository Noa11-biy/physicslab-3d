# PhysicsLab 3D

Moteur de simulation physique 3D temps réel, du collège au doctorat.
Chaque phénomène s'explique à **6 niveaux** : vulgarisation, intéressé, collège, lycée, étudiant (L1–L3), doctorant/chercheur.

## Objectifs

- Un « Unity/Unreal de la physique » : une catégorie par domaine, chacune avec ses simulations.
- Visualisation 3D temps réel (champs, particules, ondes, fluides, courbure de l'espace-temps).
- Équations, constantes et conditions initiales modifiables en direct.
- Physique proche du réel, sans approximation « arcade ».
- Outils annexes : tableau périodique, constantes fondamentales, convertisseur d'unités, graphes temps réel.

## Stack

| Élément    | Choix                                                   |
|------------|---------------------------------------------------------|
| Langage    | C++17, CMake                                            |
| Plateformes| Windows (MSYS2 mingw64) et Linux                        |
| Rendu / GPU| OpenGL 4.5 + compute shaders (GLFW + GLAD)              |
| Interface  | Dear ImGui (docking) + ImPlot                           |

Chaque simulation lourde a deux backends : un **CPU de référence en `double`** (validation) et un **GPU en `float`** (gros volumes). Le CPU vérifie que le GPU reste dans une tolérance définie.

## Compilation

Prérequis : compilateur C++17 (GCC via MSYS2 sous Windows), CMake ≥ 3.20, Ninja, pilote graphique OpenGL 4.5.

```bash
git clone --recurse-submodules https://github.com/Noa11-biy/physicslab-3d.git
cd physicslab-3d
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure   # tests de validation
./build/physicslab                           # lance l'application
./build/physicslab --level 5 --sim 4        # niveau pédagogique 5 (1 à 6), simulation 4 (1 à 25 : M1, M2, M3, M3b, M4a, M4b, M5a, M5b, M5c, M6, M7, O0, O1, O2, O3, O4, O5, E0, E1, E2, E2b, E3, E4, E5, E6)
./build/physicslab --gpu-test               # M7, O3 à O5 : compare les calculs du GPU (compute shaders : N corps, équation d'onde 2D, écran à fentes, sources mobiles) au CPU double, mesure les temps
```

Si le dépôt a été cloné sans `--recurse-submodules` : `git submodule update --init --recursive`.

## Structure du dépôt

```
include/physicslab/   en-têtes publics : core/ (maths, solveurs, monde), mechanics/ (problèmes de référence
                      avec solution exacte), waves/ (FFT, équation d'onde sur grille), render/ (OpenGL)
src/                  sources : core/, mechanics/, waves/, render/, app/ (fenêtre, interface, un module par simulation)
shaders/              *.comp, *.vert, *.frag
tests/                validations (invariants, solutions analytiques, écart CPU/GPU) : test_core (Mécanique), test_waves (Ondes)
tools/                scripts utilitaires (capture d'écran automatique pour vérifier l'interface)
third_party/          GLFW 3.4, ImGui 1.92 (docking), ImPlot 1.0 en sous-modules ; GLAD généré (GL 4.5 core)
docs/
  PASSATION.md        état du projet, règles de travail, pièges et prochaine étape (à lire pour reprendre)
  cours/              cours compilés par domaine (PDF / Word) : « La mécanique par la simulation »
  devlog/             journal de développement par module
  roue-des-domaines.html   page à ouvrir dans un navigateur : les 9 domaines, ce qui est prêt, ce qu'il reste à construire
```

## Feuille de route

Ordre de progression (cocher au fil des modules) :

- [x] Mécanique (terminée : devlog, cours et roue des domaines livrés ; fusionnée dans `main`, tag `mecanique-1`)
  - [x] M0 : socle (CMake, fenêtre, ImGui docking, maths, interface Solver, sélecteur de niveau)
  - [x] M1 : projectile avec frottement, comparaison Euler / Euler symplectique / Verlet / RK4 / RK45
  - [x] M2 : ressort-masse (libre, amorti, forcé, résonance)
  - [x] M3 : pendule simple (solution exacte elliptique) puis pendule double (chaos, exposant de Lyapunov)
  - [x] M4 : gravitation (Kepler à 2 corps avec précession numérique prédite ; N-corps : huit, triangle de Lagrange, amas chaotique)
  - [x] M5 : collisions et frottements (frottement sec de Coulomb ; chocs et rebonds ; berceau de Newton : contact de Hertz contre impulsions séquentielles)
  - [x] M6 : corps rigide (solides libres symétrique et asymétrique, toupie de Lagrange, intégrateurs d'orientation : Euler, RK4, groupe de Lie, découpage symplectique)
  - [x] M7 : N-corps sur GPU (compute shader, float ou double, kick-drift-kick sur GPU, comparaison au CPU double ; `--sim 11`, `--gpu-test`)
- [ ] Ondes (acoustique, optique), en cours sur la branche `module/ondes`
  - [x] O0 : socle (FFT, équation d'onde 1D et 2D en saute-mouton, bords fixe / libre / éponge, relief coloré ; `--sim 12`)
  - [x] O1 : corde vibrante (chaîne de masses intégrée par les solveurs de la Mécanique, modes propres f_n = n c / 2L, harmoniques absents, dispersion, spectre FFT ; `--sim 13`)
  - [x] O2 : dispersion numérique et condition CFL (vitesses de phase et de groupe de la grille, anisotropie 2D, convergence, instabilité mesurée ; `--sim 14`)
  - [x] O3 : cuve à ondes 2D, CPU `double` et GPU `float` (milieu à vitesse variable, source ponctuelle, réflexion et réfraction de Snell-Descartes, réflexion totale ; `--sim 15`, `--gpu-test`)
  - [x] O4 : fentes de Young et diffraction (écran à fentes, source en ligne, 1 à 5 fentes, théorie de Fraunhofer, intégrale de Rayleigh-Sommerfeld avec la phase de la grille ; `--sim 16`, `--gpu-test`)
  - [x] O5 : acoustique (tuyau d'orgue en 3D axisymétrique, correction d'extrémité contre Levine-Schwinger exact, effet Doppler et cône de Mach ; `--sim 17`, `--gpu-test`)
- [ ] Thermodynamique
- [ ] Électrodynamique (en cours, branche `module/electrodynamique`)
  - [x] E0 : particule chargée dans E et B uniformes, force de Lorentz, intégrateur de Boris contre Euler et RK4, solution exacte (hélice, dérive E×B) ; `--sim 18`
  - [x] E1 : bouteille magnétique (miroir, invariant adiabatique μ, cône de perte, rebond harmonique, flèches du champ, ensemble de particules) ; `--sim 19`
  - [x] E2 : électrostatique sur grille, équation de Poisson 2D par Jacobi, Gauss-Seidel, SOR et multigrille (charges, dipôle, condensateur plan, quadrupôle ; flux de Gauss, facteurs de convergence contre la théorie) ; `--sim 20`
  - [x] E2b : charges libres en interaction de Coulomb (atome de Bohr, diffusion de Rutherford, plasma de charges ± jusqu'à 4000, champ sur CPU double ou GPU float via le shader de gravitation) ; `--sim 21`, `--gpu-test` [6]
  - [x] E3 : champ magnétique des bobines (Biot-Savart : segments droits, boucle exacte par intégrales elliptiques, paire de Helmholtz, courants opposés, solénoïde, lignes de champ et flèches) ; `--sim 22`
  - [x] E4 : onde électromagnétique en FDTD (grille de Yee 1D et 2D TM_z, interface de Fresnel mesurée, couche absorbante PML de Bérenger contre mur conducteur) ; `--sim 23`
  - [x] E5 : circuit RLC série (même équation que le ressort de M2 : fréquence propre, facteur de qualité, résonance, bande passante, déphasage, bilan d'énergie, loi des mailles) ; `--sim 24`
  - [x] E6 : rayonnement d'un dipôle oscillant (FDTD à symétrie de révolution avec PML : puissance P = mu0 p0² w⁴ / 12 pi c, loi en w⁴, diagramme en sin²theta, champ proche et lointain) ; `--sim 25`
- [ ] Fluides
- [ ] Plasma
- [ ] Atomique / Quantique / Nucléaire
- [ ] Relativité / Astro / Cosmologie
- [ ] Domaines appliqués (vivant, santé, géophysique, climat)

À prévoir : une **notice d'utilisation** du logiciel (comment il marche : niveaux, navigation 3D, panneaux, options), distincte du cours de physique. Elle n'est pas encore écrite.

## Méthode par phénomène

1. Dérivation théorique à la main
2. Solution analytique d'un cas de référence
3. Discrétisation numérique (Euler / Verlet / RK4 ou schéma adapté)
4. Implémentation CPU `double`, puis GPU si le cas est lourd
5. Validation : invariants, comparaison à l'analytique, écart CPU/GPU
6. Déclinaison pédagogique sur les 6 niveaux

## Conventions Git

- Branche principale : `main`, toujours dans un état qui compile.
- Une branche par module : `module/<nom>` (ex. `module/mecanique`).
- Commits courts à l'impératif, préfixés : `feat:`, `fix:`, `docs:`, `refactor:`, `test:`, `build:`.
- Fin de module : merge dans `main` puis tag `v<module>-<n>` (ex. `mecanique-1`).

## Licence

Projet open source sous licence [MIT](LICENSE).
