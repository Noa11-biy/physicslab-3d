# O3 : cuve à ondes (milieu variable, Snell, Fresnel, GPU)

Commits : `74f1d5d` (CPU), `a4f2913` (GPU), `11c237b` (module). Date : 2026-10-10. `--sim 15`, `--gpu-test` [5].

## Objectif

Une cuve à ondes de profondeur variable, donc de vitesse variable c(x, y) : réfraction (Snell-Descartes), réflexion, réflexion totale, sources ponctuelles. Deuxième utilisation du GPU après M7 : un compute shader en float, vérifié par le CPU en double.

## Physique et schéma

`u_tt = div(c² grad u)`. Le saute-mouton utilise `c²` sur chaque face, égal à la **moyenne arithmétique** des `c²` des deux noeuds : c'est ce qui garde l'énergie discrète exactement conservée. Le pas de temps est fixé par la vitesse maximale. Le GPU reprend les coefficients des faces tels quels (trois tampons qui tournent) ; les sources sont calculées en double sur le CPU.

## Résultats mesurés

- **Énergie** avec c de 0,6 à 1,7 : dérive 3,6e-15 à 3,8e-15 sur 1500 pas.
- **Source ponctuelle** : `A(r) / |H0(kr)|` constant à 0,57 % (fonction de Hankel exacte), pente log-log −0,5017 (−1/2 attendu).
- **Réfraction d'un paquet** (θ1 = 20°, c1 = 1 → c2 = 0,7) : transmis 15,32° mesuré, 13,85° pour Snell du continu, **15,42° pour la loi de la grille**.
- **Énergie réfléchie** : la prédiction « paquet » (moyenne de `|R(θ)|²` sur le spectre angulaire) suit la mesure, alors que Fresnel en onde plane se trompe d'un facteur 4 près de l'angle critique (0,0227 mesuré, 0,0247 paquet, 0,0051 onde plane).
- **GPU float contre CPU double** : écart L2 1,0e-6 à 2,8e-6 sur quatre cas ; dérive float/double 9,6e-6 → 3,9e-5 de 2500 à 10 000 pas. Débit GPU environ 100 à 150 fois celui du CPU (build Debug).

## Ce que la mesure a corrigé

- « Snell du continu donne l'angle du faisceau » : **faux sur une grille**. La direction d'un faisceau est celle de la vitesse de **groupe**, qui s'écarte du vecteur d'onde (+1,5° à 7 cases par longueur d'onde). La loi de la grille (ω et k_y conservés, relation de dispersion discrète) prévoit l'angle à 0,1° près.

## Pièges rencontrés

- Un faisceau réfléchi de quelques % d'énergie n'a pas de centre fiable : ne pas afficher son angle sous 10 %.
- La zone « transmise » d'un test de réflexion totale doit commencer à 1 m de l'interface (onde évanescente).
- GPU : `glMemoryBarrier` après chaque pas ; tableaux uniformes interrogés par « nom[0] ».
- Le champ est singulier au noeud de la source : écrêter l'affichage, pas le calcul.
- CPU double à 5,7 ms par pas pour 75 000 noeuds en Debug : finesse plafonnée sur le CPU, cadence adaptée pour viser 8 à 18 ms par image.

## Vérification

`testVariableSpeedEnergy`, `testSpeedFieldUniform`, `testRefraction`, `testPointSourceAmplitude` ; `--gpu-test` [5].

## Taille

18 fichiers, 1640 lignes ajoutées.
