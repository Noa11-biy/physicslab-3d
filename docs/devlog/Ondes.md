# Devlog du domaine Ondes (O0 à O5)

Journal de développement de PhysicsLab 3D pour le domaine **Ondes**, écrit en fin de domaine (2026-12-08). Un fichier par module ; ce fichier donne la vue d'ensemble, ce que les mesures ont **corrigé**, le fil rouge du domaine et comment tout revérifier. Le devlog de la Mécanique est dans [README.md](README.md).

Provenance des chiffres : exécution réelle, relevée module par module dans `docs/PASSATION.md` (section 2). Au moment d'écrire ce devlog, `test_waves` a été relancé sur le code actuel (fichiers d'ondes compilés en -O2) : tout passe, et les valeurs clés coïncident (ordres 2,022 / 1,998 de d'Alembert, croissance de l'instabilité 1,442964, pente −0,5017 de la source ponctuelle, mode radial 3,829418, correction d'extrémité à 0,0091 a). Les dérives d'énergie à l'arrondi changent au dernier chiffre avec l'optimisation (par exemple 3,3e-15 au lieu de 3,7e-15) : seul l'ordre de grandeur compte.

## Les modules

| Module | Contenu | `--sim` | Commits | Fichier |
|---|---|---|---|---|
| O0 | socle : FFT, équation d'onde 1D et 2D (saute-mouton), bords fixe / libre / éponge, relief coloré | 12 | `558fee6`, `17e585d` | [O0-socle-ondes.md](O0-socle-ondes.md) |
| O1 | corde vibrante : chaîne de masses, modes propres, harmoniques absents, spectre | 13 | `274593a`, `b724a7b` | [O1-corde-vibrante.md](O1-corde-vibrante.md) |
| O2 | dispersion numérique et condition CFL | 14 | `0b65279`, `8ad94ab` | [O2-dispersion-et-cfl.md](O2-dispersion-et-cfl.md) |
| O3 | cuve à ondes : milieu variable, Snell, Fresnel, CPU double et GPU float | 15 | `74f1d5d`, `a4f2913`, `11c237b` | [O3-cuve-a-ondes.md](O3-cuve-a-ondes.md) |
| O4 | fentes de Young et diffraction : écran, source en ligne, Fraunhofer, Rayleigh-Sommerfeld | 16 | `30858be`, `b405d1e` | [O4-young-et-diffraction.md](O4-young-et-diffraction.md) |
| O5 | acoustique : tuyau d'orgue axisymétrique, correction d'extrémité, Doppler, cône de Mach | 17 | `aa67c39`, `149e3fc` | [O5-acoustique.md](O5-acoustique.md) |

## Chronologie

- **2026-10-09** : feuille de route du domaine validée par l'utilisateur, O0.
- **2026-10-10** : O1, O2, O3 (dont le GPU).
- **2026-10-12 et 13** : réécriture de l'historique git (suppression des lignes de co-auteur), remise à jour des hashes cités ; O4.
- **2026-10-17 au 2026-12-08** : projet en pause (un autre projet a pris le créneau).
- **2026-12-08** : reprise, O5, puis ce devlog.

La branche `module/ondes` compte 21 commits depuis `main`, ce devlog compris. Le domaine a ajouté environ 6400 lignes d'en-têtes, de sources et de shaders (6 modules d'interface), et `tests/test_waves.cpp` compte 41 fonctions de test sur 1770 lignes, plus les cas [5] de `--gpu-test`.

## La méthode, et ce qui a changé en route

La méthode de la Mécanique est restée la même : dérivation, solution de référence, discrétisation, CPU `double` puis GPU `float`, validation, six niveaux, tests avant l'interface. Trois ajouts sont venus du domaine :

1. **Comparer à la théorie de la grille, pas seulement à celle du continu.** Le saute-mouton a sa propre relation de dispersion, exacte (O2). Chaque module suivant en a tiré une loi « de la grille » : Snell de la grille (O3), phase de la grille (O4), Doppler de la grille (O5). On montre les deux : le continu pour la physique, la grille pour vérifier le code.
2. **Vérifier les valeurs de référence dans la littérature avant de coder** (O5, alphaXiv) : la valeur classique de la correction d'extrémité était fausse de 0,1 %.
3. **Les tests doivent rester rapides** : 63 s en Debug avant O5, 18 s après, en compilant les boucles de grille en -O2 même en Debug.

## Ce que la mesure a corrigé

