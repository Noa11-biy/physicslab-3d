const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 1,
  title: "Une charge dans un champ : la force de Lorentz",
  lead: "Un électron dans un tube cathodique, un proton du vent solaire, un faisceau dans un accélérateur : tous obéissent à la même loi, la force de Lorentz. Ce chapitre montre ce qu’elle fait (tourner sans accélérer), comment l’ordinateur la calcule, et pourquoi la bonne méthode n’est pas celle qu’on croit.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** pourquoi un champ magnétique fait tourner une charge sans lui donner d’énergie, et pourquoi un calcul pas à pas peut tricher sur l’énergie, sur la phase, ou sur les deux.",
      "**Le cas d’étude :** une particule dans des champs électrique et magnétique uniformes, dont on connaît la trajectoire exacte (une hélice qui dérive).",
      "**Dans le logiciel :** module E0, simulation 18 ({{--sim 18}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Une particule électrique dans un champ magnétique se comporte comme une voiture dont le volant serait bloqué : **elle ne va ni plus vite ni moins vite, elle tourne**. Lancée à la bonne vitesse, elle décrit un cercle parfait, encore et encore, dans un temps qui ne dépend pas de la vitesse. C’est ainsi que les aimants courbent les faisceaux d’un accélérateur et que la Terre piège les particules du vent solaire.`),
      p(`Si l’on ajoute un champ électrique perpendiculaire, il pousse la particule à chaque tour, mais d’un côté elle va plus vite (et son cercle est plus large), de l’autre plus lentement (cercle plus serré). Le résultat est étonnant : **le cercle tout entier glisse de côté**, dans une direction qui ne dépend ni de la charge ni de la masse.`),
      p(`L’ordinateur calcule ces trajectoires par petits pas. Une méthode naïve (Euler) fait grandir le cercle à chaque tour jusqu’à l’explosion ; une méthode très précise (RK4) le fait rétrécir lentement ; la méthode de **Boris**, inventée pour la physique des plasmas, le garde exactement de la même taille. C’est l’histoire de ce chapitre.`),
    ],
    2: [
      p(`Le champ magnétique pousse toujours **à angle droit** de la vitesse : il change la direction, jamais la vitesse. C’est pourquoi on dit qu’il **ne travaille pas** : l’énergie de la particule reste la même. Seul le champ électrique peut l’accélérer.`),
      p(`Le cercle est d’autant plus petit que le champ est fort, que la particule est lente ou que sa masse est faible. Un électron, qui est 1836 fois plus léger qu’un proton, tourne **1836 fois plus vite** dans le même champ et sur un cercle bien plus petit. La durée d’un tour ne dépend que du champ, de la charge et de la masse : c’est le principe du cyclotron et des horloges des spectromètres de masse.`),
      p(`Pour le calcul, la méthode de Boris coupe chaque pas en trois temps : un demi-coup de pouce du champ électrique, **une rotation exacte** due au champ magnétique, un autre demi-coup de pouce. La rotation étant exacte, la vitesse ne grossit ni ne diminue jamais. Mais elle tourne un peu trop lentement : l’énergie est parfaite, la position se décale peu à peu.`),
    ],
    3: [
      p(`La force sur une charge $q$ de vitesse $v$ dans des champs $E$ et $B$ est la **force de Lorentz** $F = q (E + v × B)$. Dans un champ magnétique seul, la particule parcourt un cercle de rayon $r = m v / (|q| B)$ en une période $T = 2 π m / (|q| B)$.`),
      box("exemple", "Exemple : un proton dans 0,1 tesla", [
        p(`Un proton à 1000 km/s dans 0,1 T : rayon $r = 1,6726 × 10⁻²⁷ × 10⁶ / (1,602 × 10⁻¹⁹ × 0,1)$ = **10,44 cm**, période **0,656 µs**, soit 1,52 million de tours par seconde. Un électron à la même vitesse tourne sur un cercle de **0,057 mm**, environ 1836 fois plus petit.`),
      ]),
      p(`Avec un champ électrique $E$ perpendiculaire à $B$, le centre du cercle dérive à la vitesse $E / B$ : pour $E = 1000$ V/m et $B = 0,01$ T, **100 000 m/s**, quelle que soit la particule.`),
    ],
    4: [
      p(`Décomposons la vitesse en une partie le long de $B$ et une partie perpendiculaire. **Le long de $B$**, seul le champ électrique agit (mouvement uniformément accéléré). **Perpendiculairement**, la vitesse tourne à la pulsation $ω_c = q B / m$ ; si $E_⊥ ≠ 0$ le centre du cercle dérive à $v_d = E × B / B²$. La trajectoire est une hélice dont le pas est $v_∥ T$, qui avance en dérivant.`),
      eq(`m frac{dv}{dt} = q (E + v × B),    frac{dx}{dt} = v`),
      p(`**Deux façons de se tromper.** Euler explicite multiplie la norme de la vitesse par $sqrt{1 + (ω_c Δt)²}$ à chaque pas : avec 20 pas par tour, 1,048 par pas, donc un facteur $2 × 10^{16}$ après 40 tours : la trajectoire devient une spirale géante. RK4 est bien meilleur à court terme (pente d’erreur $−4$) mais **perd lentement de l’énergie** : 5,1 % après 200 tours à 20 pas par tour.`),
      fig("fig_boris_energie.png", "Gauche : écart relatif de l’énergie sur 200 périodes, à 20 pas par période (échelle logarithmique) : Euler explose, RK4 perd 5 %, Boris reste à 4 × 10⁻¹⁴. Droite : écart de position en rayons de Larmor : Boris se décale en phase.", 0.95),
      fig("fig_boris_helice.png", "Un cercle qui dérive sous E × B (12 pas par période) : la trajectoire exacte, la méthode de Boris, et Euler qui quitte l’image en spirale.", 0.8),
    ],
    5: [
      p(`**L’algorithme de Boris.** Avec $h = q Δt / 2m$ : $v⁻ = v + h E$ ; $v⁺ = R v⁻$ où $R$ est la rotation d’angle $θ$ avec $tan(θ/2) = ω_c Δt / 2$ (construite par $t = h B$, $s = 2t / (1 + t²)$, $v' = v⁻ + v⁻ × t$, $v⁺ = v⁻ + v' × s$) ; $v_{n+1} = v⁺ + h E$. La position avance par demi-pas avant et après, avec les champs lus à mi-pas : $x → x + v Δt / 2$, kick, $x → x + v Δt / 2$.`),
      eq(`θ = 2 arctan paren{frac{ω_{c} Δt}{2}} = ω_{c} Δt − frac{(ω_{c} Δt)³}{12} + …`),
      p(`**Ce que cela garantit.** La rotation est orthogonale : en champ magnétique pur $|v|$ est conservée **à l’arrondi près, quel que soit le pas** (écart de $3 × 10⁻¹⁴$ à $2 × 10⁻¹¹$ sur $10^5$ pas, de $ω_c Δt = 0,1$ à 20). Le schéma est symétrique, donc **réversible** : $400$ pas en avant puis $400$ en arrière, dans des champs variables, ramènent à l’état initial à $8 × 10⁻¹⁴$. Il est d’ordre 2 : pentes mesurées **2,000** (Boris) et **4,000** (RK4).`),
      fig("fig_boris_ordre.png", "Erreur de position d’une hélice avec E et B obliques en fonction du nombre de pas : Boris est d’ordre 2, RK4 d’ordre 4 (RK4 avec 5 fois moins de pas pour le même coût).", 0.62),
      p(`**Mais la phase.** La pulsation numérique est $θ / Δt < ω_c$ : à 20 pas par période elle vaut **0,99189** $ω_c$, soit 0,8 % trop lente. Après $n$ périodes la particule a un retard de phase $2 π n (1 − 0,99189)$ : 0,92 radian après 18 périodes, soit un écart de position de $2 sin(0,46) ≈ 0,88$ rayon de Larmor (0,91 mesuré). Le logiciel l’affiche : **le schéma qui conserve l’énergie n’est pas pour autant le plus précis en position**.`),
      box("attention", "Attention : « conservatif » ne veut pas dire « précis »", [
        p(`Boris tient l’énergie à $10^{-14}$ mais perd la phase ; RK4 a une position excellente à court terme et une énergie qui fuit. Selon la question (où est la particule ? quelle est son énergie ? combien de tours ?), ce n’est pas la même méthode qui gagne. Pour un plasma de millions de particules suivies pendant des milliards de pas, c’est la conservation qui compte, et Boris est le standard.`),
      ]),
    ],
    6: [
      p(`**Pourquoi Boris est si bon.** Pour $E = 0$, la rotation de Cayley $R = (1 − Δt Ω/2)^{−1} (1 + Δt Ω/2)$ ($Ω$ : matrice antisymétrique du champ) est orthogonale, donc de déterminant 1 : **le volume de l’espace des phases est conservé** (Qin et coll., 2013), ce qui explique l’absence de dérive d’énergie à long terme même en champs variables. L’étude de Wang, Zhang, Ye et Xu (arXiv:2503.18482) montre que parmi les algorithmes de ce type, Boris, dont l’angle est $2 arctan(ω_c Δt/2)$, suit le mieux le **centre-guide** (mouvement lent), alors qu’une rotation d’angle exactement $ω_c Δt$ suit mieux la **giration** (mouvement rapide) : le bon choix dépend des fréquences qui comptent.`),
      p(`**Dérive de $E × B$ à grand pas.** À $ω_c Δt = 1$ (6 pas par tour seulement), la vitesse de dérive moyenne vue par Boris vaut 0,50002 pour $E/B = 0,5$ : le mouvement lent est correct même quand la giration est mal résolue, ce qui permet des pas bien plus grands que la période cyclotron dans les codes de plasma.`),
      p(`**Constantes et unités.** Le logiciel travaille en unités SI avec les valeurs CODATA 2022 : proton $m_p = 1,67262192595 × 10⁻²⁷$ kg, électron $m_e = 9,1093837139 × 10⁻³¹$ kg, $e = 1,602176634 × 10⁻¹⁹$ C. Pour un proton à 1 T, $ω_c = 9,57883 × 10⁷$ rad/s, $T = 65,594$ ns, rayon à $10⁶$ m/s : 1,044 cm. Au-delà de $0,1 c$ le modèle non relativiste cesse de valoir et le module le signale.`),
      p(`**Limites.** Champs uniformes seulement pour la solution exacte ; pas de rayonnement de la particule (une charge qui tourne rayonne : voir le chapitre 8) ; pas de correction relativiste. La combinaison de ce chapitre avec un champ non uniforme est le sujet du suivant.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 5 --sim 18}} : une particule chargée dans des champs uniformes.`),
      ul([
        "Choisissez **proton** ou **électron**, puis réglez le champ B, la vitesse et l’angle entre la vitesse et B (hélice si l’angle n’est pas 90°).",
        "Ajoutez un **champ électrique perpendiculaire** (niveau 3 et plus) : le cercle dérive sous E × B.",
        "Au niveau 5 cochez **Euler**, **RK4** et **Boris** : regardez l’écart d’énergie (courbe logarithmique) et l’écart de position. Baissez le nombre de pas par période pour voir chaque méthode s’écarter.",
      ]),
    ]),
    fig("shot_s18.png", "La simulation 18 au niveau 5 : l’hélice exacte (bleu) et les trois méthodes, le tableau d’écarts, les courbes d’énergie et de position.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Pourquoi une charge tourne sans accélérer",
      statement: [p(`Un champ magnétique courbe la trajectoire d’une particule chargée mais ne change pas sa vitesse. Expliquez pourquoi avec l’idée d’une force toujours perpendiculaire au mouvement.`)],
      solution: [p(`Une force perpendiculaire à la vitesse ne peut pas faire avancer plus vite ni ralentir la particule : elle ne fait que tourner la direction du mouvement, comme la tension d’une corde fait tourner une pierre qu’on fait tournoyer sans l’accélérer. **Le champ magnétique ne travaille pas** ; seul un champ électrique peut changer l’énergie de la particule.`)],
    },
    {
      level: 2,
      title: "Électron et proton",
      statement: [p(`Dans un même champ magnétique, un électron et un proton ont la même vitesse. Qui tourne le plus vite ? De quel facteur ? Qui décrit le plus grand cercle ?`)],
      solution: [
        p(`La pulsation $ω_c = |q| B / m$ est inversement proportionnelle à la masse : l’électron tourne $m_p / m_e$ = **1836** fois plus vite.`),
        p(`Le rayon $r = m v / (|q| B)$ est proportionnel à la masse : c’est le **proton** qui décrit le plus grand cercle, 1836 fois plus grand.`),
      ],
    },
    {
      level: 3,
      title: "Un proton dans 0,1 tesla",
      statement: [p(`Un proton va à 1000 km/s perpendiculairement à un champ de 0,1 T. Calculez le rayon de son cercle, sa période et le nombre de tours par seconde. Quel est le rayon pour un électron de même vitesse ?`)],
      solution: [
        p(`$r = m_p v / (e B)$ = **10,44 cm** ; $T = 2 π m_p / (e B)$ = **0,656 µs** ; fréquence = **1,525 million de tours par seconde**.`),
        p(`Électron : $r = m_e v / (e B)$ = **0,0569 mm**.`),
      ],
    },
    {
      level: 4,
      title: "Dérive de E × B",
      statement: [p(`Dans un champ magnétique de 0,01 T on ajoute un champ électrique de 1000 V/m perpendiculaire. À quelle vitesse dérive le centre du cercle ? Dépend-elle de la charge de la particule ?`)],
      solution: [
        p(`$v_d = E / B = 1000 / 0,01$ = **$10^5$ m/s**.`),
        p(`Non : ni la charge ni la masse n’y interviennent ; un électron et un proton dérivent ensemble, dans la même direction ($E × B$), ce qui ne crée donc aucun courant.`),
      ],
    },
    {
      level: 5,
      title: "La phase de Boris",
      statement: [p(`On intègre un mouvement circulaire avec la méthode de Boris à 20 pas par période. Calculez l’angle de rotation par pas, le rapport de la pulsation numérique à la pulsation exacte, le retard de phase après 18 périodes et l’écart de position correspondant (en rayons de Larmor).`)],
      solution: [
        p(`$ω_c Δt = 2π / 20$ = 0,3142 ; $θ = 2 arctan(0,1571)$ = **0,3116 rad** ; rapport $θ / (ω_c Δt)$ = **0,9919**.`),
        p(`Retard après 18 périodes : $2π × 18 × (1 − 0,9919)$ = **0,917 rad**.`),
        p(`Écart de position : $2 sin(0,917 / 2)$ = **0,885** rayon de Larmor (0,91 mesuré dans le logiciel).`),
      ],
    },
    {
      level: 6,
      title: "L’explosion d’Euler",
      statement: [p(`Euler explicite multiplie la vitesse par $sqrt{1 + (ω_c Δt)²}$ à chaque pas. Avec 20 pas par période, calculez ce facteur, puis le facteur total sur la vitesse après 800 pas (40 périodes) et sur l’énergie après 4000 pas (200 périodes). Comparez à la valeur mesurée $3,2 × 10^{163}$.`)],
      solution: [
        p(`Facteur par pas : $sqrt{1 + 0,3142²}$ = **1,048**. Après 800 pas : $1,048^{800}$ = **$2,2 × 10^{16}$** sur la vitesse.`),
        p(`Énergie après 4000 pas : $(1 + 0,3142²)^{4000}$ = **$3,24 × 10^{163}$**, exactement la valeur relevée dans le logiciel : le calcul à la main explique l’explosion.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "**Force de Lorentz** : $F = q (E + v × B)$. Le champ magnétique **ne travaille pas** : il fait tourner la vitesse, à la pulsation $ω_c = |q| B / m$, sur un cercle de rayon $m v / (|q| B)$.",
      "Avec $E ⊥ B$, le cercle **dérive** à la vitesse $E / B$, la même pour toutes les charges.",
      "**Euler explicite** fait croître la vitesse de $sqrt{1 + (ω_c Δt)²}$ par pas ; **RK4** perd lentement de l’énergie ; **Boris** garde $|v|$ à l’arrondi près (rotation exacte, réversible, ordre 2).",
      "Boris **retarde la phase** : pulsation numérique $2 arctan(ω_c Δt/2) / Δt$, 0,8 % trop lente à 20 pas par période : l’énergie parfaite ne garantit pas la position.",
      "La dérive lente ($E × B$) reste juste même quand la giration est mal résolue : on peut prendre des pas bien plus grands que la période.",
    ]),
  ]),
};
