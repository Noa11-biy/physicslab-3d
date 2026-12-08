# O4 : fentes de Young et diffraction

Commits : `30858be` (cœur, tests, GPU), `b405d1e` (module). Date : 2026-10-13. `--sim 16`, `--gpu-test` [5].

## Objectif

Une onde plane traverse un écran percé de 1 à 5 fentes : diffraction par une fente, franges de Young, réseau. Comparer à Fraunhofer (champ lointain) et comprendre chaque écart.

## Physique et nouvelles briques

- **Écran** : un masque de noeuds dont toutes les faces ont un coefficient **nul** (mur rigide, `du/dn = 0`). Un noeud d'épaisseur suffit, l'énergie reste conservée, et le GPU n'a rien à changer : il lit les coefficients des faces.
- **Source en ligne** : une ligne de sources en phase, donc une onde plane d'amplitude `A dx / (2 c² sin(k dx))` sur la grille.
- **Théorie** : `I(θ) / I(0) = sinc²(π b sin θ / λ) × [sin(Nφ) / (N sin φ)]²`, `φ = π a sin θ / λ` ; FFT de l'ouverture ; intégrale de Rayleigh-Sommerfeld (valable à toute distance) ; la même intégrale avec la **phase de la grille** (`RayPhase2D` : phase stationnaire le long de la vitesse de groupe).
- **Mesure de l'intensité** : détection synchrone (fenêtre de Hann) dans les tests ; dans le module, quatre instantanés espacés d'un quart de période, `A = √((u0 − u2)² + (u1 − u3)²) / 2`.

## Résultats mesurés

- Écran troué : énergie conservée à 1,1e-14 ; écran plein : l'autre côté reste à **0 exactement**, en double comme en float.
- Source en ligne : amplitude mesurée 0,084357 pour 0,084303 prévu par la formule de la grille (rapport 1,00063) ; le continu `A / (2cω)` est 6 % trop bas.
- FFT de l'ouverture contre la formule : 8,4e-4 ; minima 0,125 / 0,375 / 0,5 / 0,625 / 0,875 exacts.
- **Franges mesurées sur un arc de 22 λ** (10 cases par λ) : premier minimum à sin θ = 0,1338 contre 0,1238 prévu (**+8,1 %**). Avec la phase de la grille : écart au plus 0,0024 / 0,0038 / 0,0055 en sin θ (fente simple, a = 4, a = 6). À 20 cases par λ, le décalage tombe à +2,7 %.
- GPU contre CPU : écran à deux fentes et source en ligne, L2 9,2e-7.
- Module (D = 12 m) : interfrange 3,21 à 3,24 m contre 3,02 m (continu) et 3,20 m (phase de la grille).

## Ce que la mesure a corrigé

- Le décalage de 8 % des franges venait de l'**anisotropie de la grille**, pas de l'écran. Preuve : deux sources ponctuelles dans le vide donnent le même décalage, et la phase stationnaire de la grille le prédit à 4 chiffres (0,1346 et 0,3907 pour les deux).
- Cinq fentes à 12 m ne donnent pas le réseau de Fraunhofer : nombre de Fresnel 27, on est en **champ proche** (effet Talbot). La courbe de Rayleigh-Sommerfeld avec la phase de la grille, elle, colle à la mesure.

## Pièges rencontrés

- L'outil Bash dé-échappe `\n` dans le texte d'une commande : des chaînes C++ ont été cassées ; écrire les scripts avec l'outil Write.
- Un `str.replace` Python sur une chaîne trop courte a modifié un test d'O3 : ne contrôler que des ajouts dans `git diff`.
- Exiger une profondeur pour les minima (< 30 % du maximum) ; ignorer le minimum dégénéré où le zéro de la fente coïncide avec un minimum du réseau.

## Vérification

`testWallEnergyAndOpacity`, `testLockIn`, `testFraunhoferFormula`, `testLineSourcePlane`, `testYoungFringes` ; `--gpu-test` [5].

## Taille

17 fichiers, 1379 lignes ajoutées.
