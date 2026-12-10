# E6 : rayonnement d'un dipôle oscillant

Commit : `8862df2`. Date : 2026-12-10. `--sim 25`.

## Objectif

Un dipôle qui oscille émet des ondes : puissance rayonnée en `ω⁴`, diagramme en `sin²θ`, champ proche et lointain, par une FDTD à symétrie de révolution.

## Physique et nouvelles briques

- `Yee2DAxi` (dans `electro/Fdtd`) : E_r, E_z, H_phi, PML à champs séparés (H = H_r + H_z), dipôle ponctuel par un courant dans la maille de l'axe.
- `dipoleRadiatedPower`, `dipoleEquatorialEz` (champ complet au temps retardé, trois termes).

## Sources

Milonni et Maclay, arXiv:2408.05844 (champ du dipôle au temps retardé, formule de Larmor) ; Jackson § 9.2 : `P = μ0 p0² ω⁴ / (12π c)`.

## Résultats mesurés

(maille 1 mm, p0 = 1e-12 C m, 110 x 181 mailles, PML de 14 mailles, mesure sur 4 périodes après 8)

- λ = 24 mailles : puissance par le flux de Poynting à travers un cylindre fermé **4,22687e3 W contre 4,21906e3 W** (rapport 1,0019).
- Loi en ω⁴ (λ = 40, 30, 24, 18 mailles) : rapports 1,0075 / 1,0009 / 1,0019 / 1,0031 ; **pente 3,9952**.
- Diagramme à 2,5 λ : 15°, 30°, 45°, 60°, 75° : 0,0655, 0,2501, 0,5053, 0,7585, 0,9348 contre `sin²` = 0,0670, 0,2500, 0,5000, 0,7500, 0,9330 (écart max 0,0085).
- Champ à l'équateur à 2 λ : amplitude **0,9981** de l'exacte, phase à 0,019 rad.

## Ce que la mesure a corrigé

- Le travail de la source `-ṗ E_z` dans la maille singulière donnait **-583 W (-14 % de la théorie)** : non fiable. La puissance se mesure par le flux ; `sourcePower()` a été supprimée.

## Pièges rencontrés

- Les mailles de l'axe : le volume de la maille d'injection est `π (d/2)² d` ; nz impair pour un dipôle au centre.
- Vérification visuelle : aucune (module en `--smoke-test` seulement).

## Vérification

`tests/test_dipole.cpp` (3 fonctions, 0,6 s).

## Taille

10 fichiers, 676 lignes ajoutées.
