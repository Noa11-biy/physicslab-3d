const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 7,
  title: "Le circuit RLC : oscillations et résonance",
  lead: "Une bobine, un condensateur et une résistance : trois composants qui, mis en série, se comportent exactement comme un ressort, une masse et un frottement. Ce chapitre montre cette équivalence, la résonance qui permet à une radio de choisir sa station, et ce que signifie le facteur de qualité.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** pourquoi un circuit électrique oscille comme un ressort, ce que fixent la fréquence propre et le facteur de qualité Q, et comment une source choisit sa fréquence de résonance.",
      "**Le cas d’étude :** le circuit RLC série, libre (une capacité chargée qu’on referme) ou forcé (une source sinusoïdale).",
      "**Dans le logiciel :** module E5, simulation 24 ({{--sim 24}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Un condensateur chargé relié à une bobine se vide : le courant monte, dépasse le point d’équilibre, recharge le condensateur dans l’autre sens, et recommence. C’est le **même mouvement qu’une masse au bout d’un ressort**. La bobine joue la masse (elle résiste aux changements de courant), le condensateur joue le ressort (il rappelle la charge vers zéro). Une résistance joue le frottement : elle transforme peu à peu l’énergie en chaleur et les oscillations s’éteignent.`),
      p(`Si l’on pousse le circuit au bon rythme avec une source, comme on pousse une balançoire, l’amplitude grandit beaucoup : c’est la **résonance**. Le bon rythme est une propriété du circuit lui-même : plus la bobine et le condensateur sont grands, plus il est lent.`),
      p(`C’est ce qui permet à une radio de choisir une station parmi des milliers : on règle un condensateur variable pour que la fréquence propre du circuit soit celle de la station voulue, et seule celle-là fait réagir le circuit.`),
    ],
    2: [
      p(`La fréquence propre ne dépend que de la bobine et du condensateur : si l’on **divise par quatre** la capacité du condensateur, la fréquence **double**. La résistance ne change presque pas la fréquence mais fixe la durée de vie des oscillations.`),
      p(`On résume cette durée de vie par le **facteur de qualité** $Q$, à peu près le nombre d’oscillations visibles avant l’extinction. Un $Q$ élevé donne une résonance **très étroite** : le circuit ne répond qu’à une fréquence très précise, ce qui rend une radio sélective. À la résonance, la bobine et le condensateur se compensent exactement et seule la résistance limite le courant.`),
      p(`Une surprise : à la résonance, la tension aux bornes du condensateur peut être **bien plus grande que celle de la source** : $Q$ fois plus grande. Avec $Q$ = 30, une source de 2 V fait monter le condensateur à 63 V.`),
      fig("fig_rlc_libre.png", "Décharge d’un condensateur dans un circuit : oscillations amorties pour Q = 10 (avec l’enveloppe exponentielle), amortissement critique et sur-amortissement (pas d’oscillation). À droite, l’énergie qui diminue sans cesse.", 0.95),
    ],
    3: [
      p(`**Fréquence propre** : $f_0 = 1 / (2π sqrt{L C})$. Avec $L$ = 10 mH et $C$ = 100 nF : $f_0$ = **5033 Hz**. Pour $C$ = 25 nF, la fréquence double : **10 066 Hz**.`),
      p(`**Facteur de qualité** : $Q = (1/R) sqrt{L/C}$. Pour $L$ = 1 mH, $C$ = 1 µF et $R$ = 5 Ω : $f_0$ = 5033 Hz, $Q$ = **6,32** et la **largeur de la résonance** (bande passante) $f_0 / Q$ = **796 Hz**.`),
      p(`**À la résonance**, le courant est $I = U / R$ : avec $U$ = 2 V et $R$ = 10 Ω, **0,2 A**. La tension aux bornes du condensateur est $Q U$ : avec $L$ = 10 mH, $C$ = 100 nF, $Q$ = 31,6 et la tension du condensateur est **63,2 V**.`),
    ],
    4: [
      p(`**L’équation du circuit** (loi des mailles) : la somme des tensions aux bornes des trois éléments vaut celle de la source. Avec $q$ la charge du condensateur et $i = dq/dt$ le courant :`),
      eq(`L frac{d²q}{dt²} + R frac{dq}{dt} + frac{q}{C} = U cos(ω t)`),
      p(`C’est **exactement** l’équation du ressort amorti forcé du cours de mécanique, avec $L ↔ m$, $R ↔ c$, $1/C ↔ k$, $q ↔ x$ et $i ↔ v$. Pulsation propre $ω_0 = 1 / sqrt{L C}$, amortissement $γ = R / 2L$, facteur de qualité $Q = ω_0 / (2γ)$. En régime libre sous-amorti, la charge oscille à $ω_d = sqrt{ω_0² − γ²}$ en s’amortissant comme $e^{−γ t}$.`),
      p(`**Régime forcé.** L’impédance est $Z = sqrt{R² + (L ω − 1/C ω)²}$ et le courant maximal $I = U / Z$ ; il est maximal pour $ω = ω_0$ où $Z = R$ (le courant et la source sont alors en phase). Le **déphasage** vaut $tan φ = (L ω − 1/Cω)/R$ ; aux fréquences où le courant est tombé à $1/sqrt{2}$ de son maximum, il vaut ±45°. La **largeur de bande** (écart entre ces deux fréquences) vaut exactement $R/L = ω_0 / Q$.`),
      fig("fig_rlc_resonance.png", "Gauche : amplitude du courant en fonction de la fréquence de la source, pour quatre facteurs de qualité (la ligne pointillée marque 1/√2) : plus Q est grand, plus la résonance est étroite. Droite : déphasage du courant, de −90° à +90°, avec ±45° aux demi-puissances.", 0.95),
    ],
    5: [
      p(`**Points à demi-puissance.** Les pulsations pour lesquelles $I = I_{max} / sqrt{2}$ sont $ω_± = ω_0 (sqrt{1 + 1/(4Q²)} ± 1/(2Q))$, avec $ω_+ − ω_- = R/L$ et $ω_+ ω_- = ω_0²$ : elles sont symétriques **en logarithme** autour de $ω_0$. Pour $Q$ = 31,6 : $ω_-$ = 31 127 rad/s et $ω_+$ = 32 127 rad/s (écart 1000 rad/s = R/L).`),
      p(`**Trois résonances différentes.** Le courant est maximal à $ω_0$ ; la **charge** (donc la tension du condensateur) est maximale à $ω_q = sqrt{ω_0² − R²/(2L²)}$, un peu en dessous : pour $Q = 1,58$, à $0,894 ω_0$. Les deux ne coïncident que si $Q ≫ 1$.`),
      p(`**Bilan d’énergie.** $W = ½ L i² + ½ q²/C$ et $dW/dt = −R i² + U i$. En régime libre, la chaleur dissipée $∫ R i² dt$ sur 20 pseudo-périodes est égale à la perte d’énergie à $10^{-6}$ près (4,906041 × 10⁻⁶ J), et le rapport de deux maxima successifs vaut exactement $e^{−γT}$ = 0,905418 ($Q$ = 31,6).`),
      p(`**Mesures.** Le logiciel retrouve : $ω_0$ = 31 622,7766 rad/s, résonance du courant à 2 × 10⁻⁶ près sur un balayage fin, $I_{max} = U/R$ à $10^{-9}$, largeur $R/L$ à $10^{-12}$, produit $ω_+ ω_-/ω_0^2$ = 1 à $10^{-12}$, déphasage ±45,0000°, résidu de l’équation du circuit sur la solution exacte $1,9 × 10^{-10} U$.`),
    ],
    6: [
      p(`**Une expérience publiée.** Torriente-García et ses coauteurs (arXiv:2308.03315) ont mesuré la tension aux bornes d’une résistance dans un circuit RLC série alimenté par un smartphone : $L$ = 10,37 mH, $C$ = 1 µF, $R_T$ = 250 Ω. Leur ajustement donne $f_0$ = 1560,5 ± 5,9 Hz ; la formule donne **1562,9 Hz**, dans l’intervalle. Ce circuit a $Q$ = **0,407**, inférieur à 1/2 : il est **sur-amorti**, sans oscillation libre ; sa résonance du courant existe pourtant et se lit à 1563 Hz, entre des points à demi-puissance à 556 Hz et 4393 Hz (largeur $R/(2π L)$ = 3837 Hz).`),
      p(`**Pourquoi le circuit est une équation à deux pôles.** La fonction de transfert $q/U = 1/(1/C − L ω² + j R ω)$ a deux pôles $s = −γ ± j ω_d$ (sous-amorti) ; la résonance est le passage de la courbe de réponse près du pôle. Pour $Q < 1/2$ les pôles sont réels : plus d’oscillation, une courbe de réponse large.`),
      p(`**Limites du modèle.** Composants idéaux (pas de résistance de bobine, de capacité parasite ni de noyau saturable), régime linéaire, source sinusoïdale pure, résistance interne de la source ignorée. Un RLC parallèle, un couplage entre deux circuits, une bobine non linéaire ne sont pas faits.`),
      p(`**Lien avec la mécanique.** Toute la mécanique de M2 (ordre des solveurs, résonance, régimes d’amortissement) s’applique mot pour mot. C’est pour cela que {{SeriesRlc::toOscillator}} renvoie un oscillateur du module M2 : les solveurs, la solution exacte et les tests sont ceux de la mécanique.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 5 --sim 24}} : le circuit RLC.`),
      ul([
        "**Libre** : réglez R, L et C ; le facteur de qualité s’affiche, avec la période et la bande passante. La loi des mailles est vérifiée à $10^{-9}$ près.",
        "**Forcé** : déplacez la fréquence de la source sur la courbe de résonance ; le déphasage s’affiche (niveau 4 et plus).",
        "Le bouton **Expérience publiée** charge le circuit d’arXiv:2308.03315.",
      ]),
    ]),
    fig("shot_s24.png", "La simulation 24 au niveau 5 : les tensions aux bornes de chaque élément, le portrait de phase, la charge et le courant, l’énergie qui décroît.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Un ressort électrique",
      statement: [p(`Dans l’analogie entre un circuit RLC et un ressort avec une masse, que joue chaque composant ? Pourquoi la résistance fait-elle disparaître les oscillations ?`)],
      solution: [
        p(`**Bobine = masse** (inertie), **condensateur = ressort** (rappel), **résistance = frottement**, charge = position, courant = vitesse.`),
        p(`La résistance transforme l’énergie électrique en chaleur à chaque instant : l’énergie des oscillations diminue sans cesse, comme avec un frottement, et finit par s’éteindre.`),
      ],
    },
    {
      level: 2,
      title: "Accorder une radio",
      statement: [p(`Un circuit a $L$ = 10 mH et $C$ = 100 nF. Quelle est sa fréquence propre ? On remplace le condensateur par un autre quatre fois plus petit : que devient-elle ?`)],
      solution: [
        p(`$f_0 = 1 / (2π sqrt{L C})$ = **5033 Hz**.`),
        p(`Avec $C/4$ : $f_0$ est multipliée par 2, **10 066 Hz**.`),
      ],
    },
    {
      level: 3,
      title: "Facteur de qualité",
      statement: [p(`Un circuit a $L$ = 1 mH, $C$ = 1 µF et $R$ = 5 Ω. Calculez $f_0$, $Q = (1/R) sqrt{L/C}$ et la bande passante $f_0 / Q$.`)],
      solution: [
        p(`$f_0$ = **5033 Hz** ; $sqrt{L/C} = 31,62$ Ω, donc $Q$ = **6,32**.`),
        p(`Bande passante : $f_0 / Q$ = **796 Hz** (c’est aussi $R/(2π L)$).`),
      ],
    },
    {
      level: 4,
      title: "Surtension",
      statement: [p(`Le circuit $L$ = 10 mH, $C$ = 100 nF, $R$ = 10 Ω est alimenté à la résonance par une source de 2 V. Quel est le courant ? Quelle est la tension aux bornes du condensateur ?`)],
      solution: [
        p(`À la résonance $Z = R$ : $I = U / R$ = **0,2 A**.`),
        p(`$Q = (1/R) sqrt{L/C}$ = 31,62 et la tension du condensateur vaut $Q U$ = **63,2 V** : bien plus que la source.`),
      ],
    },
    {
      level: 5,
      title: "Les points à demi-puissance",
      statement: [p(`Pour le circuit de l’exercice précédent ($ω_0$ = 31 623 rad/s, $Q$ = 31,62), calculez $ω_±$ avec $ω_0(sqrt{1 + 1/4Q²} ± 1/2Q)$ puis la largeur $ω_+ − ω_-$. Comparez à $R/L$.`)],
      solution: [
        p(`$ω_-$ = **31 127 rad/s** ; $ω_+$ = **32 127 rad/s**.`),
        p(`Largeur = **1000 rad/s** = $R/L$ = 10 / 0,01 = 1000 rad/s : égalité exacte.`),
      ],
    },
    {
      level: 6,
      title: "Une expérience avec un smartphone",
      statement: [p(`Pour $L$ = 10,37 mH, $C$ = 1 µF et $R_T$ = 250 Ω, calculez $f_0$, $Q$, les fréquences à demi-puissance et la largeur $R/(2π L)$. Le circuit oscille-t-il librement ?`)],
      solution: [
        p(`$f_0$ = **1563 Hz** ; $Q$ = **0,407** ; $f_-$ = **556 Hz**, $f_+$ = **4393 Hz** ; largeur $R/(2π L)$ = **3837 Hz**.`),
        p(`$Q < 1/2$ : le circuit est **sur-amorti** et n’oscille pas librement, mais il présente une résonance de courant large autour de 1563 Hz, dans l’intervalle 1560,5 ± 5,9 Hz mesuré par les auteurs.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Le circuit RLC série est le **ressort amorti forcé** : $L ↔ m$, $R ↔ c$, $1/C ↔ k$, charge $↔$ position, courant $↔$ vitesse.",
      "**Fréquence propre** $f_0 = 1/(2π sqrt{L C})$ ; **facteur de qualité** $Q = (1/R) sqrt{L/C}$ ; amortissement $γ = R/2L$.",
      "**Résonance du courant** à $ω_0$ exactement ($I = U/R$, en phase) ; **bande passante** $R/L = ω_0/Q$ ; déphasage ±45° aux demi-puissances ; surtension $Q U$ aux bornes de $C$.",
      "La résonance de la **charge** est à $sqrt{ω_0² − R²/2L²}$, un peu plus basse ; les deux coïncident si $Q ≫ 1$.",
      "$Q < 1/2$ : sur-amorti, pas d’oscillation libre mais une résonance de courant large (expérience d’arXiv:2308.03315).",
    ]),
  ]),
};
