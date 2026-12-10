# E3 : champ magnétique des bobines (Biot-Savart)

Commit : `a8542b7`. Date : 2026-12-09. `--sim 22`.

## Objectif

Le champ d'un courant : fil, boucle, paire de Helmholtz, courants opposés, solénoïde, lignes de champ.

## Physique et nouvelles briques

- `electro/BiotSavart` : champ exact d'un segment droit (Hanson et Hirshman), boucle par polygone, boucle exacte par intégrales elliptiques (moyenne arithmético-géométrique), `helmholtzCenterField`, `solenoidCenterField`.
- **Polygone décalé** : sommets repoussés de `κ L²/12` vers l'extérieur : ordre 4 au lieu de 2.

## Sources

McGreivy, Zhu, Gunderson, Hudson, arXiv:2105.12522 (ordre 2 des sommets sur la boucle, ordre 4 décalés). `(4/5)^(3/2)` de Helmholtz : classique, mesuré.

## Résultats mesurés

- K(0,5) = 1,854074677301372 et E(0,5) = 1,350643881047675 à 1e-14 ; fil infini 1,2e-5 T à 1e-9 ; loi d'Ampère 3,76991121e-6 contre 3,76991118e-6.
- Boucle, polygones M = 16, 32, 64 : sommets sur la boucle pentes **2,02 et 2,00** ; décalés **3,99 et 4,00** (erreur 1,2e-6 à M = 64).
- **Helmholtz** : B au centre 0,715542 `μ0 N I / R` (formule 0,715541753) ; écart en z = 0,1 R : -1,139e-4 contre `-(144/125)(z/R)⁴` = -1,152e-4 ; courbure au centre -0,803 (d = 0,8 R), -9e-4 (d = R), +0,713 (d = 1,2 R).
- Solénoïde 400 spires : rapport mesure / formule **1,000000** ; dipôle lointain 0,99906.
- Paire de Maxwell (d = √3 R) : B(0) = 0, gradient uniforme à 4e-3 jusqu'à 0,3 R.
- Divergence 1,2e-9, rotationnel 9e-10 (différences finies).

## Ce que la mesure a corrigé

- Une phrase absurde du niveau 3 (« 20 fois moins que le champ de la Terre, multiplié par 18 ») : 0,899 mT, c'est environ 18 fois le champ terrestre.

## Pièges rencontrés

- Tolérances de test trop serrées sur la divergence et le rotationnel : l'erreur de troncature des différences finies domine.
- Le module utilise la boucle **exacte** (milliers d'évaluations pour les lignes de champ).

## Vérification

`tests/test_biot.cpp` (7 fonctions, 0,2 s).

## Taille

10 fichiers, 746 lignes ajoutées.
