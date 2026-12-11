# Brief design V2.5 : PhysicsLab 3D, interface façon Unreal Editor + navigateur de simulations

Rédigé le 2026-12-11 par le Lead Design Engineer. Entrées : `docs/design/contexte-v25.md`, `src/app/Application.cpp` (`applyTheme`, `loadFont`, `drawMenuBar`, `buildDefaultLayout`, `buildUi`), `src/app/EditorPanels.cpp`, `SceneModule.cpp`, `BlockDiagramModule.cpp`, `SimulationModule.hpp`, `include/physicslab/core/Level.hpp`.
Cible : **Dear ImGui 1.92.9b (docking) + ImPlot**, bureau Windows, écran de référence 1920×1080 à 125 % (soit **1536×864 points logiques**), plancher 1366×768 à 125 % (**1093×614**). Toutes les tailles de ce brief sont en points logiques, multipliées par `uiScale_` à l'exécution.

---

## 1. Direction : « le banc d'instruments »

Le sujet est un laboratoire : on règle un montage, on lance, on mesure, on lit l'explication. L'interface doit ressembler à un **banc de mesure sobre**, pas à un outil de développeur ni à un site web. Trois conséquences :

1. **Surfaces graphite neutres** (sans la teinte bleue actuelle) : la couleur est réservée à ce qui compte, la vue 3D, la sélection et l'action principale. Aujourd'hui tout est cyan (boutons, en-têtes, onglets, curseurs), donc rien ne ressort ; c'est la première cause du « look outil de dev ».
2. **Les valeurs sont des lectures d'instrument** : grandeurs mesurées, temps, valeurs des curseurs et console en police à chasse fixe, unités toujours affichées.
3. **Le niveau est le bouton de réglage le plus visible après Lecture** : c'est l'identité du logiciel (un même phénomène, six profondeurs). Il vit dans la barre d'outils comme un sélecteur à 6 crans, pas dans un menu déroulant.

