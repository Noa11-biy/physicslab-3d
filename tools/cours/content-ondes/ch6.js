const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 6,
  title: "Acoustique : le tuyau d’orgue et l’effet Doppler",
  lead: "Un tuyau d’orgue ne chante que certaines notes, et la bouche du tuyau le rallonge un peu. Une ambulance sonne plus aigu quand elle arrive et plus grave quand elle s’éloigne. Deux phénomènes du quotidien que l’on peut calculer précisément, à condition de savoir ce que vaut la grille.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** pourquoi un tuyau a des notes précises (ouvert ou bouché), pourquoi il paraît plus long qu’il n’est (correction d’extrémité), pourquoi une source en mouvement change la fréquence que l’on reçoit (Doppler) et ce qu’est un cône de Mach.",
      "**Les cas d’étude :** un tuyau cylindrique calculé en vrai 3D (symétrie de révolution) ; une source qui avance dans une cuve à ondes, plus ou moins vite que les ondes.",
      "**Dans le logiciel :** module O5, simulation 17 ({{--sim 17}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Soufflez en travers d’une bouteille : elle siffle. L’air qu’elle contient vibre, et la note dépend de sa taille : une grande bouteille siffle grave, une petite aiguë. Un **tuyau d’orgue** est la même chose en plus soigné : un tube dans lequel l’air peut vibrer, et qui ne « tient » que certaines notes, bien précises. Un tuyau long donne une note grave, un tuyau court une note aiguë.`),
      p(`Si l’on **bouche** un bout du tuyau, la note devient beaucoup plus grave : elle baisse d’une octave, comme si le tuyau était deux fois plus long. Et en plus de cette note de base, un tuyau bouché ne fait entendre que certains de ses harmoniques (les « impairs »), ce qui donne à une clarinette son timbre particulier.`),
      p(`Autre étonnement : le bout ouvert d’un tuyau n’est pas exactement là où le son s’arrête. L’air continue de vibrer **un peu au-delà** de l’extrémité, comme si le tuyau était un peu plus long qu’il n’est vraiment (d’environ six dixièmes du rayon du tuyau). Les facteurs d’orgues en tiennent compte depuis des siècles.`),
      p(`Enfin l’**effet Doppler** : quand une ambulance arrive vers vous, sa sirène paraît plus aiguë ; quand elle s’éloigne, plus grave. La sirène n’a pas changé : mais devant elle les ondes sonores sont serrées, derrière elles sont étirées. Et si une source va **plus vite que ses propres ondes** (un avion supersonique), elle les devance : les ondes s’empilent en un cône, et l’on entend un grand « bang » quand ce cône passe sur nous.`),
    ],
    2: [
      p(`**Les notes d’un tuyau.** Dans un tuyau de longueur $L$ ouvert aux deux bouts, les notes possibles sont celles dont une demi-longueur d’onde entière tient dans le tuyau : $f_n = n c / (2L)$ ($n = 1, 2, 3…$). Bouché à un bout : un nombre impair de quarts d’onde, $f_n = (2n − 1) c / (4L)$, soit $f_1, 3f_1, 5f_1…$ : à longueur égale, le tuyau bouché est **une octave plus grave** que l’ouvert, et ne produit que les harmoniques impairs.`),
      fig("fig_tuyau_spectre.png", "Spectre du son d’un tuyau bouché de 30 cm (rayon 3 cm), « frappé » dans le logiciel et enregistré au fond : les pics sont les notes du tuyau. Les traits bleus sont la formule c/4L (impairs), les traits orange la même formule avec la correction d’extrémité. L’échelle verticale est logarithmique.", 0.86),
      p(`**La bouche rallonge le tuyau.** À un bout ouvert, le son déborde un peu dans l’air extérieur : c’est comme si le tuyau avait une longueur $L + δ$ avec $δ ≈ 0,6 a$ ($a$ = rayon). La figure montre que les vrais pics sont plus graves que la formule sans correction (traits bleus), et tombent sur les traits orange.`),
      p(`**Doppler.** Pour un observateur immobile devant une source qui avance à la vitesse $v$ (vitesse du son $c$) : la fréquence reçue est $f' = f_0 / (1 − v/c)$ ; derrière la source, $f' = f_0 / (1 + v/c)$. Les formules sont **asymétriques** : le saut de fréquence est plus grand à l’approche qu’à l’éloignement. À $v = c/2$ on reçoit le double de la fréquence devant et deux tiers derrière.`),
      p(`**Mach.** Une source plus rapide que le son ($v > c$) n’a plus d’« avant » : devant elle, rien n’arrive avant elle. Les ondes émises s’empilent sur un **cône** de demi-angle $α$ tel que $sin α = c / v$ : plus la source va vite, plus le cône est étroit.`),
      fig("fig_doppler.png", "Fréquence reçue devant et derrière une source qui avance (source à 1 Hz), mesurée dans le logiciel sur des ondes planes (points), comparée à f₀/(1 − v/c) et f₀/(1 + v/c) (pointillés).", 0.78),
    ],
    3: [
      p(`**Notes d’un tuyau de 50 cm.** Avec $c = 343$ m/s : ouvert, $f_1 = 343 / (2 × 0,5)$ = **343 Hz** (environ un fa), $f_2 = 686$ Hz, $f_3 = 1029$ Hz. Bouché, $f_1 = 343 / (4 × 0,5)$ = **171,5 Hz**, puis $3 f_1$ = 514,5 Hz et $5 f_1$ = 857,5 Hz. Quelle longueur donne un la (440 Hz) en tuyau bouché ? $L = c / (4 f) = 343 / 1760$ = **0,195 m**.`),
      p(`**Correction d’extrémité.** Un tuyau bouché de 30 cm et de rayon 3 cm (le tuyau du logiciel) a un fondamental $343 / (4 × 0,3)$ = 285,8 Hz sans correction. Avec $δ = 0,6127 × 0,03 = 18,4$ mm, la longueur effective est 31,84 cm et $f_1 = 343 / (4 × 0,3184)$ = **269,3 Hz** : 5,8 % plus grave.`),
      box("exemple", "Exemple : l’ambulance", [
        p(`Une sirène à 700 Hz roule à 20 m/s (72 km/h). À l’approche on reçoit $700 / (1 − 20/343) = 743$ Hz ; à l’éloignement $700 / (1 + 20/343) = 661$ Hz. L’écart est de 82 Hz, soit un rapport de 1,12 (environ un ton) : très audible, d’où le « i-ou » caractéristique.`),
      ]),
    ],
    4: [
      p(`**Pression dans le tuyau.** La pression acoustique $p$ obéit à $p_{tt} = c² Δp$. À un fond **fermé** l’air ne peut pas sortir : $∂p/∂z = 0$ (ventre de pression). À un bout **ouvert** l’air est à la pression extérieure : $p ≈ 0$ (nœud de pression). Les ondes stationnaires $p = cos(k z) cos(ω t)$ doivent donc vérifier $cos(k L) = 0$ pour un tuyau fermé-ouvert : $k L = (2n − 1) π / 2$, soit $f_n = (2n − 1) c / (4L)$ ; et $sin(k L) = 0$ pour ouvert-ouvert : $f_n = n c / (2L)$.`),
      p(`**La correction d’extrémité.** À la bouche, le nœud de pression n’est pas exactement au bout du tuyau : il est repoussé à l’extérieur de la longueur $δ$ (« correction d’extrémité »). Pour un tuyau **mince sans bride** (paroi d’épaisseur nulle) $δ ≈ 0,6127 a$ aux basses fréquences ($k a → 0$) ; pour un tuyau qui **débouche dans un mur infini** (bride) $δ = 0,8216 a$. Les notes se calculent avec $L_{eff} = L + δ$ par bout ouvert :`),
      eq(`f_{n} = frac{(2n − 1) c}{4 (L + δ)}  (text{bouché}),   f_{n} = frac{n c}{2 (L + 2δ)}  (text{ouvert})`),
      p(`Pour le tuyau de 30 cm et 3 cm de rayon : $δ = 18,4$ mm donne $f_1 = 269,3$ Hz au lieu de 285,8 Hz.`),
      p(`**Doppler.** La source émet des crêtes à intervalles $T_0 = 1/f_0$ et avance de $v T_0$ entre deux crêtes. Devant, les crêtes sont plus proches : $λ' = (c − v) T_0$ et $f' = c / λ' = f_0 / (1 − v/c)$ ; derrière, $λ' = (c + v) T_0$. Notons que la **fréquence de la source ne change pas** : c’est la longueur d’onde qui change, et la fréquence reçue en découle.`),
      p(`**Cône de Mach.** À $v > c$, les cercles émis successivement ont leur enveloppe sur deux droites : le demi-angle $α$ vérifie $sin α = c t / (v t) = c / v$. Pour $v = 1,3 c$, $α = 50,3°$ ; pour $v = 2 c$, $α = 30°$. Dans le logiciel, les traits bleus tracent ce cône prévu.`),
    ],
    5: [
      p(`**Le tuyau en vrai 3D.** Un tuyau cylindrique a une symétrie de révolution : le champ ne dépend que de la position le long de l’axe $z$ et de la distance $r$ à l’axe. L’équation d’onde devient :`),
      eq(`frac{∂²p}{∂t²} = c² paren{frac{1}{r} frac{∂}{∂r} paren{r frac{∂p}{∂r}} + frac{∂²p}{∂z²}}`),
      p(`On la discrétise en **volumes finis** : cellules centrées en $r_j = (j + 1/2) h$, flux à travers les faces proportionnels à leur aire ($∝ r$ pour une face radiale, $∝ r_j$ pour une face longitudinale) ; la face de l’axe a une aire nulle, et aucune condition particulière n’est nécessaire. L’énergie discrète (poids $r_j$) est conservée exactement (8,9 × 10⁻¹⁵ sur 2000 pas, avec un bloc plein et une paroi mince), et le pas de temps limite est le même qu’en 2D ($C ≤ 1/sqrt{2}$). La paroi **infiniment mince** du tuyau est faite de faces fermées (et non de cases pleines).`),
      p(`**Test de l’opérateur.** Un cylindre rigide a pour mode radial $J_0(x_1 r / a)$ avec $x_1 = 3,8317$ (premier zéro de $J_1$). Les nombres d’onde mesurés $k a$ pour 8, 16 et 32 cellules par rayon valent 3,795157 ; 3,822552 ; 3,829418 (écarts −3,65 × 10⁻² ; −9,15 × 10⁻³ ; −2,29 × 10⁻³) : le rapport des erreurs est 3,99 puis 4,00, **ordre 2 exact**.`),
      p(`**La correction d’extrémité mesurée.** On frappe le tuyau bouché (impulsion), on enregistre au fond et on lit les fréquences par FFT ; la longueur effective est déduite du nombre d’onde de la **grille** le long de l’axe. L’erreur due à l’arête vive de la paroi est d’**ordre 1** : on extrapole avec 6 et 12 cellules par rayon, $δ = 2 δ_{12} − δ_6$.`),
      fig("fig_correction_extremite.png", "Correction d’extrémité δ/a d’un tuyau mince sans bride en fonction de ka. Courbe : solution exacte de Levine et Schwinger (approximation d’Aarts 2026). Carrés et triangles : calcul à 6 et 12 cellules par rayon. Disques : extrapolation de Richardson (l’erreur est d’ordre 1).", 0.82),
      p(`Écart à la solution exacte après extrapolation, pour les harmoniques 3 à 8 ($k a$ de 0,74 à 2,26) : **0,009 $a$ au pire** (+0,007 ; +0,001 ; +0,003 ; +0,009 ; +0,001 ; +0,002). Le fondamental et l’harmonique 2 sont moins bons (+0,021 et −0,012), pour une raison que le niveau 6 explique.`),
      p(`**Doppler sur la grille.** La relation de dispersion de la grille (chapitre 3) change la formule : pour une source de pulsation $ω_0$, la pulsation reçue vérifie $ω' = ω_0 ± v k(ω')$ avec $k(ω')$ donné par $sin(ω' dt/2) = C sin(k dx/2)$. À $v = 0,6 c$ avec 20 cases par longueur d’onde, le continu donne 2,5000 Hz et la grille **2,5724 Hz** (+2,9 %), la valeur mesurée sur des ondes planes. La source mobile est répartie sur les 4 cases voisines avec des poids bilinéaires (somme 1) pour glisser sans saut ; CPU et GPU donnent le même champ à 2,3 × 10⁻⁶ près, y compris pour une source supersonique.`),
    ],
    6: [
      p(`**Une valeur de référence corrigée.** Levine et Schwinger (1948) ont résolu exactement le rayonnement d’un tuyau mince sans bride, et ont publié $δ_0/a = 0,6133$ pour $k a → 0$. En évaluant leur solution avec 50 chiffres, R. M. Aarts (arXiv:2612.01816, 2026) obtient **0,612701**, valeur déjà donnée par Tupov puis par Rienstra et Hirschberg : la valeur de 1948 est trop grande de 0,1 % et a été recopiée depuis. L’effet est minuscule ($0,0006 a$, soit 0,018 mm pour $a = 3$ cm, 6 × 10⁻⁵ en fréquence relative) mais il compte pour valider un solveur. Le même article donne une approximation de $δ(k a)$ valable sur $0 < k a < 3,8317$ à $0,002 a$ près, utilisée comme référence dans ce cours. Pour la bride infinie, $δ = 0,8216 a$ (Norris et Sheng, 1989) ; Rayleigh avait trouvé $8/(3π) = 0,849$ avec un piston uniforme.`),
      p(`**Pourquoi le fondamental est mauvais.** À $k a = 0,15$ la longueur d’onde est de 1,3 m, alors que l’éponge n’est qu’à 0,3 m de la bouche : on est en **champ proche**, et l’éponge (qui absorbe mal les ondes longues, chapitre 1) change l’impédance de rayonnement. Avec 0,6 m de domaine au lieu de 0,3 m, δ/a passe de 0,6915 à 0,6564 à 6 cellules. Le tuyau **à bride** converge, avec 6, 12 et 24 cellules par rayon, vers 0,8754 ; 0,8588 ; 0,8523, soit environ 0,848, plus proche de Rayleigh (0,849) que de la valeur exacte 0,8216, **et** il change de 15 % quand on double le domaine (0,759 avec 0,6 m de fluide) : ce cas n’est **pas validé**, faute d’une frontière absorbante pour les ondes longues (PML).`),
      p(`**Une paroi épaisse n’est pas une paroi mince.** Avec une paroi d’une cellule d’épaisseur (a/6) le fondamental donne 0,726 $a$ au lieu de 0,61 $a$ : une paroi épaisse se comporte en partie comme une bride. La solution de Levine et Schwinger exige la paroi d’épaisseur nulle, ce qui a imposé les faces fermées.`),
      p(`**Doppler : les ondes planes sont les bonnes.** Avec une ligne source mobile dans un couloir de 160 m à bords libres, on mesure derrière la source 0,908909 ; 0,833078 ; 0,768953 ; 0,714010 ; 0,666405 et 0,624759 Hz pour $v/c = 0,1$ à 0,6, contre la formule de la grille 0,908910 ; 0,833078 ; 0,768953 ; 0,714010 ; 0,666406 et 0,624758 (écarts de l’ordre de 10⁻⁶ à 10⁻⁷) alors que le continu s’écarte de 2 à 4 × 10⁻⁴. Devant, l’accord n’est que de 10⁻⁴ à 2 × 10⁻³ selon $v$ (fenêtre plus courte, traîne du front encore présente). Pour une **source ponctuelle** dans une surface, la lecture derrière la source n’est bonne qu’au pourcent : la fonction de Green en 2D a une **queue** (le sillage), et l’éponge renvoie un peu d’ondes longues.`),
      p(`**Pièges.** (1) En 1D la réponse à une source est l’**intégrale** de la source (fonction de Green « en marche ») : composante continue et traîne dispersive du front qui mettent des dizaines de secondes à passer ; une fenêtre qui commence 4 s après le front donne une fréquence fausse de 2 × 10⁻³ **même pour une source immobile**. (2) La fonction $ω' − ω_0 − v k(ω')$ n’est pas monotone près de la coupure de la grille : il faut prendre la première racine au-dessus de $ω_0$. (3) Une éponge de 1 m pour des ondes de 1,5 m fausse la fréquence derrière la source de 2 % ; avec 2 m, c’est correct.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 4 --sim 17}} : le tuyau d’orgue.`),
      ul([
        "Cochez « **Bouché d’un côté** » ou non, et réglez la **longueur L** : le spectre se déplace, les harmoniques impairs seuls apparaissent pour un tuyau bouché ; au niveau 3 le tableau compare les fréquences mesurées à la formule.",
        "Au niveau 4, cochez « **Bride** » ; au niveau 5, le tableau donne aussi le **δ/a mesuré** à côté de la théorie ; au niveau 6, regardez la remarque sur l’éponge en champ proche.",
        "Cliquez sur « **Effet Doppler** », réglez la **vitesse de la source** : au-delà de 1 le cône de Mach apparaît (traits bleus au niveau 4). Les micros devant et derrière donnent la fréquence mesurée, comparée à la formule.",
      ]),
    ]),
    fig("shot_s17.png", "La simulation 17, tuyau d’orgue au niveau 4 : le champ de pression (vue en coupe, recadrée sur le tuyau), le tableau des fréquences et le spectre.", 1.0),
    fig("shot_s17b.png", "La simulation 17, effet Doppler au niveau 4, source à 0,5 c : les vagues sont serrées devant la source (à droite) et étirées derrière ; les micros donnent 2,023 Hz devant et 0,667 Hz derrière.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Fermer un bout",
      statement: [p(`Pourquoi un tuyau d’orgue bouché à un bout sonne-t-il une octave plus bas qu’un tuyau ouvert de même longueur ?`)],
      solution: [p(`Dans un tuyau ouvert aux deux bouts, la note de base correspond à **une demi-longueur d’onde** dans la longueur du tuyau. Quand on ferme un bout, il ne tient plus qu’**un quart de longueur d’onde** : la longueur d’onde est **deux fois plus grande**, donc la fréquence **deux fois plus petite** : une octave plus bas.`)],
    },
    {
      level: 2,
      title: "Ouvert ou bouché",
      statement: [p(`Un tuyau de 50 cm, avec $c = 343$ m/s. Donnez les trois premières notes s’il est ouvert, puis s’il est bouché. Quel rapport entre les deux fondamentaux ?`)],
      solution: [
        p(`Ouvert : $n c / (2L)$ = **343 ; 686 ; 1029 Hz**. Bouché : $(2n − 1) c / (4L)$ = **171,5 ; 514,5 ; 857,5 Hz**.`),
        p(`Les fondamentaux sont dans le rapport **2** (une octave) ; le bouché n’a que les harmoniques impairs ($f_1$, $3 f_1$, $5 f_1$).`),
      ],
    },
    {
      level: 3,
      title: "L’ambulance",
      statement: [p(`Une sirène émet 700 Hz et l’ambulance roule à 20 m/s ; $c = 343$ m/s. Quelles fréquences entend un piéton devant elle, puis derrière elle ? Quel est l’écart ?`)],
      solution: [
        p(`Devant : $700 / (1 − 20/343)$ = **743,3 Hz** ; derrière : $700 / (1 + 20/343)$ = **661,4 Hz**.`),
        p(`Écart : **82 Hz**, soit un rapport de 1,12 (environ un ton). L’asymétrie est visible : +43 Hz devant, −39 Hz derrière.`),
      ],
    },
    {
      level: 3,
      title: "Longueur d’un tuyau",
      statement: [p(`Quelle longueur de tuyau bouché donne un la à 440 Hz (sans tenir compte de la correction d’extrémité) ? De combien l’a-t-on raccourcie si l’on tient compte d’une correction $δ = 0,6 a$ pour un tuyau de 1 cm de rayon ?`)],
      solution: [
        p(`$L = c / (4 f) = 343 / 1760$ = **0,195 m**.`),
        p(`Avec la correction, $L + δ = 0,195$ m donc $L = 0,195 − 0,006$ = **0,189 m** : on raccourcit le tuyau de 6 mm.`),
      ],
    },
    {
      level: 4,
      title: "Correction d’extrémité",
      statement: [p(`Un tuyau bouché de longueur 0,30 m et de rayon 3 cm. Calculez son fondamental sans correction, puis avec $δ = 0,612701 a$. De combien de pour cent change-t-il ?`)],
      solution: [
        p(`Sans correction : $343 / (4 × 0,3)$ = **285,8 Hz**.`),
        p(`$δ = 0,612701 × 0,03$ = **18,4 mm** ; $L + δ = 0,3184$ m ; $f_1 = 343 / (4 × 0,3184)$ = **269,3 Hz**, soit **5,8 % plus grave**. Le logiciel mesure 267,3 Hz : 0,7 % plus grave encore à cause de la grille (6 cellules par rayon).`),
      ],
    },
    {
      level: 4,
      title: "Cône de Mach",
      statement: [p(`Quel est le demi-angle du cône d’une source à $v = 1,3 c$ ? Quelle vitesse donne un demi-angle de 30° ? Que reçoit un observateur placé devant la source ?`)],
      solution: [
        p(`$sin α = 1/1,3$ donc $α$ = **50,3°**. Pour $α = 30°$ : $v = c / sin 30°$, soit **2 c**.`),
        p(`Un observateur devant la source ne reçoit **rien avant que la source ne l’atteigne** : elle va plus vite que ses propres ondes. Le « bang » arrive quand le cône passe sur lui.`),
      ],
    },
    {
      level: 5,
      title: "Doppler sur la grille",
      statement: [p(`Pour une source de 1 Hz à $v = 0,6 c$, le continu donne $f' = 1/(1 − 0,6)$ Hz devant. Sur la grille (20 cases par longueur d’onde, $C = 0,6$), la fréquence solution de $ω' = ω_0 + v k(ω')$ est 2,5724 Hz. Quel écart relatif ? Même question à $v = 0,4 c$ (grille : 1,6752 Hz).`)],
      solution: [
        p(`$v = 0,6 c$ : continu **2,5000 Hz** ; grille 2,5724 Hz : écart **+2,9 %**.`),
        p(`$v = 0,4 c$ : continu $1/0,6$ = **1,6667 Hz** ; grille 1,6752 Hz : **+0,5 %**.`),
        p(`L’écart croît avec $v$ parce que devant la source les ondes sont plus courtes ($λ' = 0,4 λ_0$, soit 8 cases) donc plus ralenties par la grille ; derrière (ondes longues) il est de l’ordre de 10⁻⁴.`),
      ],
    },
    {
      level: 6,
      title: "0,6133 ou 0,612701 ?",
      statement: [p(`La valeur publiée en 1948 était $δ_0/a = 0,6133$, la valeur exacte est 0,612701. Quel écart relatif ? Pour $a = 3$ cm quel écart sur $δ$ en millimètres, et sur le fondamental du tuyau bouché de 0,30 m (longueur effective 0,3184 m) ? Cela se voit-il dans une simulation à 6 cellules par rayon ?`)],
      solution: [
        p(`Écart relatif : $0,6133 / 0,612701 − 1$ = **+0,098 %**.`),
        p(`Sur $δ$ : $0,0006 × 30$ mm = **0,018 mm**. Sur la fréquence : $0,018 × 10⁻³ / 0,3184$ = **5,6 × 10⁻⁵** (environ 0,015 Hz).`),
        p(`**Non** : l’erreur de la grille à 6 cellules par rayon (0,06 $a$ soit 1,8 mm sur $δ$) est 100 fois plus grande. Ce niveau de détail ne compte que pour valider un solveur avec une référence exacte, ce que l’extrapolation à 0,009 $a$ ne permet pas non plus de séparer : il faudrait des grilles beaucoup plus fines.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Un tuyau ouvert chante $f_n = n c / (2L)$, un tuyau bouché $(2n − 1) c / (4L)$ : une octave plus bas, harmoniques impairs seulement.",
      "La bouche ouverte **rallonge** le tuyau de $δ ≈ 0,6127 a$ (sans bride) ou $0,8216 a$ (bride) ; la valeur de 1948 (0,6133) était trop grande de 0,1 %.",
      "Le calcul **axisymétrique** (r, z) donne un vrai tuyau 3D ; sur 6 harmoniques la correction est retrouvée à 0,009 $a$ près, après extrapolation de l’erreur d’ordre 1.",
      "**Doppler** : devant $f_0/(1 − v/c)$, derrière $f_0/(1 + v/c)$ ; au-delà de $c$, cône de Mach $sin α = c/v$. Sur la grille $ω' = ω_0 ± v k(ω')$ : le continu se trompe de 2,9 % à $v = 0,6 c$.",
      "Des pièges mesurés : l’éponge fausse les notes graves d’un tuyau (champ proche), une paroi épaisse n’est pas une paroi mince, et une source 1D immobile se lit mal si la fenêtre commence trop tôt.",
    ]),
  ]),
};
