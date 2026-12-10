# Générateur des cours « La mécanique par la simulation » et « Les ondes par la simulation »

Ces fichiers fabriquent les cours Word (`docs/cours/La-mecanique-par-la-simulation.docx`, `docs/cours/Les-ondes-par-la-simulation.docx`) et leur version PDF. Le cours est choisi par la variable d'environnement **`COURSE`** (`mecanique` par défaut, `ondes` ou `electro`) ; la liste des cours est dans `courses.js`. Les fichiers du cours d'ondes sont `content-ondes/` (texte), `figdata_ondes.cpp` et `figures_ondes.py` (figures dans `img-ondes/`), `exos_check_ondes.py`, `crop_shots_ondes.py` ; les sorties sont `cours-ondes.docx` et `cours-ondes.pdf`. Le Word livré peut être modifié directement ; ce dossier sert à **régénérer** le cours (corriger un chiffre, ajouter un chapitre ou un exercice) en gardant la même mise en page.

## Contenu

| Fichier | Rôle |
|---|---|
| `content/front.js`, `ch1.js` … `ch7.js`, `back.js` | le texte du cours : couverture et avant-propos, un fichier par chapitre (six niveaux, logiciel, exercices et corrigés, « À retenir »), conclusion et annexes (corrigés, glossaire, formulaire, logiciel, références) |
| `lib/blocks.js`, `lib/render.js`, `lib/tex.js`, `lib/theme.js` | mise en page (encadrés, tableaux, figures, listes), mini-langage de formules converti en vraies équations Word (OMML), couleurs des niveaux |
| `build.js` | assemble le `.docx`, y compris la table des matières (champ Word avec numéros de page en cache) |
| `finalize.py`, `convert.py` | convertit en PDF avec LibreOffice, relève la page de chaque titre et recommence jusqu'à ce que la table des matières soit stable |
| `figdata.cpp`, `figures.py` | figures tirées de **vraies exécutions** des solveurs du projet (convergence, énergie de l'oscillateur, orbites de Kepler, chaos du pendule double) et des mesures de `--gpu-test` |
| `exos_check.py` | recalcule toutes les réponses numériques des exercices (aucune valeur n'est écrite à la main) |
| `crop_shots.py` | découpe les captures de `tools/screenshot.ps1` pour les figures du logiciel |

## Fabriquer le cours

Prérequis : Node.js, Python 3 avec `pymupdf`, `matplotlib`, `pillow`, `numpy`, LibreOffice (pour le PDF), et le dépôt compilé (`build/libphysicslab_core.a`).

```bash
cd tools/cours
npm install                                   # docx, jszip
# 1. données et figures
g++ -std=c++17 -O1 -I ../../include figdata.cpp ../../build/libphysicslab_core.a -o figdata && mkdir -p data && ./figdata data
python figures.py                             # écrit img/fig_*.png
python exos_check.py                          # réponses numériques des exercices
# 2. captures du logiciel (PowerShell, depuis la racine du dépôt) :
#    .\tools\screenshot.ps1 -Level 3 -Sim 1 -Wait 9 -Out s01.png       (de même s02 : niveau 4 sim 2 ; s03 : 4 / 3 ; s04 : 5 / 4 ;
#    s05 : 5 / 5 ; s06 : 5 / 6 ; s07 : 4 / 7 ; s08 : 4 / 8 ; s09 : 5 / 9 ; s10 : 5 / 10 ;
#    s11_l1 : niveau 1 sim 11 ; s11_l5 : niveau 5 sim 11 -Clicks "175,411" -Wait 12)
python crop_shots.py
# 3. le cours
python finalize.py                            # cours.docx + cours.pdf, table des matières calculée en deux passes
```

Le chemin de LibreOffice est écrit dans `convert.py` (`C:\Program Files\LibreOffice\program\soffice.exe`). Pour valider le `.docx` : `python <compétence docx>/scripts/office/validate.py cours.docx`.

## Syntaxe du contenu

Marqueurs dans le texte : `**gras**`, `//italique//`, `{{code}}`, `[[RRGGBB|texte coloré]]`, `$formule$`. Les formules s'écrivent **sans antislash** : `frac{a}{b}`, `sqrt{x}`, `paren{…}`, `sum_{i}^{n}`, `x_{i}`, `x^{2}`, `text{…}`, les fonctions `sin cos tan ln log exp` suivies de leur argument ; lettres grecques et symboles en Unicode.

## Pièges rencontrés (à ne pas refaire)

- **LibreOffice sert à fabriquer le PDF** et interprète certains mots des formules comme des mots-clés de son propre langage : un indice `lim`, un `max`, un `min` s'affichent mal (un « ¿ » apparaît). Éviter ces mots dans les formules (on note la vitesse limite `v_{∞}`). Une formule qui **commence ou finit par « = »** donne aussi un « ¿ » : mettre le signe égal dans le texte, hors de `$…$`. La flèche de vecteur (caractère combinant) se détache de sa lettre : ne pas l'utiliser.
- Le repère de la table des matières doit être suivi d'un paragraphe vide : la rupture de section est portée par le dernier paragraphe de la section, et le remplacer fusionnerait les sections.
- Vérifier le PDF à l'œil (PyMuPDF : `python render.py cours.pdf pg`) et par une recherche de glyphes suspects (« ¿ », U+FFFD) dans le texte extrait.

## Fabriquer le cours d'ondes

```bash
cd tools/cours
g++ -std=c++17 -O2 -I ../../include figdata_ondes.cpp ../../build/libphysicslab_core.a -o figdata_ondes && mkdir -p data-ondes && ./figdata_ondes data-ondes   # environ 30 s
python figures_ondes.py                  # img-ondes/fig_*.png
python exos_check_ondes.py               # réponses numériques des exercices (imprimées)
# captures (PowerShell, depuis la racine du dépôt, dans $env:TEMP\physicslab_shots_ondes) :
#   s12 : niveau 3 sim 12 (-Wait 8) ; s13 : niveau 4 sim 13 (8) ; s14 : niveau 5 sim 14 (10) ; s15 : niveau 4 sim 15 -Clicks "175,493" (-Wait 8, avant 10 s)
#   s16 : niveau 4 sim 16 (-Wait 24) ; s17 : niveau 4 sim 17 (8) ; s17b : niveau 4 sim 17 -Clicks "175,253" (-Wait 30)
python crop_shots_ondes.py               # img-ondes/shot_s*.png et cover_scene.png (découpe de s16)
COURSE=ondes python finalize.py          # cours-ondes.docx + cours-ondes.pdf, table des matières en deux passes
```

Pièges propres au cours d'ondes : `arcsin` et `arccos` ont été ajoutés aux fonctions reconnues par `lib/tex.js` (sans cela la formule affichait « ar c sin ») ; une formule `$ ... = $` qui finit par « = » donne un « ¿ » dans le PDF (voir plus haut) : le signe égal va hors des dollars ; la capture s15 se prend vers t = 9 s (le paquet d'ondes est dans la cuve) ; l'angle « mesuré » de l'interface d'O3 dérivait quand le paquet entrait dans l'éponge (34,1° à t = 14,7 s), corrigé le 2026-12-09 : la mesure est gelée quand le centre du paquet approche de l'éponge.

## Fabriquer le cours d'électrodynamique

```bash
cd tools/cours
g++ -std=c++17 -O2 -I ../../include figdata_electro.cpp ../../build/libphysicslab_core.a -o figdata_electro && mkdir -p data-electro && ./figdata_electro data-electro   # environ 6 s
python figures_electro.py                # img-electro/fig_*.png et cover_scene.png
python exos_check_electro.py             # réponses numériques des exercices (imprimées)
# captures : niveau 5, sims 18 à 25, sans clic (-Wait 8 sauf s19 : 9, s22 : 6, s23 : 14, s25 : 10), dans $env:TEMP\physicslab_shots_electro
#   puis découpe de chaque capture (146, 46, 1776, 998) vers img-electro/shot_sNN.png
COURSE=electro python finalize.py        # cours-electro.docx + cours-electro.pdf, table des matières en deux passes
```

Le texte est dans `content-electro/` (front, ch1 à ch8, back). **Piège** : `tools/screenshot.ps1` envoie de vrais clics de souris à des coordonnées d'écran : si une autre fenêtre (une vidéo en plein écran) est au premier plan, le clic va dans cette fenêtre. Pour le cours d'électrodynamique aucun clic n'a été utilisé (les simulations sont prises dans leur état par défaut : s21 montre le scénario Atome).
