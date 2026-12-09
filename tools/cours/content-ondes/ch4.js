const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 4,
  title: "La cuve à ondes : réflexion et réfraction",
  lead: "Quand une vague passe d’une eau profonde à une eau peu profonde, elle ralentit et change de direction, exactement comme un rayon de lumière qui entre dans l’eau. Ce chapitre suit cette idée jusqu’au calcul sur carte graphique.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** pourquoi une vague tourne en changeant de profondeur (loi de Snell-Descartes), pourquoi une partie rebondit, quand toute l’onde rebondit (réflexion totale), et pourquoi des rides circulaires s’affaiblissent en 1/√r.",
      "**Le cas d’étude :** une cuve à ondes de profondeur variable : une interface plane, une lentille circulaire, une source ponctuelle ou un paquet d’ondes plan.",
      "**Dans le logiciel :** module O3, simulation 15 ({{--sim 15}}), calcul sur le processeur en double précision, sur la carte graphique en simple précision, ou sur les deux.",
    ]),
  ]),
  levels: {
    1: [
      p(`Roulez en voiture sur un trottoir en pente douce qui descend vers un champ de sable, de biais. La roue gauche touche le sable en premier et ralentit ; la roue droite, encore sur le bitume, continue à pleine vitesse. Résultat : la voiture **tourne** vers le côté qui ralentit. C’est exactement ce que fait une vague qui passe d’une eau profonde (rapide) à une eau peu profonde (lente) : son front se redresse et elle change de direction.`),
      p(`C’est aussi pourquoi les vagues arrivent presque parallèlement à la plage, même quand le vent les pousse de côté : près du bord l’eau est peu profonde, la vague ralentit et se redresse. Et c’est pourquoi un rayon de lumière se plie en entrant dans l’eau : la lumière y va moins vite.`),
      p(`À la frontière entre les deux zones, une **partie** de la vague ne passe pas et rebondit, comme un reflet sur une vitre. Plus l’écart de vitesse entre les deux zones est grand, plus ce reflet est fort. Et dans certains cas (en venant de la zone lente, avec un angle assez oblique) **toute** la vague est renvoyée : c’est la réflexion totale, la même qui fait briller l’intérieur d’un diamant.`),
      p(`Laissez enfin tomber une goutte : des rides circulaires s’éloignent. Elles ont une hauteur de plus en plus faible, parce que la même énergie doit se répartir sur un cercle de plus en plus grand. Et si l’on pose au fond une bosse en forme de disque, les vagues se rassemblent derrière elle, comme la lumière derrière une loupe.`),
    ],
    2: [
      p(`À la surface de l’eau, la **vitesse des vagues** dépend de la profondeur $h$ : $c = sqrt{g h}$ pour les vagues longues, avec $g = 9,81$ m/s². Quatre fois moins profond, deux fois plus lent. La **fréquence**, elle, est imposée par la source et **ne change pas** quand l’onde passe d’une zone à l’autre. Comme $c = λ f$, la longueur d’onde se raccourcit dans la zone lente : les crêtes se resserrent.`),
      p(`On appelle **indice** de la zone lente le rapport $n = c_{rapide} / c_{lent}$. La loi de **Snell-Descartes** relie les angles (mesurés par rapport à la perpendiculaire à la frontière) :`),
      p(`**sin θ₁ / sin θ₂ = c₁ / c₂**`, { align: "center", color: "1F3A5F", bold: true }),
      p(`Si la zone d’arrivée est plus lente, l’angle diminue : la vague se redresse. Dans le cas inverse (lent vers rapide), le sinus de θ₂ pourrait dépasser 1 : il n’y a plus d’onde transmise, c’est la **réflexion totale**, au-delà de l’**angle limite** $θ_c$ tel que $sin θ_c = c_{lent} / c_{rapide}$.`),
      fig("fig_rides.png", "Amplitude des rides autour d’une source ponctuelle. Les points sont les maxima relevés dans le calcul ; la courbe est la solution exacte (fonction de Hankel) et la courbe en pointillés la loi en 1/√r. L’écart est de 0,6 %.", 0.78),
      p(`**Rides circulaires :** l’énergie d’une onde en cercle se répartit sur un cercle de circonférence $2π r$ ; l’énergie par mètre de cercle décroît comme $1/r$, et l’amplitude, qui varie comme la racine de l’énergie, décroît comme $1/sqrt{r}$. Le logiciel mesure une pente de −0,5017 pour une pente exacte de −1/2.`),
    ],
    3: [
      p(`**Vitesse selon la profondeur.** Avec $c = sqrt{g h}$ et $g = 9,81$ m/s² : $h = 1$ m donne $c = 3,13$ m/s ; $h = 0,25$ m donne $c = 1,57$ m/s. Un quart de la profondeur : la **moitié** de la vitesse. Dans le logiciel on règle directement le rapport des vitesses (par défaut 0,6).`),
      p(`**Longueur d’onde.** Une source à $f = 2$ Hz envoie, dans la zone rapide ($c_1 = 1$ m/s), des vagues de longueur $λ_1 = c_1 / f = 0,5$ m. Dans la zone lente ($c_2 = 0,6$ m/s) : $λ_2 = 0,6 / 2 = 0,3$ m. Les crêtes sont plus serrées dans le rapport 0,6, et l’indice vaut $n = 1/0,6 = 1,67$.`),
      p(`**Snell-Descartes.** Un train d’ondes arrive sur la frontière avec $θ_1 = 30°$, la zone d’arrivée étant à 0,6 fois la vitesse : $sin θ_2 = 0,6 × sin 30° = 0,3$, donc $θ_2$ = **17,46°**. La vague se redresse de 12,5°.`),
      box("exemple", "Exemple : la partie qui rebondit", [
        p(`Incidence normale (θ₁ = 0), même rapport de vitesses 0,6. Le **coefficient de réflexion** de l’amplitude est $R = (c_1 − c_2) / (c_1 + c_2) = 0,4 / 1,6 = 0,25$, donc l’énergie renvoyée est $R² = 0,0625$ soit 6,25 %. Inclinée à 30°, la valeur est de 4,2 %. Tout le reste passe : la réflexion est faible tant que les vitesses sont voisines.`),
      ]),
      p(`**Angle limite.** En allant de la zone lente vers la zone rapide (rapport 0,6), $sin θ_c = 0,6$, donc $θ_c = 36,87°$. Au-delà, plus rien ne passe.`),
    ],
    4: [
      p(`**Raccord à la frontière.** Les deux grandeurs qui doivent être continues sont la hauteur $u$ et le flux $c² ∂u/∂x$ (c’est ce qui conserve l’énergie quand $c$ saute). Pour une onde plane incidente avec l’angle $θ_1$, ces deux conditions et la conservation de $k_y$ (la composante parallèle à la frontière du vecteur d’onde, $k = ω/c$) donnent :`),
      eq(`frac{sin θ_{1}}{c_{1}} = frac{sin θ_{2}}{c_{2}}`),
      eq(`R = frac{c_{1} cos θ_{1} − c_{2} cos θ_{2}}{c_{1} cos θ_{1} + c_{2} cos θ_{2}}`),
      p(`$R$ est le coefficient de réflexion de l’amplitude ; la fraction d’**énergie** réfléchie est $R²$. Pour $c_2 / c_1 = 0,6$ et $θ_1 = 30°$ : $θ_2 = 17,46°$, $R = (0,866 − 0,6 × 0,954) / (0,866 + 0,6 × 0,954) = 0,2042$ et $R² = 4,17$ %, valeur affichée par le logiciel (« réfléchie : 4,2 % »). Au-delà de l’angle limite, $sin θ_2 > 1$, $θ_2$ devient complexe, $|R| = 1$ et l’onde dans le second milieu est **évanescente** (elle décroît exponentiellement avec la distance à la frontière).`),
      fig("fig_snell.png", "Angle du faisceau transmis en fonction de l’angle d’incidence pour un milieu 1,43 fois plus lent (c₂/c₁ = 0,7) : loi de Snell-Descartes du continu (pointillés), loi de la grille (trait plein) et deux mesures du logiciel sur un paquet d’ondes (points).", 0.78),
      p(`La figure montre que **la mesure est plus proche de la loi de la grille que de celle du continu** : l’écart (1,5° à 20°) vient de la grille de calcul, étudiée au niveau 5.`),
      p(`**Rides circulaires.** L’énergie conservée sur un cercle donne $A ∝ 1/sqrt{r}$ ; la forme exacte est la fonction de Hankel $|H_0(k r)|$, qui tend vers $sqrt{2/(π k r)}$ loin de la source. Entre $r = 0,5$ m et 2,5 m, le rapport $A sqrt{r}$ varie de 0,05679 à 0,05717 : constant à 0,7 %.`),
    ],
    5: [
      p(`**L’équation.** Pour une profondeur variable, $u_{tt} = ∇·(c² ∇u)$ (avec $c² = g h$). On la discrétise comme au chapitre 1, avec une particularité : la valeur de $c²$ sur la face entre deux cases est la **moyenne arithmétique** des $c²$ des deux cases. Ce choix, et pas un autre, rend l’énergie discrète (avec les mêmes $c²$ de face) **exactement conservée** : dérive de 3,8 × 10⁻¹⁵ avec $c$ variant de 0,6 à 1,7, quatre murs, sur 1500 pas. Un champ de vitesse partout égal redonne le schéma uniforme à l’identique (écart 0). Le pas de temps est fixé par la **vitesse maximale** du milieu.`),
      p(`**Une source ponctuelle** $A sin(ω t)$ ajoutée à une case donne le champ $|H_0(k r)|$ : $A(r) / |H_0(k r)|$ est constant à 0,57 % de $r = 0,5$ à 2,5 m (λ = 0,5 m, 16 cases par longueur d’onde).`),
      p(`**Le faisceau suit la vitesse de groupe.** Un paquet d’ondes avance à la vitesse de **groupe**, dont la direction diffère de celle du vecteur d’onde sur une grille anisotrope (chapitre 3) : l’écart atteint +1,5° dans la zone lente où le paquet n’a que 7 cases par longueur d’onde. La loi de Snell **de la grille** exprime la conservation de $ω$ et de $k_y$ avec la relation de dispersion discrète, puis calcule la direction de la vitesse de groupe $(v_x, v_y)$. Mesuré (λ = 0,5 m, 10 cases par longueur d’onde, $c_1 = 1$, $c_2 = 0,7$, paquet de largeur 0,5 m) :`),
      tbl(
        ["θ₁", "Snell du continu", "Loi de la grille", "Mesuré"],
        [["20°", "13,85°", "15,36° (15,42° pour le paquet entier)", "15,32°"], ["40°", "26,74°", "28,32° (28,34°)", "28,25°"]],
        [1400, 2300, 3400, 2198],
        { align: ["c", "c", "c", "c"] }
      ),
      p(`**Calcul sur carte graphique.** L’équation 2D se prête très bien à un calcul parallèle : chaque case a besoin de ses quatre voisines, **un fil de calcul par case**. Le programme (un « compute shader ») calcule en simple précision (float, environ 7 chiffres) ; le CPU, en double précision, sert de **juge**. Écarts mesurés après 300 à 600 pas : $10⁻⁶$ à $3 × 10⁻⁶$ dans quatre configurations (uniforme avec source, interface avec paquet, lentille et bords mixtes, dimensions quelconques) ; sur 10 000 pas, la dérive float / double passe de 9,6 × 10⁻⁶ à 3,9 × 10⁻⁵. Débit : de 1,5 à 2,2 milliards de cases mises à jour par seconde sur le GPU contre 15 millions sur le CPU (en construction de développement) : un facteur 100 à 150.`),
    ],
    6: [
      p(`**L’énergie réfléchie d’un paquet n’est pas celle d’une onde plane.** Un paquet de largeur 0,5 m a un spectre angulaire d’écart-type $1/(k σ) ≈ 10°$ : il contient des ondes planes d’angles voisins, dont chacune est réfléchie selon son propre $|R(θ)|²$. La prédiction correcte est la moyenne de $|R(θ)|²$ sur ce spectre, pondérée par $ω² exp(−σ² |k − k_0|²)$ en suivant la vitesse de groupe de chaque composante. Mesures (énergie réfléchie : mesure, prédiction « paquet », Fresnel d’onde plane) :`),
      tbl(
        ["Cas", "Mesurée", "Paquet", "Onde plane"],
        [
          ["θ₁ = 20°, c₂/c₁ = 0,7", "0,0197", "0,0221", "0,0258"],
          ["θ₁ = 40°, c₂/c₁ = 0,7", "0,0074", "0,0085", "0,0103"],
          ["θ₁ = 30°, de 0,7 vers 1", "0,0227", "0,0247", "0,0051"],
          ["θ₁ = 55° (réflexion totale)", "0,9713", "0,9587", "1"],
        ],
        [3600, 1900, 1900, 1898],
        { align: ["l", "c", "c", "c"] }
      ),
      p(`Près de l’angle limite ($θ_c = asin(0,7) = 44,4°$) l’onde plane se trompe **d’un facteur 4** (0,0051 contre 0,0227 mesuré) : une partie des composantes du paquet est en dessous de l’angle limite et se transmet (0,0287 mesuré en transmission à 55°). La prédiction du paquet perd elle-même en précision près de l’angle limite (1,3 % d’énergie, 0,9° d’angle).`),
      p(`**Une lentille circulaire est un escalier** de cases : rugosité de l’ordre de $dx$, alors qu’une interface verticale est exacte. Avec $c$ lent au centre, le disque focalise les vagues derrière lui.`),
      p(`**Pièges de mesure.** (1) Un faisceau réfléchi de quelques % d’énergie n’a pas de centre fiable : à 40° et 0,7 % de l’énergie le centre donne 36,1° pour 40° ; le logiciel n’affiche donc l’angle réfléchi qu’au-dessus de 10 %. (2) La zone « transmise » d’une réflexion totale doit commencer à 1 m de l’interface : l’onde évanescente y vaut $exp(−2 κ x)$ avec $κ = 5,3$ m⁻¹. (3) Un paquet doit partir à 4 largeurs au moins des bords et de l’interface (queue gaussienne) et arriver loin de l’éponge ; les instants de mesure se déduisent de la géométrie. (4) Sur le GPU, il faut une barrière mémoire après chaque pas avant de relire le champ, et les valeurs des sources sont calculées en double sur le CPU. (5) Le champ est singulier au nœud de la source (pointe cinq fois plus haute que les rides) : on écrête l’**affichage**, pas le calcul.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 4 --sim 15}}, choisissez « **un train d’ondes plan** » et « **interface : zone plus lente à droite** ».`),
      ul([
        "Réglez l’**angle d’incidence θ₁** : les rayons blancs et bleus montrent les directions prévues, le panneau Invariants compare l’angle **mesuré** à l’angle prévu.",
        "Cochez « **zone lente à gauche** » (niveau 4) et montez θ₁ au-delà de l’angle limite : plus rien ne passe, c’est la réflexion totale.",
        "Au niveau 5, choisissez le **processeur** : CPU, GPU ou les deux (le CPU vérifie le GPU : l’écart max et L2 s’affichent).",
        "Avec « **une goutte** » et « **eau partout pareille** », la courbe A(r) montre la loi en 1/√r, comparée à |H₀(kr)| au niveau 5.",
      ]),
    ]),
    fig("shot_s15.png", "La simulation 15 au niveau 4 : un paquet d’ondes oblique a traversé la frontière (trait orange). À droite, les angles prévus (17,5°) et mesuré (18,9°, loi de la grille) ; en bas la répartition de l’énergie.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Pourquoi les vagues arrivent droit sur la plage",
      statement: [p(`Le vent pousse des vagues de biais vers une plage. Pourquoi arrivent-elles presque parallèlement au rivage ? (Pensez à la voiture dont une roue entre dans le sable.)`)],
      solution: [p(`Près du rivage l’eau est peu profonde, donc les vagues vont plus lentement. La partie du front d’onde qui est la plus proche du bord ralentit en premier, l’autre partie continue plus vite : le front **tourne** et se redresse jusqu’à devenir presque parallèle à la plage.`)],
    },
    {
      level: 2,
      title: "Longueur d’onde dans la zone lente",
      statement: [p(`Une source à 2 Hz envoie des vagues de vitesse 1 m/s dans la zone profonde. Elles entrent dans une zone où la vitesse est 0,6 m/s. Calculez la longueur d’onde de chaque côté. Que vaut la fréquence dans la zone lente ?`)],
      solution: [
        p(`Zone rapide : $λ_1 = c_1 / f = 1 / 2$ = **0,5 m** ; zone lente : $λ_2 = 0,6 / 2$ = **0,3 m**.`),
        p(`La fréquence reste **2 Hz** de chaque côté : elle est imposée par la source et ne change pas.`),
      ],
    },
    {
      level: 3,
      title: "Loi de Snell-Descartes",
      statement: [p(`Un train d’ondes arrive sur une frontière avec un angle d’incidence de 30°. La zone d’arrivée est 0,6 fois plus lente. Calculez l’angle transmis, l’indice $n$ de la zone lente et l’angle de réflexion.`)],
      solution: [
        p(`$sin θ_2 = 0,6 × sin 30° = 0,3$ donc $θ_2$ = **17,46°**.`),
        p(`$n = c_1 / c_2 = 1/0,6$ = **1,67**.`),
        p(`Réflexion : l’angle de l’onde réfléchie est égal à l’angle d’incidence, soit **30°**.`),
      ],
    },
    {
      level: 3,
      title: "Vitesse et profondeur",
      statement: [p(`La vitesse des vagues longues est $c = sqrt{g h}$ avec $g = 9,81$ m/s². Calculez-la pour $h = 1$ m et pour $h = 0,25$ m. Quel est le rapport ? Quelle profondeur donne 0,6 fois la vitesse d’une eau profonde de 1 m ?`)],
      solution: [
        p(`$h = 1$ m : $c = sqrt{9,81}$ = **3,13 m/s** ; $h = 0,25$ m : $c$ = **1,57 m/s** ; rapport **0,5**.`),
        p(`Pour un rapport 0,6, $h_2 / h_1 = 0,6² = 0,36$ : une profondeur de **0,36 m**.`),
      ],
    },
    {
      level: 4,
      title: "La partie qui rebondit",
      statement: [p(`Pour $c_2/c_1 = 0,6$, calculez la fraction d’énergie réfléchie en incidence normale, puis à 30° avec $R = (c_1 cos θ_1 − c_2 cos θ_2)/(c_1 cos θ_1 + c_2 cos θ_2)$ (on a trouvé $θ_2 = 17,46°$). Comparez à la valeur affichée par le logiciel (4,2 %).`)],
      solution: [
        p(`Normale : $R = 0,4/1,6 = 0,25$, énergie $R²$ = **6,25 %**.`),
        p(`À 30° : $cos 30° = 0,866$, $cos 17,46° = 0,954$ ; $R = (0,866 − 0,572)/(0,866 + 0,572)$ = **0,2042** ; $R²$ = **4,17 %**, soit les 4,2 % affichés. Le reste (95,8 %) est transmis.`),
      ],
    },
    {
      level: 4,
      title: "Angle limite",
      statement: [p(`Les vagues vont de la zone lente ($c = 0,6$) vers la zone rapide ($c = 1$). Calculez l’angle limite $θ_c$. Que se passe-t-il pour $θ_1 = 50°$ ?`)],
      solution: [
        p(`$sin θ_c = c_{lent}/c_{rapide} = 0,6$ donc $θ_c$ = **36,87°**.`),
        p(`À 50° (> θ_c), $sin θ_2 = sin 50° / 0,6 = 1,28 > 1$ : il n’y a plus d’onde transmise, c’est la **réflexion totale** (l’onde dans la zone rapide est évanescente, elle décroît en s’éloignant de la frontière).`),
      ],
    },
    {
      level: 5,
      title: "Amplitude des rides",
      statement: [p(`L’amplitude d’une ride circulaire varie comme $1/sqrt{r}$. Si elle vaut 0,08 à $r = 0,5$ m, que vaut-elle à 2,5 m ? Que valent le rapport des énergies par mètre de cercle et la pente log-log de $A(r)$ ?`)],
      solution: [
        p(`$A(2,5) = 0,08 × sqrt{0,5 / 2,5}$ = **0,0358**.`),
        p(`L’énergie par mètre de cercle varie comme $A²$, donc dans le rapport $0,5 / 2,5 = 0,2$ ; la **pente log-log** de $A(r)$ vaut **−1/2**. Le logiciel mesure −0,5017.`),
      ],
    },
    {
      level: 5,
      title: "Snell du continu contre Snell de la grille",
      statement: [p(`Dans le logiciel ($c_2/c_1 = 0,7$, 10 cases par longueur d’onde dans le milieu 1), on mesure 15,32° pour $θ_1 = 20°$ avec un paquet d’ondes. Calculez la prédiction du continu $arcsin(0,7 sin θ_1)$ et comparez à la mesure. Que faut-il en conclure ?`)],
      solution: [
        p(`$arcsin(0,7 × sin 20°) = arcsin(0,2394)$ = **13,85°**.`),
        p(`La mesure (15,32°) est **1,47° plus grande** : le continu se trompe de 1,5°. La loi de la grille (conservation de $ω$ et $k_y$, vitesse de groupe discrète) donne **15,36°** pour l’onde plane de même fréquence (15,42° pour le paquet entier), à 0,04° de la mesure.`),
        p(`Conclusion : à 10 cases par longueur d’onde, c’est la loi de la **grille** qui décrit le faisceau ; l’écart au continu est un défaut de calcul qui diminuerait avec un maillage plus fin.`),
      ],
    },
    {
      level: 6,
      title: "Énergie réfléchie d’un paquet",
      statement: [p(`On mesure, pour $θ_1 = 30°$ en allant de $c_1 = 0,7$ vers $c_2 = 1$, une énergie réfléchie de 0,0227, alors que Fresnel pour une onde plane en prédit 0,0051. Calculez l’angle limite. Pourquoi l’onde plane se trompe-t-elle d’un facteur 4 ici ?`)],
      solution: [
        p(`$θ_c = arcsin(0,7)$ = **44,4°**.`),
        p(`À 30° l’incidence est loin sous $θ_c$ : la réflexion de l’onde plane est faible (0,5 %). Mais le paquet a un spectre angulaire de ±10° environ, donc il contient des composantes jusqu’à 40° ; $|R(θ)|²$ croît très vite quand on s’approche de $θ_c$, et la moyenne pondérée (0,0247) est dominée par les composantes les plus obliques. Le rapport mesure / onde plane vaut $0,0227 / 0,0051 ≈ 4,5$.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Une vague **ralentit** en eau peu profonde ($c = sqrt{g h}$) ; sa fréquence ne change pas, sa **longueur d’onde** diminue.",
      "À la frontière, **Snell-Descartes** : $sin θ_1 / c_1 = sin θ_2 / c_2$ ; une partie rebondit ($R² ≈ 4$ % à 30° pour 0,6) ; au-delà de l’**angle limite** (lent → rapide), réflexion totale.",
      "Une source ponctuelle donne des rides en $1/sqrt{r}$ (fonction de Hankel $|H_0(k r)|$ exacte, mesurée à 0,6 %).",
      "Sur une grille, le faisceau suit la **vitesse de groupe** : la loi de la **grille** prévoit l’angle à 0,05° près, le continu se trompe de 1,5° à 10 cases par longueur d’onde.",
      "La carte graphique calcule en simple précision, un fil par case : 100 à 150 fois plus vite que le processeur, à $10⁻⁶$ près ; le CPU en double précision vérifie.",
    ]),
  ]),
};
