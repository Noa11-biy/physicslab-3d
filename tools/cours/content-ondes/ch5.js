const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 5,
  title: "Deux fentes et la diffraction",
  lead: "Quand une onde traverse une fente étroite, elle ne continue pas tout droit : elle s’étale. Avec deux fentes, les deux ondes qui en sortent se croisent et dessinent des bandes. C’est l’expérience par laquelle on a compris que la lumière est une onde.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** la diffraction par une fente, les franges d’interférence de deux fentes (Young), le réseau de plusieurs fentes, et pourquoi la théorie du manuel (Fraunhofer) ne colle pas toujours à la mesure.",
      "**Le cas d’étude :** une onde plane arrive sur un écran percé de 1 à 5 fentes ; on lit l’intensité sur un écran d’observation et on la compare à la théorie.",
      "**Dans le logiciel :** module O4, simulation 16 ({{--sim 16}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Dans une cuve d’eau, des vagues régulières arrivent sur une barrière percée d’une petite ouverture. De l’autre côté, les vagues ne continuent pas en ligne droite comme un faisceau : elles repartent de l’ouverture **en demi-cercles**, comme si l’ouverture était elle-même une petite source. On appelle cela la **diffraction**, et elle est d’autant plus marquée que l’ouverture est petite.`),
      p(`Percez maintenant **deux** ouvertures voisines. Chacune renvoie ses demi-cercles, et les deux familles de rides se croisent. En certains endroits une crête de l’une rencontre une crête de l’autre : elles s’additionnent et l’eau monte très haut. En d’autres, une crête de l’une rencontre un creux de l’autre : elles s’annulent et l’eau reste calme. Sur un mur placé au fond, on voit une alternance régulière de zones agitées et de zones calmes : ce sont des **franges**.`),
      p(`Thomas Young a fait cette expérience avec de la **lumière** au début des années 1800 : il a vu des franges, et c’est ce qui a convaincu les savants que la lumière est une onde (une balle ne ferait pas de franges). On la refait aujourd’hui avec des électrons, avec des atomes, et même avec de grosses molécules : eux aussi se comportent comme des ondes.`),
      p(`Écartez les deux fentes : les franges se resserrent. Prenez des vagues plus longues : les franges s’élargissent. Le logiciel permet de faire tout cela, et il mesure la position des franges pour la comparer à la formule.`),
    ],
    2: [
      p(`**Deux idées, deux effets.** (1) **Chaque fente diffracte** : plus elle est étroite devant la longueur d’onde $λ$, plus l’onde s’étale. Si la fente est plus étroite que $λ$, l’onde part dans toutes les directions ; si elle est très large, elle forme un faisceau presque droit. (2) **Les fentes interfèrent** : en un point de l’écran, les deux ondes arrivent avec un **retard** différent selon le trajet. Si le retard est un nombre entier de périodes, elles s’ajoutent (frange brillante) ; s’il est d’une demi-période en plus, elles s’annulent (frange sombre).`),
      p(`**L’interfrange.** La distance entre deux franges brillantes sur un écran placé à la distance $D$ des fentes est $i = λ D / a$, où $a$ est l’écartement des fentes. Elle double si l’on double la longueur d’onde ou la distance, elle est divisée par deux si l’on double l’écartement.`),
      p(`**Le motif complet** est le **produit** des deux effets : la tache de diffraction d’une fente (large, à bords doux) sert d’enveloppe, et les franges des deux fentes s’y logent. C’est pourquoi, à l’écran, les franges sont fortes au centre et s’éteignent sur les côtés.`),
      fig("fig_young_facteurs.png", "Le motif de deux fentes (vert) est le produit de la tache d’une fente (bleu, large) par les franges d’interférence de deux fentes (orange, fines). Pour λ = 1 m, fentes de largeur b = 2 m écartées de a = 4 m.", 0.78),
      p(`Un détail curieux : avec $b = 2$ m et $a = 4$ m (le double), la frange d’ordre 2 **manque**. Elle tombe exactement là où la tache d’une fente s’annule. Chaque fois que l’écartement est un multiple entier de la largeur, certains ordres disparaissent.`),
    ],
    3: [
      p(`**Interfrange.** Un laser rouge de longueur d’onde $λ = 650$ nm éclaire deux fentes écartées de $a = 0,2$ mm ; l’écran est à $D = 2$ m. L’interfrange vaut $i = λ D / a = 650 × 10⁻⁹ × 2 / (0,2 × 10⁻³)$ = **6,5 mm** : des franges bien visibles à l’œil. Dans une cuve avec $λ = 1$ m, $a = 4$ m, $D = 12$ m : $i = 1 × 12 / 4$ = **3 m**.`),
      p(`**Une seule fente.** La tache centrale de diffraction est limitée par un premier minimum à l’angle $θ$ tel que $sin θ = λ / b$ ($b$ = largeur de la fente). Pour $λ = 1$ m et $b = 2$ m : $sin θ = 0,5$ donc $θ = 30°$. Pour une fente plus large ($b = 3$ m) : $sin θ = 0,333$ et $θ = 19,5°$ : la tache se resserre. Si $b < λ$, $sin θ$ dépasserait 1 : il n’y a plus de minimum, l’onde part dans toutes les directions.`),
      box("exemple", "Exemple : trois nombres à retenir", [
        p(`Pour la simulation par défaut ($λ = 1$ m, $b = 2$ m, $a = 4$ m, écran à $D = 12$ m) : l’interfrange prévu est $λ D / a = 3,0$ m ; la tache d’une fente s’annule en $y = ± D tan 30° = ± 6,9$ m ; entre ces deux zéros on voit donc environ **$2 × 6,9 / 3 ≈ 4,6$** franges, soit en comptant les maxima 5 franges brillantes.`),
      ]),
    ],
    4: [
      p(`**Différence de marche.** Deux fentes séparées de $a$ : pour un point vu sous l’angle $θ$ (loin des fentes), le trajet de l’onde qui vient de la fente du haut est plus long (ou plus court) de $δ = a sin θ$. L’interférence est constructive si $δ = m λ$ et destructive si $δ = (m + 1/2) λ$. Premier minimum : $sin θ = λ / (2a)$. Pour de petits angles, $sin θ ≈ tan θ ≈ y / D$ et l’on retrouve l’interfrange $i = λ D / a$.`),
      p(`**Intensité.** Chaque fente, de largeur $b$, diffracte avec une intensité $sinc²(π b sin θ / λ)$ où $sinc(x) = sin x / x$ ; deux fentes interfèrent avec $cos²(π a sin θ / λ)$. L’intensité totale est leur produit :`),
      eq(`frac{I(θ)}{I(0)} = sinc² paren{frac{π b sin θ}{λ}} × cos² paren{frac{π a sin θ}{λ}}`),
      p(`Positions des minima de Young pour $a = 4$ m, $λ = 1$ m : $sin θ = 0,125$ ; 0,375 ; 0,625…, soit $θ = 7,18°$ ; $22,0°$ ; $38,7°$, donc sur un écran à 12 m : $y = 1,51$ m, 4,85 m… Le zéro de $sinc$ en $sin θ = λ/b = 0,5$ ne coïncide avec aucun de ces minima, mais **l’ordre 2** des maxima ($sin θ = 2λ/a = 0,5$) tombe dessus : il disparaît. Plus généralement, si $a / b$ est un entier $q$, les ordres multiples de $q$ manquent.`),
      p(`La **distance** compte : la formule suppose l’écran très loin devant la taille de l’ouverture. Le **nombre de Fresnel** $F = b² / (λ D)$ le dit : $F ≪ 1$ (champ lointain, Fraunhofer) ; $F ≈ 1$ ou plus (champ proche, la tache change de forme avec la distance). Pour la simulation par défaut, $F = 4 / 12 = 0,33$ pour une fente, mais $a² / (λ D) = 1,33$ pour l’écartement : on n’est pas tout à fait « loin ».`),
      fig("shot_s16.png", "La simulation 16 au niveau 4 : une onde plane (venue de la gauche) traverse deux fentes (écran orange) ; les traits blanc et bleu sont les directions des premiers minima ; l’écran d’observation est le trait turquoise ; en bas l’intensité mesurée (vert) contre la théorie de Fraunhofer (bleu).", 1.0),
    ],
    5: [
      p(`**Le calcul.** L’écran est un **masque** de cases : toutes les faces qui touchent une case de l’écran ont un coefficient **nul** (mur rigide, $∂u/∂n = 0$). Un écran d’une case d’épaisseur est déjà opaque : avec un écran plein, de l’autre côté la valeur reste à **zéro exactement**, en double comme en float sur la carte graphique, et l’énergie discrète reste conservée à $10⁻¹⁴$. Une fente de $W$ cases ouvertes mesure exactement $W dx$ (la frontière est sur la face entre deux cases). Le GPU n’a pas à connaître l’écran : il lit les mêmes coefficients de faces qu’au chapitre 4.`),
      p(`**Une onde plane** est produite par une **ligne** de sources en phase, de chaque côté de laquelle part une onde d’amplitude $A dx / (2 c² sin(k dx))$ : sur la grille, le saut au nœud de la source avec la relation de dispersion discrète donne 0,084303 pour une source d’amplitude 1, et le logiciel mesure 0,084357 (rapport 1,0006). L’expression du continu $A / (2 c ω)$ donnerait 0,079577 : **6 % de trop peu** à 10 cases par longueur d’onde.`),
      p(`**Lire l’intensité.** Le module prend quatre instantanés espacés d’un quart de période : pour $u = A cos(φ + k π/2)$, $u_0 − u_2 = 2 A cos φ$ et $u_1 − u_3 = −2 A sin φ$, d’où $A = sqrt{(u_0 − u_2)² + (u_1 − u_3)²} / 2$, exact pour une sinusoïde. Dans les tests on utilise la **détection synchrone** : somme de $u(t) e^{−iω t}$ avec une fenêtre de Hann ; elle retrouve 0,700000 et 0,200000 pour des signaux de 0,7 et 0,2, même sans nombre entier de périodes.`),
      p(`**Fraunhofer par FFT.** Le champ lointain est la transformée de Fourier de l’ouverture : $A(θ) ∝ F[text{ouverture}](sin θ / λ)$. Pour $N$ fentes de largeur $b$ et de pas $a$ :`),
      eq(`frac{I(θ)}{I(0)} = sinc² paren{frac{π b sin θ}{λ}} × paren{frac{sin(N φ)}{N sin φ}}²,   φ = frac{π a sin θ}{λ}`),
      p(`Pics principaux en $sin θ = m λ / a$, de largeur $≈ λ/(N a)$, séparés par $N − 1$ minima et $N − 2$ pics secondaires ; au sommet l’intensité est $N²$ fois celle d’une fente. La FFT d’une ouverture de deux fentes ($b = 2$, $a = 4$) retrouve la formule à 8,4 × 10⁻⁴ près et les minima à 0,125 ; 0,375 ; 0,5 ; 0,625 ; 0,875 exactement.`),
      fig("fig_young.png", "Intensité sur un arc de 22 m derrière l’écran (λ = 1 m, 10 cases par longueur d’onde) : mesure sur la grille (vert), théorie de Fraunhofer (bleu) et intégrale de Rayleigh-Sommerfeld avec la phase de la grille (orange pointillé), pour une et pour deux fentes.", 0.95),
      box("attention", "Attention : cinq fentes en champ proche", [
        p(`À $D = 12$ m, un réseau de 5 fentes ($a = 4$ m, $b = 2$ m, largeur totale 18 m) a un nombre de Fresnel $(N a)² / (λ D) = 27$ : on est en **champ proche**, et la théorie de Fraunhofer ne s’applique pas. La mesure montre des pics larges (de l’ordre de 2 m) et un minimum au centre, qui n’ont rien à voir avec les pics fins prévus (largeur $λ/(N a) = 0,05$ en $sin θ$). Ils sont très bien décrits par l’intégrale de Rayleigh-Sommerfeld avec la phase de la grille (niveau 6). Il faudrait $D ≫ N² a² / λ$, soit des centaines de mètres ici : la longueur de **Talbot** $2 a² / λ = 32$ m donne l’ordre de grandeur des « images » du réseau.`),
      ]),
    ],
    6: [
      p(`**Au-delà de Fraunhofer.** L’intégrale de **Rayleigh-Sommerfeld** (écran rigide, 2ᵉ espèce) calcule le champ à n’importe quelle distance :`),
      eq(`u(P) = −frac{k}{2} ∫_{text{ouverture}} H_{0}^{(1)}(k r) dy'`),
      p(`où $H_0^{(1)} = J_0 + i Y_0$ est la fonction de Hankel et $r$ la distance entre un point $y'$ de l’ouverture et le point $P$ (le facteur vient de $∫ H_0 dy' = 2 e^{i k x} / k$ sur un plan entier : sans écran on retrouve une amplitude 1). Elle redonne Fraunhofer quand $r → ∞$.`),
      p(`**La grille décale les franges.** Sur un arc de 22 longueurs d’onde, avec 10 cases par longueur d’onde, **le premier minimum des franges de deux fentes est mesuré à $sin θ = 0,1338$ contre 0,1238 prévu**, soit **+8,1 %** (+3,8 % pour le premier zéro d’une fente simple : 0,5135 contre 0,4948). Les trois courbes théoriques (Fraunhofer, Rayleigh-Sommerfeld continu, grille) s’écartent de la mesure de 0,060 ; 0,058 ; 0,012 pour une fente et de 0,151 ; 0,095 ; 0,028 pour deux fentes ($a = 4$ m), en différence maximale des courbes normalisées.`),
      p(`**La cause est l’anisotropie de la grille (chapitre 3), pas l’écran.** Preuve : deux sources ponctuelles en phase dans le vide, séparées de 4 m, donnent le même décalage (minima à 0,1346 et 0,3907 mesurés, 0,1262 et 0,3739 par Hankel exact). Le nombre d’onde de la grille varie d’environ 1 % avec la direction à 10 cases par longueur d’onde ; sur un trajet de 22 longueurs d’onde, deux directions voisines (écart de 10° environ) se déphasent d’environ $0,02 λ$, soit quelques pour cent du demi-$λ$ qui fixe le premier minimum. La **phase stationnaire de la grille** (la phase de l’onde de la grille dont la vitesse de groupe va de la source au point) prévoit **exactement** le décalage : 0,1346 et 0,3907, identiques à quatre chiffres. Avec elle, l’écart sur les minima de la mesure à l’intégrale tombe à 0,0024 ; 0,0038 et 0,0055 en $sin θ$ (une fente, $a = 4$ m, $a = 6$ m). À 20 cases par longueur d’onde (grille deux fois plus fine) le décalage n’est plus que de **+2,7 %** (0,1282 contre 0,1248).`),
      p(`**Dans le module** (écran à $D = 12$ m, $a = 4$ m) : l’interfrange mesuré vaut 3,21 à 3,24 m, contre 3,00 m (formule $λ D / a$), 3,02 m (premier minimum exact) et 3,20 m (phase de la grille). La courbe orange du graphique (niveau 5 et 6) se superpose à la mesure.`),
      p(`**Pièges.** (1) Lire un minimum sur une courbe bruitée : exiger une profondeur (< 30 % du maximum). (2) Le minimum où le zéro de la fente coïncide avec celui du réseau est **dégénéré** ; on l’ignore à ±0,06. (3) Un test où une grandeur « presque nulle » est mesurée (amplitude de l’autre côté d’un écran plein) doit exiger **zéro exactement** et non « petit ». (4) Les tolérances de ces tests ne se desserrent pas à la légère : un écart de 8 % qu’on explique est plus précieux qu’un seuil à 10 %.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 4 --sim 16}} : une onde plane traverse deux fentes.`),
      ul([
        "Réglez la **largeur** et l’**écartement** des fentes, la **taille des vagues** (longueur d’onde) : l’interfrange mesuré s’affiche à côté de la valeur prévue (niveau 3 et suivants).",
        "Passez à **une fente** : la tache centrale s’élargit quand on rétrécit la fente. Au niveau 5 (« Nombre de fentes ») essayez 3, 4, 5 : les pics secondaires apparaissent.",
        "Au niveau 5, choisissez le **processeur** (CPU, GPU, les deux) : l’écart GPU / CPU est de l’ordre de 10⁻⁶. Au niveau 6, la courbe orange est l’intégrale de Rayleigh-Sommerfeld avec la phase de la grille ; la courbe blanche (graphe de droite) est la FFT de l’ouverture.",
      ]),
    ]),
  ],
  exercises: [
    {
      level: 1,
      title: "Pourquoi des bandes ?",
      statement: [p(`Deux fentes voisines laissent passer des vagues. Pourquoi voit-on sur le mur du fond des zones très agitées séparées par des zones calmes, plutôt qu’une agitation uniforme ?`)],
      solution: [p(`Chaque fente est une source de rides circulaires. En un point du mur, les deux rides arrivent avec un retard différent : si une crête rencontre une crête, elles s’additionnent (zone très agitée) ; si une crête rencontre un creux, elles s’annulent (zone calme). Le retard dépend de la position sur le mur : d’où l’alternance régulière de bandes.`)],
    },
    {
      level: 2,
      title: "Que devient l’interfrange ?",
      statement: [p(`Dans l’expérience de Young, l’interfrange vaut $i = λ D / a$. Que devient-elle si l’on : (a) double la distance à l’écran ? (b) passe à une lumière bleue de longueur d’onde deux fois plus courte ? (c) double l’écartement des fentes ?`)],
      solution: [
        p(`(a) $i$ est **doublée** (proportionnelle à $D$). (b) $i$ est **divisée par 2** (proportionnelle à $λ$). (c) $i$ est **divisée par 2** (inversement proportionnelle à $a$).`),
      ],
    },
    {
      level: 3,
      title: "Laser et fentes",
      statement: [p(`Un laser de 650 nm éclaire deux fentes écartées de 0,2 mm ; l’écran est à 2 m. Calculez l’interfrange. Pour la cuve ($λ = 1$ m, $a = 4$ m, $D = 12$ m), calculez-la aussi.`)],
      solution: [
        p(`Laser : $i = λ D / a = 650 × 10⁻⁹ × 2 / (2 × 10⁻⁴)$ = **6,5 mm**.`),
        p(`Cuve : $i = 1 × 12 / 4$ = **3 m**.`),
      ],
    },
    {
      level: 3,
      title: "Diffraction par une fente",
      statement: [p(`Pour une onde de longueur d’onde 1 m, calculez l’angle du premier minimum de diffraction pour une fente de largeur 2 m, puis de 3 m. Que dire d’une fente de 0,5 m ?`)],
      solution: [
        p(`$sin θ = λ / b$ : $b = 2$ m donne $sin θ = 0,5$, $θ$ = **30°** ; $b = 3$ m donne $sin θ = 0,333$, $θ$ = **19,5°**.`),
        p(`Pour $b = 0,5$ m, $sin θ = 2 > 1$ : il n’y a **pas de minimum**, l’onde part dans toutes les directions.`),
      ],
    },
    {
      level: 4,
      title: "Minima de Young et ordre manquant",
      statement: [p(`Pour $λ = 1$ m, $a = 4$ m et $b = 2$ m : calculez les trois premiers angles de minimum des franges ($sin θ = (m + 1/2) λ / a$), leur position sur un écran à 12 m, puis dites quel ordre de maximum disparaît.`)],
      solution: [
        p(`$sin θ$ = **0,125 ; 0,375 ; 0,625**, donc $θ$ = **7,18° ; 22,0° ; 38,7°**.`),
        p(`Sur l’écran : $y = D tan θ$ = **1,51 m** et **4,85 m** pour les deux premiers.`),
        p(`$a / b = 2$ : l’ordre **2** manque : le maximum d’ordre 2 est à $sin θ = 2 λ / a = 0,5$, exactement là où la tache d’une fente s’annule ($sin θ = λ / b = 0,5$).`),
      ],
    },
    {
      level: 5,
      title: "Un réseau de cinq fentes",
      statement: [p(`Cinq fentes ($N = 5$, $a = 4$ m, $b = 2$ m, $λ = 1$ m), écran à $D = 12$ m. Donnez : la position du premier pic principal, sa largeur $λ/(N a)$, le nombre de minima et de pics secondaires entre deux pics principaux, le gain d’intensité au sommet, le nombre de Fresnel $((N−1)a + b)²/(λ D)$ et la longueur de Talbot $2 a²/λ$. L’écran est-il en champ lointain ?`)],
      solution: [
        p(`Premier pic : $sin θ = λ/a$ = **0,25**. Largeur $λ/(N a)$ = **0,05** en $sin θ$. Entre deux pics : $N − 1$ = **4 minima** et $N − 2$ = **3 pics secondaires**. Gain : $N²$ = **25**.`),
        p(`Nombre de Fresnel : $(4 × 4 + 2)² / 12$ = **27**, longueur de Talbot $2 × 16 / 1$ = **32 m**.`),
        p(`**Non** : $27 ≫ 1$, l’écran est en champ **proche** : les pics fins prévus ne sont pas encore séparés.`),
      ],
    },
    {
      level: 5,
      title: "La FFT d’une ouverture",
      statement: [p(`Une ouverture est échantillonnée tous les $dy = 0,1$ m ; une fente est faite de 20 échantillons égaux à 1. (a) Quelle est sa largeur $b$ ? (b) À quelle fréquence spatiale $f$ le spectre s’annule-t-il pour la première fois ? (c) Quel angle ($λ = 1$ m) correspond à $sin θ = λ f$ ?`)],
      solution: [
        p(`(a) $b = 20 × 0,1$ = **2 m**. (b) Le spectre d’une fente est un $sinc$ qui s’annule en $f = 1/b$ = **0,5 m⁻¹**.`),
        p(`(c) $sin θ = λ f = 0,5$, soit $θ$ = **30°**, le même angle que la formule $sin θ = λ/b$ : la FFT de l’ouverture contient bien la diffraction.`),
      ],
    },
    {
      level: 6,
      title: "Ce que la grille ajoute",
      statement: [p(`(a) L’onde plane d’une source en ligne a, sur la grille, l’amplitude $A dx / (2 c² sin(k dx))$ au lieu de $A / (2 c ω)$. Calculez le rapport pour $λ = 1$ m, $c = 1$ m/s, $C = 0,625$, avec 10 cases ($dx = 0,1$ m) puis 20 cases ($dx = 0,05$ m) par longueur d’onde, où $k dx = 2 arcsin(sin(ω dt/2)/C)$. (b) Le premier minimum des franges est mesuré à 0,1338 pour 0,1238 en théorie ; la phase de la grille prévoit 0,1320. Quels écarts relatifs ?`)],
      solution: [
        p(`(a) 10 cases : rapport **1,059** (6 % de plus que le continu) ; 20 cases : **1,014** (1,4 %). Le défaut diminue comme le carré du pas, comme la dispersion de la grille.`),
        p(`(b) Mesure contre théorie : $0,1338 / 0,1238$ = **+8,1 %** ; mesure contre phase de la grille : $0,1338 / 0,1320$ = **+1,4 %**. La grille explique plus de 80 % de l’écart ; avec une grille deux fois plus fine, le premier est à +2,7 % (0,1282 contre 0,1248).`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Une ouverture **diffracte** : $sin θ = λ/b$ au premier minimum ; deux ouvertures **interfèrent** : interfrange $i = λ D / a$. Le motif est le **produit** des deux effets.",
      "Si $a/b$ est un entier $q$, les ordres multiples de $q$ manquent ; avec N fentes, pics fins de largeur $λ/(N a)$ et $N − 2$ pics secondaires.",
      "Fraunhofer (champ lointain) est la **FFT de l’ouverture** ; il n’est valable que si $D ≫ b²/λ$ (nombre de Fresnel petit) : 5 fentes à 12 m sont en champ proche.",
      "Un écran est un **masque** de faces fermées : opaque à zéro exactement ; une onde plane vient d’une **ligne** de sources dont l’amplitude sur la grille a sa propre formule.",
      "La **grille décale les franges** de 8 % à 22 longueurs d’onde (10 cases par λ) par son anisotropie ; la phase de la grille le prédit à quatre chiffres, 20 cases par λ le ramènent à 2,7 %.",
    ]),
  ]),
};
