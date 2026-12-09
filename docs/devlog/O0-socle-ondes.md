# O0 : socle des ondes (FFT, équation d'onde 1D et 2D, bords)

Commits : `558fee6` (cœur et tests), `17e585d` (module). Date : 2026-10-09. `--sim 12`.

## Objectif

Poser les briques de tout le domaine : une FFT pour lire des fréquences, l'équation d'onde sur une grille en 1D et en 2D, trois sortes de bords, et une façon de dessiner un champ (relief coloré). Le menu de l'application est rangé par domaine à partir de ce module.

## Physique et schéma

`u_tt = c² Δu`, schéma « saute-mouton » : `u^{n+1} = 2u^n − u^{n−1} + C² Δu^n`, avec `C = c dt / dx` (nombre de Courant). C'est le Verlet des orbites appliqué à chaque case. L'état d'avant `u^{−1}` vient d'un développement de Taylor d'ordre 2. Bords : mur fixe (`u = 0`, l'onde revient inversée), bout libre (`du/dn = 0`, elle revient de même signe), éponge (`u_tt + 2σ u_t = c² Δu` devant un mur, `σ = σmax s^p`).

## Résultats mesurés

- **FFT** (Cooley-Tukey base 2) : écart à la DFT naïve 2,3e-14 (n = 256), aller-retour 8e-16, Parseval à l'arrondi ; gaussienne échantillonnée contre sa transformée continue : 2,2e-16.
- **Énergie discrète conservée exactement** (produit d'un instant par le précédent, poids ½ sur les bords libres) : dérive 1,5e-15 à 7e-15 sur 5000 pas en 1D, 3,3e-15 à 4,4e-15 sur 1500 pas en 2D.
- **Un mode propre de la grille est une solution exacte du schéma** : `sin²(ω dt / 2) = C² Σ sin²(k dx / 2)`, écart 4,7e-15 ; `ω/(ck) = 0,99996669` pour le premier mode, égal à la formule `1 − (1 − C²)(k dx)²/24`.
- **d'Alembert** : à `C = 1` le schéma 1D est exact (1,6e-15, rien à mesurer) ; à `C = 0,5`, erreurs 7,0e-3 / 1,7e-3 / 4,3e-4 pour 200 / 400 / 800 cases, **ordre 2,022 puis 1,998**.
- **Réflexions** (méthode des images) : 1,0e-14 à 1,5e-14.
- **Stabilité** : 1D `C = 1,02` explose (5e255), 2D `C = 0,72` explose (limite 1/√2 = 0,7071).
- **Éponge** : réglage retenu `R = 0,03`, profil linéaire ; résidu d'une bosse 8,9e-3 (couche de 0,6 m) puis 2,25e-3 (1,2 m), environ `(largeur / épaisseur)²`.

## Ce que la mesure a corrigé

- « Une éponge plus dure absorbe mieux » : **faux**. Pour une bosse (grandes longueurs d'onde) la zone devient suramortie et se comporte comme un mur : une éponge plus dure, ou un profil plus lisse, réfléchit **plus**. La formule de réflexion visée ne vaut que pour les ondes courtes ; seule l'épaisseur aide. Ce piège reviendra en O5.

## Pièges rencontrés

- À `C = 1` en 1D le schéma est exact : mesurer l'ordre à `C = 0,5` (même piège que la chute libre en M1).
- Le nombre de pas se calcule depuis le temps voulu (`lround(t / dt)`) : deux tests avaient 320 pas au lieu de 80.
- `std::max(m, NaN)` renvoie `m` : un calcul qui a explosé passait pour calme ; `maxAbs` propage les NaN.
- L'énergie instantanée « naïve » n'est conservée qu'à l'ordre 2 : il faut le produit `Du^n · Du^{n−1}`.

## Vérification

`tests/test_waves.cpp` (nouveau, un exécutable de test par domaine) : `testFft`, `testWave1DEnergy`, `testWave1DModes`, `testWave1DAlembert`, `testWave1DReflection`, `testWave1DSponge`, `testWave1DStability` et les équivalents 2D.

## Taille

14 fichiers, 1672 lignes ajoutées.
