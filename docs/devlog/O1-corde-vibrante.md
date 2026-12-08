# O1 : corde vibrante

Commits : `274593a` (cœur et tests), `b724a7b` (module). Date : 2026-10-10. `--sim 13`.

## Objectif

Relier la Mécanique et les Ondes : une corde est une chaîne de N masses reliées par des ressorts, intégrée par les solveurs de M1. Quand N grandit, on retrouve la corde continue, ses modes propres et ses harmoniques.

## Physique

Masses `m = μ a`, ressorts `k = T / a`, `a = L / (N + 1)`. Unités du module : `L = 1 m`, `T = 4 N`, `μ = 1 kg/m`, donc `c = 2 m/s` et `f1 = 1 Hz` (une corde « au ralenti »). Modes de la chaîne : `ω_n = 2 √(k/m) sin(nπ / (2(N + 1)))` ; corde continue : `f_n = n c / (2L)`. Solution exacte de la chaîne par transformée en sinus discrète.

## Résultats mesurés

- **Dispersion de la chaîne** : `ω_n / (nπc/L) = sin(t)/t` ; N = 50 : 0,99984190 (mode 1), 0,649044 (mode 50) ; N = 3000 : 1 à 1e-6.
- **Énergie par mode** : `Σ E_n / E − 1 = 2,2e-16`. Solution exacte contre RK45 serré : 4,4e-12.
- **Harmoniques absents** : pincement à L/3, modes 3, 6, 9 ≤ 7e-17 ; à L/2, modes pairs ≤ 6,3e-17.
- **Ordres des solveurs sur la chaîne** : Verlet 1,997 / 2,007 / 2,002, RK4 3,988 / 4,001 / 4,002 (erreurs 6,4e-6 → 1,6e-9) ; Euler symplectique vers 1.
- **Le Verlet de la chaîne EST le saute-mouton d'O0** : écart 4,6e-16.
- **Fréquences lues dans le spectre** du mouvement d'une masse (16 384 échantillons) : 0,999889 / 1,999116 / 2,997017 / 3,992931 / 4,986197 / 5,976157 Hz pour la chaîne (la corde continue donnerait 1 à 6) ; spectre de la solution exacte à 2,2e-6 près.
- **Pas limites** : Verlet `ω_max dt < 2`, RK4 `ω_max dt < 2√2` ; à 1,10 fois la limite, explosion (1e149 et 3e107 en 400 pas).

## Ce que la mesure a corrigé

- La différence chaîne contre corde continue (5,6e-4) n'est pas une erreur de schéma : c'est la **dispersion** des modes aigus de la chaîne (n ≳ 30).
- L'écart affiché à la solution exacte (2e-3 m) était un décalage de temps (exacte rafraîchie à 120 Hz) : l'écart réel est de 7,6e-5 m.

## Pièges rencontrés

- La fenêtre de recherche d'un pic doit être plus étroite que l'écart entre harmoniques (±20 % prenait le mode 4 pour le 5 ; ±10 % est bon jusqu'au mode 10).
- Pour que les harmoniques absents soient exactement nuls, le point de pincement doit tomber sur une masse (N + 1 multiple de 60).
- RK4 dissipe les modes aigus en `(ω dt)⁶` : 6e-3 d'énergie perdue en 4 s à `0,4 a/c` ; défaut `0,2 a/c`.
- Une FFT de 65 536 points par image est trop chère : spectre en cache, une seule FFT pour la courbe et les fréquences.

## Vérification

`testStringFormulas`, `testStringModes`, `testStringExact`, `testStringContinuum`, `testStringHarmonics`, `testStringSolvers`, `testStringStability`, `testStringIsLeapfrog`, `testStringFrequencies`.

## Taille

11 fichiers, 1169 lignes ajoutées.
