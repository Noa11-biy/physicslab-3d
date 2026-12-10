# E4 : ondes électromagnétiques en FDTD, interface de Fresnel, PML

Commit : `122e69f`. Date : 2026-12-09. `--sim 23`.

## Objectif

Le schéma de Yee en 1D et en 2D (TM_z), un diélectrique, l'interface de Fresnel mesurée, et la couche absorbante PML de Bérenger comparée à un mur conducteur. Cette PML est ce qu'il manquait aux Ondes (éponge qui réfléchit).

## Physique et nouvelles briques

- `electro/Fdtd` : `Yee1D` (E_z, H_y, permittivité, PML, énergie), `Yee2D` (TM_z, PML à champs séparés, bloc de diélectrique), `pmlSigmaMax`.
- Énergie de Yee : `1/2 ε E_n² + 1/2 μ0 H_{n+1/2} H_{n-1/2}`, **E à l'instant n et les deux H qui l'encadrent**.

## Sources

Saima et Intisar, arXiv:2607.17360 (PML à champs séparés, profil polynomial, `σ_max = -(m + 1) ln R(0) / (2 η L)`, limite de Courant 2D) ; Makarov et Shcheglov, arXiv:2512.14863 (Fresnel discret de Yee, écart d'ordre 2).

## Résultats mesurés

- Pas magique S = 1 : écart à la translation exacte **6,7e-16**.
- Cavité 1D (mode 5) : période à 6e-9 (S = 0,5) et 2e-8 (S = 0,9) de la formule de la grille ; la grille est 1,9e-4 et 4,9e-5 plus lente que l'exacte ; énergie à 8e-15.
- **Fresnel** (n = 1 vers 2) : r = **-0,33355** (-1/3), t = **0,66678** (2/3), R + T = 1,00044.
- **PML 1D** (10 mailles, ordre 3, fond conducteur) : cible 1e-2 mesurée 1,07e-2 ; 1e-3 mesurée 1,23e-3 ; 1e-4 mesurée 1,55e-4.
- Cavité 2D (mode (3,2)) : période à 3,6e-8 de la formule de la grille ; énergie à 8e-15.
- **PML 2D** : énergie restante après 900 pas, **1,000 avec parois conductrices, 7,6e-6 avec la PML**.

## Ce que la mesure a corrigé

- Une « dérive d'énergie » fausse de 5 à 17 % : j'appariais E_{n+1} avec les mauvais H. Corrigé en gardant E_n.
- Une pulsation « mesurée » 15 fois trop grande : la sonde était sur un noeud du mode propre.

## Pièges rencontrés

- La formule de Taflove est juste à un facteur 1,1 à 1,6 près ; l'écart grandit quand la cible baisse (réflexion numérique du profil de σ).
- La PML à champs séparés se dégrade en incidence rasante ; CPML et UPML non faites.
- La dette des Ondes (fondamental d'un tuyau) n'est **pas** réglée : cette PML est pour Maxwell, pas pour l'équation d'onde scalaire.

## Vérification

`tests/test_fdtd.cpp` (6 fonctions, 0,6 s).

## Taille

10 fichiers, 890 lignes ajoutées.
