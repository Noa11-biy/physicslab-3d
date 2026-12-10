const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 4,
  title: "Les charges libres : Coulomb, atome et Rutherford",
  lead: "Deux charges s’attirent ou se repoussent comme deux planètes qui s’attireraient (ou se fuiraient). Ce chapitre suit des charges libres : un électron autour d’un proton, une particule alpha qui rebondit sur un noyau d’or, un nuage de plusieurs milliers de charges, et montre comment la carte graphique aide à les calculer.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** la force de Coulomb et son cousin la gravitation, pourquoi l’atome « de Bohr » tourne comme une planète, et comment Rutherford a découvert le noyau.",
      "**Le cas d’étude :** trois mises en scène : un atome (orbite circulaire), une diffusion (angle de déviation prévu), un plasma de charges de signes opposés.",
      "**Dans le logiciel :** module E2b, simulation 21 ({{--sim 21}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Deux charges de même signe se repoussent, deux charges de signes opposés s’attirent, et plus elles sont proches, plus la force est grande. C’est exactement la loi de la gravitation, avec une différence capitale : la gravitation **n’attire que**, alors que l’électricité attire **ou** repousse.`),
      p(`Trois histoires dans le logiciel. **L’atome** : un électron tourne autour d’un proton, retenu par l’électricité comme la Lune par la Terre. **Rutherford** : en 1911, on envoie des particules sur une feuille d’or et l’on constate que certaines rebondissent en arrière ; il y a donc au centre de l’atome un noyau minuscule et dense. **Le plasma** : un nuage de charges des deux signes où chacune est poussée par toutes les autres.`),
      p(`Plus il y a de charges, plus le calcul devient lourd : chacune doit « parler » à toutes les autres. C’est un travail sur lequel la carte graphique, faite pour faire beaucoup de petits calculs identiques, est très bonne.`),
    ],
    2: [
      p(`La force électrique entre deux charges décroît avec le **carré de la distance**, comme la gravitation. Dans un atome d’hydrogène, la force électrique entre l’électron et le proton est environ **$2 × 10^{39}$ fois** plus forte que leur attraction gravitationnelle : la gravitation est négligeable à l’échelle de l’atome.`),
      p(`L’électron de l’atome d’hydrogène fait un tour en **$1,5 × 10^{-16}$ seconde**, soit 6,6 millions de milliards de tours par seconde. Ce n’est pas la vraie image de l’atome (la mécanique quantique est venue ensuite), mais le modèle de Bohr (1913) en tire les bonnes grandeurs : la vitesse de l’électron et les 13,6 eV d’énergie qu’il faut fournir pour l’arracher.`),
      p(`Rutherford : plus la particule vise près du centre du noyau, plus elle est déviée. Une particule qui vise **en plein centre** rebondit droit en arrière.`),
    ],
    3: [
      p(`**Loi de Coulomb** : $F = k q_1 q_2 / r²$ avec $k = 1 / (4π ε_0) = 8,988 × 10⁹$ N·m²/C². Pour le proton et l’électron à la distance de Bohr $a_0 = 5,29 × 10⁻¹¹$ m : $F = k e² / a_0²$ = **$8,24 × 10^{-8}$ N**, bien que minuscule, c’est une accélération colossale sur un électron.`),
      p(`**Atome de Bohr.** La force électrique fournit la force centripète : $m v² / r = k e² / r²$, d’où $v = sqrt{k e² / m r}$ = **$2,19 × 10^6$ m/s** (environ 1/137 de la vitesse de la lumière), une période de **$1,52 × 10^{-16}$ s** et une énergie de **−13,6 eV** (négative : l’électron est lié).`),
      p(`**Rutherford.** L’angle de déviation vaut $θ = 2 arctan(a / b)$, où $b$ est le paramètre d’impact (de combien la particule rate le centre) : $b = a$ donne 90°, $b = a/2$ donne 127°, $b = 2a$ donne 53°.`),
    ],
    4: [
      p(`L’**énergie potentielle** de deux charges est $U = k q_1 q_2 / r$ : négative si elles s’attirent (l’état lié a une énergie négative), positive si elles se repoussent. Pour une orbite circulaire, $m v² / r = k |q_1 q_2| / r²$ donne $E = −k |q_1 q_2| / (2 r)$ : l’énergie totale est l’opposé de l’énergie cinétique.`),
      p(`Avec deux corps de masses différentes, c’est le mouvement **relatif** qui compte : même équation qu’un seul corps de **masse réduite** $μ = m_1 m_2 / (m_1 + m_2)$. Dans l’hydrogène $μ$ est 0,99946 $m_e$ ; dans le **positronium** (un électron et un positron) $μ = m_e / 2$ : pour le même rayon la période est $sqrt{2}$ fois **plus courte** (la période varie comme $sqrt{μ}$).`),
      p(`**Rutherford** : l’approche minimale pour une collision frontale est $2a$ avec $a = k q_1 q_2 / (μ v²)$. Une particule alpha de 5 MeV sur un noyau d’or ($Z = 79$) : $a$ = **23,2 fm** et approche minimale de **46,4 fm** (45,5 fm en négligeant le recul du noyau) : le noyau d’or fait au plus 7 fm de rayon, il y a bien un grand vide au centre de l’atome.`),
      fig("fig_rutherford.png", "Gauche : angle de déviation en fonction du paramètre d’impact (courbe : 2 arctan(a/b), points : simulation). Droite : trajectoires relatives pour quatre paramètres d’impact, en unités de a.", 0.95),
    ],
    5: [
      p(`**Le problème de Kepler, version électrique.** Le mouvement relatif de deux charges suit exactement celui d’un corps gravitationnel, avec $G M → k |q_1 q_2| / μ$ : orbite circulaire $v_{rel} = sqrt{k |q_1 q_2| / (μ a)}$, période $T = 2π sqrt{μ a³ / (k |q_1 q_2|)}$ ; **hyperbole de Rutherford** pour deux charges de même signe, d’excentricité $sqrt{1 + (b/a)²}$ et de distance minimale $a + sqrt{a² + b²}$.`),
      p(`**Mesures** (alpha de 5 MeV sur or, intégrateur RK45 à $10^{-11}$) : pour $b / a$ = 0,2 ; 0,5 ; 1 ; 3 ; 10 les écarts relatifs avec la formule sont **1,5 × 10⁻⁴, 3,0 × 10⁻⁴, 4,0 × 10⁻⁴, 2,9 × 10⁻⁴ et 1,1 × 10⁻⁴** (par exemple 89,964° pour 90°). L’approche minimale mesurée dans le logiciel : 5,604 × 10⁻¹⁴ m, exactement la formule.`),
      fig("fig_bohr.png", "Orbite circulaire du proton et de l’électron sur 20 tours (400 pas par tour, Verlet des vitesses) : le rayon varie de 1,2 × 10⁻⁶ et l’énergie de moins de 10⁻⁸ (écart du schéma, qui reste borné).", 0.85),
      p(`**Piège de la mesure de Rutherford.** Mettre la particule à distance finie $D$ avec la vitesse asymptotique donne une approche minimale 0,8 % trop petite : la particule a déjà perdu de l’énergie cinétique en grimpant la colline de potentiel. Le logiciel corrige la vitesse initiale ($v_0² = v² − 2 k q_1 q_2 / (μ D)$) et le décalage ($b_0 = b v / v_0$ par conservation du moment cinétique) pour que $v$ et $b$ soient les valeurs **à l’infini**.`),
      p(`**Plasma.** Pour $N$ charges, $E_i = k sum_{j≠i} q_j (r_i − r_j) / (|r_i − r_j|² + ε²)^{3/2}$ et l’accélération est $(q_i / m_i) E_i$ ; $ε$ évite les forces infinies des paires proches. L’énergie est conservée par Verlet à l’ordre $Δt²$ : écarts 1,6 × 10⁻², 4,4 × 10⁻³, 1,2 × 10⁻³ et 3,0 × 10⁻⁴ pour $Δt$ = 2, 1, 0,5, 0,25 × 10⁻³, soit des ordres de 1,87 ; 1,84 et 2,02.`),
    ],
    6: [
      p(`**Le champ de Coulomb sur la carte graphique.** Le shader qui calcule la gravitation en $O(N²)$ (module M7 du cours de mécanique) calcule $a_i = G sum_j m_j (r_j − r_i) / (r² + ε²)^{3/2}$. Avec des **charges signées à la place des masses et $G = −k$**, le même calcul donne le champ de Coulomb $E_i$ ; son potentiel $ϕ_i$ donne l’énergie électrostatique $U = ½ sum q_i V_i$. L’accélération réelle $(q_i / m_i) E_i$ est calculée côté processeur. **Le shader n’a pas été modifié.**`),
      p(`**Précision.** Champ du GPU en float contre CPU en double : écart relatif global $2,4 × 10^{-7}$ ($N$ = 2), $3,8 × 10^{-7}$ (127), $6,1 × 10^{-7}$ (1000) et $1,2 × 10^{-6}$ (4000) ; énergie à $10^{-6}$. Le centrage sur le barycentre est désactivé (le barycentre pondéré par des charges de somme nulle n’existe pas) : l’échelle est celle du problème.`),
      p(`**Quand le GPU gagne-t-il ?** Dans le logiciel, avec 400 charges, **0,99 ms par pas sur le GPU contre 0,51 ms sur le CPU** : le champ revient au processeur à chaque pas, ce qui coûte autant que le calcul lui-même. Le gain commence autour du millier de charges (mesure de M7 : 7 fois plus rapide à $N$ = 1024 pour le calcul seul). L’intégration complète sur le GPU (kick-drift-kick avec le facteur $q_i/m_i$) n’est pas faite.`),
      p(`**Au-delà.** Un arbre de Barnes-Hut ou la méthode multipôle rapide ramèneraient le coût de $N²$ à $N log N$ ou $N$ ; l’adoucissement $ε$ rend le plasma stable numériquement mais change la physique à courte portée ; le plasma réel est écranté sur la longueur de Debye, ce que le modèle de charges nues ne montre pas.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 5 --sim 21}} : trois scénarios au choix.`),
      ul([
        "**Atome** : hydrogène ou positronium, rayon réglable ; la période et l’énergie affichées sont comparées à la formule.",
        "**Rutherford** : réglez le paramètre d’impact $b / a$ et l’énergie de l’alpha ; l’approche minimale et l’angle mesurés sont comparés à la formule.",
        "**Plasma** : jusqu’à 4000 charges ; choisissez **processeur** ou **carte graphique** et regardez les millisecondes par pas.",
      ]),
    ]),
    fig("shot_s21.png", "La simulation 21 au niveau 5 : le scénario Atome (l’électron en orbite autour du proton), avec la période et l’énergie comparées à la formule ; les scénarios Rutherford et Plasma se choisissent en haut du panneau.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Attirer ou repousser",
      statement: [p(`Dites si les paires suivantes s’attirent ou se repoussent : proton-proton, proton-électron, électron-électron. Quelle différence principale avec la gravitation ?`)],
      solution: [p(`Proton-proton : **repulsion** ; proton-électron : **attraction** ; électron-électron : **répulsion**. La gravitation n’est jamais répulsive, alors que la force électrique l’est entre charges de même signe.`)],
    },
    {
      level: 2,
      title: "L’électricité contre la gravitation",
      statement: [p(`Calculez la force électrique entre un proton et un électron à la distance de Bohr ($a_0 = 5,29 × 10^{-11}$ m), puis la force de gravitation $G m_p m_e / a_0²$. Quel est leur rapport ?`)],
      solution: [
        p(`$F_{él} = k e² / a_0²$ = **$8,24 × 10^{-8}$ N** ; $F_{grav}$ = **$3,63 × 10^{-47}$ N**.`),
        p(`Rapport : **$2,27 × 10^{39}$** : la gravitation est négligeable dans un atome.`),
      ],
    },
    {
      level: 3,
      title: "L’atome de Bohr",
      statement: [p(`Pour l’électron de l’hydrogène à $r = a_0$, calculez la vitesse $v = sqrt{k e² / (μ a_0)}$, la période et l’énergie $−k e² / 2a_0$ (en eV). Quelle fraction de la vitesse de la lumière est atteinte ?`)],
      solution: [
        p(`$v$ = **$2,188 × 10^6$ m/s** ; $T = 2 π a_0 / v$ ≈ **$1,52 × 10^{-16}$ s** ; $E$ = **−13,61 eV**.`),
        p(`$v / c = 2,188 × 10^6 / 2,998 × 10^8$ = **0,0073** (environ 1/137, la constante de structure fine).`),
      ],
    },
    {
      level: 4,
      title: "Rutherford sur de l’or",
      statement: [p(`Une particule alpha de 5 MeV ($q = 2e$) vise un noyau d’or ($Z = 79$). Calculez $a = k q_1 q_2 / (μ v²)$ avec le recul du noyau ($μ / m_α$ = 0,980), puis l’approche minimale d’une collision frontale ($2a$). Comparez avec $k q_1 q_2 / E$ sans recul.`)],
      solution: [
        p(`$a$ = **23,21 fm** ($1 fm = 10^{-15}$ m).`),
        p(`Approche minimale $2a$ = **46,43 fm** ; sans recul $k q_1 q_2 / E = 45,50$ fm : le recul du noyau la fait croître de 2 %.`),
      ],
    },
    {
      level: 5,
      title: "Angles de déviation",
      statement: [p(`Calculez l’angle de déviation $θ = 2 arctan(a/b)$ pour $b = 0,5 a$, $b = a$ et $b = 2 a$. Quel paramètre d’impact donne 60° ?`)],
      solution: [
        p(`$b = 0,5 a$ : **126,87°** ; $b = a$ : **90°** ; $b = 2 a$ : **53,13°**.`),
        p(`Pour 60° : $tan 30° = a / b$, donc $b = a / tan 30°$ = **1,732 $a$**.`),
      ],
    },
    {
      level: 6,
      title: "L’ordre du schéma de Verlet",
      statement: [p(`Dans un plasma de 100 charges, l’écart maximal d’énergie vaut $1,612 × 10^{-2}$, $4,406 × 10^{-3}$, $1,232 × 10^{-3}$ et $3,047 × 10^{-4}$ pour $Δt$ = $2 × 10^{-3}$, $1 × 10^{-3}$, $5 × 10^{-4}$ et $2,5 × 10^{-4}$. Calculez les trois ordres. Que conclure ?`)],
      solution: [
        p(`$log_2(1,612 × 10^{-2} / 4,406 × 10^{-3})$ = **1,871** ; $log_2(4,406 × 10^{-3} / 1,232 × 10^{-3})$ = **1,838** ; $log_2(1,232 × 10^{-3} / 3,047 × 10^{-4})$ = **2,016**.`),
        p(`L’ordre tend vers **2** quand le pas devient petit : à gros pas, les rencontres rapprochées entre charges de signes opposés ne sont pas bien résolues et l’ordre est un peu inférieur.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "**Coulomb** : $F = k q_1 q_2 / r²$ avec $k = 8,988 × 10⁹$ ; attirante ou répulsive, $2 × 10^{39}$ fois plus forte que la gravitation dans l’atome d’hydrogène.",
      "Le mouvement relatif de deux charges est le **problème de Kepler** avec $G M → k |q_1 q_2| / μ$ : orbite de Bohr (période $1,52 × 10^{-16}$ s, énergie −13,6 eV), hyperbole de Rutherford ($θ = 2 arctan(a/b)$).",
      "Il faut donner à la particule la **vitesse et le décalage à l’infini** pour mesurer Rutherford : sinon l’approche minimale est 0,8 % trop petite.",
      "Le **même shader** de gravitation calcule le champ de Coulomb avec des charges signées et $G = −k$ ; le GPU n’est plus rapide qu’au-dessus du millier de charges.",
      "Verlet des vitesses conserve l’énergie à l’ordre 2, l’impulsion et le moment cinétique à l’arrondi près.",
    ]),
  ]),
};
