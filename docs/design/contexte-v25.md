# Contexte pour l'équipe design : V2.5, épuration de l'interface de PhysicsLab 3D

Rédigé le 2026-12-10 (décisions de l'utilisateur, étudiant, pas designer). À lire avant d'écrire `docs/design/brief.md`.

## Le produit
Logiciel de simulation physique 3D pédagogique, **bureau Windows**, C++17 + OpenGL 4.5 + **Dear ImGui (branche docking)** + ImPlot. 27 simulations (Mécanique, Ondes, Électrodynamique, éditeur de scène de particules, diagrammes de blocs). Public : profs de physique et élèves de tous niveaux, **sans programmation requise** ; interface **en français**. Chaque phénomène est expliqué à **6 niveaux** (1 Vulgarisation, 2 Intéressé, 3 Collège, 4 Lycée, 5 Étudiant, 6 Doctorant) : le sélecteur de niveau change textes, curseurs offerts, tableaux et courbes. Il fait l'identité du logiciel.

## Ce que l'utilisateur a décidé (réponses du 2026-12-10)
- **Référence** : l'interface d'Unreal Editor (page Epic « Unreal Editor Interface Overview »). Zones : Viewport au centre ; Outliner à droite (liste hiérarchique des objets) ; Details Panel (propriétés de la sélection) ; Toolbar en haut (enregistrer, lancer) ; Modes Panel à gauche (outils) ; Content Browser en bas (gestion des ressources).
- **Disposition choisie : « calque Unreal »** : haut = barre d'outils (Lecture / Pause / Recommencer, niveau pédagogique) ; gauche = choix de la simulation par domaine (rôle des Modes) ; centre = vue 3D ; droite = Outliner (particules, blocs) puis Détails ; bas = onglets Tracés, Console, Explication.
- **Ce qui gêne aujourd'hui** (tout coché) : trop de fenêtres ; doublons de réglages entre « Simulation » et « Détails » ; look général d'outil de développeur ; trouver une simulation (menu de 27 entrées sans recherche).
- **Périmètre** : épurer **+ un navigateur de simulations** (Content Browser) : vignettes des 27 simulations par domaine, recherche, favoris, projets récents. Pas d'annuler/refaire dans cette étape.
- **Outil** : l'équipe design (direction, maquettes Figma) ; l'implémentation se fait ensuite en ImGui (thème, espacements, disposition).

## Contraintes techniques de l'implémentation (ImGui, pas du web)
- Fenêtres ImGui **dockables** : disposition par défaut fabriquée avec `DockBuilder` (`Application.cpp`, `buildDefaultLayout`), enregistrée dans `imgui.ini`. Les zones Unreal se traduisent en nœuds de dock.
- Thème actuel dans `Application.cpp` (`initImGui`) : fond sombre bleu-gris, accent cyan (`ImGuiCol_*`). Une police unique (celle d'ImGui par défaut, mise à l'échelle `uiScale_`).
- Pas de CSS, pas d'images vectorielles dans l'interface, pas d'animations de transition : **couleurs, arrondis, espacements, tailles de police, icônes bitmap ou glyphes de police** seulement. Les vignettes du navigateur sont des images (à produire : captures automatiques `tools/screenshot.ps1` ou illustrations).
- Panneaux actuels (fenêtres ImGui) : Simulation (réglages du module), Explication (texte du niveau), Invariants (mesures), Graphes, Analyse, **Détails** et **Tracés** (générés depuis le registre de grandeurs), **Console** (script Lua), **Diagramme de blocs** (canevas flottant), menu Fichier / Simulation (27 entrées par domaine) / Fenêtre, sélecteur de niveau dans la barre de menu.
- Doublons à fusionner : pour les 25+ modules migrés au registre, « Simulation » et « Détails » affichent les mêmes curseurs.
- Écran de référence : portable avec Intel UHD, souvent 1920×1080 ou moins, échelle 125 %.

## Ce que le brief doit trancher (questions ouvertes pour l'équipe, à valider avec l'utilisateur)
1. Hiérarchie visuelle : que voit un élève de 12 ans au premier regard, que voit un doctorant ? Le niveau modifie-t-il aussi la densité de l'interface ?
2. Palette, typographie (une police embarquée ?), arrondis, densité, icônes.
3. Contenu et fonctionnement du navigateur de simulations (vignettes, domaines, recherche, favoris, récents) et son emplacement (panneau gauche, volet bas, ou plein écran à l'ouverture).
4. Quelles zones sont fixes, lesquelles se masquent (mode simple pour les élèves).

## Livrables attendus
`docs/design/brief.md` (direction, tokens, composants, écrans), maquettes Figma (disposition par défaut, navigateur, états), puis revue d'écrans réels une fois implémenté (captures : voir la règle de l'utilisateur sur les captures d'écran, ci-dessous).

## Règles de travail propres à cet utilisateur
Réponses courtes, en français ; il valide par « oui » ; ne le solliciter que pour ses décisions. **Captures d'écran** : `tools/screenshot.ps1` envoie de vrais clics de souris sur l'écran de l'utilisateur ; ne le lancer qu'avec son accord explicite.
