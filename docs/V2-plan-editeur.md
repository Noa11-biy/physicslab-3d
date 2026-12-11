# Plan V2 : l'éditeur PhysicsLab (une page, à valider avant de coder)

Brouillon du 2026-12-10. Rien n'est codé. Décisions déjà prises par l'utilisateur : voir PASSATION §6 (vision V2).

## But
Passer de « 25 simulations figées » à « un atelier où l'on compose, mesure et enseigne », sans jeter les modules : ils deviennent les **scènes par défaut**. Public : profs et élèves d'abord, **sans programmer**. Le script est un bonus (V2 tardive). L'outil doit aussi **fabriquer les cours** (aujourd'hui : `figdata_*.cpp` + `figures_*.py` + captures à la main).

## Constat sur le code existant (ce qui rend le plan réaliste)
- Les **cœurs** (`include/physicslab/*`) sont propres : un problème, un solveur, une référence exacte, des tests. Ils ne dépendent pas de l'interface.
- Les **modules** (`src/app/*Module.cpp`) sont, eux, monolithiques : curseurs, graphes et textes sont codés en dur dans une classe par simulation (interface `SimulationModule`). C'est là que se joue le refactor.
- ImGui en version docking + ImPlot sont déjà là : disposition libre des fenêtres, tracés interactifs, zéro nouvelle dépendance pour les étapes 1 et 2.

## Architecture visée (trois couches)
1. **Cœurs** (inchangés).
2. **Registre de grandeurs** (nouveau, petit) : chaque module déclare ses *paramètres* (nom, unité, bornes, valeur, niveaux où il apparaît) et ses *sorties* (séries temporelles, scalaires, champs). Tout l'éditeur ne parle qu'à ce registre. Les modules actuels continuent de fonctionner pendant la migration.
3. **Éditeur** : panneaux génériques construits sur le registre.

## Étapes (chacune livrable seule, testée, poussée)
| # | Étape | Ce que l'utilisateur voit | Taille |
|---|---|---|---|
| V0 | Registre de grandeurs + 2 modules migrés (oscillateur M2, RLC E5) | rien de neuf, mais la même simulation pilotée par le registre | petite |
| V1 | **Tracés et console de mesure** : panneau « Détails » généré (curseurs auto), graphes ImPlot libres (choisir x et y parmi les sorties, superposer, curseurs de lecture, export CSV/PNG) | style MATLAB sans code | moyenne |
| V2 | **Fichier de projet** (JSON : module + paramètres + disposition) et **mode sans fenêtre** `--run projet.json --export dossier/` | un prof enregistre une expérience ; les cours se génèrent par une commande au lieu de trois outils | moyenne |
| V3 | **Éditeur de scène** pilote : une scène de particules chargées/massives (Coulomb + gravitation partagent déjà l'interface `accelerations`) : ajouter, déplacer, charger, lancer | style Unreal, un seul type de scène d'abord | grosse |
| V4 | **Graphes de blocs** (Simulink) : source → système → mesure, pour circuits RLC et oscillateurs | glisser des blocs, relier | grosse |
| V5 | **Script** (console `>>`) : Lua 5.4 intégré, mêmes noms que le registre | pour qui veut vraiment programmer | moyenne |
| V6 | Migration du reste des 25 modules vers le registre, un domaine à la fois | | longue |

Ordre voulu : V0 → V1 → V2 apportent déjà 80 % de la valeur (mesurer, sauvegarder, générer les cours) avec peu de risque ; V3 à V5 sont les paris.

## Choix à valider
1. **Registre d'abord**, pas de réécriture des modules d'un coup (recommandé : on ne casse jamais les 25 simulations).
2. **Format de projet JSON** (lisible, versionné dans git) via une bibliothèque en-tête seule (nlohmann/json ou équivalent).
3. **Script = Lua** (petit, MIT, intégration simple) plutôt que Python (lourd à embarquer). Repoussé à V5.
4. **Graphes de blocs** : bibliothèque de nœuds ImGui (imnodes) plutôt que maison. À confirmer à V4, pas avant.
5. **Branche** `v2/editeur` ; la V1 actuelle reste sur `main` jusqu'à ce que V2 soit livrable.

## Risques
- La **scène éditable** (V3) est le vrai pari : chaque domaine a ses propres cas (grille FDTD, cuve à ondes, corps rigide) qui ne se ramènent pas à « une liste d'objets ». Parti pris : un seul type de scène d'abord (particules).
- Le **GPU** (float, pas de double sur Intel UHD) impose de garder deux chemins CPU/GPU dans le registre.
- **Pédagogie à 6 niveaux** : le registre doit porter la visibilité par niveau, sinon l'éditeur ruine le sélecteur de niveau qui fait l'identité du logiciel.
- Charge : V0 à V2 environ 3 à 4 sessions comme celles d'un domaine ; V3 à V5 chacune un domaine entier.
