# E2b : charges libres, Coulomb, atome, Rutherford, plasma

Commit : `fd624bf`. Date : 2026-12-09. `--sim 21`, `--gpu-test` [6].

## Objectif

La dynamique de charges en interaction de Coulomb : l'orbite de type Bohr, la diffusion de Rutherford, un plasma de charges de signes opposés (jusqu'à 4000), le champ calculé sur CPU en double ou sur GPU en float.

## Physique et nouvelles briques

- `electro/Coulomb` : `fields` (champ en chaque charge, paires i < j), `potentialEnergy`, `CoulombProblem` (accélération `(q_i/m_i) E_i`), `circularPair`, `scattering`, `plasma`.
- **Réutilisation sans modifier M7** : le shader de gravitation calcule le champ de Coulomb avec `G = -k` et des charges signées à la place des masses ; son potentiel donne `1/2 Σ q_i V_i`. Centrage sur le barycentre désactivé (poids de somme nulle).

## Sources

Formules classiques de Kepler et de Rutherford (`tan(θ/2) = a/b`, `a = k q1 q2 / (μ v²)`) ; mesurées, non revérifiées sur alphaXiv.

## Résultats mesurés

- Somme des forces 1,9e-13 ; force = -gradient de l'énergie à 2,2e-9.
- **Orbite de Bohr** (proton et électron, a = a0, 20 tours, Verlet 4000 pas par tour) : T = 1,51942e-16 s à **8,2e-7** près ; énergie -13,60569 eV = -k e²/2a à 1e-12.
- **Rutherford** (alpha 5 MeV sur or, RK45 1e-11) : écart relatif 1,5e-4 (b = 0,2 a, 157,357°), 3,0e-4, **4,0e-4** (b = a, 89,964°), 2,9e-4, 1,1e-4.
- Plasma de 100 charges : énergie conservée à 1,8e-4, impulsion 2e-13, moment cinétique 5e-13.
- **GPU float contre CPU double** : champ 2,4e-7 (N = 2) à **1,2e-6** (N = 4000) ; énergie 2,7e-7 à 1,1e-6.
- Dans le module : à N = 400 le **GPU (0,99 ms par pas) est plus lent que le CPU (0,51 ms)** (aller-retour par pas) ; avantage vers le millier de charges.

## Ce que la mesure a corrigé

- L'approche minimale de Rutherford était 0,8 % trop petite : la particule partait à distance finie avec la vitesse asymptotique. Vitesse et décalage de départ corrigés pour que `v` et `b` soient les valeurs à l'infini.
- RK45 enjambait l'interaction en un seul pas quand la force est faible au départ : pas plafonné.

## Pièges rencontrés

- L'intégration complète sur GPU n'est pas faite : le noyau de pas de M7 suppose `a_i` = champ, sans le facteur `q_i/m_i`.

## Vérification

`tests/test_coulomb.cpp` (4 fonctions, 1,4 s) ; `--gpu-test` [6] ; module.

## Taille

11 fichiers, 881 lignes ajoutées.
