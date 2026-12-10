# E1 : bouteille magnétique, moment magnétique et cône de perte

Commit : `9d2980d`. Date : 2026-12-09. `--sim 19`.

## Objectif

Un champ non uniforme : miroir magnétique, invariant adiabatique, cône de perte, rebond. (Le cyclotron et la dérive E x B, prévus ici, étaient déjà dans E0.)

## Physique et nouvelles briques

- `electro/Bottle` : champ paraxial `B_z = B0 (1 + (R - 1)(z/L)²)`, `B_r = -(r/2) dB_z/dz` (`div B = 0`).
- Dans ce champ le centre-guide est un **oscillateur harmonique** : `ω_b = v sinα √(R - 1) / L`, point de rebroussement `z_m = L cotα / √(R - 1)`, période `2π L / (v sinα √(R - 1))`.
- Cône de perte : réflexion si `sin²α >= 1/R` ; fraction piégée `√((R - 1)/R)`.

## Sources

Einkemmer, Guerra, Li, Zepeda-Núñez, arXiv:2607.26479 § 3.2 : `μ = v⊥²/2B` invariant adiabatique, angle critique `arcsin(1/√R)`, fraction piégée `cos θc`.

## Résultats mesurés

- `div B` mesuré à 2,6e-12.
- α = 60°, R = 2 : `z_m` mesuré 34,634 contre 34,641 prévu ; période de rebond 435,29 contre 435,31 (-0,01 %) ; μ varie de 0,00 à +0,03 % ; `|v|` à 2,7e-15.
- Cône de perte, 300 particules : R = 2 fraction perdue **0,2933** (théorie 0,2929) ; R = 4 **0,1333** (0,1340) ; 0 particule mal classée sur 300.
- Application : 44 particules perdues sur 150 (29,3 % pour 29,3 %), `z_m` 2,308 m (prévu 2,309), μ jusqu'à +0,068 % à `r_L / L = 0,026`.

## Ce que la mesure a corrigé

- Rien de faux à corriger ici ; la prédiction harmonique exacte permet une comparaison à 1e-4, bien plus fine que « à peu près ».

## Pièges rencontrés

- Le champ paraxial n'est que du premier ordre en r : `rot B` n'est pas exactement nul (ordre `r/L²`), négligeable à cet ordre ; dit dans le niveau 6.
- Rayon de Larmor minuscule devant L : la scène dilate l'échelle radiale (x11) et le dit.

## Vérification

`testBottleDivergence`, `testBottleBounce`, `testBottleLossCone` dans `tests/test_electro.cpp`.

## Taille

10 fichiers, 612 lignes ajoutées.
