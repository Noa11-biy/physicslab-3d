const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 3,
  title: "Le potentiel : l’équation de Poisson",
  lead: "Comment l’ordinateur trouve-t-il le champ électrique de charges quelconques ? En devinant d’abord un « relief » appelé potentiel, qu’il corrige jusqu’à ce que tout soit cohérent. Ce chapitre compare quatre façons de corriger, dont l’une est des milliers de fois plus rapide que les autres.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** ce qu’est le potentiel électrique, comment on le calcule sur une grille, et pourquoi la méthode multigrille change tout.",
      "**Le cas d’étude :** des fils chargés dans une boîte reliée à la terre : un fil seul, un dipôle, un condensateur plan.",
      "**Dans le logiciel :** module E2, simulation 20 ({{--sim 20}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Une charge électrique crée autour d’elle une colline ou un creux invisible : le **potentiel**. Les charges positives font des collines, les négatives des creux. Une petite charge positive posée sur ce relief roule vers le bas, et le sens de la pente indique celui de la **force**. Le champ électrique, c’est la pente du relief.`),
      p(`L’ordinateur ne connaît pas la forme du relief : il la **devine** en l’ajustant case après case. Il part d’un terrain plat, puis remplace la hauteur de chaque case par la moyenne de ses quatre voisines en tenant compte des charges, et recommence jusqu’à ce que plus rien ne bouge. Le logiciel montre le relief se construire sous vos yeux.`),
      p(`Cette méthode simple est lente : l’information avance d’une case par tour. Les méthodes plus malignes, qui calculent d’abord une version grossière puis l’affinent, sont des centaines de fois plus rapides.`),
    ],
    2: [
      p(`Le potentiel d’un fil chargé baisse **lentement** quand on s’éloigne : sa pente (donc le champ) décroît comme l’inverse de la distance. Pour deux fils de signes opposés (un **dipôle**), les lignes de champ sortent du positif et rentrent dans le négatif, et le champ est presque nul loin des deux : leurs effets se compensent. Entre deux plaques proches chargées de signes opposés (un **condensateur**), le champ est presque **uniforme**, c’est la raison d’être de ce composant.`),
      p(`La **loi de Gauss** dit que le flux du champ à travers un contour fermé ne dépend que de la charge à l’intérieur, pas de la taille du contour : le logiciel le vérifie et trouve, pour quatre contours emboîtés, la même valeur à $10^{-5}$ près.`),
      p(`Une boîte métallique reliée à la terre entoure tout : le potentiel y est nul au bord. C’est un choix de calcul qui change peu de chose près des charges et un peu plus loin d’elles.`),
    ],
    3: [
      p(`Le champ est la **pente** du potentiel : $E = −ΔV / Δx$. Une variation de 12 V sur 3 cm donne **400 V/m**. Pour un condensateur dont les plaques portent une densité de charge $σ$ (par exemple 1 nC/m²), le champ vaut $E = σ / ε_0$ = **113 V/m**, et la tension entre deux plaques espacées de 1 cm est $U = E d$ = **1,13 V**.`),
      p(`Pour un long fil de charge linéique $λ$ (charge par mètre), le champ à la distance $r$ est $E = λ / (2 π ε_0 r)$. Avec $λ = 1$ nC/m, à 5 cm : $E = 17,98 / 0,05$ = **359,5 V/m**. Le potentiel baisse de $(λ / 2π ε_0) ln(r_2 / r_1) = 17,98 × ln 5$ = **28,9 V** entre 2 cm et 10 cm.`),
      p(`**Combien de calculs ?** Pour une grille de $N × N$ cases, la méthode « moyenne des voisins » demande de l’ordre de $N²$ tours. Doubler la finesse (deux fois plus de cases par côté) multiplie les tours par 4 et le travail total par **16**.`),
    ],
    4: [
      p(`**L’équation de Poisson** relie le potentiel $V$ à la densité de charge $ρ$ : $−ΔV = ρ / ε_0$, où $ΔV = V_{xx} + V_{yy}$ est le laplacien. Sur une grille de pas $h$, la valeur au centre vérifie $4 V_{ij} − V_{i+1,j} − V_{i−1,j} − V_{i,j+1} − V_{i,j−1} = h² ρ_{ij} / ε_0$ : **le potentiel au centre vaut la moyenne des quatre voisins plus un terme de charge**.`),
      eq(`V_{ij} = frac{1}{4} (V_{i+1,j} + V_{i−1,j} + V_{i,j+1} + V_{i,j−1}) + frac{h² ρ_{ij}}{4 ε_{0}}`),
      p(`Répéter cette mise à jour partout est la méthode de **Jacobi**. **Gauss-Seidel** réutilise tout de suite les valeurs déjà mises à jour : deux fois plus rapide. **SOR** (sur-relaxation) pousse la correction plus loin que la moyenne ($ω ≈ 1,9$) : de l’ordre de $N$ tours au lieu de $N²$. La **multigrille** résout d’abord le problème sur une grille deux fois plus grossière, interpole la correction, lisse, et recommence à toutes les échelles : un nombre de cycles **indépendant de $N$**.`),
      fig("fig_poisson_residu.png", "Décroissance du résidu (échelle logarithmique) pour quatre méthodes sur une grille 63 × 63 : Jacobi et Gauss-Seidel mettent des milliers de tours, SOR une centaine, la multigrille cinq cycles.", 0.78),
      fig("fig_poisson_cartes.png", "Potentiel (couleur et équipotentielles) et lignes de champ (flèches) d’un dipôle et d’un condensateur plan, grille 127 × 127.", 0.95),
    ],
    5: [
      p(`**Facteurs de convergence.** Pour Poisson sur le carré avec $N$ points par côté et $h = L/(N+1)$, le rayon spectral de Jacobi est exactement $ρ_J = cos(π h / L)$ ; Gauss-Seidel rouge-noir réduit le résidu de $ρ_J²$ par itération ; SOR avec $ω_{opt} = 2 / (1 + sqrt{1 − ρ_J²})$ de $ω_{opt} − 1$. La multigrille V(2,1) avec lissage rouge-noir, restriction pondérée et interpolation bilinéaire donne environ 0,07 par cycle, **quel que soit $N$**.`),
      box("exemple", "Exemple : N = 63", [
        p(`$ρ_J = cos(π/64)$ = 0,9988. Pour diviser le résidu par $10^6$ il faut $ln 10^6 / (−ln ρ_J)$ = **11 460 tours de Jacobi**, la moitié (**5 730**) pour Gauss-Seidel, et avec $ω_{opt}$ = 1,906 environ **141 tours de SOR**. Dans le logiciel, pour un dipôle sur 63 × 63 : Jacobi 3596 tours (les modes rapides s’éteignent d’abord, le facteur moyen est meilleur que l’asymptote), Gauss-Seidel 1851, SOR 150, multigrille **5 cycles**.`),
      ]),
      p(`**Mesures.** À $N = 31$ : Jacobi 0,99518 (théorie $cos(π/32)$ = 0,99518), Gauss-Seidel 0,99039 (0,99039), SOR 0,828 ($ω − 1$ = 0,821). Multigrille 0,062 / 0,072 / 0,071 / 0,070 pour $N$ = 15, 31, 63, 127. **Ordre 2** du schéma à 5 points : erreur maximale 3,219 × 10⁻³ / 8,036 × 10⁻⁴ / 2,008 × 10⁻⁴ pour $N$ = 15, 31, 63, soit des pentes de 2,002 et 2,001.`),
      fig("fig_poisson_ordre.png", "Erreur de la solution fabriquée sin(πx) sin(πy) en fonction du pas : pente 2.", 0.52),
      p(`**Dépôt des charges.** Un fil à une position quelconque est réparti sur les quatre nœuds voisins avec des poids bilinéaires (somme 1) : la charge totale est exacte à $10^{-12}$ près, et la loi de Gauss discrète donne **1,00000** pour quatre contours de demi-côté 6, 12, 24 et 40 nœuds.`),
    ],
    6: [
      p(`**D’où viennent les ordres de grandeur.** Les valeurs propres de l’itération de Jacobi sont $(cos(m π h) + cos(n π h))/2$ ; $ρ_J = 1 − (π h)²/2 + …$, d’où un nombre d’itérations $ln(1/ε) / (π² h² / 2)$ qui croît en $N²$. Pour une matrice « consistently ordered » (Young), $ρ_{GS} = ρ_J²$ et $ρ_{SOR} = ω_{opt} − 1 ≈ 1 − 2 π h$ : un gain d’un facteur $N$. La multigrille doit sa performance à la séparation des échelles : le lissage rouge-noir amortit les modes oscillants (facteur voisin de 1/4 par itération) et la correction grossière traite les modes lisses (Brandt ; Briggs, Henson et McCormick).`),
      p(`**Le condensateur plan.** Deux plaques de largeur $w$ = 0,6 m espacées de $d$ = 0,08 m, densité $σ$ = 1 nC/m² : le champ au centre est 100,5 V/m ; la formule de deux bandes infinies de largeur finie $(2σ / π ε_0) arctan(w/d)$ donne 103,4 V/m (rapport 0,972, la boîte à la terre écrase le champ de 3 %), alors que $σ / ε_0$ = 112,9 V/m ne vaut que pour des plaques infinies. **Ma première attente (5 % de $σ/ε_0$) était fausse : il fallait la formule des bandes de largeur finie.**`),
      p(`**Superposition et symétrie.** Le champ de deux fils est la somme des champs : écart $7,5 × 10⁻¹⁴$ ; le dipôle symétrique est antisymétrique à $1,3 × 10⁻¹⁵$ : le schéma respecte exactement les symétries du problème.`),
      p(`**Limites.** Pas de conducteur à l’intérieur du domaine (la multigrille avec masque est plus délicate), condition de bord $V = 0$ seulement, deux dimensions (fils infinis).`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 5 --sim 20}} : l’équation de Poisson et ses solveurs.`),
      ul([
        "Choisissez **Une charge**, **Dipôle**, **Condensateur plan** ou **Quadrupôle** : le relief du potentiel se construit à l’écran, avec les flèches du champ.",
        "Au niveau 3 ou plus, comparez **Jacobi** et **Multigrille** (curseur « Itérations par image »), puis cliquez sur **Comparer les 4 méthodes** pour le nombre de tours de chacune.",
        "La ligne **Flux de E autour de la 1re charge** doit valoir 1,0000 × λ/ε0 : c’est la loi de Gauss.",
      ]),
    ]),
    fig("shot_s20.png", "La simulation 20 au niveau 5 : le dipôle en relief, les flèches du champ, la courbe de décroissance du résidu et le tableau de comparaison des quatre méthodes.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Le potentiel comme un relief",
      statement: [p(`Décrivez avec l’image d’un relief le potentiel d’une charge positive isolée et d’une charge négative isolée. Dans quel sens la force pousse-t-elle une petite charge positive posée sur ce relief ?`)],
      solution: [p(`Une charge positive crée une **colline**, une négative un **creux**. Une petite charge positive est poussée **vers le bas** de la pente : elle est repoussée de la colline (charge positive) et attirée vers le creux (charge négative). Le champ électrique est précisément la pente du relief, orientée vers le bas.`)],
    },
    {
      level: 2,
      title: "Doubler la finesse",
      statement: [p(`On double le nombre de cases de chaque côté de la grille pour mieux voir un champ. Pour la méthode de Jacobi (dont le nombre de tours croît comme $N²$), par combien le nombre de tours est-il multiplié ? Et le travail total (qui compte aussi le nombre de cases) ?`)],
      solution: [
        p(`Le nombre de tours est multiplié par $2² = 4$.`),
        p(`Chaque tour touche 4 fois plus de cases : le travail total est multiplié par $4 × 4$ = **16**.`),
      ],
    },
    {
      level: 3,
      title: "Un condensateur",
      statement: [p(`Les plaques d’un condensateur portent une densité de charge $σ = 1$ nC/m², séparées de 1 cm. Calculez le champ entre les plaques ($E = σ / ε_0$) puis la tension. Un potentiel qui varie de 12 V sur 3 cm correspond à quel champ ?`)],
      solution: [
        p(`$E = σ / ε_0 = 10^{-9} / 8,854 × 10^{-12}$ = **112,9 V/m** ; $U = E d$ = **1,129 V**.`),
        p(`$E = ΔV / Δx = 12 / 0,03$ = **400 V/m**.`),
      ],
    },
    {
      level: 4,
      title: "Un long fil chargé",
      statement: [p(`Un fil porte $λ = 1$ nC/m. Calculez le champ à 5 cm, puis la différence de potentiel entre 2 cm et 10 cm : $E = λ / (2π ε_0 r)$ et $ΔV = (λ / 2π ε_0) ln(r_2 / r_1)$.`)],
      solution: [
        p(`$λ / (2π ε_0)$ = **17,98 V** ; $E(5 cm) = 17,98 / 0,05$ = **359,5 V/m**.`),
        p(`$ΔV = 17,98 × ln(10/2) = 17,98 × 1,609$ = **28,93 V**.`),
      ],
    },
    {
      level: 5,
      title: "Combien de tours ?",
      statement: [p(`Pour une grille de 63 points par côté, calculez le facteur $ρ_J = cos(π/64)$ de Jacobi puis le nombre de tours pour diviser le résidu par $10^6$ pour Jacobi, Gauss-Seidel ($ρ_J²$) et SOR ($ω_{opt} = 2/(1 + sqrt{1 − ρ_J²})$, facteur $ω_{opt} − 1$).`)],
      solution: [
        p(`$ρ_J$ = **0,99880**. Jacobi : $ln 10^6 / (−ln ρ_J)$ = **11 460 tours** ; Gauss-Seidel ($ρ_J²$) : **5 730 tours**.`),
        p(`$ω_{opt}$ = **1,906**, facteur 0,9065, soit **141 tours** pour SOR. Le logiciel donne 150 pour un dipôle réel : même ordre de grandeur.`),
      ],
    },
    {
      level: 6,
      title: "L’ordre du schéma",
      statement: [p(`L’erreur maximale d’un calcul de Poisson vaut $3,219 × 10^{-3}$, $8,036 × 10^{-4}$ et $2,008 × 10^{-4}$ pour $N$ = 15, 31 et 63. Calculez les deux ordres de convergence $p = log_2(e_1 / e_2)$ et $log_2(e_2 / e_3)$. Que vaut le rapport d’erreurs attendu à chaque doublement de $N$ ?`)],
      solution: [
        p(`$p_{12} = log_2(3,219 × 10^{-3} / 8,036 × 10^{-4})$ = **2,002** ; $p_{23}$ = **2,001**.`),
        p(`Le schéma est d’ordre 2 : diviser le pas par 2 divise l’erreur par $2² = 4$ (rapports mesurés 4,006 et 4,002).`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Le **potentiel** est un relief ; le champ en est la pente : $E = −∇V$.",
      "**Poisson** : $−ΔV = ρ/ε_0$ ; sur une grille, le potentiel d’une case est la moyenne de ses quatre voisines plus un terme de charge (schéma à 5 points, ordre 2).",
      "**Jacobi** (facteur $cos(π h)$), **Gauss-Seidel** (carré), **SOR** (≈ $1 − 2π h$) et **multigrille** (≈ 0,07 par cycle, indépendant de $N$) : travail en $N⁴$, $N⁴$, $N³$, $N²$.",
      "La **loi de Gauss** discrète donne un flux égal à $Q/ε_0$ à $10^{-5}$ près, quel que soit le contour.",
      "Pour des plaques de largeur finie, le champ du condensateur est inférieur à $σ/ε_0$ : la formule des bandes de largeur finie en rend compte.",
    ]),
  ]),
};
