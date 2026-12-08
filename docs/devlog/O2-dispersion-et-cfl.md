# O2 : dispersion numérique et condition CFL

Commits : `0b65279` (cœur et tests), `8ad94ab` (module). Date : 2026-10-10. `--sim 14`.

## Objectif

Comprendre ce que la grille fait aux ondes : elle les ralentit (dispersion numérique) et, au-delà d'un pas de temps limite, elle explose (condition CFL). Ces formules servent ensuite dans tous les modules suivants (Snell de la grille en O3, phase de la grille en O4, Doppler de la grille en O5).

## Physique

Une onde plane est solution **exacte** du saute-mouton : `sin(ω dt / 2) = C sin(k dx / 2)` en 1D, `sin²(ω dt / 2) = C² [sin²(kx dx / 2) + sin²(ky dx / 2)]` en 2D. Avec `x = k dx` : `v_phase / c = 2 asin(C sin(x/2)) / (C x) ≈ 1 − (1 − C²) x² / 24`, `v_groupe / c = cos(x/2) / √(1 − C² sin²(x/2))`. À `C = 1` en 1D, `v_phase = v_groupe = c` exactement. Stabilité de von Neumann : facteur de croissance `|b| + √(b² − 1)`, `b = 1 − 2 C² s²`.

## Résultats mesurés

- Formules : à `C = 1`, phase et groupe valent c à 1e-14 ; dérivée de ω contre vitesse de groupe à 1e-8.
- **Vitesse de groupe d'un paquet** : écart à la formule −1,2e-15 (`C = 1`), −9,9e-6 (0,9), −2,4e-5 (0,5).
- **Vitesse de phase lue dans le spectre** d'un mode : écarts de 1,6e-7 à 1,9e-6.
- **Anisotropie 2D** (`C = 0,65`) : 0,960058 sur l'axe, 0,994527 en diagonale, formule = mesure à 1e-7 ; à `C = 1/√2` la diagonale est exacte à l'ordre dominant.
- **Croissance de l'instabilité** : 1,442964 mesuré pour 1,442964 prévu (1D, `C = 1,02`) ; 3,433275 (`C = 1,2`) ; 2D 2,450844 : accord à 6 chiffres.
- **L'erreur d'une bosse est proportionnelle à `(1 − C²)`** : rapports 1,280 / 0,254 / 0,027 contre 1,280 / 0,253 / 0,027 prévus.

## Ce que la mesure a corrigé

- Les vitesses de groupe mesurées étaient fausses de 1,5e-2 au début : ce n'était pas la grille, mais l'**état initial**. `setInitial` donne une vitesse initiale au sens continu, ce qui laisse 8 % d'onde de retour à 6 cases par longueur d'onde. D'où `Wave1D::setStates(previous, current)` : un paquet cohérent avec la relation de dispersion de la grille.

## Pièges rencontrés

- Garder les paquets à au moins 8 largeurs des murs (à 5 largeurs, la queue gaussienne donnait exactement l'écart mesuré).
- Un mode stable qui oscille n'a pas d'amplitude instantanée constante : tester l'énergie.
- La croissance d'une instabilité mesurée avec une éponge est plus faible que la formule (l'éponge amortit les ondes courtes) : mesurer avec des bords fixes.

## Vérification

`testDispersionFormulas`, `testSetStatesShift`, `testGroupVelocity`, `testPhaseVelocityFromSpectrum`, `testAnisotropy2D`, `testGrowthRates`, `testDispersionErrorConstant`.

## Taille

11 fichiers, 1079 lignes ajoutées.
