# Devlog du domaine Électrodynamique (E0 à E6)

> Le devlog couvre trois domaines : [Mécanique](README.md), [Ondes](Ondes.md) et **Électrodynamique** (ce fichier).

Journal de développement de PhysicsLab 3D pour le domaine **Électrodynamique**, écrit en fin de domaine (2026-12-10). Un fichier par module ; ce fichier donne la vue d'ensemble, ce que les mesures ont **corrigé**, le fil rouge et comment tout revérifier.

Provenance des chiffres : exécution réelle, relevée module par module dans `docs/PASSATION.md` (section 2). Les bornes sont vérifiées en continu par sept exécutables de test (`test_electro`, `test_poisson`, `test_coulomb`, `test_biot`, `test_fdtd`, `test_rlc`, `test_dipole`, 1422 lignes) qui passent tous, plus `--gpu-test` [6].

## Les modules

| Module | Contenu | `--sim` | Commits | Fichier |
|---|---|---|---|---|
| E0 | force de Lorentz, méthode de Boris contre Euler et RK4, hélice et dérive E x B | 18 | `ffe841e` | [E0-lorentz-et-boris.md](E0-lorentz-et-boris.md) |
| E1 | bouteille magnétique : miroir, moment magnétique, cône de perte, rebond harmonique | 19 | `9d2980d` | [E1-bouteille-magnetique.md](E1-bouteille-magnetique.md) |
| E2 | équation de Poisson : Jacobi, Gauss-Seidel, SOR, multigrille | 20 | `8f0710c` | [E2-poisson.md](E2-poisson.md) |
| E2b | charges libres de Coulomb : Bohr, Rutherford, plasma, champ GPU | 21 | `fd624bf` | [E2b-coulomb-libre.md](E2b-coulomb-libre.md) |
| E3 | Biot-Savart : Helmholtz, solénoïde, lignes de champ | 22 | `a8542b7` | [E3-biot-savart.md](E3-biot-savart.md) |
| E4 | FDTD de Yee, interface de Fresnel, PML | 23 | `122e69f` | [E4-fdtd-et-pml.md](E4-fdtd-et-pml.md) |
| E5 | circuit RLC (le ressort de M2) | 24 | `d690959`, `692fd4a` | [E5-circuit-rlc.md](E5-circuit-rlc.md) |
| E6 | rayonnement d'un dipôle (FDTD axisymétrique) | 25 | `8862df2` | [E6-dipole-rayonnant.md](E6-dipole-rayonnant.md) |

## Chronologie

- **2026-12-09** : branche `module/electrodynamique` ; E0 à E5 dans la journée (mode « oui, enchaîne » à chaque module, feuille de route courte présentée avant E0).
- **2026-12-10** : correctif du commit de E5 qui ne compilait pas, puis E6, puis ce devlog.

La branche compte 9 commits depuis `main` avant ce devlog : 43 fichiers, environ 6100 lignes ajoutées (cœur, tests et 8 modules d'interface).

## La méthode, et ce qui a changé en route

Même méthode que les domaines précédents (dérivation, solution de référence, discrétisation, CPU `double`, validation, six niveaux, tests avant l'interface) avec trois ajouts :

1. **Le cœur d'un module est souvent un module précédent sous un autre nom.** E5 est le ressort de M2 (`toOscillator`), E2b est le N-corps de M7 (le shader de gravitation calcule le champ de Coulomb avec des charges signées), E0 réutilise les solveurs, E4 reprend la dispersion de la grille de O2.
2. **Vérifier chaque valeur de référence sur alphaXiv avant de coder**, et dire quand c'est un résultat de manuel mesuré contre sa propre formule (E2, E2b).
3. **Mesurer là où c'est fiable** : le travail de la source dans une maille singulière est faux de 14 % (E6) ; le flux de Poynting est juste à 0,2 %.

## Ce que la mesure a corrigé

| Module | Affirmation | Réalité mesurée |
|---|---|---|
| E0 | l'intégrateur qui conserve l'énergie est le plus précis | Boris conserve l'énergie à l'arrondi mais accumule une erreur de **phase** : 1 rayon de Larmor après 18 périodes à 20 pas par période (RK4 : 9,5e-3) |
| E1 | cyclotron et dérive E x B sont à faire ici | ils étaient déjà dans E0 ; E1 est devenu la bouteille magnétique |
| E2 | le condensateur plan donne `σ/ε0` | 0,89 de `σ/ε0` ; la formule des bandes de largeur finie donne 0,972 (la boîte à la terre fait le reste) |
| E2b | l'approche minimale de Rutherford suit la formule | 0,8 % trop petite : départ à distance finie ; vitesse et décalage corrigés pour les valeurs à l'infini |
| E2b | le GPU est toujours plus rapide | à N = 400, 0,99 ms par pas contre 0,51 ms au CPU (aller-retour par pas) |
| E3 | phrase du niveau 3 sur le champ de la Terre | absurde ; 0,899 mT = environ 18 fois le champ terrestre |
| E4 | dérive d'énergie de 5 à 17 % en cavité | fausse : E_n doit être apparié avec H_{n-1/2} et H_{n+1/2} ; vraie dérive 8e-15 |
| E4 | la formule de la PML donne la réflexion visée | juste à un facteur 1,1 à 1,6 ; l'écart croît quand la cible baisse |
| E5 | un commit « fait » | il ne compilait pas (accolade en trop) ; corrigé dans `692fd4a` |
| E6 | la puissance se lit sur le travail de la source | -14 % de la théorie ; le flux de Poynting donne 1,0019 |

## Le fil rouge : le cœur de calcul est réutilisable

Presque rien n'a été écrit deux fois : les solveurs de M1 (E0), l'oscillateur de M2 (E5), le N-corps GPU de M7 (E2b), la dispersion de O2 et la source en ligne de O4 (E4), la FFT de O0. Les modules E sont des **combinaisons** du même cœur `physicslab_core`. C'est la base du refactor prévu ensuite (éditeur façon Unreal et MATLAB, voir `docs/PASSATION.md` et la décision du 2026-12-10).

## Le GPU

E2b a validé le champ de Coulomb sur GPU en `float` contre le CPU en `double` (1,2e-6 à N = 4000) sans toucher au shader. Le pas de temps complet sur GPU n'est pas fait (le noyau de M7 suppose une accélération égale au champ).

## Comment tout revérifier

```bash
cmake --build build                                            # dossier build en MinGW Makefiles / Debug : ne pas repasser -G Ninja
ctest --test-dir build --output-on-failure                     # 9 tests, environ 55 s
for s in 18 19 20 21 22 23 24 25; do ./build/physicslab --smoke-test --sim $s --level 6; done
./build/physicslab --gpu-test                                  # cas [6] : champ de Coulomb GPU float contre CPU double
```

## Ce qui reste (détail dans `docs/PASSATION.md`, section 7)

- PML convolutive (CPML) et UPML ; polarisation TE_z ; Fresnel oblique et Snell en FDTD ; la **dette de l'éponge des Ondes** (une PML scalaire pour l'équation d'onde).
- Intégration complète des charges libres sur GPU ; arbre de Barnes-Hut.
- Conducteurs à l'intérieur du domaine de Poisson ; RLC parallèle ; dipôle magnétique et antennes réelles.
- Captures d'écran à refaire : E5 (régime forcé) et E6 (jamais vu à l'écran).

## Suite

Cours « L'électrodynamique par la simulation », roue des domaines, prompt de reprise, copie de la passation, puis merge dans `main` et tag `electrodynamique-1` (à confirmer). Ensuite : V2 en éditeur.
