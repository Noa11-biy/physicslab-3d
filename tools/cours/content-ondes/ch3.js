const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 3,
  title: "Quand la grille ralentit les ondes",
  lead: "Une grille de calcul n’est pas un simple décor : c’est un petit milieu matériel, avec sa propre façon de ralentir les ondes courtes et sa propre vitesse maximale. Comprendre ce milieu, c’est comprendre toutes les erreurs que l’on rencontrera ensuite.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** pourquoi un calcul d’onde ralentit quand les ondes sont courtes, pourquoi cela dépend de la direction sur une surface, et pourquoi un pas de temps trop grand fait tout exploser.",
      "**Le cas d’étude :** une onde plane sur la grille du saute-mouton, solution **exacte** du schéma, que l’on compare à la mesure.",
      "**Dans le logiciel :** module O2, simulation 14 ({{--sim 14}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Une grille de calcul est comme un escalier : les marches sont régulières, et si l’on veut y dessiner une courbe, on la voit en marches. Pour une grande vague (des marches toutes petites devant elle) l’escalier est invisible. Pour une toute petite vague (presque aussi petite qu’une marche), il se voit, et la vague **ralentit**, un peu comme une bille qui doit monter et descendre chaque marche au lieu de rouler tout droit.`),
      p(`Conséquence : sur la grille, les petites vagues vont moins vite que les grandes. Si l’on envoie une impulsion qui contient des vagues de toutes tailles, les grandes arrivent en premier et les petites en retard : l’impulsion s’étale et se couvre d’un petit « sillage » de ridules. C’est exactement ce que fait un **prisme** avec la lumière (où les couleurs ne vont pas à la même vitesse), mais ici c’est un défaut de calcul, pas de la physique.`),
      p(`Autre surprise : sur une surface, l’escalier est carré. Une vague qui avance **en diagonale** ne ressent pas les marches comme une vague qui avance parallèlement aux bords. Elle va un tout petit peu plus vite ou plus lentement : on dit que la grille est **anisotrope** (elle a des directions privilégiées).`),
      p(`Enfin la grille a une **vitesse limite** : l’information ne peut passer que d’une case à la case voisine à chaque pas. Si on demande à l’onde réelle d’avancer de plus d’une case par pas, la grille ne peut pas suivre : les valeurs se mettent à osciller de plus en plus fort et tout explose. Le calcul est alors dit **instable**.`),
    ],
    2: [
      p(`La règle pratique est la suivante : une onde est bien calculée si elle compte **au moins une dizaine de cases par longueur d’onde**. Avec 10 cases par longueur d’onde, la vitesse d’une onde simulée est inférieure d’environ 1 % à la vitesse réelle ; avec 5 cases, d’environ 5 % ; avec 4 cases, d’environ 8 % ; avec 3,3 cases (la limite du raisonnable), d’environ 12 %.`),
      fig("fig_vitesse_phase.png", "Vitesse de phase calculée par la grille (divisée par la vraie vitesse) en fonction du nombre de cases par longueur d’onde, pour quatre valeurs du nombre de Courant. Les points sont mesurés dans le logiciel (C = 0,5). À C = 1 la grille est parfaite en 1D.", 0.82),
      p(`Il y a deux vitesses à ne pas confondre. La **vitesse de phase** est celle d’une crête isolée ; la **vitesse de groupe** est celle d’un **paquet d’ondes** (une salve d’oscillations), donc celle de l’énergie et de l’information. Sur la grille, la seconde est plus lente que la première pour les ondes courtes : un paquet qui contient environ 6 cases par longueur d’onde avance à 90 % de la vitesse réelle, alors que ses crêtes avancent à 97 %.`),
      p(`Plus le **nombre de Courant** $C = c dt / dx$ est proche de 1, plus la grille est précise en une dimension : à $C = 1$ l’erreur d’espace et l’erreur de temps se **compensent exactement**. En contrepartie $C$ ne doit pas dépasser 1. Sur une surface, la limite tombe à environ 0,71 ; et à cette limite un résultat curieux apparaît : la diagonale devient exacte, mais pas les axes.`),
      p(`L’erreur de la grille se calcule : c’est le tableau le plus utile à connaître avant de se fier à un résultat de simulation.`),
      tbl(
        ["Cases par longueur d’onde", "Vitesse de phase (C = 0,5)", "Retard après 20 longueurs d’onde"],
        [["40", "0,9992", "0,015 λ"], ["20", "0,9969", "0,06 λ"], ["10", "0,9876", "0,25 λ"], ["6,7", "0,9719", "0,56 λ"], ["5", "0,9495", "1,0 λ"], ["3,3", "0,8837", "2,3 λ"]],
        [3200, 3000, 3098],
        { align: ["c", "c", "c"] }
      ),
    ],
    3: [
      p(`**Combien de cases par longueur d’onde ?** Pour $λ = 1$ m et des cases de $dx = 0,1$ m, on a $λ / dx = 10$ cases par longueur d’onde. On note $x = 2π / 10 = 0,628$ (le « déphasage par case »).`),
      p(`**La vitesse simulée.** Une formule approchée suffit pour les ondes assez longues : vitesse simulée / vitesse réelle $≈ 1 − (1 − C²) x² / 24$. Avec $C = 0,5$ : $1 − 0,75 × 0,395 / 24 = 0,9877$ ; l’exacte (calculée par la formule complète) vaut 0,9876. Avec $C = 0,9$, 0,9969 : plus proche de 1 encore.`),
      box("exemple", "Exemple : le retard accumulé", [
        p(`Une onde simulée à 10 cases par longueur d’onde ($C = 0,5$) voyage à 98,76 % de sa vitesse réelle. Après avoir parcouru 20 longueurs d’onde, son retard vaut $20 × (1 − 0,9876) = 0,25$ longueur d’onde, soit **un quart de période** : c’est largement visible si l’on compare deux calculs. Avec 20 cases par longueur d’onde, le retard n’est que de 0,06.`),
      ]),
      p(`**Le pas de temps maximal.** Pour des cases de 1 cm et une vitesse $c = 340$ m/s (le son dans l’air), la condition de stabilité en une dimension est $dt ≤ dx / c = 0,01 / 340 = 2,94 × 10⁻⁵$ s ; sur une surface $dt ≤ dx / (c sqrt{2}) = 2,08 × 10⁻⁵$ s. Pour simuler 1 s de son il faut donc au moins 34 000 pas (1D) ou 48 000 pas (2D).`),
    ],
    4: [
      p(`Une onde plane $e^{i(k x − ω t)}$ est solution **exacte** du schéma (la grille est linéaire et ne change pas si on la décale d’une case) à condition que $ω$ et $k$ soient reliés par :`),
      eq(`sin paren{frac{ω dt}{2}} = C sin paren{frac{k dx}{2}}`),
      p(`C’est la **relation de dispersion de la grille**. La vitesse de phase s’en déduit, avec $x = k dx$ :`),
      eq(`frac{v_{ph}}{c} = frac{ω}{c k} = frac{2 arcsin paren{C sin(x/2)}}{C x} ≈ 1 − frac{(1 − C²) x²}{24}`),
      p(`Pour $C = 1$ : $sin(ω dt / 2) = sin(k dx / 2)$ et $ω dt = k dx$, c’est-à-dire $ω = c k$ **exactement**. Pour $C → 0$ (l’espace seul, sans le temps), on retrouve la chaîne de masses du chapitre 2, $v_{ph}/c = sin(x/2)/(x/2)$.`),
      p(`**La condition CFL** (Courant, Friedrichs, Lewy, 1928) a une version géométrique : le **domaine de dépendance numérique** (les cases dont dépend une case après un pas : ses voisines) doit contenir le domaine de dépendance physique (la zone parcourue par l’onde en un pas, $c dt$). Cela impose $c dt ≤ dx$ en 1D. Elle découle aussi de la relation de dispersion : $arcsin$ n’est défini que si $C sin(k dx/2) ≤ 1$, et le pire cas $k dx = π$ donne $C ≤ 1$.`),
      box("attention", "Attention : une erreur de grille n’est pas une erreur de modèle", [
        p(`La dispersion de la grille **n’existe pas dans la physique** de la corde continue : c’est un artefact. On le distingue de la dispersion physique d’une chaîne réelle de masses (chapitre 2) en diminuant $dx$ : l’artefact disparaît, la dispersion physique reste.`),
      ]),
    ],
    5: [
      p(`**Vitesse de groupe.** En dérivant la relation de dispersion on obtient :`),
      eq(`frac{v_{g}}{c} = frac{dω}{c dk} = frac{cos(x/2)}{sqrt{1 − C² sin²(x/2)}}`),
      p(`Pour $x = 1$ (6,3 cases par longueur d’onde) et $C = 0,5$ : $v_{ph}/c = 0,968280$ et $v_g/c = 0,903938$ ; pour la chaîne seule ($C → 0$) 0,958851 et 0,877583. Le logiciel vérifie la dérivée de $ω(k)$ par différences finies (écart de l’ordre de $10⁻⁸$) et mesure la vitesse d’un paquet d’ondes en suivant le centre de $sum x u²$ : écart relatif à la formule de −1,2 × 10⁻¹⁵ ($C = 1$), −9,9 × 10⁻⁶ ($C = 0,9$), −2,4 × 10⁻⁵ ($C = 0,5$).`),
      p(`**En 2D**, $sin²(ω dt/2) = C² [sin²(k_x dx/2) + sin²(k_y dx/2)]$. La vitesse de phase dépend de la direction :`),
      fig("fig_anisotropie.png", "Vitesse de phase divisée par c en fonction de la direction de l’onde (C = 0,6), pour trois finesses de grille. Sur les axes (0°, 90°) l’onde est plus lente qu’en diagonale (45°) ; l’écart croît quand la grille est plus grossière.", 0.6),
      p(`Mesures : pour $C = 0,65$ et 60 × 60 cases, un mode à 2,4° de l’axe a $v_{ph}/c = 0,960058$, un mode à 45° : 0,994527, à 61,4° : 0,983010. La formule et la mesure par le spectre s’accordent à $10⁻⁷$. La diagonale va **0,034 c plus vite** que l’axe à ce $C$, soit 3,6 %. À $C = 1/sqrt{2}$ (la limite 2D) la diagonale est exacte à l’ordre dominant ; en revanche les axes ne le sont pas.`),
      p(`**Instabilité.** Pour un mode de nombre d’onde $k$ la récurrence en temps a les racines $λ + 1/λ = 2 − 4 C² S²$ où $S² = sin²(k_x dx/2) + sin²(k_y dx/2)$. Si $|2 − 4 C² S²| > 2$ une racine a un module supérieur à 1 : $|b| + sqrt{b² − 1}$ avec $b = 1 − 2 C² S²$. Le logiciel mesure la croissance d’un mode proche de Nyquist : 1,442964 pour $C = 1,02$ (1D, mode 190), 3,433275 pour $C = 1,2$, 2,450844 en 2D à $C = 0,78$, **soit les valeurs prévues à 6 chiffres**.`),
    ],
    6: [
      p(`**L’état initial doit être cohérent avec la grille.** Quand on lance un paquet d’ondes avec la vitesse initiale du continu ($u_t = −c f'$), la grille « entend » ce paquet comme un mélange d’une onde qui va à droite et d’une petite onde qui va à gauche : 8 % d’amplitude de retour à 6 cases par longueur d’onde. Les vitesses de groupe mesurées sont alors fausses de −1,5 × 10⁻² ($C = 1$), −1,0 × 10⁻², −2,6 × 10⁻³ et −1,1 × 10⁻³ : ce n’est pas la grille qui se trompe, c’est l’état initial. D’où la méthode `+"{{Wave1D::setStates}}"+`, qui impose les **deux** niveaux de temps $u^{−1}$ et $u^0$ d’un paquet purement progressif ; l’écart tombe à 3 × 10⁻⁵ au plus et, à $C = 1$, à 7 × 10⁻¹⁴ (le paquet est décalé d’une case par pas).`),
      p(`**Vitesse de phase lue dans le spectre d’un mode.** 200 cases, $C = 0,5$, 8192 pas : modes 10, 40, 80 et 120 donnent 0,999229 ; 0,987588 ; 0,949508 et 0,883716 contre la formule à $+1,9 × 10⁻⁶$, $+1,6 × 10⁻⁷$, $+2,3 × 10⁻⁷$ et $−1,6 × 10⁻⁷$.`),
      p(`**L’erreur d’une bosse est proportionnelle à $1 − C²$.** Pour une bosse de d’Alembert (400 cases, $t = 0,8$) l’erreur vaut 2,207 × 10⁻³ ($C = 0,2$), 1,724 × 10⁻³ (0,5), 4,384 × 10⁻⁴ (0,9), 4,602 × 10⁻⁵ (0,99) et 1,6 × 10⁻¹⁵ ($C = 1$). Les rapports à $C = 0,5$ sont 0,254 et 0,027 contre $(1 − C²)/0,75$ = 0,253 et 0,027.`),
      p(`**Dans le module.** En 2D, avec 5 cases par longueur d’onde et $C = 0,5$ à $t = 1,68$ s, la crête de l’anneau est à 1,768 m sur un axe et à 1,807 m en diagonale (+2,2 %, la diagonale va plus vite pour $C < 1/sqrt{2}$). En 1D instable ($C = 1,2$, 5 cases) la croissance prévue est 3,4720 et la mesurée 2,9387 : l’éponge amortit les ondes courtes, donc l’accord à 6 chiffres exige des bords fixes et un mode exact.`),
      box("attention", "Attention : mesurer l’instabilité jusqu’au bout", [
        p(`Un calcul instable doit continuer jusqu’à l’explosion pour que l’on puisse mesurer sa croissance ; le logiciel l’arrête à $10⁶$ (« diverged ») sans polluer les graphes. Et un mode **stable** n’a pas d’amplitude constante (il oscille) : pour tester sa stabilité on regarde l’énergie, pas l’amplitude instantanée.`),
      ]),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 5 --sim 14}} : dispersion numérique et condition CFL.`),
      ul([
        "Réglez le **nombre de cases par longueur d’onde** : en dessous de 6, un paquet d’ondes se déforme visiblement, et sa vitesse mesurée suit la formule de la vitesse de groupe.",
        "Montez le **nombre de Courant C** au-delà de la limite : la croissance de l’instabilité est mesurée et comparée à la formule (niveaux 5 et 6).",
        "En 2D, regardez l’anneau émis par une source : il n’est pas rond (diagonale plus rapide pour C < 0,71).",
      ]),
    ]),
    fig("shot_s14.png", "La simulation 14 au niveau 5 : une onde sur la grille, les vitesses mesurées et les formules.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Pourquoi le calcul explose",
      statement: [p(`On demande à un calcul d’avancer par pas de temps de plus en plus grands, sans changer la taille des cases. À partir d’un certain pas, les valeurs deviennent énormes en quelques dizaines de pas. Expliquez pourquoi, avec l’idée de l’information qui passe de case en case.`)],
      solution: [p(`À chaque pas, une case ne peut apprendre que ce que savent ses voisines immédiates : l’information avance d’**une case par pas au plus**. Si le pas est si grand que l’onde réelle devrait avancer de plus d’une case, la grille ne peut pas suivre : elle corrige trop, puis trop dans l’autre sens, et les erreurs s’amplifient à chaque pas. C’est l’instabilité.`)],
    },
    {
      level: 2,
      title: "Cases par longueur d’onde",
      statement: [p(`Une onde de 1 m de longueur d’onde est calculée avec des cases de 0,1 m ($C = 0,5$). Combien de cases par longueur d’onde ? Avec la formule approchée $1 − (1 − C²) x² / 24$, $x = 2π/10$, calculez la vitesse simulée en pourcentage de la vraie. Même question avec $C = 0,9$.`)],
      solution: [
        p(`**10 cases** par longueur d’onde ; $x = 0,628$.`),
        p(`$C = 0,5$ : $1 − 0,75 × 0,3948 / 24$ = **0,9877** (exacte : 0,9876) : 1,2 % trop lent.`),
        p(`$C = 0,9$ : $1 − 0,19 × 0,3948 / 24$ = **0,9969** (exacte : 0,9968) : 0,3 % trop lent seulement.`),
      ],
    },
    {
      level: 3,
      title: "Le retard accumulé",
      statement: [p(`Avec les valeurs de l’exercice précédent ($C = 0,5$, 10 cases par longueur d’onde, vitesse simulée 0,9876 de la vraie), de combien de longueurs d’onde une onde est-elle en retard sur la vraie onde après avoir parcouru 20 longueurs d’onde ? Est-ce négligeable ?`)],
      solution: [
        p(`Retard : $20 × (1 − 0,9876)$ = **0,248 longueur d’onde**, soit environ un quart de période.`),
        p(`Ce n’est **pas négligeable** : après 20 longueurs d’onde, la crête simulée est décalée d’un quart de période par rapport à la vraie. On le voit dans les franges d’interférence du chapitre 5, où les trajets font plus de 20 longueurs d’onde.`),
      ],
    },
    {
      level: 4,
      title: "Pas de temps maximal",
      statement: [p(`Un son se propage à 340 m/s dans une grille de cases de 1 cm. Quel est le pas de temps maximal en 1D ($dt ≤ dx / c$) et en 2D ($dt ≤ dx/(c sqrt{2})$) ? Combien de pas faut-il pour simuler 1 s ?`)],
      solution: [
        p(`1D : $dt ≤ 0,01 / 340$ = **2,94 × 10⁻⁵ s** ; 2D : $dt ≤ 2,94 × 10⁻⁵ / 1,414$ = **2,08 × 10⁻⁵ s**.`),
        p(`Pour 1 s : au moins **34 000 pas** (1D) ou **48 000 pas** (2D).`),
      ],
    },
    {
      level: 5,
      title: "Vitesses de phase et de groupe",
      statement: [p(`Avec $x = k dx = 1$ et $C = 0,5$, calculez $v_{ph}/c = 2 arcsin(C sin(x/2))/(C x)$ et $v_g/c = cos(x/2)/sqrt{1 − C² sin²(x/2)}$. Comparez à la chaîne seule ($C → 0$) : $sin(x/2)/(x/2)$ et $cos(x/2)$. Quel schéma retarde le plus un paquet d’ondes ?`)],
      solution: [
        p(`$sin(0,5) = 0,4794$ ; $arcsin(0,5 × 0,4794) = arcsin(0,2397) = 0,2421$ ; donc $v_{ph}/c = 2 × 0,2421 / 0,5$ = **0,9683**.`),
        p(`$cos(0,5) = 0,8776$ ; $sqrt{1 − 0,25 × 0,2298} = 0,9709$ ; donc $v_g/c = 0,8776 / 0,9709$ = **0,9039**.`),
        p(`Chaîne seule : $sin(0,5)/0,5$ = **0,9589** et $cos(0,5)$ = **0,8776**. À $C = 0,5$ le paquet (0,904) est donc plus rapide que dans la chaîne seule (0,878) : l’erreur de temps compense en partie l’erreur d’espace.`),
      ],
    },
    {
      level: 5,
      title: "Croissance d’une instabilité",
      statement: [p(`Pour $C = 1,2$ en 1D le pire mode a $S² = 1$, donc $b = 1 − 2 C²$ et un facteur de croissance $|b| + sqrt{b² − 1}$ par pas. Calculez-le, puis l’amplification en 50 pas. Comparez à la valeur 3,433 mesurée par le logiciel pour un mode proche de celui-ci.`)],
      solution: [
        p(`$b = 1 − 2 × 1,44 = −1,88$ ; facteur $1,88 + sqrt{1,88² − 1}$ = $1,88 + 1,592$ = **3,472** par pas.`),
        p(`En 50 pas : $3,472^{50} ≈ 1,1 × 10^{27}$ : une erreur d’arrondi de $10^{−16}$ devient énorme en moins de 40 pas.`),
        p(`Le mode mesuré (n = 190, mode proche de Nyquist mais pas le pire) croît de 3,433 par pas : un peu moins que le maximum 3,472, comme prévu.`),
      ],
    },
    {
      level: 6,
      title: "L’erreur est proportionnelle à 1 − C²",
      statement: [p(`On mesure l’erreur d’une bosse : 1,724 × 10⁻³ à $C = 0,5$, 4,384 × 10⁻⁴ à $C = 0,9$ et 4,602 × 10⁻⁵ à $C = 0,99$. Comparez les rapports d’erreur à ceux de $(1 − C²)$. Que se passe-t-il à $C = 1$ ?`)],
      solution: [
        p(`$C = 0,5$ contre $0,9$ : mesure $1,724 × 10⁻³ / 4,384 × 10⁻⁴$ = **3,93**, prévu $(1 − 0,25)/(1 − 0,81)$ = **3,95**.`),
        p(`$C = 0,5$ contre $0,99$ : mesure **37,5**, prévu $0,75 / 0,0199$ = **37,7**.`),
        p(`À $C = 1$ : $1 − C² = 0$, l’erreur de dispersion s’annule (1,6 × 10⁻¹⁵ mesuré, c’est l’arrondi) : le schéma est exact en 1D.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Une grille est un **milieu** : les ondes courtes y vont moins vite (**dispersion**), et sur une surface la vitesse dépend de la direction (**anisotropie**).",
      "Au moins **10 cases par longueur d’onde** : la vitesse simulée est alors à 1 % de la vraie ; le retard s’accumule avec la distance parcourue.",
      "La relation exacte est $sin(ω dt/2) = C sin(k dx/2)$ ; **vitesse de phase** pour les crêtes, **vitesse de groupe** pour les paquets (et l’énergie).",
      "**Condition CFL** : $C ≤ 1$ en 1D, $C ≤ 1/sqrt{2}$ en 2D ; au-delà le calcul explose, avec une croissance que la formule prévoit à 6 chiffres.",
      "À **C = 1** en 1D la grille est exacte ; sinon l’erreur d’une bosse est proportionnelle à $1 − C²$. L’état initial doit être cohérent avec la grille.",
    ]),
  ]),
};