Chaque domaine physique a une **couleur de voie** (comme les voies d'un oscilloscope), utilisée seulement en pastille ou en liseré, jamais en aplat ni en texte d'état.

Alternative écartée : thème clair par défaut. Il serait meilleur sur un vidéoprojecteur en salle éclairée, mais la vue 3D (fond sombre, champs et particules lumineux) impose un cadre sombre. Un thème clair « Projection » est prévu en option (passe P6), à valider par l'utilisateur (voir § 11).

---

## 2. Palette (thème sombre, obligatoire)

Toutes les couleurs passent par une table de tokens unique (un fichier de thème) ; plus aucun `ImVec4(...)` littéral hors de ce fichier.

### 2.1 Surfaces et texte

| Token | Hex | Rôle | `ImGuiCol_*` |
|---|---|---|---|
| `bg.app` | `#121314` | fond du dockspace, interstices entre panneaux | `DockingEmptyBg`, `MenuBarBg` |
| `bg.panel` | `#1E1F22` | fond des panneaux, onglet actif | `WindowBg`, `ChildBg`, `TabSelected`, `TabDimmedSelected` |
| `bg.panel.header` | `#17181A` | barre d'onglets des panneaux, onglet inactif, barre d'outils, barre d'état | `TitleBg`, `TitleBgActive`, `Tab`, `TabDimmed` |
| `bg.input` | `#2A2C30` | champs, curseurs, cases | `FrameBg` |
| `bg.popup` | `#26282B` | menus, infobulles, combo | `PopupBg` |
| `border.subtle` | `#33363B` | séparations de panneaux, contour des cartes | `Border`, `Separator`, `TableBorderLight` |
| `border.strong` | `#4A4E55` | séparateur survolé, contour de champ actif | `SeparatorHovered`, `TableBorderStrong` |
| `text.primary` | `#E6E6E3` | texte courant | `Text` |
| `text.secondary` | `#A4A7AC` | libellés, sous-titres, unités | (via `PushStyleColor`) |
| `text.disabled` | `#6B6F75` | désactivé, indications | `TextDisabled` |
| `scrollbar.grab` | `#3A3D42` | | `ScrollbarGrab` (+ `.hover` `#484C52`, `.active` `#565A61`) |

Contrastes mesurés sur `bg.panel` : `text.primary` 13,4:1 ; `text.secondary` 6,3:1 ; `text.disabled` 3,0:1 (désactivé, exempté, mais jamais pour une information utile).

### 2.2 Accent et états interactifs (une famille de tokens par état)

| Token | Hex | Usage | `ImGuiCol_*` |
|---|---|---|---|
| `accent` | `#3D9BE0` | curseur de slider, case cochée, indicateur d'onglet actif (liseré 2 px) | `SliderGrab`, `CheckMark`, `TabSelectedOverline` |
| `accent.fill` | `#2A78B8` | bouton principal (Lecture/Pause), cran de niveau actif ; texte blanc dessus 4,6:1 | `ButtonActive` n'est **pas** utilisé pour ça (voir pressé) |
| `hover.frame` | `#33363B` | survol d'un champ / curseur | `FrameBgHovered` |
| `hover.button` | `#383B40` | survol d'un bouton secondaire | `ButtonHovered` |
| `hover.row` | `#2A2D31` | survol d'une ligne de liste ou d'une carte (neutre, jamais bleu) | `HeaderHovered` |
| `hover.primary` | `#3388CC` | survol du bouton principal | (PushStyleColor) |
| `pressed.frame` | `#3B3F45` | champ en cours d'édition | `FrameBgActive` |
| `pressed.button` | `#42464C` | bouton secondaire enfoncé | `ButtonActive` |
| `pressed.primary` | `#23679F` | bouton principal enfoncé (plus sombre, pas plus clair) | (PushStyleColor) |
| `pressed.grab` | `#6CB8F0` | curseur de slider tenu | `SliderGrabActive` |
| `selected` | `#22415C` | ligne ou carte sélectionnée (simulation active, particule choisie) | `Header`, `HeaderActive` |
| `selected.hover` | `#284C6B` | sélectionné + survolé | (PushStyleColor) |
| `focus.ring` | `#6CB8F0` | contour clavier (navigation Tab/flèches) | `NavCursor` |
| `disabled.alpha` | `0.45` | opacité des contrôles sous `BeginDisabled` | `style.DisabledAlpha` |
| `disabled.fill` | `#26282B` | fond de bouton désactivé | (PushStyleColor dans le composant) |
| `button` | `#2E3034` | bouton secondaire au repos | `Button` |

Règle : **survol = neutre plus clair ; sélection = bleu sombre ; focus = contour bleu clair ; pressé = plus sombre**. Ces quatre états restent distinguables entre eux, et « sélectionné + survolé » diffère de « sélectionné ».

### 2.3 Couleurs de voie (domaines)

| Token | Hex | Domaine | Contraste sur `bg.panel` |
|---|---|---|---|
| `domain.mecanique` | `#C9824A` (cuivre) | Mécanique, 11 simulations | 5,0:1 |
| `domain.ondes` | `#35B5A6` (sarcelle, cuve à ondes) | Ondes, 6 | 5,9:1 |
| `domain.electro` | `#D46A9F` (magenta, lignes de champ) | Électrodynamique, 8 | 4,6:1 |
| `domain.editeur` | `#9AA0A6` (acier) | Éditeur (particules, blocs), 2 | 6,1:1 |

Usage autorisé : pastille de 8 px devant un titre, liseré de 3 px en haut d'une vignette, chiffre du compteur dans les filtres. Interdit : fond de bouton, texte d'état, survol.

### 2.4 États de statut (toujours icône + mot, jamais la couleur seule)

| Token | Hex | Contraste | Exemple de texte réel |
|---|---|---|---|
| `status.success` | `#5CC47F` | 7,1:1 | « Enregistré : projet.json » |
| `status.warning` | `#E8B23A` | 8,0:1 | « Non tracées : E (longueur différente) » |
| `status.error` | `#F0706A` | 5,1:1 | « Erreur : console:3: attempt to call a nil value (field 'sett') » |
| `status.running` | `#5CC47F` | | barre d'état « En cours » |
| `status.paused` | `text.secondary` | | barre d'état « En pause » |

Distinction garantie : `domain.electro` et `status.error` sont proches en teinte ; c'est acceptable parce qu'un domaine n'apparaît jamais comme texte et qu'une erreur porte toujours l'icône `circle-alert` et le mot « Erreur ».

### 2.5 Tracés (ImPlot)

Fond du tracé = `bg.input`, grille = `border.subtle`, axes et libellés = `text.secondary`. Séries : palette ImPlot `Deep` remplacée par 6 couleurs dans l'ordre `#3D9BE0`, `#E8B23A`, `#5CC47F`, `#D46A9F`, `#35B5A6`, `#C9824A` (au-delà, ImPlot boucle). Le mode sombre est natif ; aucune série en `text.disabled`.

---

## 3. Typographie

**Paire : IBM Plex Sans (interface) + IBM Plex Mono (valeurs, unités, console, codes de simulation).**
Raison : une seule famille dessinée pour l'ingénierie, donc les deux voix (texte / mesure) se répondent sans friction ; chasse et formes nettes à petite taille ; `l`, `I` et `1` bien distincts (indispensable pour les symboles physiques) ; accents français complets ; licence SIL OFL (redistribuable dans un dépôt MIT). Segoe UI, aujourd'hui utilisée, n'existe pas hors Windows et ne donne aucune voix « mesure ».

| Token | Police | Taille | Usage |
|---|---|---|---|
| `type.title` | Plex Sans Medium | 18 | titre de la simulation (barre d'outils, en-tête d'Explication), titres de sections du navigateur |
| `type.body` | Plex Sans Regular | 15 | texte courant, libellés de curseurs, texte d'Explication |
| `type.label` | Plex Sans Medium | 15 | titres de sections dans Détails (`SeparatorText`), onglets, boutons |
| `type.small` | Plex Sans Regular | 13 | sous-titres de cartes, barre d'état, infobulles |
| `type.value` | Plex Mono Regular | 14 | valeurs numériques, unités, temps simulé, FPS, codes (`M3b`) |
| `type.code` | Plex Mono Regular | 14 | Console Lua (saisie et sortie) |

Minimum absolu : 13 points. Texte d'Explication : longueur de ligne bornée à 90 caractères (`PushTextWrapPos`), interligne par défaut d'ImGui.
Glyphes à couvrir (vérifier dans Plex Sans, sinon fusionner Segoe UI en repli avec `MergeMode`) : `θ ω λ μ ρ σ Ω Δ Φ ε ² ³ √ ≈ ± · × → ∞ ⊥ °`. ImGui 1.92 charge les glyphes à la demande : pas de plage à déclarer.

**Provenance** : dépôt officiel `github.com/IBM/plex`, page Releases, archives `ibm-plex-sans` et `ibm-plex-mono` ; ne garder que `IBMPlexSans-Regular.ttf`, `IBMPlexSans-Medium.ttf`, `IBMPlexMono-Regular.ttf` et `OFL.txt`, placés dans `assets/fonts/`. **Pas encore en local** : la session principale demande l'accord de l'utilisateur pour le téléchargement (nom, source, taille), puis le copie. Dans Figma : IBM Plex Sans et IBM Plex Mono sont disponibles via Google Fonts, rien à installer.

---

## 4. Espacements, arrondis, densité

Échelle de 4 : `space.1` 4, `space.2` 8, `space.3` 12, `space.4` 16, `space.6` 24.

| Style ImGui | Valeur | Token |
|---|---|---|
| `WindowPadding` | 12, 12 | `space.3` |
| `FramePadding` | 8, 5 | `space.2`, hauteur de contrôle 25–26 |
| `ItemSpacing` | 8, 6 | |
| `ItemInnerSpacing` | 6, 4 | |
| `CellPadding` | 6, 4 | |
| `IndentSpacing` | 16 | `space.4` |
| `ScrollbarSize` | 12 | |
| `GrabMinSize` | 12 | |
| `WindowBorderSize` | 1 (`border.subtle`) | les panneaux dockés se séparent par un trait, pas par du vide |
| `FrameBorderSize`, `TabBorderSize` | 0 | |
| `SeparatorTextBorderSize` | 1 | |
| `WindowRounding` | 0 | panneaux dockés à angles droits (calque Unreal) |
| `ChildRounding`, `FrameRounding`, `TabRounding` | 3 | `radius.sm` |
| `PopupRounding`, cartes du navigateur | 4 | `radius.md` |
| `GrabRounding`, `ScrollbarRounding` | 2 | `radius.xs` |

Aucun arrondi au-delà de 4. Aucune ombre (ImGui n'en fait pas, et on n'en simule pas). Cible de clic minimale : 26 de haut, 26 de large pour un bouton icône.

**Densité** : une seule densité (celle ci-dessus). Le niveau ne change **pas** la densité ni la disposition : un prof qui passe du niveau 2 au niveau 5 devant la classe ne doit pas voir les panneaux sauter. Le niveau change le **contenu** (textes, curseurs offerts via `minLevel` du registre, courbes, tableaux). La simplification de l'écran passe par le mode **Simple / Complet** (§ 6).

---

## 5. Icônes

**Lucide** (licence ISC), en police `lucide.ttf` fusionnée dans Plex Sans (`MergeMode`, même taille que le texte, `GlyphOffset` à ajuster). Trait unique, lisible à 15–18 points, cohérent avec Plex. Jamais d'emoji.
Jeu fermé (26) : `play`, `pause`, `rotate-ccw` (Recommencer), `layout-grid` (navigateur), `search`, `x`, `star`, `clock` (récents), `folder-open`, `save`, `chevron-right`, `chevron-down`, `list-tree` (Outliner), `sliders-horizontal` (Détails), `book-open` (Explication), `chart-line` (Tracés, Graphes), `terminal` (Console), `gauge` (Mesures), `chart-scatter` (Analyse), `cpu` (badge GPU), `plus`, `copy`, `trash-2`, `circle-check`, `triangle-alert`, `circle-alert`.
Tout bouton icône seul a une infobulle en français (« Recommencer (R) »).

**Provenance** : paquet npm `lucide-static` (dossier `font/` : `lucide.ttf` + table des points de code) ou archive « lucide-font » des Releases de `github.com/lucide-icons/lucide`, plus `LICENSE`. **Pas en local** : même procédure que les polices (accord de l'utilisateur, puis `assets/fonts/lucide.ttf`), et un en-tête `IconsLucide.hpp` écrit à la main avec les 26 points de code seulement. Dans Figma : bibliothèque communautaire « Lucide Icons » si le designer y a accès, sinon la session principale fournit les 26 SVG depuis lucide.dev.

---

## 6. Disposition par défaut (Complet)

```
┌ Menu : Fichier  Simulation  Fenêtre  Aide ────────────────────────────────────────────┐
├ Barre d'outils (40) ──────────────────────────────────────────────────────────────────┤
│ [grille] Simulations │ ● M3 Pendule simple │ [▶ Lecture] [⟲ Recommencer] │ Niveau [1][2][3][4][5][6] Lycée │ [Simple|Complet] │
├───────────────┬───────────────────────────────────────────────┬───────────────────────┤
│ Simulations   │                                               │ Outliner (35 %)       │
│ (240)         │              Vue 3D (nœud central)            │ (masqué si la simu    │
│ recherche     │                                               │  n'a ni scène ni blocs)│
│ Favoris       │                                               ├───────────────────────┤
│ Récents       │                                               │ Détails (65 %) (320)  │
│ Mécanique 11  │                                               │ Préréglages           │
│ Ondes 6       │                                               │ Paramètres            │
│ Électro 8     ├───────────────────────────────────────────────┤ Mesures               │
│ Éditeur 2     │ Explication │ Graphes │ Tracés │ Analyse │ Console  (30 %)      │
├───────────────┴───────────────────────────────────────────────┴───────────────────────┤
│ Barre d'état (24) : ● En cours  t = 12,40 s │ Enregistré : projet.json │ 60 i/s  CPU  │
└───────────────────────────────────────────────────────────────────────────────────────┘
```

À 1536×864 : vue 3D ≈ 976×520, soit **≥ 38 % de la fenêtre** (critère mesurable).

### 6.1 Barre d'outils (fixe, `BeginViewportSideBar` en haut, hauteur 40, fond `bg.panel.header`)
De gauche à droite :
1. Bouton `layout-grid` « Simulations » (ouvre le navigateur, `Ctrl+O`).
2. Simulation active : pastille de domaine + code en `type.value` + titre court en `type.title`. Clic = navigateur.
3. Groupe temps : **Lecture/Pause** (seul bouton `accent.fill` de l'écran, icône + mot, raccourci Espace), **Recommencer** (secondaire, `R`). Ces deux boutons quittent les panneaux des modules (`SceneModule.cpp:309-311`, `BlockDiagramModule.cpp:225-227` et l'équivalent dans les 25 autres modules).
4. **Sélecteur de niveau** : 6 crans numérotés de 32 de large, cran actif en `accent.fill` + nom du niveau à droite en `type.label` (« 4 · Lycée »). Infobulle par cran : nom + une ligne (« 3 · Collège : grandeurs, unités, premières formules »). Raccourcis `Ctrl+1` à `Ctrl+6`.
5. Bascule **Simple / Complet** (contrôle segmenté à 2 crans, secondaire).

### 6.2 Fusion des panneaux (fin des doublons)
- **« Simulation » disparaît.** Son contenu non couvert par le registre (préréglages, boutons d'action comme « Ajouter », « Dupliquer », « Supprimer le bloc ») passe dans **Détails**, section « Préréglages » en haut et « Actions » en bas. Les curseurs déjà dans le registre ne sont affichés qu'une fois.
- **Détails**, dans cet ordre : Préréglages, Paramètres (registre filtré par niveau), Sélection (particule ou bloc choisi, sims 26 et 27), Mesures (scalaires du registre + ex-panneau « Invariants »), Actions. Chaque section est un en-tête repliable (`CollapsingHeader`, ouvert par défaut).
- Rangée de paramètre : libellé `type.body` à gauche (40 %), curseur, valeur `type.value` + unité `text.secondary`. Un paramètre qui relance la simulation porte l'icône `rotate-ccw` en `text.secondary` et l'infobulle « Modifier ce réglage recommence la simulation ».
- **Invariants** n'est plus une fenêtre. **Explication** passe en bas (premier onglet, sélectionné par défaut) avec en-tête : pastille, titre court, et un rappel « Niveau 4 · Lycée ».
- **Outliner** : liste des particules (sim 26) ou des blocs (sim 27), tirée de la liste aujourd'hui dessinée dans `SceneModule::drawControls` (`SceneModule.cpp:272`). Pour les 25 autres simulations, la fenêtre n'est pas soumise et Détails prend toute la hauteur (à vérifier : sinon, état vide d'une ligne « Cette simulation n'a pas d'objets à lister. »).
- **Diagramme de blocs** (sim 27) : docké dans la zone du bas, premier onglet, au lieu de flotter.
- Le message `projectStatus_` quitte le menu Fichier pour la barre d'état.

### 6.3 Zones fixes et masquables (réponse à la question 4)
| Zone | Statut |
|---|---|
| Menu, barre d'outils, barre d'état, vue 3D | **fixes** (ni fermables ni déplaçables) |
| Détails, Explication | **toujours présentes** (pas de bouton fermer), déplaçables |
| Simulations (gauche), Outliner, Graphes, Tracés, Analyse, Console | **masquables** via le menu Fenêtre, déplaçables |

**Mode Simple** (pour la classe) : masque Simulations (gauche), Outliner, Graphes, Tracés, Analyse, Console. Restent : barre d'outils, vue 3D, Détails à droite (seulement Préréglages, Paramètres, Mesures), Explication seule en bas (26 %). Vue 3D ≥ 50 % de la fenêtre. On choisit une autre simulation par le bouton « Simulations » de la barre d'outils.
Mode initial : choisi une seule fois, au premier lancement, d'après le niveau choisi sur l'écran d'accueil (niveaux 1 à 3 → Simple, 4 à 6 → Complet). Ensuite, seul l'utilisateur le change.
Sous 1280 points de large, le panneau Simulations démarre masqué même en Complet.

### 6.4 Barre d'état (fixe, `BeginViewportSideBar` en bas, 24, `type.small` / `type.value`)
Gauche : état (`status.running` + « En cours » ou `pause` + « En pause ») et `t = 12,40 s`. Milieu : dernier message (succès, avertissement, erreur) avec icône, effacé après la prochaine action. Droite : images par seconde, badge `cpu` « GPU » pour les sims 11, 15, 16, 17, 21.

---

## 7. Navigateur de simulations (réponse à la question 3)

**Deux formes d'un même contenu :**
- **Panneau gauche « Simulations »** (compact, Complet seulement) : champ de recherche, puis groupes repliables Favoris, Récents, Mécanique (11), Ondes (6), Électrodynamique (8), Éditeur (2). Ligne de 28 : pastille de domaine, code en `type.value` `text.secondary`, titre court. Simulation active = `selected`.
- **Navigateur plein cadre** (fenêtre modale qui couvre tout sous la barre de menu ; `Ctrl+O`, bouton de la barre d'outils, clic sur le titre) : la vitrine, avec vignettes. Il s'ouvre **automatiquement au premier lancement** (précédé du choix du niveau) ; ensuite l'application rouvre la dernière simulation utilisée (le prof reprend où il en était).

### 7.1 Contenu du navigateur plein cadre
- En haut : champ de recherche (focus automatique, placeholder « Rechercher : pendule, ressort, lumière, aimant… »), puis filtres : Tout, Favoris, Récents, Mécanique 11, Ondes 6, Électrodynamique 8, Éditeur 2.
- Si « Tout » et des récents existent : rangée « Reprendre » (4 cartes au plus).
- Puis une section par domaine : titre `type.title` + pastille + une ligne de description (« Mouvements, forces, énergie : du projectile aux galaxies. »), grille de cartes.
- **Carte** 240×(135 + 56) : vignette 16:9 avec liseré de 3 px `domain.*` en haut, code `type.value` + titre court `type.label`, accroche `type.small` sur une ligne, étoile en haut à droite (visible au survol, toujours visible si favorite, couleur `status.warning`), badge « GPU » si besoin. Colonnes : autant que la largeur le permet, gouttière 16.
- Clavier : flèches entre cartes, Entrée ouvre, Échap ferme, `F` bascule le favori.
- Recherche : sous-chaîne, insensible à la casse et aux accents, sur titre court, accroche, mots-clés, domaine et code. Entrée ouvre le premier résultat.

### 7.2 Titres courts, accroches et mots-clés (contenu réel, à fournir par module)
Les titres actuels (« E2 - Électrostatique sur grille : l'équation de Poisson et ses solveurs ») sont trop longs pour une carte. Proposition de titres courts (≤ 28 caractères) :

| # | Code | Titre court | # | Code | Titre court |
|---|---|---|---|---|---|
| 1 | M1 | Projectile et frottement | 15 | O3 | Cuve à ondes |
| 2 | M2 | Ressort-masse | 16 | O4 | Fentes de Young |
| 3 | M3 | Pendule simple | 17 | O5 | Tuyau d'orgue et Doppler |
| 4 | M3b | Pendule double (chaos) | 18 | E0 | Particule dans un champ B |
| 5 | M4a | Orbite de Kepler | 19 | E1 | Bouteille magnétique |
| 6 | M4b | Problème à N corps | 20 | E2 | Électrostatique (Poisson) |
| 7 | M5a | Frottement sur plan incliné | 21 | E2b | Charges libres et atome |
| 8 | M5b | Chocs et rebonds | 22 | E3 | Bobines et Biot-Savart |
| 9 | M5c | Berceau de Newton | 23 | E4 | Onde lumineuse (FDTD) |
| 10 | M6 | Corps rigide | 24 | E5 | Circuit RLC |
| 11 | M7 | Galaxie : N corps (GPU) | 25 | E6 | Dipôle rayonnant |
| 12 | O0 | Impulsion sur une grille | 26 | V3 | Éditeur de particules |
| 13 | O1 | Corde vibrante | 27 | V4 | Diagramme de blocs |
| 14 | O2 | Dispersion et CFL | | | |

Accroche : la fin du titre actuel (« ressort, circuit, régulation »). Mots-clés : 3 à 6 mots du langage courant par module (ex. M3 : « balançoire, horloge, oscillation » ; O4 : « lumière, interférences, diffraction »), à écrire par la session principale.

### 7.3 Vignettes
Images 16:9 de 320×180, une par simulation, **générées par le logiciel lui-même** (pas par `tools/screenshot.ps1`) : un mode sans fenêtre à ajouter par l'intégrateur (`--thumbnails <dossier>`) qui fait tourner chaque simulation 2 s simulées et rend la vue 3D dans un tampon hors écran. Stockées dans `assets/thumbnails/`. Vignette absente = repli : fond `domain.*` à 15 % sur `bg.input`, code en Plex Mono 32 centré.
Dans Figma, en attendant : uniquement ce repli, étiqueté comme tel ; aucune illustration inventée.

### 7.4 Favoris, récents, niveau, mode
Enregistrés dans `imgui.ini` via un gestionnaire de réglages ImGui (`ImGuiSettingsHandler`) : aucun nouveau fichier. Récents : 6 dernières simulations ouvertes (avec le niveau). Projets récents : seulement quand un vrai dialogue d'ouverture existera (aujourd'hui `projet.json` est un chemin fixe) ; hors périmètre V2.5.

---

## 8. Hiérarchie visuelle (réponse à la question 1)

Test du plissement d'yeux (capture réduite à 25 %) : on doit reconnaître, dans l'ordre, **la vue 3D**, **le bouton Lecture**, **le sélecteur de niveau**, **le titre de la simulation**. Rien d'autre ne doit attirer l'œil.

- **Élève de 12 ans (niveau 1–3, mode Simple)** : la vue 3D, Lecture, 3 à 5 curseurs (déjà filtrés par `minLevel`), le texte d'Explication sans équation. Pas de console, pas de code de simulation mis en avant, pas de menu à ouvrir pour réussir la séance.
- **Doctorant (niveau 6, Complet)** : tout, y compris Outliner, Tracés avec export CSV, Analyse, Console Lua, Mesures en Plex Mono. Même thème, même densité : seule la quantité d'information change.

---

## 9. États à couvrir

| Famille | États |
|---|---|
| Contrôles (bouton principal, secondaire, icône, curseur, champ, case, combo, onglet, ligne de liste, carte, cran de niveau) | repos, survol, pressé, focus clavier, désactivé ; + sélectionné et sélectionné-survolé pour lignes, cartes, crans, onglets |
| Simulation | en cours, en pause, chargement (seulement si l'activation d'une simulation GPU dépasse 300 ms ; texte « Préparation de la simulation… » au centre de la vue) |
| Navigateur | normal, recherche avec résultats, recherche sans résultat (« Aucune simulation pour « aimantt ». Essayez : pendule, onde, aimant. » + « Effacer la recherche »), Favoris vide (« Aucun favori. Cliquez sur l'étoile d'une simulation pour la retrouver ici. »), Récents vide, premier lancement (choix du niveau), vignette absente |
| Erreurs | projet invalide (« Projet invalide : champ "sim" manquant »), écriture impossible (« Impossible d'écrire courbes.csv »), erreur Lua dans la Console, simulation GPU indisponible (carte désactivée + « Nécessite une carte compatible OpenGL 4.5 ») |
| Vides | Tracés sans courbe cochée, Outliner sans objet, simulation sans registre (« Cette simulation n'a pas encore de registre : rien à enregistrer. ») |
| Thème | sombre (obligatoire) ; clair « Projection » (optionnel, P6) |

---

## 10. Ce qu'on refuse

- Tout ce qui coche le test « look IA » : dégradés, halos, blobs, cartes génériques à icône dans un rond, emojis, texte creux.
- Le cyan partout (état actuel) : l'accent n'apparaît que sur sélection, focus, curseurs et le bouton principal.
- Les valeurs de couleur en dur hors du fichier de thème (aujourd'hui `Application.cpp:425`, `EditorPanels.cpp:80`).
- Un deuxième bouton `accent.fill` à l'écran.
- Les fenêtres flottantes par défaut (Diagramme de blocs).
- Les codes internes mis en avant pour l'élève (`V3 -`, `[id]` dans les libellés de courbes, `EditorPanels.cpp:40`) : le code reste en secondaire, l'identifiant `[E]` va dans l'infobulle.
- Les animations de transition (ImGui n'en a pas, on n'en simule pas).
- Annuler/refaire (hors périmètre, décision de l'utilisateur).

---

## 11. Questions ouvertes : propositions (à valider par l'utilisateur)

1. **Hiérarchie et densité selon le niveau** : le niveau change le contenu, jamais la disposition ni la densité ; la simplification passe par le mode Simple/Complet, réglé une fois au premier lancement selon le niveau. *Pourquoi* : un prof change de niveau en direct ; les panneaux ne doivent pas bouger.
2. **Palette, police, arrondis, icônes** : graphite neutre + accent bleu réservé, couleurs de voie par domaine ; IBM Plex Sans + Mono embarquées ; arrondis 0 à 4 ; Lucide en police. *À valider* : téléchargement des polices et de Lucide (≈ 1 Mo au total), et faut-il le thème clair « Projection » dans la V2.5 ou plus tard ?
3. **Navigateur** : panneau gauche compact + navigateur plein cadre avec vignettes, ouvert au premier lancement puis à la demande ; vignettes générées par le logiciel (`--thumbnails`). *À valider* : titres courts du § 7.2.
4. **Zones fixes / masquables** : § 6.3. *À valider* : Détails et Explication non fermables.

---

## 12. Critères de revue

### 12.1 Maquettes Figma (outils du critique : `get_screenshot`, `get_design_context`, `get_metadata`)
1. Cadres à 1536×864 (et 1093×614 pour l'écran 9), vérifiés par `get_metadata`.
2. Toutes les couleurs, rayons et espacements des composants sont des variables Figma portant les noms des tokens de ce brief (`get_design_context` : aucune valeur hexadécimale nue sur les composants).
3. Deux familles de polices exactement (Plex Sans, Plex Mono) ; aucune taille < 13.
4. Contrastes texte ≥ 4,5:1 (calculés depuis les hex des variables), éléments non textuels ≥ 3:1.
5. Un seul bouton `accent.fill` par écran.
6. Vue 3D ≥ 38 % de la surface en Complet, ≥ 50 % en Simple (mesuré sur `get_metadata`).
7. Chaque composant a ses variantes d'état du § 9 (repos, survol, pressé, focus, désactivé, + sélectionné) ; survol, sélection, focus et pressé ont quatre teintes différentes.
8. Plissement d'yeux : `get_screenshot` avec `maxDimension` 384 ; le critique liste les 4 éléments qu'il identifie, qui doivent être vue 3D, Lecture, niveau, titre.
9. Contenu réel : titres du § 7.2, libellés français existants du code, aucune phrase générique.

### 12.2 Écran réel (après implémentation)
Préparation requise : captures produites **sans clics de souris** par un mode `--capture <fichier.png> --sim N --level L --mode simple|complet` (à ajouter par l'intégrateur, rendu hors écran). `tools/screenshot.ps1` seulement avec l'accord explicite de l'utilisateur.
1. Écart de couleur entre capture et maquette : pipette sur 5 points (fond panneau, texte, bouton Lecture, cran actif, ligne sélectionnée) = hex du token.
2. `rg "ImVec4\(" src/app` ne trouve des littéraux que dans le fichier de thème.
3. Aucun paramètre n'apparaît dans deux panneaux (comparer les libellés de Détails avec les autres fenêtres sur les sims 2, 15, 24, 26, 27).
4. Les 27 simulations sont trouvables par leur titre court et par au moins un mot-clé (test unitaire sur la fonction de recherche).
5. À 1093×614, pas de défilement horizontal dans Détails ni dans la barre d'outils.
6. Clavier : Espace (Lecture/Pause), R, Ctrl+1–6, Ctrl+O, Échap et flèches dans le navigateur fonctionnent.
7. Premier lancement sans `imgui.ini` : choix du niveau puis navigateur ; second lancement : dernière simulation.

---

## Plan d'équipe

Ordre : veille-references et designer-ui P0 en parallèle → designer-ui P1 à P5 (critique-visuel après chaque passe) → validation de l'utilisateur → integrateur-front I0 à I6 → critique-visuel sur écrans réels → verdict du Lead.
**Budget Figma : 10 appels par minute au maximum**, partagé entre designer et critique : jamais les deux en même temps sur le fichier. Le designer regroupe ses créations (un appel par composant avec ses variantes, pas un par variante) et vise ≤ 30 appels par passe ; le critique fait au plus 1 `get_screenshot` par écran et 1 `get_design_context` par jeu de composants.

### veille-references
- Entrées : ce brief ; page Epic « Unreal Editor Interface Overview » ; simulations PhET (Colorado), GeoGebra 3D, Algodoo, panneaux de Blender.
- Livrable : `docs/design/references.md`, 6 à 8 références, chacune avec lien, une capture ou description, ce qu'on prend, ce qu'on refuse, et la section du brief qu'elle éclaire.
- Terminé quand : chaque référence est rattachée à une décision du brief (§ 4, 6, 7 ou 8) ; aucune n'est retenue pour sa seule esthétique.

### designer-ui (Figma, passes de 12 composants ou 3 écrans au plus)
Entrées : ce brief ; polices Plex via Google Fonts dans Figma ; icônes Lucide (bibliothèque communautaire ou 26 SVG fournis par la session principale) ; aucune vignette réelle (repli du § 7.3).
- **P0 Fondations** : variables (toutes les couleurs du § 2, espacements et rayons du § 4), styles de texte du § 3. *Arrêt* : chaque token du brief existe sous le même nom ; zéro autre couleur.
- **P1 Composants A (12)** : bouton principal, bouton secondaire, bouton icône, sélecteur de niveau 6 crans, bascule Simple/Complet, rangée de paramètre (libellé, curseur, valeur, unité, icône relance), champ de recherche, case à cocher, combo, onglet de panneau, en-tête de section repliable, ligne d'Outliner. *Arrêt* : toutes les variantes d'état du § 9 présentes.
- **P2 Composants B (11)** : carte de simulation, ligne du panneau Simulations, filtre de domaine, étoile favori, barre d'outils assemblée, barre d'état, message succès/avertissement/erreur, infobulle, état vide, vignette de repli, en-tête de section du navigateur. *Arrêt* : idem P1 ; carte en 6 états (repos, survol, focus, sélectionnée, favorite, désactivée GPU).
- **P3 Écrans 1–3** : (1) Complet, M3 Pendule simple, niveau 4, en cours ; (2) Simple, même simulation, niveau 2 ; (3) V3 Éditeur de particules, niveau 5, particule sélectionnée dans l'Outliner. *Arrêt* : critères 12.1 n° 1 à 9 tenus sur les trois.
- **P4 Écrans 4–6** : (4) navigateur plein cadre, Tout, avec rangée Reprendre ; (5) recherche sans résultat ; (6) premier lancement : choix du niveau puis navigateur, Favoris et Récents vides. *Arrêt* : idem.
- **P5 Écrans 7–9** : (7) V4 Diagramme de blocs docké en bas ; (8) Complet avec Console en erreur Lua + barre d'état en erreur ; (9) écran 1 à 1093×614. *Arrêt* : idem, et aucun défilement horizontal sur l'écran 9.
- **P6 (si l'utilisateur le valide)** : thème clair « Projection » des écrans 1 et 4.

### critique-visuel
- Entrées : ce brief, fichier Figma après chaque passe ; plus tard, captures produites par `--capture`.
- Livrable : rapport par passe (dans sa réponse à la session principale), critères 12.1 (ou 12.2) cochés un par un avec la mesure (hex, ratio, dimensions, nombre).
- Terminé quand : chaque critère a une mesure ou un « non mesurable : il manque X ».

### integrateur-front (après validation des maquettes par l'utilisateur)
Entrées : maquettes validées, ce brief, `assets/fonts/` rapatrié.
- **I0** : mode `--capture` et `--thumbnails` (rendu hors écran, PNG via `stb_image_write` déjà présent dans `third_party/glfw/deps` ; la lecture des PNG demandera `stb_image.h`, à rapatrier avec accord, ou un format brut). *Terminé* : 27 vignettes et une capture par écran 1, 2, 3 produites sans fenêtre visible.
- **I1** : fichier de thème (tokens du § 2–4), polices et icônes. *Terminé* : critère 12.2 n° 2.
- **I2** : barre d'outils, barre d'état, Lecture/Pause/Recommencer au niveau de l'application (drapeau de pause dans `App`, `reset()` existant), retrait des boutons dans les modules. *Terminé* : raccourcis du critère 12.2 n° 6, tests existants verts.
- **I3** : fusion Simulation → Détails, Invariants → Mesures, Outliner, Diagramme docké, nouvelle `buildDefaultLayout`. *Terminé* : critère 12.2 n° 3.
- **I4** : navigateur (panneau + plein cadre), recherche, favoris et récents dans `imgui.ini`, titres courts et mots-clés. *Terminé* : critère 12.2 n° 4 et n° 7, avec un test de la recherche.
- **I5** : mode Simple/Complet et premier lancement. *Terminé* : critère 12.2 n° 5.
- **I6** : captures des 9 écrans via `--capture` pour la revue. *Terminé* : 9 PNG remis à la session principale.

À lancer par la session principale si utile : `pick-ui-library` n'a pas d'objet ici (ImGui imposé) ; `prototype` et `review-animations` non plus (pas d'animation).
