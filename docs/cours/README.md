# Cours compilés de PhysicsLab 3D

Trois cours, un par domaine terminé : **Mécanique** (M0 à M7), **Ondes** (O0 à O5) et **Électrodynamique** (E0 à E6). Même forme, mêmes six niveaux, même générateur.

## « La mécanique par la simulation »

Cours à **six niveaux** (vulgarisation, intéressé, collège, lycée, étudiant L1-L3, doctorant/chercheur) pour expliquer à des non-initiés tout le domaine Mécanique de PhysicsLab 3D (modules M0 à M7), avec **64 exercices corrigés**.

| Fichier | Format | Usage |
|---|---|---|
| `La-mecanique-par-la-simulation.docx` | Word | version modifiable (table des matières à jour : clic droit sur la table, « Mettre à jour le champ », si vous changez la pagination) |
| `La-mecanique-par-la-simulation.pdf` | PDF, 75 pages | version à distribuer ou à projeter |

Contenu : avant-propos et mode d'emploi, 7 chapitres (calculer pas à pas ; le ressort ; le pendule et le chaos ; la gravitation ; frottements, chocs et rebonds ; les solides qui tournent ; mille étoiles sur une carte graphique), conclusion en dix idées, annexe A (corrigés), B (glossaire), C (formulaire et valeurs de référence), D (utiliser le logiciel), E (références).

Chaque chapitre déroule les six niveaux, un encadré « Dans le logiciel » avec une capture, des exercices rangés par niveau et un encadré « À retenir ». Les chiffres viennent de l'exécution du logiciel (voir `docs/devlog/`) ; les figures sont tracées à partir des solveurs du projet.

Le générateur (texte du cours, mise en page, figures, calcul des réponses) est dans `tools/cours/`.

## « Les ondes par la simulation »

Cours à six niveaux sur tout le domaine **Ondes** (modules O0 à O5), avec **47 exercices corrigés**.

| Fichier | Format | Usage |
|---|---|---|
| `Les-ondes-par-la-simulation.docx` | Word | version modifiable (mettre à jour la table des matières si la pagination change) |
| `Les-ondes-par-la-simulation.pdf` | PDF, 67 pages (environ 24 000 mots) | version à distribuer ou à projeter |

Contenu : avant-propos, 6 chapitres (une onde sur une grille ; la corde vibrante ; quand la grille ralentit les ondes ; la cuve à ondes, réflexion et réfraction ; deux fentes et la diffraction ; acoustique, tuyau d'orgue et effet Doppler), conclusion en dix idées, annexes A (corrigés), B (glossaire), C (formulaire), D (logiciel), E (références, dont R. M. Aarts, arXiv:2612.01816).

Les figures sont tracées à partir de vraies exécutions du logiciel (`tools/cours/figdata_ondes.cpp`), les réponses numériques sont recalculées par `tools/cours/exos_check_ondes.py`, les captures viennent de `tools/screenshot.ps1`. Le fil rouge du cours : une grille de calcul est un milieu, avec sa dispersion, son anisotropie et ses bords imparfaits.

## « L'électrodynamique par la simulation »

Cours à six niveaux sur tout le domaine **Électrodynamique** (modules E0 à E6, huit simulations 18 à 25), avec **48 exercices corrigés**.

| Fichier | Format | Usage |
|---|---|---|
| `L-electrodynamique-par-la-simulation.docx` | Word | version modifiable (mettre à jour la table des matières si la pagination change) |
| `L-electrodynamique-par-la-simulation.pdf` | PDF, 70 pages (environ 22 000 mots) | version à distribuer ou à projeter |

Contenu : avant-propos, 8 chapitres (une charge dans un champ : Lorentz et Boris ; la bouteille magnétique ; le potentiel et l'équation de Poisson ; les charges libres : Coulomb, atome et Rutherford ; le champ des courants : Biot-Savart et Helmholtz ; la lumière sur une grille : FDTD et couche absorbante ; le circuit RLC ; le dipôle qui rayonne), conclusion en dix idées, annexes A (corrigés), B (glossaire), C (formulaire), D (logiciel), E (références alphaXiv et classiques).

Les figures viennent de vraies exécutions des solveurs (`tools/cours/figdata_electro.cpp`), les réponses numériques sont recalculées par `tools/cours/exos_check_electro.py`, les captures de `tools/screenshot.ps1`. Le fil rouge : le cœur de calcul est réutilisé d'un domaine à l'autre (le RLC est le ressort de M2, le champ de Coulomb passe par le shader de gravitation de M7, la dispersion de Yee est celle de la corde et de la cuve), et chaque chiffre est mesuré, pas supposé.
