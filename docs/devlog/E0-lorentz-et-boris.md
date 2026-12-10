# E0 : force de Lorentz et méthode de Boris

Commit : `ffe841e`. Date : 2026-12-09. `--sim 18`.

## Objectif

Socle de l'Électrodynamique : une particule chargée dans des champs E et B uniformes, intégrée par la méthode de Boris, comparée à Euler, RK4 et à la solution exacte (hélice, dérive E x B), en unités SI réelles (proton ou électron).

## Physique et nouvelles briques

- `electro/Lorentz` : `Particle`, `Fields`, `exactUniform` (hélice et dérive `E x B / B²`), `borisStep`, `lorentzRhs` pour les solveurs de la Mécanique.
- **Boris** : demi-dérive, kick de Boris (demi-impulsion de E, rotation d'angle `2 arctan(ωc Δt / 2)`, demi-impulsion de E), demi-dérive. Symétrique, ordre 2, rotation exacte donc `|v|` conservée en B pur.

## Sources

Wang, Zhang, Ye, Xu, arXiv:2503.18482 (angle de rotation, norme conservée, volume de l'espace des phases conservé, ordre 2) ; Qin et al., Phys. Plasmas 20, 084503 (2013).

## Résultats mesurés

- Proton dans 1 T : `ωc` = 9,57883e7 rad/s, T = 65,594 ns, rayon à 1e6 m/s = 1,044 cm.
- Solution exacte : résidu de l'EDO 2,7e-10 (E et B obliques) ; dérive E x B égale à E/B à 1e-12 pour q = ±1 et +7.
- Boris, B pur, 1e5 pas : `|v|/|v0| - 1` de 2,9e-14 (ωc Δt = 0,1) à 2,0e-11 (ωc Δt = 20) : arrondi accumulé, pas une erreur de méthode.
- Pentes de convergence : **2,000 (Boris)** et **4,000 (RK4)**.
- 200 périodes à 20 pas par période : énergie Boris -4,4e-14, **RK4 -5,14 %**, Euler explicite +3,2e163.
- Réversibilité aller-retour de 400 pas en champs variables : 8,2e-14.

## Ce que la mesure a corrigé

- **Boris conserve l'énergie, pas la phase** : à 20 pas par période la pulsation numérique vaut 0,99189 ωc, et l'écart de position atteint un rayon de Larmor après 18 périodes (RK4 : 9,5e-3). Le module l'affiche : le plus « conservatif » n'est pas le plus précis en position.

## Pièges rencontrés

- Une tolérance trop serrée sur `|v|` (1e-11) alors que l'arrondi s'accumule sur 1e5 pas.
- Le pas de Boris compte la position à mi-pas : les champs sont lus à mi-pas.

## Vérification

`tests/test_electro.cpp` (10 fonctions) ; `physicslab --smoke-test --sim 18`.

## Taille

10 fichiers, 892 lignes ajoutées.
