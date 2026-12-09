const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 2,
  title: "La corde vibrante",
  lead: "Pincez une corde de guitare : elle ne chante pas une seule note mais une famille de notes, le fondamental et ses harmoniques. Ce chapitre montre d’où vient cette famille, ce que l’on y gagne à penser la corde comme une chaîne de perles, et pourquoi la chaîne se trompe un peu.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** pourquoi une corde produit des notes bien précises, pourquoi pincer au milieu en supprime certaines, et ce que l’ordinateur change à ce portrait.",
      "**Le cas d’étude :** une chaîne de N masses reliées par des ressorts (le ressort-masse du cours de mécanique, N fois), dont on connaît les modes exacts.",
      "**Dans le logiciel :** module O1, simulation 13 ({{--sim 13}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Pincez la corde d’une guitare et regardez-la au ralenti : elle ne ressemble pas à un simple arc qui va et vient. Elle se tord en plusieurs ventres à la fois, comme une corde à sauter animée par un grand rythme lent et, en même temps, par d’autres plus rapides. **Chaque façon de vibrer est une « note » de la corde, et le son que l’on entend est un mélange de ces notes.**`),
      p(`La plus grave s’appelle le **fondamental** : toute la corde monte et descend d’un seul ventre. La suivante a deux ventres et sonne une octave plus haut, la troisième en a trois, et ainsi de suite : ce sont les **harmoniques**. Le timbre d’une guitare, d’un violon ou d’un piano tient à la quantité de chaque harmonique dans le mélange.`),
      p(`On peut penser la corde comme un **collier de perles** reliées par de petits ressorts : chaque perle tire ses voisines et est tirée par elles. C’est exactement ce que fait le logiciel, avec quelques dizaines de perles. Plus il y en a, plus on se rapproche d’une vraie corde.`),
      p(`Un secret de guitariste : si l’on pince la corde **juste au milieu**, le son devient creux, presque nasal. C’est parce qu’en pinçant au milieu on ne peut pas faire naître les harmoniques « pairs » : ils ont un nœud (un point qui ne bouge pas) à cet endroit précis, et l’on ne peut pas mettre en mouvement un point qui doit rester immobile.`),
    ],
    2: [
      p(`La vitesse $c$ d’une onde sur une corde dépend de sa **tension** $T$ (en newtons) et de sa **masse par mètre** $μ$ : $c = sqrt{T/μ}$. Tendre la corde l’accélère ; une corde plus grosse la ralentit. Sur une corde de longueur $L$ fixée aux deux bouts, une onde qui fait un aller-retour met $2L/c$ ; les notes possibles sont celles pour lesquelles un nombre entier de demi-longueurs d’onde tient dans $L$ :`),
      p(`**fréquence de la note n = n × c / (2 L)**, avec n = 1, 2, 3…`, { align: "center", color: "1F3A5F", bold: true }),
      p(`La première (n = 1) est le fondamental $f_1 = c / (2L)$. Raccourcir la corde avec le doigt, tendre la clé de l’accordeur : on augmente $f_1$. Les suivantes sont des multiples entiers du fondamental, d’où la sonorité harmonieuse d’une corde.`),
      p(`**Pincer au tiers de la corde** supprime l’harmonique 3 (et donc aussi 6, 9…) : le point de pincement tombe sur un nœud de ces notes. Pincer au milieu supprime les harmoniques pairs. Le spectre de la figure ci-dessous le montre : on y voit les pics du fondamental et de ses harmoniques, et trois « trous » à 3, 6 et 9 Hz.`),
      fig("fig_spectre_corde.png", "Spectre du mouvement d’une masse d’une chaîne de 47 masses pincée au tiers (le fondamental est à 1 Hz). Les harmoniques 3, 6 et 9 sont absents : leur amplitude relative vaut moins de 10⁻⁶. L’échelle verticale est logarithmique.", 0.86),
      p(`**Un défaut de la chaîne de perles.** Avec un nombre fini de masses, les harmoniques élevés sont un peu **trop graves** par rapport à ceux d’une vraie corde : la chaîne est **dispersive**. Pour 47 masses les cinq premiers harmoniques sont justes à moins de 5 pour mille ; plus on monte, plus l’écart croît.`),
    ],
    3: [
      p(`**Une corde de guitare.** La corde de mi aigu (329,6 Hz) vibre sur $L = 0,65$ m. La vitesse des ondes vient de $f_1 = c / (2L)$, donc $c = 2 L f_1 = 2 × 0,65 × 329,6$ = **428,5 m/s**. Si sa masse linéique est $μ = 0,4$ g/m, la tension vaut $T = μ c² = 0,0004 × 428,5²$ = **73,4 N** (environ 7,5 kg-force).`),
      p(`Les harmoniques sont $f_2 = 659,2$ Hz et $f_3 = 988,8$ Hz : l’octave et la quinte de l’octave.`),
      p(`**Accorder.** La fréquence varie comme la **racine carrée** de la tension : pour monter la note de 10 %, il faut tendre de 21 % ($1,1² = 1,21$). Pour la monter d’une quinte (× 1,5) en raccourcissant la corde avec le doigt, il faut ne laisser vibrer que les **deux tiers** de sa longueur.`),
      box("exemple", "Exemple : la chaîne de 3 masses", [
        p(`Trois masses égales reliées par des ressorts ($k/m = 1$) ont trois façons de vibrer de pulsations $ω_n = 2 sqrt{k/m} sin(n π / 8)$ : 0,765 ; 1,414 et 1,848 rad/s. La corde continue donnerait des multiples exacts de $π/4 = 0,785$ : 0,785 ; 1,571 et 2,356. La chaîne est donc un peu en retard, de 2,5 %, 10 % et 22 % pour les modes 1, 2 et 3 : avec si peu de masses, le troisième mode est déjà très faux.`),
      ]),
    ],
    4: [
      p(`**Les modes de la corde continue.** On cherche les solutions de $u_{tt} = c² u_{xx}$ de la forme $u = X(x) cos(ω t)$ avec $u = 0$ aux deux bouts : $X = sin(n π x / L)$ et $ω_n = n π c / L$. Un pincement en $x_0$ (triangle de hauteur $h$) se décompose en modes avec les coefficients :`),
      eq(`b_{n} = frac{2 h L²}{n² π² x_{0} (L − x_{0})} sin paren{frac{n π x_{0}}{L}}`),
      p(`Le facteur $sin(n π x_0 / L)$ s’annule si $n x_0 / L$ est entier : un pincement à $L/4$ supprime les harmoniques 4, 8…, à $L/3$ les harmoniques 3, 6…, au milieu tous les pairs. Les amplitudes décroissent comme $1/n²$ : le pincement donne un son riche mais dominé par les premières notes. Pour un pincement à $L/4$ : $b_2/b_1 = 0,354$, $b_3/b_1 = 0,111$, $b_4 = 0$, $b_5/b_1 = −0,04$.`),
      p(`**La chaîne de masses.** N masses $m = μ a$ avec $a = L/(N + 1)$, ressorts de raideur $k = T/a$ : $m u_j'' = k (u_{j+1} − 2 u_j + u_{j−1})$. Les modes $u_j = sin(n π j / (N + 1)) cos(ω_n t)$ ont :`),
      eq(`ω_{n} = 2 sqrt{frac{k}{m}} sin paren{frac{n π}{2 (N + 1)}}`),
      p(`En développant le sinus pour $N$ grand on retrouve $ω_n → n π c / L$ : la corde continue est la limite de la chaîne. À $N$ fini, le rapport vaut $ω_n / (n π c / L) = sin(t)/t$ avec $t = n π / (2(N + 1))$, toujours inférieur à 1.`),
      fig("fig_dispersion_chaine.png", "Dispersion de la chaîne de 47 masses : la courbe donne la fréquence de chaque harmonique rapportée à celle de la corde continue (sin t / t) ; les points sont les fréquences lues par FFT dans le mouvement calculé par le logiciel.", 0.8),
    ],
    5: [
      p(`**L’énergie se range par mode.** Avec $q_n = (2/(N + 1)) sum_{j} u_j sin(n π j/(N + 1))$ l’amplitude du mode $n$, l’orthogonalité des sinus donne $E = sum_{n} (m (N + 1) / 4)(q_n'² + ω_n² q_n²)$ : les modes n’échangent pas d’énergie. Le logiciel vérifie que la somme des énergies des modes vaut l’énergie totale à $2,2 × 10⁻¹⁶$ près, et qu’un mode pur n’excite les autres qu’à $4 × 10⁻²⁸$ de son énergie.`),
      p(`**Solution exacte** de la chaîne pour des conditions initiales quelconques : la transformée en sinus discrète. Elle sert de juge aux solveurs de la Mécanique. Comparée à un RK45 serré ($10⁻¹²$), elle s’accorde à $4,4 × 10⁻¹²$ après 1,7 s (N = 30).`),
      p(`**Les solveurs sur la chaîne** (N = 20, pincement à 0,3, $t = 2,7$ s, de 800 à 6400 pas) : Verlet a des ordres 1,997 ; 2,007 ; 2,002, RK4 3,988 ; 4,001 ; 4,002 (erreurs de 6,4 × 10⁻⁶ à 1,6 × 10⁻⁹), Euler symplectique 1,352 ; 1,186 ; 1,049 (vers 1, encore loin de l’asymptote). **Le Verlet de la chaîne est exactement le saute-mouton du chapitre 1** : à $C = c dt / a$, l’écart entre les deux vaut 4,6 × 10⁻¹⁶ sur 300 pas.`),
      p(`**Pas limites.** Les pulsations de la chaîne vont jusqu’à $ω_{max} = 2 sqrt{k/m} = 2 c / a$ (204 rad/s pour N = 50, L = 1 m et c = 2 m/s). Verlet est stable si $ω_{max} dt < 2$, soit $dt < a / c$ = 9,80 ms ; RK4 jusqu’à $ω_{max} dt < 2 sqrt{2}$, soit 13,86 ms. À 0,98 fois la limite l’amplitude reste de l’ordre de 10⁻³ ; à 1,10 fois la limite elle explose (10¹⁴⁹ pour Verlet après 400 pas).`),
      box("attention", "Attention : l’harmonique « manquant » doit être sur une masse", [
        p(`Pour que les harmoniques absents soient exactement nuls dans le calcul, le point de pincement doit tomber **sur une masse** : le logiciel prend N + 1 multiple de 60 (N = 59 par défaut), où 1/2, 1/3, 1/4, 1/5 et 1/6 de la corde tombent sur une masse. Avec N = 47, 1/3 est la masse 16 : les modes 3, 6, 9 sont absents à $10⁻¹⁷$ près.`),
      ]),
    ],
    6: [
      p(`**Fréquences lues dans le spectre.** Pour la chaîne de 47 masses pincée au tiers (figure du niveau 2 ; 16 384 échantillons à 200 Hz, soit 82 s, fenêtre de Hann puis interpolation parabolique de $ln|X|$), les harmoniques 1, 2, 4, 5, 7 et 8 sortent à 0,99982 ; 1,99857 ; 3,98859 ; 4,97772 ; 6,93894 et 7,90893 Hz (les 3, 6 et 9 sont absents), contre 0,999822 ; 1,998572 ; 3,988587 ; 4,977719 ; 6,938939 et 7,908927 par la formule de la chaîne : l’accord est de l’ordre de $10⁻⁶$. La corde continue donnerait 1, 2, 4, 5, 7 et 8 : la chaîne est en retard de 0,3 % au 4ᵉ harmonique, 1,1 % au 8ᵉ. Sur d’autres mouvements, le spectre d’une solution exacte s’accorde à 2,2 × 10⁻⁶ au pire, celui d’un calcul RK4 à 9,8 × 10⁻⁶.`),
      p(`**Dispersion et coupure.** La relation $ω(k) = (2 c / a) sin(k a / 2)$ est celle d’un réseau de masses ; la pulsation de coupure $2c/a$ est la plus haute que la chaîne puisse porter. À $N = 50$, le mode 50 est à 0,649 de la corde continue, et à $N = 3000$ le mode 1 s’écarte de $10⁻⁶$ seulement : la limite continue est atteinte. La différence entre la chaîne de 400 masses et la corde continue (5,6 × 10⁻⁴ après 0,37 s pour un pincement $h = 0,1$) est de la **dispersion physique** des harmoniques au-delà de 30 environ, et non une erreur de schéma.`),
      p(`**Série de Fourier du pincement.** 4000 termes de $b_n$ redonnent le triangle initial à 1,2 × 10⁻⁵ : la série converge lentement ($1/n²$) parce que le triangle a un coin. Ce coin est aussi ce qui fait que les harmoniques élevés comptent encore.`),
      p(`**Pièges de mesure.** (1) La fenêtre de recherche d’un pic doit être plus étroite que l’écart entre deux harmoniques consécutifs : ±20 % prenait le pic de 4 pour celui de 5 ; ±10 % convient jusqu’au 10ᵉ. (2) Les harmoniques absents ne sont **pas** des pics de hauteur nulle mais des niveaux d’arrondi : la recherche de pic y trouve du bruit (amplitude relative inférieure à 10⁻⁶ ici) ; on déclare « absent » un pic sous 10⁻⁴. (3) À 400-1600 pas Verlet (1,48) et Euler symplectique (1,37) sont encore **pré-asymptotiques** : l’ordre se lit sur 3200-6400 pas. (4) RK4 dissipe les modes aigus comme $(ω dt)^6$ : à $dt = 0,4 a/c$ il perd 6 × 10⁻³ d’énergie en 4 s ; le logiciel prend $0,2 a/c$ (1 × 10⁻⁴).`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 4 --sim 13}} : la corde vibrante, avec sa chaîne de masses.`),
      ul([
        "Choisissez **un pincement** (à une position réglable) ou **un mode pur** (l’un des harmoniques seuls) : le spectre montre un seul pic dans le second cas.",
        "Pincez au **tiers** ou au **quart** de la corde : les harmoniques manquants apparaissent comme des creux dans le spectre (niveaux 4 à 6).",
        "Au niveau 5 changez le **solveur** (Euler symplectique, Verlet, RK4) et le pas : au-dessus de la limite de stabilité la corde « explose ».",
      ]),
    ]),
    fig("shot_s13.png", "La simulation 13 au niveau 4 : la corde pincée (en haut), son spectre et l’énergie par mode (en bas).", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Pourquoi pincer au milieu change le son",
      statement: [p(`Quand on pince une corde exactement en son milieu, quel type de notes manque dans le son ? Expliquez-le avec l’idée du point qui ne peut pas bouger.`)],
      solution: [p(`Les harmoniques **pairs** (2, 4, 6…) : ils ont un nœud (un point immobile) au milieu de la corde, et l’on ne peut pas faire vibrer un point qu’on pince justement là. Il reste les harmoniques impairs, d’où un son plus creux.`)],
    },
    {
      level: 2,
      title: "Les notes d’une corde",
      statement: [p(`Une corde de 0,5 m a une vitesse d’ondes $c = 200$ m/s. Calculez son fondamental et ses deux harmoniques suivants. On raccourcit la corde à 0,4 m avec le doigt (même tension) : que devient le fondamental ?`)],
      solution: [
        p(`$f_1 = c / (2L) = 200 / 1,0$ = **200 Hz**, $f_2$ = **400 Hz**, $f_3$ = **600 Hz**.`),
        p(`Avec $L = 0,4$ m : $f_1 = 200 / 0,8$ = **250 Hz** : une corde plus courte donne une note plus aiguë, dans le rapport 0,5 / 0,4 = 1,25.`),
      ],
    },
    {
      level: 3,
      title: "Une corde de guitare",
      statement: [p(`La corde de mi aigu vibre sur 0,65 m à $f_1 = 329,6$ Hz ; sa masse linéique est 0,4 g/m. Calculez la vitesse des ondes puis la tension. Quelle est la fréquence de l’harmonique 3 ?`)],
      solution: [
        p(`$c = 2 L f_1 = 2 × 0,65 × 329,6$ = **428,5 m/s**.`),
        p(`$T = μ c² = 4 × 10⁻⁴ × 428,5²$ = **73,4 N**.`),
        p(`$f_3 = 3 f_1$ = **988,8 Hz**.`),
      ],
    },
    {
      level: 3,
      title: "Accorder et raccourcir",
      statement: [p(`(a) De combien faut-il augmenter la tension pour monter la fréquence de 10 % ? (b) Quelle fraction de la longueur faut-il laisser vibrer pour monter la note d’une quinte (fréquence × 1,5) ?`)],
      solution: [
        p(`(a) $f ∝ sqrt{T}$, donc $T$ doit être multipliée par $1,1² = 1,21$ : **+ 21 %**.`),
        p(`(b) $f ∝ 1/L$ : il faut $L' = L / 1,5$, soit **les deux tiers** de la longueur.`),
      ],
    },
    {
      level: 4,
      title: "Un pincement au quart",
      statement: [p(`On pince une corde à $x_0 = L/4$. Quels harmoniques sont absents ? Calculez les rapports $b_n/b_1$ pour $n = 2, 3, 5$ avec $b_n ∝ sin(n π x_0/L)/n²$.`)],
      solution: [
        p(`$sin(n π/4)$ s’annule pour $n$ multiple de 4 : les harmoniques **4, 8, 12…** sont absents.`),
        p(`$b_2/b_1 = (sin(π/2)/4)/(sin(π/4)) = 0,354$ ; $b_3/b_1 = (sin(3π/4)/9)/sin(π/4) = 0,111$ ; $b_5/b_1 = (sin(5π/4)/25)/sin(π/4) = −0,04$ (le signe est celui du sinus : ce mode part dans l’autre sens).`),
      ],
    },
    {
      level: 5,
      title: "Une chaîne de 3 masses",
      statement: [p(`Pour N = 3 masses ($k/m = 1$, $a = L/4$), calculez les pulsations $ω_n = 2 sin(n π/8)$ de la chaîne et rapportez-les à celles de la corde continue $n π / 4$. Quel mode est le plus faussé ?`)],
      solution: [
        p(`$ω_1 = 0,765$, $ω_2 = 1,414$, $ω_3 = 1,848$ rad/s ; la corde continue donne $0,785$ ; $1,571$ ; $2,356$.`),
        p(`Rapports : **0,975 ; 0,900 ; 0,784** (le rapport est $sin(t)/t$ avec $t = n π / 8$). Le mode 3, déjà 22 % trop grave, est le plus faussé : plus l’harmonique est élevé, moins il y a de masses par longueur d’onde.`),
      ],
    },
    {
      level: 6,
      title: "Pas limites d’une chaîne",
      statement: [p(`Une chaîne de N = 50 masses sur L = 1 m, avec $c = 2$ m/s. Calculez $a$, la pulsation de coupure $ω_{max} = 2c/a$, puis les pas limites de Verlet ($2/ω_{max}$) et de RK4 ($2 sqrt{2}/ω_{max}$). Quel est le rapport entre la pulsation du mode 50 et celle de la corde continue ?`)],
      solution: [
        p(`$a = 1/51$ = **0,0196 m** ; $ω_{max} = 2 × 2 / 0,0196$ = **204 rad/s**.`),
        p(`Verlet : $dt < 2/204$ = **9,80 ms** (c’est exactement $a/c$) ; RK4 : $dt < 2 sqrt{2}/204$ = **13,86 ms**.`),
        p(`$ω_{50} / (50 π c / L) = sin(t)/t$ avec $t = 50 π / 102$ : **0,649**.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Une corde fixée aux deux bouts a des **notes** $f_n = n c / (2L)$ avec $c = sqrt{T/μ}$ : le fondamental et ses harmoniques entiers.",
      "Le point de pincement **supprime** les harmoniques dont il est un nœud (au milieu : les pairs ; au tiers : 3, 6, 9…).",
      "Une **chaîne de masses** converge vers la corde continue mais est dispersive : $ω_n / (n π c / L) = sin(t)/t < 1$, les harmoniques élevés sont trop graves.",
      "Le Verlet de la chaîne **est** le saute-mouton ; il est stable pour $dt < a/c$ (RK4 pour $dt < sqrt{2} a / c$).",
      "On lit les notes dans un **spectre** (FFT) ; la fenêtre de recherche d’un pic doit rester plus étroite que l’écart entre harmoniques.",
    ]),
  ]),
};
