# E2 : équation de Poisson sur grille

Commit : `8f0710c`. Date : 2026-12-09. `--sim 20`.

## Objectif

L'électrostatique sur grille : potentiel de charges, champ, et quatre solveurs (Jacobi, Gauss-Seidel, SOR, multigrille) dont on compare le nombre d'itérations à la théorie.

## Physique et nouvelles briques

- `electro/Poisson` : stencil à 5 points sur N x N points intérieurs, Dirichlet (bord à la terre), fils chargés déposés par interpolation bilinéaire.
- Gauss-Seidel et SOR **rouge-noir** ; multigrille : cycle en V (2 pré-lissages, 1 post-lissage, restriction pondérée, interpolation bilinéaire).

## Sources

Briggs, Henson, McCormick, « A Multigrid Tutorial » ; Press et al. § 19.5 (résultats de manuel, **mesurés** contre la formule, non revérifiés sur alphaXiv).

## Résultats mesurés

- Solution fabriquée : erreur 3,219e-3 / 8,036e-4 / 2,008e-4 (N = 15, 31, 63), pentes **2,002 et 2,001**.
- Facteurs de réduction du résidu (N = 31) : Jacobi **0,99518** (théorie `cos(πh)` = 0,99518) ; Gauss-Seidel **0,99039** (0,99039) ; SOR 0,828 (ω - 1 = 0,821).
- Multigrille V(2,1) : 0,062 / 0,072 / 0,071 / 0,070 pour N = 15, 31, 63, 127 : **indépendant de N**.
- Loi de Gauss, fil de 1 nC/m : flux / (λ/ε0) = **1,00000** pour quatre contours.
- Condensateur plan : E au centre 100,5 V/m contre 103,4 pour deux bandes de largeur finie `(2σ/πε0) arctan(w/d)` (0,972) et 112,9 pour des plaques infinies.
- Dipôle dans l'application, 63 x 63 : Jacobi 3596 itérations, Gauss-Seidel 1851, SOR 150, **multigrille 5 cycles**.

## Ce que la mesure a corrigé

- Ma première attente (5 % de σ/ε0 pour le condensateur) était fausse : il fallait la formule des bandes de largeur finie.

## Pièges rencontrés

- La multigrille finissait avant d'être vue : un cycle toutes les 10 images.
- Pas de conducteur à l'intérieur du domaine (la multigrille avec masque est plus délicate).

## Vérification

`tests/test_poisson.cpp` (5 fonctions, 0,1 s).

## Taille

10 fichiers, 826 lignes ajoutées.
