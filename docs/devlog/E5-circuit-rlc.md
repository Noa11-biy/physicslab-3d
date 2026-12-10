# E5 : circuit RLC

Commits : `d690959` (module et tests), `692fd4a` (correctif de compilation). Date : 2026-12-09 et 2026-12-10. `--sim 24`.

## Objectif

Le circuit RLC série : oscillations libres et forcées, résonance, facteur de qualité, bande passante, déphasage, bilan d'énergie, loi des mailles.

## Physique et nouvelles briques

- `electro/Rlc` : `SeriesRlc` ; `toOscillator` renvoie un `OscillatorProblem` de M2 (L = masse, R = frottement, 1/C = raideur, charge = position, courant = vitesse). **La solution exacte et les solveurs de la Mécanique servent tels quels.**

## Sources

Torriente-García et al., arXiv:2308.03315 (`I_m = U / √(R² + (Lω - 1/Cω)²)`, résonance à `X_L = X_C` ; L = 10,37 mH, C = 1 µF, R = 250 Ω).

## Résultats mesurés

- 10 mH, 100 nF, 10 ohm : ω0 = 31622,7766 rad/s, f0 = 5032,92 Hz, Q = 31,62278.
- Résidu de l'équation du circuit sur la solution exacte 1,9e-10 V0.
- Résonance du courant à ω0 (écart 2e-6) ; `I_max = V0/R` à 1e-9 ; points à demi-puissance : largeur = **R/L à 1e-12**, produit = ω0² à 1e-12 ; déphasage 0 à ω0 et **±45,0000°** aux points à demi-puissance.
- Résonance de la charge (Q = 1,58) à 0,89443 ω0 = `√(ω0² - R²/2L²)` = résonance de M2.
- Décroissance libre : `ω_d/γ = √(4Q² - 1)` à 1e-9 ; chaleur dissipée sur 20 pseudo-périodes égale à la perte d'énergie à **1e-6** près ; rapport de deux maxima 0,905418 = `exp(-γT)`.
- Expérience publiée : f0 = 1562,90 Hz, dans 1560,5 ± 5,9 Hz.

## Ce que la mesure a corrigé

- Rien de faux dans les résultats ; une erreur de ma part dans la procédure (voir ci-dessous).

## Pièges rencontrés

- **Un commit qui ne compilait pas** : le nettoyage d'une fonction inutilisée a laissé une accolade en trop, j'ai lancé les tests sur d'anciens binaires et commité. Corrigé dans `692fd4a` ; le commit cassé reste dans l'historique de la branche.
- Le régime forcé n'a pas été regardé à l'écran (capture tombée sur une autre fenêtre).

## Vérification

`tests/test_rlc.cpp` (5 fonctions) ; module `--smoke-test`.

## Taille

10 fichiers, 623 lignes ajoutées (+ le correctif).
