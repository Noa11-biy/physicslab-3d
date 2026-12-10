const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 6,
  title: "La lumière sur une grille : FDTD et couche absorbante",
  lead: "Les ondes de la radio, du four à micro-ondes et de la lumière sont la même chose : des ondes électromagnétiques. Ce chapitre montre comment l’ordinateur les calcule case par case, ce qui se passe à l’entrée d’un matériau, et comment simuler l’espace libre avec une frontière qui n’en est pas une.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** le schéma de Yee, la réflexion et la transmission à l’entrée d’une lame de verre, et la couche parfaitement adaptée (PML) qui absorbe sans réfléchir.",
      "**Le cas d’étude :** une impulsion qui arrive sur un diélectrique (1D), et une onde dans un plan avec bords absorbants ou réfléchissants (2D).",
      "**Dans le logiciel :** module E4, simulation 23 ({{--sim 23}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`La lumière, les ondes radio, le Wi-Fi et les micro-ondes sont la même chose, seule la taille des ondulations change. L’ordinateur les calcule case par case, comme des vagues sur une grille : chaque case n’a besoin de connaître que ses voisines.`),
      p(`Quand une onde arrive sur un matériau transparent comme le verre, **une partie rebondit** (c’est le reflet que l’on voit sur une vitre) et **une partie traverse en ralentissant**. Dans le logiciel on suit une impulsion qui frappe une lame : une partie revient, retournée, l’autre avance plus lentement.`),
      p(`Autre difficulté : l’ordinateur doit couper l’espace quelque part. Si le bord de la grille est un mur, les ondes rebondissent et reviennent brouiller le calcul. La solution est de border la grille d’une **éponge spéciale** qui avale les ondes sans en renvoyer, inventée en 1994 par Jean-Pierre Bérenger : la couche parfaitement adaptée, ou PML.`),
    ],
    2: [
      p(`Dans un matériau d’**indice** $n$, la lumière va $n$ fois moins vite que dans le vide et sa longueur d’onde est $n$ fois plus courte (l’eau : $n$ = 1,33 ; le verre : 1,5 ; le diamant : 2,4). À l’entrée d’un matériau d’indice 2, **un tiers de l’amplitude** de l’onde est renvoyé, en s’inversant, et deux tiers passent ; en énergie, 1/9 est renvoyé et 8/9 passe.`),
      p(`La PML est un matériau fictif dont l’absorption augmente **très progressivement** : une absorption brutale ferait réfléchir l’onde comme un mur. En 10 mailles on réduit la réflexion à un dix-millième de l’onde incidente. Sans elle, avec des murs, **toute l’énergie reste dans la boîte** et les ondes rebondissent indéfiniment.`),
      fig("fig_fdtd_fresnel.png", "Gauche : trois instants d’une impulsion qui arrive sur une lame de permittivité 4 (indice 2) : elle se divise en une onde réfléchie négative (−1/3) et une onde transmise plus étroite (2/3). Droite : le signal vu par deux sondes, avant et dans la lame.", 0.95),
    ],
    3: [
      p(`**Vitesse et longueur d’onde.** Dans un matériau d’indice $n = sqrt{ε_r}$, $v = c / n$ et $λ = λ_0 / n$. À 10 GHz ($λ_0$ = 3 cm), dans un verre d’indice 2 : $v$ = 1,5 × 10⁸ m/s et $λ$ = **15 mm**.`),
      p(`**Réflexion et transmission à l’entrée** (incidence normale, de l’air vers un matériau d’indice $n$) : $r = (1 − n)/(1 + n)$ et $t = 2/(1 + n)$ pour le champ électrique. Pour un verre ($n = 1,5$) : $r = −0,2$, $t = 0,8$ ; la fraction d’énergie renvoyée est $r² = 4$ % et celle transmise 96 %. Pour $n = 2$ : $r = −1/3$, $t = 2/3$.`),
      p(`**Pas de temps.** La grille impose que l’onde ne parcoure pas plus d’une case par pas : en une dimension $Δt ≤ Δx / c$ ; pour $Δx$ = 1 mm, **3,34 ps**. En deux dimensions $Δt ≤ Δx / (c sqrt{2})$ = 2,36 ps. À 10 GHz avec 20 cases par longueur d’onde ($Δx$ = 1,5 mm) et 95 % de la limite, **3,36 ps** par pas et 29,8 pas par période.`),
    ],
    4: [
      p(`**Les équations de Maxwell en une dimension** (onde plane, champ $E$ dans une direction, $H$ dans l’autre) : $ε ∂E/∂t = ∂H/∂x$ et $μ_0 ∂H/∂t = ∂E/∂x$. Le **schéma de Yee** place $E$ et $H$ décalés d’une demi-case et d’un demi-pas de temps : on avance $H$ à partir de $E$, puis $E$ à partir de $H$.`),
      eq(`H_{i+½}^{n+½} = H_{i+½}^{n−½} + frac{Δt}{μ_{0} Δx} (E_{i+1}^{n} − E_{i}^{n}),    E_{i}^{n+1} = E_{i}^{n} + frac{Δt}{ε Δx} (H_{i+½}^{n+½} − H_{i−½}^{n+½})`),
      p(`**Le pas magique.** À $c Δt = Δx$ ($S = 1$), une impulsion se propage **sans la moindre déformation** : le logiciel la voit se translater sur 200 cases à $7 × 10^{-16}$ près. À $S < 1$, la grille ralentit un peu les ondes courtes : $sin(ω Δt / 2) = S sin(k Δx / 2)$, la même loi de dispersion que celle de la corde et de la cuve à ondes.`),
      p(`**Le dioptre.** Le diélectrique est une permittivité $ε_r$ qui change sur la grille ; **on retrouve $r = −0,33355$ et $t = 0,66678$** pour $n = 2$ ($−1/3$ et $2/3$ exacts), avec $r² + n t² = 1,00044$ (conservation de l’énergie).`),
      fig("fig_fdtd_2d.png", "Une impulsion lancée au centre d’une grille 2D, au même instant : avec des murs conducteurs elle rebondit et revient ; avec la PML elle disparaît. À droite, l’énergie restante dans la grille : constante avec des murs, 10⁻⁵ avec la PML.", 0.95),
    ],
    5: [
      p(`**La PML de Bérenger.** Dans la couche, on ajoute au champ électrique une conductivité $σ$ et au champ magnétique une conductivité magnétique $σ^* = σ μ_0 / ε_0$ : cet **accord d’impédance** empêche la réflexion à l’entrée de la couche, pour toute fréquence. La conductivité croît comme $σ(ρ) = σ_{max} (ρ / δ)^m$ avec la profondeur $ρ$ ($δ$ : épaisseur, $m$ = 3 ici). Pour viser une réflexion $R(0)$ (aller-retour, avec un conducteur au fond) :`),
      eq(`σ_{max} = − frac{(m + 1) ln R(0)}{2 η δ},    η = sqrt{frac{μ_{0}}{ε_{0}}} = 376,7 Ω`),
      box("exemple", "Exemple : 10 mailles de 1 mm, m = 3, R(0) = 10⁻⁶", [
        p(`$δ$ = 1 cm : $σ_{max} = 4 × 13,82 / (2 × 376,7 × 0,01)$ = **7,33 S/m**. Pour viser 10⁻⁴, 4,89 S/m.`),
      ]),
      p(`**Mesures** (PML de 10 mailles, impulsion gaussienne de 12 mailles) : cible $10^{-2}$ mesurée $1,07 × 10^{-2}$ ; cible $10^{-3}$ mesurée $1,23 × 10^{-3}$ ; cible $10^{-4}$ mesurée $1,55 × 10^{-4}$. La formule est juste à un facteur 1,1 à 1,6 près, et l’écart **grandit** quand la cible baisse. À 6 mailles, la réflexion plafonne à $1,6 × 10^{-4}$ quoi qu’on vise : c’est la réflexion due à la discrétisation du profil de $σ$.`),
      fig("fig_pml.png", "Réflexion mesurée (aller-retour) en fonction de celle visée, pour trois épaisseurs de PML : plus la couche est épaisse, plus la mesure suit la cible ; une couche trop mince plafonne.", 0.62),
      p(`**En 2D**, le champ $E_z$ est séparé en deux parties $E_{zx} + E_{zy}$ qui n’ont chacune qu’une conductivité ($σ_x$ ou $σ_y$) : c’est la PML à champs séparés. Une impulsion lancée au centre d’une grille de 160 × 160 : énergie restante après 900 pas **1,000** avec des murs, **$7,6 × 10^{-6}$** avec la PML (12 mailles, ordre 3, visée $10^{-6}$).`),
    ],
    6: [
      p(`**Dispersion et cavité.** Un mode propre d’une cavité à parois conductrices oscille à la pulsation donnée par la loi de la grille : mode 5 d’une cavité de 200 mailles, période mesurée à $6 × 10^{-9}$ ($S = 0,5$) et $2 × 10^{-8}$ ($S = 0,9$) de la formule ; la grille est $1,9 × 10^{-4}$ et $4,9 × 10^{-5}$ plus lente que l’exacte. En deux dimensions (mode (3,2) sur 64 × 64) : $3,6 × 10^{-8}$ près de la formule. **L’énergie discrète** $½ ε E_n² + ½ μ_0 H_{n+½} H_{n−½}$ est conservée à $8 × 10^{-15}$.`),
      box("attention", "Attention : l’énergie de Yee a trois instants", [
        p(`Le saute-mouton met $E$ aux instants entiers et $H$ aux demi-instants : l’énergie conservée est $½ ε E_n²$ **avec les deux $H$ qui encadrent $n$**. En l’appariant avec $E_{n+1}$ on lit une « dérive d’énergie » de 5 à 17 %, qui n’existe pas (la vraie dérive est de $8 × 10^{-15}$). Autre piège : une sonde posée sur un nœud d’un mode propre donne des passages par zéro parasites (pulsation « mesurée » 15 fois trop grande).`),
      ]),
      p(`**Interface discrète.** La grille de Yee étale l’interface sur une maille : les coefficients de Fresnel discrets s’écartent des exacts en $O((Δx/λ)²)$ (Makarov et Shcheglov, arXiv:2512.14863). Avec une impulsion de 40 mailles de large ($Δx/λ < 0,02$) l’écart est de 0,07 % sur $r$.`),
      p(`**Limites de la PML à champs séparés.** Elle se dégrade pour les incidences rasantes et les ondes évanescentes ; les variantes CPML (convolutive, Roden et Gedney) et UPML (anisotrope, Gedney) y remédient et ne sont pas faites ici. La dette des **Ondes** (éponge qui réfléchit les grandes longueurs d’onde, qui fausse par exemple le fondamental d’un tuyau d’orgue) n’est pas réglée : cette PML est pour les équations de Maxwell, pas pour l’équation d’onde scalaire.`),
      p(`**Pas fait.** Polarisation TE, milieux dispersifs (verre réel), Fresnel en incidence oblique et loi de Snell-Descartes en FDTD.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 5 --sim 23}} : deux scénarios.`),
      ul([
        "**Impulsion sur une lame (1D)** : réglez la permittivité $ε_r$ ; à la fin le logiciel affiche les amplitudes réfléchie et transmise mesurées et celles de Fresnel. Décochez la PML pour voir les murs fausser la mesure.",
        "**Onde dans un plan (2D)** : une source à 10 GHz et un bloc de diélectrique ; avec **murs** l’onde revient, avec la **PML** elle disparaît.",
        "Au niveau 5 le **courant S = cΔt/Δx** est réglable (0,2 à 1).",
      ]),
    ]),
    fig("shot_s23.png", "La simulation 23 au niveau 5 : l’impulsion sur la lame (1D), le profil du champ et les signaux des deux sondes.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Reflet et transparence",
      statement: [p(`Quand on regarde par une vitre, on voit à la fois à travers et son propre reflet. Que se passe-t-il à l’échelle d’une onde qui arrive sur le verre ? Que fait-on pour que l’ordinateur « ne voie pas » les murs de sa grille ?`)],
      solution: [
        p(`À l’entrée du verre, **une petite partie de l’onde rebondit** (le reflet) et **la plus grande partie passe** en ralentissant.`),
        p(`Pour que l’ordinateur ne voie pas les murs, on les remplace par une **couche absorbante parfaitement adaptée (PML)** : elle avale les ondes sans les renvoyer.`),
      ],
    },
    {
      level: 2,
      title: "Un verre d’indice 2",
      statement: [p(`Une onde de 3 cm de longueur d’onde dans l’air traverse un verre d’indice 2. Quelles sont sa vitesse et sa longueur d’onde dans le verre ?`)],
      solution: [
        p(`$v = c / n$ = **$1,5 × 10^8$ m/s** ; $λ = λ_0 / n$ = **15 mm**. La fréquence ne change pas.`),
      ],
    },
    {
      level: 3,
      title: "Une vitre",
      statement: [p(`Une onde arrive de face sur un verre d’indice 1,5. Calculez $r$, $t$ et la fraction d’énergie réfléchie et transmise ($r = (1−n)/(1+n)$, $t = 2/(1+n)$).`)],
      solution: [
        p(`$r = −0,5/2,5$ = **−0,2** ; $t = 2/2,5$ = **0,8**.`),
        p(`Énergie réfléchie $r²$ = **4 %** ; transmise **96 %** (le signe négatif dit que l’onde réfléchie est retournée).`),
      ],
    },
    {
      level: 4,
      title: "Pas de temps",
      statement: [p(`Quels sont les pas de temps maximaux en 1D et en 2D pour des cases de 1 mm ? À 10 GHz avec des cases de $λ/20$ et 95 % de la limite 2D, quel est le pas et combien de pas par période ?`)],
      solution: [
        p(`1D : $Δt = Δx / c$ = **3,336 ps** ; 2D : $Δx / (c sqrt{2})$ = **2,359 ps**.`),
        p(`$Δx = 3 cm / 20$ = 1,5 mm ; $Δt = 0,95 × 1,5 × 10^{-3} / (c sqrt{2})$ = **3,361 ps** ; période 100 ps : **29,8 pas** par période.`),
      ],
    },
    {
      level: 5,
      title: "Dimensionner une PML",
      statement: [p(`Calculez $σ_{max}$ pour une PML de 10 mailles de 1 mm ($δ$ = 1 cm), d’ordre $m = 3$, visant $R(0) = 10^{-6}$ puis $10^{-4}$ ($σ_{max} = −(m+1) ln R(0) / (2 η δ)$, $η = 376,7$ Ω). Dans les mesures du logiciel, pour la cible $10^{-4}$ on a mesuré $1,55 × 10^{-4}$ : quel rapport ?`)],
      solution: [
        p(`$R(0) = 10^{-6}$ : $σ_{max}$ = **7,33 S/m** ; $R(0) = 10^{-4}$ : **4,89 S/m**.`),
        p(`Rapport mesuré / visé = $1,55 × 10^{-4} / 10^{-4}$ = **1,55** : la formule est juste à un facteur 1,55 ; le profil discret de $σ$ ajoute une petite réflexion.`),
      ],
    },
    {
      level: 6,
      title: "La dispersion de la grille",
      statement: [p(`Avec $S = 0,5$, calculez le rapport vitesse de phase sur $c$ pour une onde de 20 cases par longueur d’onde puis de 10 cases, avec $v_φ / c = 2 arcsin(S sin(k Δx / 2)) / (S k Δx)$. Que conclure sur le nombre de cases par longueur d’onde ?`)],
      solution: [
        p(`20 cases ($kΔx = 2π/20$) : $v_φ / c$ = **0,9969** (0,31 % trop lent).`),
        p(`10 cases : **0,9876** (1,2 % trop lent) : l’erreur est multipliée par 4 en divisant par 2 le nombre de cases (ordre 2). Pour des mesures fines il faut au moins 20 cases par longueur d’onde.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Dans un matériau d’indice $n$, $v = c/n$ et $λ = λ_0/n$ ; à l’entrée, $r = (1−n)/(1+n)$, $t = 2/(1+n)$ pour le champ ($r² + n t² = 1$ pour l’énergie).",
      "Le **schéma de Yee** avance $H$ avec $E$ puis $E$ avec $H$ ; stable pour $c Δt ≤ Δx$ (1D) ou $Δx/sqrt{2}$ (2D) ; **exact** à $c Δt = Δx$.",
      "La **PML** (conductivités électrique et magnétique accordées, profil polynomial) absorbe sans réfléchir : $σ_{max} = −(m+1) ln R(0)/(2 η δ)$ ; la formule est juste à un facteur 1,1 à 1,6.",
      "**Murs conducteurs** : énergie conservée, ondes qui reviennent ; **PML** : énergie restante $7,6 × 10^{-6}$ après 900 pas.",
      "L’énergie de Yee est $½ ε E_n² + ½ μ_0 H_{n−½} H_{n+½}$ : **trois instants**, sinon on lit une fausse dérive.",
    ]),
  ]),
};
