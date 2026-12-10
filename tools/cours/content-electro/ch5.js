const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 5,
  title: "Le champ des courants : Biot-Savart et Helmholtz",
  lead: "Un courant crée un champ magnétique ; deux bobines bien placées créent une zone où le champ est presque partout le même. Ce chapitre construit ce champ morceau par morceau, comme l’ordinateur, et montre comment gagner un facteur d’ordre en déplaçant un peu les sommets.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** la loi de Biot et Savart, le champ d’une boucle, pourquoi l’écart de Helmholtz est « magique », et ce qui se passe quand les courants s’opposent.",
      "**Le cas d’étude :** une boucle ronde, une paire de boucles, un solénoïde, dont les formules exactes servent d’arbitre.",
      "**Dans le logiciel :** module E3, simulation 22 ({{--sim 22}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Un fil parcouru par un courant crée autour de lui un champ magnétique qui **tourne** autour du fil, comme l’eau d’un tourbillon. Enroulez le fil en cercle : les petits tourbillons de chaque morceau s’additionnent au centre et le champ y est le plus fort. Enroulez-le en ressort (un **solénoïde**) : à l’intérieur, le champ est presque partout identique, à l’extérieur il est presque nul.`),
      p(`Deux boucles face à face, à une distance précise l’une de l’autre, créent entre elles une zone où le champ est remarquablement **uniforme**. On appelle ces **bobines de Helmholtz** et elles servent à annuler le champ de la Terre dans une expérience ou à faire voyager des particules sans les dévier.`),
      p(`Si l’on fait circuler les courants en sens **opposés** dans les deux boucles, les champs se détruisent au centre : c’est le piège magnétique des atomes froids. Les lignes jaunes du logiciel suivent le champ et montrent ces trois cas.`),
    ],
    2: [
      p(`Le champ d’une boucle est le plus fort en son centre et faiblit vite quand on s’en éloigne. Pour deux boucles, deux situations opposées se compensent : si elles sont **trop proches**, le champ est plus fort au milieu et décroît de part et d’autre ; si elles sont **trop éloignées**, il y a un creux au milieu entre deux bosses. À la **distance de Helmholtz** (égale au rayon d’une boucle), la bosse et le creux s’annulent et le champ est plat sur une zone de quelques dixièmes de rayon.`),
      p(`Doubler le courant ou le nombre de tours double le champ, sans rien changer à la forme des lignes. Un **solénoïde** long a un champ uniforme à l’intérieur, égal au nombre de tours par mètre multiplié par le courant et par une constante ; plus il est court par rapport à sa largeur, plus le champ au centre est faible.`),
      fig("fig_helmholtz_axe.png", "Champ sur l’axe d’une paire de boucles (rapporté à sa valeur au centre) pour cinq écarts : en dessous de la distance de Helmholtz le centre est un sommet, au-dessus un creux ; à la distance exacte la courbe est plate.", 0.78),
    ],
    3: [
      p(`Le champ au centre d’une boucle de rayon $R$ parcourue par un courant $I$ est $B = μ_0 I / (2R)$, avec $μ_0 = 1,2566 × 10^{-6}$ T·m/A. Avec $N$ tours on multiplie par $N$. Pour 50 tours de 5 cm de rayon avec 2 A : $B = 1,2566 × 10^{-6} × 50 × 2 / 0,1$ = **1,257 mT**.`),
      p(`**Paire de Helmholtz** (écart égal au rayon) : $B = 0,7155 μ_0 N I / R$. Pour $R = 10$ cm, $N = 100$ et $I = 1$ A : **0,899 mT**, soit environ 18 fois le champ magnétique de la Terre (50 µT). Pour annuler le champ terrestre vertical avec ces bobines il suffit de **0,056 A**.`),
      p(`**Solénoïde** de $n$ tours par mètre et de courant $I$, très long : $B = μ_0 n I$. Avec $n = 2000$ tours/m et 0,5 A : **1,257 mT**. S’il est court (longueur $L$ = 0,5 m, rayon 5 cm) on multiplie par $(L/2) / sqrt{R² + L²/4}$ = 0,981 : **1,232 mT** au centre.`),
    ],
    4: [
      p(`**Loi de Biot et Savart.** Chaque petit bout de fil $dl$ parcouru par $I$ crée en un point situé à $r$ de lui un champ $dB = (μ_0 I / 4π) dl × r / r³$ (perpendiculaire au bout de fil et au vecteur qui le joint au point). Pour **un fil infini**, l’intégrale donne $B = μ_0 I / (2π d)$ et les lignes de champ sont des cercles : le logiciel trouve 1,2000 × 10⁻⁵ T à 5 cm pour 3 A.`),
      p(`**Loi d’Ampère** : la circulation du champ sur un contour fermé vaut $μ_0$ fois le courant qui le traverse. Autour du fil, 3,76991121 × 10⁻⁶ pour $μ_0 I$ = 3,76991118 × 10⁻⁶ ; sur un contour qui n’enlace pas le fil : $10^{-15}$.`),
      p(`**Sur l’axe d’une boucle** $B(z) = μ_0 I R² / (2 (R² + z²)^{3/2})$. Pour deux boucles écartées de $d$, la somme est plate au centre quand $d = R$ : $B(0)$ vaut alors $(4/5)^{3/2} μ_0 N I / R$ et le premier écart est **quatrième** : $B(z) / B(0) ≈ 1 − (144/125)(z/R)⁴$. On reste à moins de 1 % tant que $|z| < 0,3 R$.`),
      fig("fig_lignes_champ.png", "Lignes de champ dans un plan contenant l’axe, pour deux boucles de même courant (Helmholtz) et deux boucles de courants opposés écartées de √3 R : dans le second cas le champ est nul au centre et radial dans le plan médian.", 0.95),
    ],
    5: [
      p(`**Calcul numérique.** Une boucle est découpée en $M$ segments droits ; le champ d’un segment est connu exactement. Avec les sommets sur la boucle, l’erreur décroît comme $1/M²$ ; en repoussant chaque sommet vers l’extérieur de $κ L²/12$ ($κ = 1/R$ courbure, $L$ longueur d’un segment), elle décroît comme $1/M⁴$ (McGreivy et coll., arXiv:2105.12522). Mesures : pentes **2,02 et 2,00** (sommets sur la boucle), **3,99 et 4,00** (décalés) ; à $M = 64$ : $6,7 × 10^{-4}$ contre $1,2 × 10^{-6}$.`),
      fig("fig_biot_polygone.png", "Erreur relative sur B d’une boucle polygonale en fonction du nombre de segments : l’erreur d’un polygone dont les sommets sont sur la boucle décroît en 1/M², celle d’un polygone dont les sommets sont légèrement décalés en 1/M⁴.", 0.62),
      p(`**Les arbitres exacts.** La boucle exacte s’exprime par des **intégrales elliptiques** complètes $K$ et $E$, calculées ici par la moyenne arithmético-géométrique (valeurs de référence $K(0,5) = 1,8540746773$ et $E(0,5) = 1,3506438810$ à $10^{-14}$). Le logiciel utilise cette boucle exacte pour tracer ses lignes de champ.`),
      p(`**Helmholtz, solénoïde, Maxwell.** Mesures : champ au centre **0,715542** $μ_0 N I / R$ (formule 0,715541753) ; écart relatif en $z = 0,1 R$ de $−1,139 × 10^{-4}$ pour $−1,152 × 10^{-4}$ ; courbure du champ au centre $B'' R² / B$ égale à −0,803 pour $d = 0,8 R$ (sommet), −0,0009 pour $d = R$, +0,713 pour $d = 1,2 R$ (creux). Solénoïde de 400 spires : rapport mesure sur formule **1,000000**. Paire de **Maxwell** (courants opposés, écart $sqrt{3} R$) : champ nul au centre, **gradient uniforme** à $4 × 10^{-3}$ près jusqu’à $0,3 R$.`),
      fig("fig_solenoide.png", "Champ sur l’axe d’un solénoïde en unités de μ0 n I, pour trois longueurs : plus il est long, plus le plateau est plat et proche de 1.", 0.68),
    ],
    6: [
      p(`**Rotationnel et divergence.** Le champ d’un polygone fermé est à divergence nulle et à rotationnel nul hors du fil, à l’arrondi près : le logiciel mesure $1,2 × 10^{-9}$ et $9 × 10^{-10}$ contre une échelle de $9 × 10^{-4}$ T/m, avec des différences finies dont l’erreur de troncature domine. Le champ diverge en $1/d$ près du fil : les lignes de champ du logiciel s’arrêtent à $0,05 R$ des spires.`),
      p(`**Pourquoi $(4/5)^{3/2}$.** Au centre, chaque boucle est à $z = ±R/2$ et contribue $(μ_0 N I / 2R)(1 + 1/4)^{−3/2}$ ; la somme des deux donne $(4/5)^{3/2} μ_0 N I / R$. Les dérivées première et troisième de $B_z$ s’annulent par symétrie ; la deuxième s’annule exactement à l’écart $d = R$, d’où l’écart d’ordre quatre, $144/125 = 1,152$. Pour la paire de Maxwell, c’est la troisième dérivée qui s’annule à $d = sqrt{3} R$ : le champ est un gradient pur, $B_z = G z$, à l’ordre cinq près (piège magnéto-optique).`),
      p(`**Dipôle lointain.** À grande distance une boucle se comporte comme un dipôle magnétique de moment $m = I π R²$ : à 2 m sur l’axe, une boucle de 5 cm de rayon donne un champ égal à 0,99906 fois la formule dipolaire $μ_0 m / (2π r³)$, la différence venant du terme d’ordre $(R/r)²$.`),
      p(`**Limites.** Spires filiformes (pas de section de fil), pas de matériau magnétique, régime statique, symétrie de révolution pour les lignes de champ (la boucle exacte). Le champ d’un conducteur épais demande de répartir le courant sur plusieurs fils.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 5 --sim 22}} : le champ magnétique de bobines.`),
      ul([
        "Choisissez **Une boucle**, **Helmholtz**, **Courants opposés** ou **Solénoïde** : les flèches et les lignes de champ s’affichent dans le plan de l’axe.",
        "Changez l’**écart d / R** de la paire : au niveau 4 le logiciel donne l’écart relatif en $z = 0,1 R$ et la zone où le champ reste à 1 % ; le bouton **Écart de Helmholtz** remet d = R.",
        "Le champ au centre est comparé à la formule (rapport 1,000000 pour Helmholtz ou solénoïde à d = R) ; la courbe du bas montre B(z) et B(ρ).",
      ]),
    ]),
    fig("shot_s22.png", "La simulation 22 au niveau 5 : la paire de Helmholtz, ses lignes de champ colorées par la force du champ, et le champ sur l’axe.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Pourquoi deux bobines",
      statement: [p(`Pourquoi utilise-t-on deux bobines face à face plutôt qu’une seule pour obtenir un champ à peu près uniforme ?`)],
      solution: [p(`Le champ d’une seule boucle est fort au centre et chute vite quand on s’en éloigne, donc pas uniforme. Avec deux boucles bien placées, la décroissance du champ de l’une est compensée par la croissance du champ de l’autre : la somme est **presque plate** sur une zone autour du milieu. À la distance de Helmholtz, cette compensation est exacte jusqu’aux troisièmes dérivées.`)],
    },
    {
      level: 2,
      title: "Trop près, trop loin",
      statement: [p(`Que se passe-t-il au centre du champ de deux boucles coaxiales de même courant quand on les rapproche trop ? quand on les écarte trop ?`)],
      solution: [
        p(`Trop proches : le centre est un **maximum** du champ (le champ baisse de part et d’autre du milieu).`),
        p(`Trop écartées : le centre est un **creux** (le champ est plus fort près de chaque boucle). À la distance de Helmholtz, aucun des deux : le champ est plat.`),
      ],
    },
    {
      level: 3,
      title: "Une bobine de Helmholtz",
      statement: [p(`Une paire de Helmholtz de rayon 10 cm a 100 tours par bobine. Quel champ au centre pour 1 A ($B = 0,7155 μ_0 N I / R$) ? Quel courant annule la composante verticale du champ terrestre (50 µT) ?`)],
      solution: [
        p(`$B = 0,7155 × 1,2566 × 10^{-6} × 100 × 1 / 0,1$ = **0,899 mT**.`),
        p(`$I = 50 × 10^{-6} / (0,7155 × 1,2566 × 10^{-6} × 100 / 0,1)$ = **0,0556 A**.`),
      ],
    },
    {
      level: 4,
      title: "Un solénoïde court",
      statement: [p(`Un solénoïde de 2000 tours par mètre est parcouru par 0,5 A. Calculez le champ s’il est très long, puis s’il mesure 0,5 m de long pour 5 cm de rayon avec le facteur $(L/2)/sqrt{R² + L²/4}$.`)],
      solution: [
        p(`Très long : $B = μ_0 n I = 1,2566 × 10^{-6} × 2000 × 0,5$ = **1,257 mT**.`),
        p(`Facteur : $0,25 / sqrt{0,0025 + 0,0625}$ = **0,9806**, donc $B$ = **1,232 mT** au centre.`),
      ],
    },
    {
      level: 5,
      title: "Les deux ordres du polygone",
      statement: [p(`Le champ d’une boucle approchée par un polygone a une erreur relative de $1,089 × 10^{-2}$ pour $M = 16$ et de $2,692 × 10^{-3}$ pour $M = 32$ (sommets sur la boucle), contre $3,045 × 10^{-4}$ et $1,920 × 10^{-5}$ avec les sommets décalés. Calculez l’ordre de chaque méthode.`)],
      solution: [
        p(`Sommets sur la boucle : $log_2(1,089 × 10^{-2} / 2,692 × 10^{-3})$ = **2,016** (ordre 2).`),
        p(`Sommets décalés : $log_2(3,045 × 10^{-4} / 1,920 × 10^{-5})$ = **3,987** (ordre 4).`),
      ],
    },
    {
      level: 6,
      title: "Combien de segments ?",
      statement: [p(`Le polygone décalé a une erreur de $1,2 × 10^{-6}$ à $M = 64$ ; le polygone ordinaire $6,7 × 10^{-4}$. Combien de segments faut-il pour atteindre $10^{-8}$ dans chaque cas (ordre 4 et ordre 2) ?`)],
      solution: [
        p(`Ordre 4 : $M = 64 × (1,2 × 10^{-6} / 10^{-8})^{1/4}$ = **212** segments.`),
        p(`Ordre 2 : $M = 64 × (6,7 × 10^{-4} / 10^{-8})^{1/2}$ = **16 600** segments : près de **80 fois plus**, pour la même précision.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "**Biot et Savart** : $dB = (μ_0 I / 4π) dl × r / r³$ ; fil infini $μ_0 I / (2π d)$ ; **Ampère** : la circulation vaut $μ_0 I$ enlacé.",
      "Boucle : $B = μ_0 I / 2R$ au centre ; **Helmholtz** (écart $R$) : $0,7155 μ_0 N I / R$ avec un écart au centre d’ordre quatre, $−(144/125)(z/R)⁴$ ; trop proches : sommet, trop loin : creux.",
      "**Solénoïde** long : $μ_0 n I$ ; **courants opposés** (écart $sqrt{3} R$) : champ nul au centre et gradient uniforme.",
      "Un polygone de segments droits est d’ordre 2 ; **repousser les sommets** de $κ L²/12$ le fait passer à l’ordre 4 (pentes mesurées 2,02 et 3,99).",
      "La boucle exacte demande des **intégrales elliptiques** ; on la calcule par la moyenne arithmético-géométrique.",
    ]),
  ]),
};
