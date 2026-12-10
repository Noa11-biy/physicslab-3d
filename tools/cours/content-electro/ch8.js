const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 8,
  title: "Comment une antenne rayonne : le dipôle oscillant",
  lead: "Une charge qui va et vient émet des ondes : c’est le principe de toutes les antennes, du téléphone au phare de radar. Ce chapitre calcule, avec les équations de Maxwell sur une grille, la puissance rayonnée par un dipôle, sa dépendance en fréquence à la puissance quatre et sa répartition dans l’espace.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** pourquoi une charge qui oscille rayonne, pourquoi la puissance explose avec la fréquence (et colore le ciel en bleu), et pourquoi rien ne part le long de l’axe.",
      "**Le cas d’étude :** un petit dipôle électrique oscillant le long d’un axe, dans le vide, avec une frontière absorbante autour.",
      "**Dans le logiciel :** module E6, simulation 25 ({{--sim 25}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Quand une charge électrique va et vient, elle émet des ondes. C’est le principe de toutes les antennes : un petit courant qui oscille dans un fil envoie dans l’espace une onde radio qui part dans toutes les directions à la vitesse de la lumière. Dans le logiciel, une minuscule charge oscille de haut en bas au centre de l’écran, et des anneaux d’onde s’en éloignent.`),
      p(`Mais l’antenne ne rayonne pas de la même manière partout : **très fort sur les côtés, pas du tout juste au-dessus et au-dessous**. C’est comme un haut-parleur qui ne crierait pas dans l’axe de son aiguille. Pour recevoir un signal, il faut donc se placer sur le côté d’une antenne verticale et non en dessous.`),
      p(`Si la charge oscille **deux fois plus vite**, elle rayonne **seize fois plus** d’énergie. C’est la raison pour laquelle le ciel est bleu : la lumière bleue, plus rapide à osciller que la rouge, est bien plus diffusée par les molécules de l’air.`),
    ],
    2: [
      p(`L’oscillation d’une charge produit un champ électrique qui change, donc un champ magnétique, donc de nouveau un champ électrique : l’onde se détache de la source et s’éloigne. **Aucune énergie ne part le long de l’axe**, et le maximum est à angle droit de l’axe, dans un anneau tout autour.`),
      p(`La puissance varie comme la **fréquence à la puissance quatre** : doubler la fréquence multiplie la puissance par 16, la multiplier par 10 donne un facteur 10 000. Pour la lumière bleue (450 nm) et rouge (650 nm), le rapport $(650/450)^4$ vaut **4,35** : le bleu est près de quatre fois et demie plus diffusé, ce qui explique le ciel bleu et le soleil rouge au couchant.`),
      fig("fig_dipole_instantane.png", "Champ électrique d’un dipôle oscillant vertical, calculé par le logiciel : des anneaux concentriques qui s’éloignent, plus intenses sur les côtés que sur l’axe vertical.", 0.7),
    ],
    3: [
      p(`**Puissance rayonnée** par un dipôle de moment $p_0$ oscillant à la pulsation $ω$ : $P = p_0² ω⁴ / (12 π ε_0 c³)$. Pour $p_0$ = 10⁻¹² C·m et une longueur d’onde de 2,4 cm (12,5 GHz, $ω = 7,85 × 10^{10}$ rad/s) : $P$ = **4219 W**.`),
      p(`**Le champ lointain** à la distance $r$ dans la direction perpendiculaire à l’axe : $E = p_0 ω² / (4π ε_0 c² r)$. À $r$ = 1 m : **616 V/m** ; la puissance par mètre carré est $S = ½ ε_0 c E²$ = **504 W/m²**, et à travers une sphère de 1 m de rayon on retrouve **4219 W** (en intégrant le diagramme en $sin²θ$ qui donne le facteur $8π/3$).`),
      p(`**Antenne courte.** Un petit dipôle de longueur $l$ parcouru par un courant $I_0$ a un moment $p_0 = I_0 l / ω$ : pour $l = λ/20$ = 1,2 mm, à 12,5 GHz, il faut un courant de 65 A pour 4219 W, et la **résistance de rayonnement** $R = 2P / I_0²$ vaut **1,97 Ω**, égale à la formule classique $80 π² (l / λ)²$.`),
    ],
    4: [
      p(`**Les trois termes du champ.** À la distance $r$ d’un dipôle $p(t)$, le champ électrique à l’équateur est, au temps retardé $t − r/c$ :`),
      eq(`E_{z} = − frac{1}{4π ε_{0}} paren{frac{p}{r³} + frac{p'}{c r²} + frac{p''}{c² r}}`),
      p(`Le terme en $1/r^3$ domine près de la source (champ statique d’un dipôle) ; le terme en $1/r$, proportionnel à $p'' = −ω² p$, domine au loin : c’est le **champ rayonné**, qui décroît en $1/r$ donc dont la puissance par unité de surface décroît en $1/r²$ et dont le flux total ne dépend pas de la distance. Les deux premiers termes ne rapportent aucune énergie en moyenne.`),
      p(`**Diagramme.** L’intensité varie comme $sin²θ$ avec $θ$ l’angle avec l’axe : nulle sur l’axe, maximale à l’équateur. En intégrant sur la sphère ($∫ sin³θ dθ = 4/3$) on retrouve la puissance totale.`),
      fig("fig_dipole_diagramme.png", "Flux d’énergie à 2,5 longueurs d’onde du dipôle, rapporté à sa valeur à l’équateur, en fonction de l’angle avec l’axe : la simulation (points) suit sin²θ (courbe).", 0.62),
    ],
    5: [
      p(`**Mesure par le flux de Poynting.** La puissance moyenne rayonnée est le flux de $S = E × H$ à travers un cylindre fermé autour du dipôle, moyenné sur 4 périodes après 8 périodes d’établissement. Pour $λ$ = 24 mailles : **4,22687 × 10³ W** mesurés pour **4,21906 × 10³ W** théoriques, rapport **1,0019**.`),
      fig("fig_dipole_puissance.png", "Puissance rayonnée en fonction de la pulsation, en échelles logarithmiques, pour sept longueurs d’onde de 14 à 48 mailles : les points suivent la droite de pente 4.", 0.62),
      p(`**Loi en ω⁴.** Pour $λ$ = 40, 30, 24 et 18 mailles, rapports mesure / théorie 1,0075 ; 1,0009 ; 1,0019 ; 1,0031 ; **pente de $ln P$ en fonction de $ln ω$ : 3,9952**. Diagramme à 2,5 $λ$ de l’axe : 0,0655 ; 0,2501 ; 0,5053 ; 0,7585 ; 0,9348 à 15° ; 30° ; 45° ; 60° ; 75° pour 0,0670 ; 0,2500 ; 0,5000 ; 0,7500 ; 0,9330 (écart maximal 0,0085).`),
      fig("fig_dipole_equateur.png", "Champ à l’équateur à deux longueurs d’onde du dipôle, sur deux périodes : la formule complète du dipôle (ligne) et la simulation (points) sont confondues, avec le champ proche et le retard.", 0.68),
      p(`**Champ à l’équateur.** À 48 mailles (2 $λ$), l’amplitude simulée vaut **0,9981** fois celle de la formule complète, avec un écart de phase de **0,019 rad** : le champ proche et le retard sont corrects.`),
    ],
    6: [
      p(`**Méthode.** Les équations de Maxwell à symétrie de révolution ($E_r$, $E_z$, $H_φ$) sur une grille de 110 × 181 mailles de 1 mm, bordée d’une PML à champs séparés de 14 mailles ($H_φ = H_r + H_z$ ; $E_z$ amorti par $σ_r$, $E_r$ par $σ_z$). Le dipôle ponctuel est un courant $J_z = p'/(π (d/2)² d)$ injecté dans la maille de l’axe ; $n_z$ impair pour le placer exactement au milieu.`),
      p(`**Le piège de la source.** La puissance fournie par la source, $−p'·E_z$ dans la maille d’injection, donne **−583 W : −14 % de la théorie**, avec le mauvais signe. La partie réactive singulière du champ dans cette maille n’est pas moyennée à zéro par la discrétisation. La mesure fiable est celle du **flux de Poynting** (précis à 0,2 %), qui ne dépend pas de ce que fait la source dans sa maille.`),
      p(`**Dispersion de la grille.** Quand $λ$ approche 14 mailles, la puissance mesurée tombe à 0,982 de la théorie : la grille ralentit les ondes courtes (chapitre 6) et le dipôle numérique rayonne un peu moins. Au-dessus de 17 mailles par longueur d’onde l’écart reste sous 0,8 %.`),
      p(`**Limites.** Dipôle électrique seul, vide, symétrie de révolution (pas de dipôle transverse), pas d’antenne réelle (longueur finie, courant non uniforme), pas de dipôle magnétique ni de quadrupôle. La diffusion de Rayleigh du ciel est mentionnée mais non simulée.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 5 --sim 25}} : le dipôle rayonnant.`),
      ul([
        "Réglez la **longueur d’onde** et le **moment dipolaire** : la puissance mesurée (par période) est comparée à la théorie, avec leur rapport.",
        "Cliquez sur **Balayage de fréquence (loi en ω⁴)** : le logiciel calcule cinq fréquences et affiche la pente de la droite en échelles logarithmiques.",
        "Décochez la **PML** : avec des murs conducteurs l’énergie revient et la mesure est fausse.",
      ]),
    ]),
    fig("shot_s25.png", "La simulation 25 au niveau 5 : le champ du dipôle en relief, le diagramme mesuré contre sin²θ, la puissance mesurée.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Où l’antenne ne rayonne pas",
      statement: [p(`Une antenne verticale (un fil vertical qui oscille) est placée sur un toit. Un récepteur est-il mieux placé sur un côté de l’antenne ou juste au-dessus d’elle ? Pourquoi ?`)],
      solution: [p(`Le récepteur doit être **sur un côté** : le rayonnement d’un dipôle est maximal perpendiculairement à son axe et **nul le long de l’axe**. Juste au-dessus de l’antenne verticale on ne reçoit pratiquement rien.`)],
    },
    {
      level: 2,
      title: "Doubler la fréquence",
      statement: [p(`On double la fréquence d’oscillation d’un dipôle sans changer son moment. Par combien la puissance rayonnée est-elle multipliée ? Et si on la multiplie par 10 ?`)],
      solution: [
        p(`Doublée : $2⁴$ = **16** fois plus de puissance.`),
        p(`Multipliée par 10 : $10⁴$ = **10 000** fois plus.`),
      ],
    },
    {
      level: 3,
      title: "Puissance d’un dipôle",
      statement: [p(`Un dipôle de moment $p_0 = 10^{-12}$ C·m oscille avec une longueur d’onde de 2,4 cm. Calculez $ω$, la fréquence et la puissance $P = p_0² ω⁴ / (12π ε_0 c³)$.`)],
      solution: [
        p(`$ω = 2π c / λ$ = **$7,849 × 10^{10}$ rad/s**, soit $f$ = **12,49 GHz**.`),
        p(`$P$ = **4219 W** (identique au résultat du logiciel : 4,2269 kW mesurés).`),
      ],
    },
    {
      level: 4,
      title: "Le champ à un mètre",
      statement: [p(`Pour le même dipôle, calculez le champ perpendiculaire à l’axe à 1 m ($E = p_0 ω² / (4π ε_0 c² r)$), la puissance par m² ($S = ½ ε_0 c E²$) puis la puissance à travers une sphère de 1 m ($S × 8π/3 × r²$).`)],
      solution: [
        p(`$E$ = **616 V/m** ; $S$ = **504 W/m²**.`),
        p(`Sphère : $S × 8π/3 × (1 m)²$ = **4219 W**, la même puissance : l’énergie rayonnée traverse n’importe quelle sphère.`),
      ],
    },
    {
      level: 5,
      title: "Le ciel bleu",
      statement: [p(`La puissance diffusée par une molécule varie en $ω⁴$, donc en $1/λ⁴$. Calculez le rapport de la lumière diffusée à 450 nm (bleu) et à 650 nm (rouge). Que se passe-t-il pour le soleil au couchant ?`)],
      solution: [
        p(`$(650/450)^4$ = **4,35** : le bleu est diffusé 4,35 fois plus que le rouge.`),
        p(`Au couchant la lumière traverse une grande épaisseur d’air : le bleu est diffusé hors de la ligne de visée, il reste le rouge et l’orange.`),
      ],
    },
    {
      level: 6,
      title: "Résistance de rayonnement",
      statement: [p(`Un dipôle court de longueur $l = λ/20$ (1,2 mm à 12,5 GHz) porte un courant $I_0$ tel que $p_0 = I_0 l / ω$ = $10^{-12}$ C·m. Calculez $I_0$ et la résistance de rayonnement $R = 2P / I_0²$. Comparez avec $80 π² (l/λ)²$.`)],
      solution: [
        p(`$I_0 = ω p_0 / l = 7,849 × 10^{10} × 10^{-12} / 1,2 × 10^{-3}$ = **65,4 A**.`),
        p(`$R = 2 × 4219 / 65,4²$ = **1,973 Ω** ; $80π²(1/20)²$ = **1,974 Ω** : accord.`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Une charge qui oscille **rayonne** : puissance moyenne $P = p_0² ω⁴ / (12π ε_0 c³)$, en **ω⁴** (16 fois plus en doublant la fréquence ; ciel bleu).",
      "Intensité en **$sin²θ$** : maximale perpendiculairement à l’axe, **nulle sur l’axe**.",
      "Le champ lointain décroît en $1/r$ ; le champ proche (termes en $1/r²$ et $1/r³$) n’emporte pas d’énergie en moyenne.",
      "Mesures du logiciel : puissance à 1,0019 de la théorie, pente 3,9952, diagramme à 0,009 près, champ à 2 λ à 0,2 %.",
      "Le travail de la source dans la maille singulière est faux de 14 % : on mesure la puissance par le **flux de Poynting**.",
    ]),
  ]),
};
