# O5 : acoustique (tuyau d'orgue, effet Doppler)

Commits : `aa67c39` (cœur, tests, GPU), `149e3fc` (module). Date : 2026-12-08 (après une pause du projet du 2026-10-17 au 2026-12-08). `--sim 17`, `--gpu-test` [5].

## Objectif

Deux classiques de l'acoustique : les notes d'un tuyau d'orgue (avec la correction d'extrémité) et l'effet Doppler (avec le cône de Mach). Premier module dont les valeurs de référence ont été vérifiées dans la littérature avant de coder (alphaXiv).

## Physique et nouvelles briques

- **Solveur axisymétrique** (r, z) : un vrai tuyau 3D grâce à la symétrie de révolution, `p_tt = c² [ (1/r) ∂r(r ∂r p) + ∂z² p ]`. Volumes finis, cellules centrées en `r = (j + 1/2) h` : la face de l'axe a une aire nulle, aucune condition spéciale. Énergie discrète conservée (poids `r_j`), même limite de stabilité qu'en 2D. Parois pleines ou **infiniment minces** (faces fermées).
- **Tuyau** : `f_n = (2n − 1) c / 4L_eff` (bouché), `n c / 2L_eff` (ouvert), `L_eff = L + δ` par bout ouvert. La longueur effective se déduit du nombre d'onde de la grille le long de l'axe.
- **Sources mobiles** : une source ponctuelle est répartie sur ses 4 noeuds voisins (poids bilinéaires, somme 1), une ligne sur 2 colonnes ; mêmes noeuds et poids sur CPU et GPU.
- **Doppler de la grille** : `ω' = ω0 ± v k(ω')`, avec la relation de dispersion discrète d'O2.

## Sources

- R. M. Aarts, arXiv:2612.01816 (2026) : la correction d'extrémité statique d'un tuyau mince sans bride vaut **0,612701 a**, et non 0,6133 a comme publié par Levine et Schwinger (Phys. Rev. 73, 383, 1948) ; approximation sur 0 < ka < 3,8317 à 0,002 a près, utilisée comme référence.
- Tuyau à bride : 0,8216 a (Norris et Sheng, J. Sound Vib. 135, 85, 1989) ; Rayleigh 8 / (3π) = 0,849 a.

## Résultats mesurés

- Énergie axisymétrique conservée à 8,9e-15 sur 2000 pas (bloc plein et paroi mince).
- **Mode radial J0 d'un cylindre** : `k a` = 3,795157 / 3,822552 / 3,829418 pour 8 / 16 / 32 cellules par rayon (x1 = 3,831706), rapports d'erreur 3,99 et 4,00 : **ordre 2 exact**.
- **Correction d'extrémité** (tuyau bouché sans bride, L = 0,3 m, a = 3 cm) : erreur d'ordre 1 (arête vive) ; après extrapolation de 6 et 12 cellules par rayon, **écart au plus 0,009 a** à la solution exacte pour n = 3 à 8 (ka de 0,74 à 2,26).
- **Doppler en ondes planes** : derrière la source, mesure = formule de la grille à 2e-7 près (le continu se trompe de 3e-4) ; devant, à 7,5e-4 près ; à v = 0,6 c le continu se trompe de 2,9 %.
- Source ponctuelle 2D (v = 0,4) : devant 6e-5, derrière 1,7e-3 (sillage 2D).
- GPU contre CPU : source supersonique et ligne mobile, L2 2,3e-6.
- Module : notes mesurées 267,3 / 805,4 / 1344,5 Hz… (6,5 % plus graves que `c / 4L` au fondamental) ; Doppler à v = 0,5 c : 2,023 Hz devant pour 2,0228 (grille) et 2,000 (continu).

## Ce que la mesure a corrigé

- La valeur « classique » 0,6133 a est fausse de 0,1 % (trouvé sur alphaXiv avant de coder).
- Le fondamental du tuyau est **faussé par l'éponge** : à 0,3 m de la bouche pour une longueur d'onde de 1,3 m, on est en champ proche. Le tuyau à bride a convergé vers environ 0,85 a au lieu de 0,82 et change de 15 % quand on double le domaine : **non validé**, il faut une vraie frontière absorbante (PML). Le piège de l'éponge d'O0 revient.
- Une paroi d'une cellule d'épaisseur (a / 6) donne 0,73 a au lieu de 0,61 : il faut la paroi mince, celle de Levine et Schwinger.
- Une source **immobile** en 1D donnait une fréquence fausse de 2e-3 : la réponse 1D est l'intégrale de la source (composante continue) et la traîne dispersive du front met des dizaines de secondes à passer. Il faut des fenêtres de mesure longues et loin du front.

## Pièges rencontrés

- `dopplerFrequencyGrid` rendait NaN à v = 0,6 : la fonction n'est pas monotone près de la coupure ; prendre la première racine au-dessus de ω0.
- Une éponge de 1 m pour des ondes de 1,5 m : −2 % sur la fréquence derrière la source ; 2 m : correct.
- Les tests d'ondes duraient 63 s en Debug : les fichiers d'ondes sont maintenant compilés en -O2 même en Debug (les assert restent actifs) ; 18 s avec O5.

## Vérification

`testAxiEnergy`, `testAxiRadialMode`, `testPipeEndCorrection`, `testDoppler` ; `--gpu-test` [5].

## Taille

15 fichiers, 1374 lignes ajoutées.