| Module | Affirmation | Réalité mesurée |
|---|---|---|
| O0 | une éponge plus dure absorbe mieux | **faux** pour les grandes longueurs d'onde : elle se comporte comme un mur et réfléchit plus ; seule l'épaisseur aide |
| O1 | la chaîne de 400 masses s'écarte de la corde continue à cause du schéma | c'est la dispersion physique de la chaîne (modes aigus), pas une erreur |
| O2 | la grille fausse de 1,5 % la vitesse de groupe d'un paquet | c'était l'état initial (vitesse au sens continu, 8 % d'onde de retour) : `setStates` cohérent avec la grille |
| O3 | Snell du continu donne l'angle du faisceau | sur la grille le faisceau suit la vitesse de groupe : loi de la grille à 0,1° près, continu faux de 1,5° |
| O3 | l'énergie réfléchie suit Fresnel | pas près de l'angle critique : il faut moyenner sur le spectre angulaire du paquet (facteur 4) |
| O4 | les franges décalées de 8 % viennent de l'écran | elles viennent de l'**anisotropie** de la grille : deux sources dans le vide donnent le même décalage, prédit à 4 chiffres |
| O4 | 5 fentes à 12 m donnent le réseau de Fraunhofer | champ proche (Fresnel 27, Talbot) : Fraunhofer ne s'applique pas |
| O5 | correction d'extrémité 0,6133 a (Levine et Schwinger 1948) | 0,612701 a (Aarts 2026) ; mesuré à 0,009 a près sur les harmoniques |
| O5 | le fondamental du tuyau donne la meilleure mesure | il est faussé par l'éponge en champ proche ; le tuyau à bride n'est pas validé |
| O5 | une source immobile donne sa fréquence exacte au micro | en 1D, composante continue et traîne du front : 2e-3 d'erreur sur 12 s de mesure ; il faut des fenêtres longues |

## Le fil rouge : la grille est un milieu

Tout le domaine raconte la même chose : **une grille de calcul est un milieu matériel, avec sa dispersion, son anisotropie et ses bords imparfaits**.

1. **Dispersion** : les ondes courtes vont moins vite (O2). Elle déplace les fréquences d'une corde (O1), les fréquences Doppler (O5) et l'amplitude d'une source en ligne (O4 : 6 % à 10 cases par longueur d'onde).
2. **Anisotropie** : la vitesse dépend de la direction (O2). Elle tourne les faisceaux (O3) et décale les franges lointaines (O4 : 8 % à 22 longueurs d'onde).
3. **Bords** : l'éponge absorbe mal les grandes longueurs d'onde (O0). Elle fausse le fondamental d'un tuyau (O5) et la fréquence derrière une source (O5). Une vraie frontière absorbante (PML) est la dette principale du domaine.
4. **Mesure** : où et quand mesurer compte autant qu'en Mécanique (état initial cohérent, fenêtres loin des fronts, profondeur des minima, extrapolation de Richardson à l'ordre de l'erreur, 1 pour une arête vive).

## Le GPU

O3 a porté l'équation d'onde 2D sur un compute shader en `float` (un thread par noeud, trois tampons qui tournent). O4 et O5 n'ont rien changé au cœur du shader : un écran est un coefficient nul sur ses faces, une source mobile est une liste de noeuds et de poids calculés en `double` sur le CPU. L'écart GPU / CPU reste entre 5e-7 et 3e-6 dans tous les cas, et le GPU est environ 100 fois plus rapide que le CPU en Debug. Le tuyau axisymétrique d'O5 tourne sur le CPU seulement.

## Comment tout revérifier

```bash
cmake --build build                                            # dossier build en MinGW Makefiles / Debug : ne pas repasser -G Ninja
ctest --test-dir build --output-on-failure                     # « test_core : OK » et « test_waves : OK » (environ 25 s)
for s in 12 13 14 15 16 17; do ./build/physicslab --smoke-test --sim $s --level 6; done
./build/physicslab --gpu-test                                  # cas [5] : équation d'onde, écran, sources mobiles ; « gpu-test : OK »
```

## Ce qui reste (détail dans `docs/PASSATION.md`, section 7)

- **PML** (frontière absorbante parfaite) : pour le fondamental d'un tuyau, le tuyau à bride et le Doppler derrière la source.
- Tuyau à bride avec la dépendance en ka ; tuyau ouvert testé contre la théorie ; pertes visqueuses et thermiques aux parois ; tuyau soufflé (anche, biseau).
- O4 : distance d'observation réglable (passage du proche au lointain), carte d'intensité 2D, incidence oblique.
- Onglets « Explication » d'O4 et O5 non relus à l'écran ; tuyau axisymétrique sur GPU.

## Suite

Fin de domaine : cours compilé pour non-initiés, roue des domaines mise à jour, prompt de reprise court, copie complète de la passation dans le vault, puis merge dans `main` et tag `ondes-1` (à confirmer avec l'utilisateur, le dépôt est public).
