const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 2,
  title: "La bouteille magnétique",
  lead: "Comment garder des particules chargées sans toucher de paroi ? Avec un champ magnétique plus fort aux deux bouts qu’au milieu : les particules y rebondissent comme sur un miroir. Ce chapitre explique le piège, le cône de perte et l’invariant qui fait tout fonctionner.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** pourquoi certaines particules sont piégées et d’autres s’échappent, comment prévoir la fraction perdue, et ce qu’est un invariant adiabatique.",
      "**Le cas d’étude :** un champ de bouteille dans lequel le rebond est un mouvement harmonique exact, donc entièrement prévisible.",
      "**Dans le logiciel :** module E1, simulation 19 ({{--sim 19}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Imaginez un tunnel dont les deux bouts se resserrent. Une bille qui y roule ralentit en approchant d’un bout, s’arrête, et repart en arrière. Pour des particules chargées dans une **bouteille magnétique**, les « murs » sont des lignes de champ qui se resserrent : le champ est plus fort aux deux extrémités qu’au centre, et les particules rebondissent d’un bout à l’autre en spiralant. C’est ainsi que les ceintures de Van Allen retiennent des particules autour de la Terre.`),
      p(`Mais le piège a une faille : une particule qui avance **presque tout droit le long du champ** n’a pas assez de mouvement de rotation pour être arrêtée. Elle passe et s’échappe par le bout. L’ensemble de ces directions d’évasion s’appelle le **cône de perte**.`),
      p(`Dans le logiciel, des particules sont lancées dans toutes les directions depuis le centre : la majorité (en cyan) reste prisonnière, quelques-unes (en orange) sortent. Plus le champ se resserre aux bouts, plus le piège est fermé.`),
    ],
    2: [
      p(`Plus le champ aux bouts est fort par rapport au centre (on appelle ce rapport $R$), plus le piège est efficace. Avec un champ **doublé** aux bouts ($R = 2$), environ **71 %** des particules lancées au hasard sont retenues ; avec un champ **quadruplé**, **87 %** ; avec un facteur dix, 95 %.`),
      p(`Pourquoi la particule ralentit-elle en avançant ? Son énergie totale est fixe, mais le champ la fait tourner de plus en plus vite sur elle-même en s’approchant du bout : l’énergie de **rotation** augmente, donc l’énergie d’**avance** diminue jusqu’à zéro. À ce moment elle fait demi-tour. Une particule qui tourne peu au départ n’a pas assez de ressource pour arriver à zéro avant d’avoir atteint le bout.`),
      fig("fig_bouteille_profil.png", "Profil du champ d’une bouteille pour trois rapports de miroir R = 2, 4, 8 : le champ est minimal au centre et vaut R fois plus à chaque bout.", 0.6),
    ],
    3: [
      p(`Le **moment magnétique** de la particule est $μ = m v_⊥² / (2B)$, où $v_⊥$ est la vitesse de rotation. Quand la particule entre dans une zone de champ plus fort, **$μ$ reste (presque) constant** : comme $B$ augmente, $v_⊥$ augmente, et comme l’énergie totale est fixe, la vitesse d’avance $v_∥$ diminue.`),
      p(`Une particule est piégée si $sin²α ≥ 1/R$, où $α$ est l’angle entre sa vitesse et le champ au centre. L’**angle critique** est donc $α_c = arcsin(1/sqrt{R})$ : 45° pour $R = 2$, 30° pour $R = 4$, 18,4° pour $R = 10$.`),
      p(`La **fraction perdue** parmi des particules lancées dans toutes les directions vaut $1 − sqrt{(R − 1)/R}$ : 29,3 % pour $R = 2$, 13,4 % pour $R = 4$, 5,1 % pour $R = 10$.`),
      fig("fig_cone_perte.png", "Fraction de particules perdues en fonction du rapport de miroir : la courbe est la formule, les points sont la simulation (200 particules lancées par point).", 0.62),
    ],
    4: [
      p(`**Le champ.** Près de l’axe, $B_z(z) = B_0 (1 + (R − 1)(z/L)²)$ pour $|z| ≤ L$, et pour que le champ n’ait pas de source magnétique ($∇·B = 0$) il faut une petite composante radiale $B_r = −(r/2) dB_z/dz$. Le logiciel vérifie $∇·B = 0$ à $2,6 × 10⁻¹²$ près.`),
      p(`**L’énergie** $v_∥² + v_⊥² = v²$ et **le moment** ($v_⊥²/B$ constant) donnent, pour une particule partie du centre avec l’angle $α$ :`),
      eq(`v_{∥}²(z) = v² cos²α − v² sin²α (R − 1) paren{frac{z}{L}}²`),
      p(`C’est l’énergie d’un **ressort** : le mouvement du centre-guide est un **oscillateur harmonique** de pulsation $ω_b = v sin α sqrt{R − 1} / L$. Il rebondit entre $±z_m$ avec $z_m = L cot α / sqrt{R − 1}$, et la **période de rebond** $T_b = 2 π L / (v sin α sqrt{R − 1})$ ne dépend pas de l’amplitude.`),
      box("exemple", "Exemple : proton à 1000 km/s, angle 60°, R = 2, L = 4 m", [
        p(`$z_m = L cot 60° / sqrt{1} = 4 × 0,5774$ = **2,309 m** ; $T_b = 2 π × 4 / (10⁶ × 0,866 × 1)$ = **29,0 µs**. Le logiciel mesure 2,308 m et 29,02 µs.`),
      ]),
      fig("fig_bouteille_orbite.png", "Gauche : la position le long de l’axe de la particule (simulation et prévision harmonique, confondues). Droite : le moment magnétique varie de moins de 0,03 % pendant trois rebonds.", 0.95),
    ],
    5: [
      p(`**Invariant adiabatique.** Le moment $μ$ n’est pas rigoureusement constant : il l’est à l’ordre $ε = r_L / L_B$, où $r_L$ est le rayon de Larmor et $L_B = B / |∇B|$ la longueur sur laquelle le champ varie (Einkemmer et coll., arXiv:2607.26479 ; Chen). Avec $ε ≪ 1$ la particule fait de nombreux tours pendant que le champ change peu : l’aire du cercle ($∝ μ$) est préservée.`),
      box("exemple", "Exemple : la valeur de μ et l’adiabaticité", [
        p(`Proton à 1000 km/s, 60°, $B_0 = 0,1$ T : $v_⊥ = 866$ km/s, $μ = m v_⊥² / 2B_0$ = **$6,27 × 10⁻¹⁵$ J/T**. Au miroir $v_⊥ = v$ (toute la vitesse est devenue rotation) car $B = B_0 / sin²60° = 1,33 B_0$. Rayon de Larmor $r_L$ = 9,04 cm au centre et 4,52 cm au bout ($B = 2B_0$) ; avec $L = 4$ m, **$ε$ = 0,023 au centre et 0,011 au bout** : bien adiabatique.`),
      ]),
      p(`**Mesures.** Dans le test ($q = m = B_0 = v = 1$, $L = 60$, 24 pas par période au miroir) : $z_m$ mesuré **34,634** pour 34,641 prévu, période de rebond **435,29** pour 435,31, $μ$ varie de 0,00 à +0,03 %, $|v|$ à $2,7 × 10⁻¹⁵$. Dans l’application, avec $r_L / L = 0,026$, $μ$ varie jusqu’à +0,068 % : l’oscillation de $μ$ croît avec $ε$.`),
      p(`**Cône de perte mesuré** (300 particules, $|cos α|$ réparti régulièrement, quatre périodes de rebond) : $R = 2$, fraction perdue **0,2933** (théorie 0,2929, angle critique 45°) ; $R = 4$, **0,1333** (0,1340, 30°) ; aucune particule mal classée sur 300.`),
    ],
    6: [
      p(`**Pourquoi l’invariance de $μ$ n’est qu’asymptotique.** Le développement de Kruskal montre que $μ$ peut être complété par des corrections d’ordre $ε$, $ε²$… en une série qui reste **invariante à tout ordre** mais qui n’est qu’asymptotique. Près de la frontière du cône de perte, la particule passe lentement sur le sommet de la barrière et l’invariance se dégrade ; loin de la frontière $μ$ varie à $3 × 10^{-4}$ près ici.`),
      p(`**Le champ paraxial.** $B_z$ parabolique et $B_r = −(r/2) ∂_z B_z$ vérifient $∇·B = 0$ à tout $r$, mais $(∇×B)_φ = ∂_z B_r − ∂_r B_z = −(R − 1) B_0 r / L²$ n’est pas nul : le champ ne serait un champ de vide qu’au premier ordre en $r$. Négligeable à cet ordre ; une vraie bobine donne les termes suivants.`),
      p(`**Au-delà du cône de perte classique.** Si le plasma crée un champ électrique propre, les particules de faible $μ$ peuvent rester piégées par la barrière électrostatique (Einkemmer et coll., 2026) : la fraction perdue réelle est plus faible que la formule. Ici, particules indépendantes sans champ propre : la formule est exacte à l’ordre adiabatique.`),
      p(`**Limites du modèle.** Particules sans collision ni rayonnement ; pas de dérive de gradient (le champ est à symétrie de révolution) ; échelle radiale dilatée dans la scène pour être visible (×11), ce que le logiciel indique à l’écran.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 5 --sim 19}} : la bouteille magnétique et ses particules.`),
      ul([
        "Augmentez le **rapport de miroir** : plus de particules restent prisonnières. Comparez la fraction perdue affichée à la formule du cône de perte.",
        "Réglez l’**angle de la particule suivie** (blanche) : au-dessous de l’angle critique elle sort ; au-dessus elle rebondit à l’endroit prévu.",
        "Au niveau 5 la courbe de **μ/μ0 − 1** reste à quelques centièmes de pourcent.",
      ]),
    ]),
    fig("shot_s19.png", "La simulation 19 au niveau 5 : bouteille, lignes de champ, 150 particules (cyan : piégées, orange : sorties) et les courbes de la particule suivie.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Pourquoi certaines particules s’échappent",
      statement: [p(`Dans une bouteille magnétique, pourquoi une particule qui avance presque exactement le long du champ s’échappe-t-elle alors qu’une particule qui tourne beaucoup est retenue ?`)],
      solution: [p(`Le piège fonctionne en transformant l’énergie d’avance en énergie de rotation à mesure que le champ augmente. Une particule qui tourne beaucoup à l’origine peut, en convertissant son énergie d’avance, **atteindre zéro avance avant la fin** et rebrousser chemin. Une particule qui tourne peu a presque toute son énergie en avance : même en en transformant une part, il lui en reste assez pour franchir le bout.`)],
    },
    {
      level: 2,
      title: "Qui est retenu ?",
      statement: [p(`Quelle fraction des particules lancées dans toutes les directions est retenue avec un rapport de miroir de 2, de 4 ? Quelle fraction s’échappe ?`)],
      solution: [
        p(`Fraction retenue $sqrt{(R−1)/R}$ : **0,707** ($R = 2$) et **0,866** ($R = 4$).`),
        p(`Fraction perdue : **29,3 %** et **13,4 %**.`),
      ],
    },
    {
      level: 3,
      title: "Angle critique",
      statement: [p(`Calculez l’angle critique $α_c = arcsin(1/sqrt{R})$ pour $R = 2$, $R = 4$ et $R = 10$. Une particule lancée à 40° est-elle retenue dans une bouteille de rapport 2 ?`)],
      solution: [
        p(`$α_c$ = **45°** ($R = 2$), **30°** ($R = 4$), **18,43°** ($R = 10$).`),
        p(`À 40° pour $R = 2$ : $40° < 45°$, la particule est **dans le cône de perte** : elle s’échappe.`),
      ],
    },
    {
      level: 4,
      title: "Rebond d’un proton",
      statement: [p(`Un proton à 1000 km/s part du centre d’une bouteille ($R = 2$, $L = 4$ m) avec un angle de 60° avec le champ. Calculez le point de rebroussement et la période de rebond.`)],
      solution: [
        p(`$z_m = L cot α / sqrt{R − 1} = 4 × 0,5774$ = **2,309 m** (0,577 $L$).`),
        p(`$T_b = 2 π L / (v sin α sqrt{R − 1}) = 2π × 4 / (10⁶ × 0,866)$ = **29,0 µs**.`),
      ],
    },
    {
      level: 5,
      title: "Le moment magnétique",
      statement: [p(`Pour le même proton, avec $B_0 = 0,1$ T, calculez le moment magnétique $μ = m v_⊥² / 2B$. Quel est $v_⊥$ au point de rebroussement ? Quelle est la valeur du champ à ce point ?`)],
      solution: [
        p(`$v_⊥ = v sin 60° = 866$ km/s, $μ = 1,6726 × 10⁻²⁷ × (8,66 × 10⁵)² / (2 × 0,1)$ = **$6,27 × 10⁻¹⁵$ J/T**.`),
        p(`Au rebroussement $v_∥ = 0$ donc $v_⊥ = v$ = **$10^6$ m/s**, et par conservation de $μ$ : $B = B_0 v² / v_{⊥0}² = B_0 / sin²60°$ = **1,333 $B_0$** = 0,1333 T.`),
      ],
    },
    {
      level: 6,
      title: "Adiabaticité",
      statement: [p(`Calculez le rayon de Larmor du même proton au centre et au bout ($B = 2 B_0$, $v_⊥$ de départ), puis le paramètre $ε = r_L / L_B$ avec $L_B = L = 4$ m. L’approximation adiabatique est-elle bonne ?`)],
      solution: [
        p(`Au centre : $r_L = m v_⊥ / (e B_0)$ = **9,04 cm** ; au bout, à champ double et avec la même vitesse perpendiculaire de départ : **4,52 cm**.`),
        p(`$ε$ = 0,0904 / 4 = **0,023** au centre, **0,011** au bout. $ε ≪ 1$ : le moment $μ$ est conservé à mieux que le pourcent (0,07 % mesuré dans le logiciel).`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Un champ plus fort aux bouts crée un **miroir** : une particule y ralentit le long du champ et rebrousse chemin.",
      "Le **moment magnétique** $μ = m v_⊥² / 2B$ est un invariant adiabatique ; avec l’énergie il détermine tout le rebond.",
      "Piégée si $sin²α ≥ 1/R$ ; **cône de perte** d’angle $arcsin(1/sqrt{R})$ ; fraction perdue $1 − sqrt{(R−1)/R}$ (29,3 % à $R = 2$, mesuré 29,33 %).",
      "Dans un champ parabolique le rebond est **harmonique** : $z_m = L cot α / sqrt{R−1}$, période $2 π L / (v sin α sqrt{R−1})$, à $10^{-4}$ près dans le logiciel.",
      "L’invariance de $μ$ demande $ε = r_L / L_B ≪ 1$ ; elle n’est qu’asymptotique.",
    ]),
  ]),
};
