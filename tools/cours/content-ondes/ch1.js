const B = require("../lib/blocks");
const { p, eq, ul, ol, box, fig, tbl, sp } = B;

module.exports = {
  num: 1,
  title: "Une onde sur une grille",
  lead: "Une onde est une perturbation qui voyage sans que la matière voyage. Pour la calculer, l’ordinateur découpe l’espace en petites cases qui se parlent de proche en proche. Ce chapitre pose cette idée, et celle d’un schéma qui ne se trompe presque jamais d’énergie.",
  enBref: box("enbref", "En bref", [
    ul([
      "**Ce que vous allez comprendre :** ce qu’est une onde, comment un ordinateur la fait avancer case par case, pourquoi un mur renverse une onde alors qu’un bout libre ne la renverse pas, et pourquoi une plage douce (une éponge) l’avale.",
      "**Le cas d’étude :** une bosse sur une corde ou à la surface de l’eau, dont la solution exacte est connue (d’Alembert).",
      "**Dans le logiciel :** module O0, simulation 12 ({{--sim 12}}).",
    ]),
  ]),
  levels: {
    1: [
      p(`Faites une « ola » dans un stade. Personne ne court autour des gradins : chaque spectateur se lève puis se rassoit, un petit peu après son voisin. Pourtant quelque chose fait le tour du stade, et cette chose a une forme (une grande bosse humaine) et une vitesse. **Cela, c’est une onde : une forme qui avance, alors que ce qui la porte reste sur place.**`),
      p(`Secouez maintenant l’extrémité d’une corde attachée à un mur : une bosse part vers le mur. À la surface d’un bassin, une goutte fait des rides qui s’éloignent, alors que l’eau ne s’en va pas avec elles (un bouchon posé sur l’eau monte et descend, il n’avance pas). Le son, la lumière, les secousses d’un séisme : ce sont aussi des ondes.`),
      p(`Pour calculer une onde, l’ordinateur fait comme le stade : il découpe l’espace en **cases**, comme des spectateurs alignés. À chaque instant, chaque case regarde ses deux voisines et se demande : « suis-je plus haute ou plus basse qu’elles ? Si je suis plus basse, on me tire vers le haut, et inversement. » Puis tout le monde bouge un tout petit peu, et l’on recommence. De ce jeu de voisinage naît l’onde.`),
      p(`Que se passe-t-il au bout du bassin ? Si l’extrémité est **un mur fixe**, l’onde rebondit en se retournant (une bosse revient en creux). Si l’extrémité est **libre** (un anneau qui coulisse sur un poteau), elle rebondit sans se retourner. Et si le bord est **une plage en pente douce**, la vague s’éteint doucement, sans rebond : le logiciel fabrique cette plage avec ce qu’il appelle une **éponge**.`),
    ],
    2: [
      p(`Une onde est décrite par trois nombres liés entre eux : sa **vitesse** $c$ (à quelle vitesse la forme avance), sa **fréquence** $f$ (combien de crêtes passent devant vous chaque seconde, en hertz) et sa **longueur d’onde** $λ$ (la distance entre deux crêtes). Ils sont reliés par une relation toute simple : **la vitesse est la longueur d’onde multipliée par la fréquence**. Pour le son, $c$ vaut environ 340 m/s ; la note « la » à 440 Hz a donc une longueur d’onde d’environ 77 cm.`),
      p(`Deux propriétés surprenantes. D’abord le **principe de superposition** : deux ondes qui se croisent s’additionnent puis continuent chacune leur chemin comme si de rien n’était. C’est pourquoi on entend deux personnes parler en même temps. Ensuite, une onde qui se propage **sans déformation** (dans le cas idéal) se contente de translater sa forme.`),
      p(`Sur la grille, on remplace la forme continue par des valeurs sur des cases, et le temps par des **pas**. La règle de mise à jour a une particularité : la case regarde non seulement l’instant présent mais aussi l’**instant précédent** (comme une balle dont on connaît la position actuelle et l’ancienne, et d’où l’on déduit la vitesse). Ce schéma s’appelle **saute-mouton** : présent et passé se « sautent » par-dessus l’un l’autre. Il est simple et conserve très bien l’énergie.`),
      p(`Une règle de bon sens limite le pas de temps : **l’information ne doit pas traverser plus d’une case par pas**. Si l’onde réelle va plus vite que la grille ne peut la suivre, le calcul explose. On exprime cette règle par le **nombre de Courant** $C = c dt / dx$ (la vitesse multipliée par le pas de temps, divisée par la taille d’une case), qui doit rester inférieur à 1 pour une corde et à environ 0,7 pour une surface.`),
      fig("fig_dalembert.png", "Une bosse lâchée sur une corde à deux bouts fixes (calcul du logiciel). Elle se coupe en deux bosses qui partent chacune de leur côté ; au contact du mur, chaque bosse revient inversée. L’aire des bosses n’a pas changé : l’énergie est conservée.", 0.8),
      p(`Enfin la **transformée de Fourier** (FFT), un outil qui revient dans tout le cours : elle décompose un signal en « notes pures » et dit combien de chaque note il contient. C’est ainsi que l’on lira plus tard les notes d’une corde de guitare ou d’un tuyau d’orgue.`),
    ],
    3: [
      p(`**La relation de base :** $c = λ × f$. Un haut-parleur émet 440 Hz dans l’air où le son va à 340 m/s ; sa longueur d’onde est $λ = 340 / 440 = 0,77$ m. À 1 Hz sur un bassin où les vagues vont à 1 m/s, on a $λ = 1$ m.`),
      p(`**Le pas de temps.** Imaginons une surface découpée en cases de $dx = 2$ cm, des vagues de vitesse $c = 1$ m/s et un nombre de Courant $C = 0,5$. Le pas de temps vaut $dt = C × dx / c = 0,5 × 0,02 / 1 = 0,01$ s : il faut 100 pas pour simuler 1 s. Pour qu’une onde traverse 4 m, elle avance de $C × dx = 1$ cm par pas : il faut 400 pas.`),
      p(`**La règle du saute-mouton, en mots.** Pour chaque case :`),
      p(`nouvelle valeur = 2 × valeur actuelle − valeur d’il y a un pas + $C²$ × (voisine de gauche + voisine de droite − 2 × valeur actuelle)`, { align: "center", color: "1F3A5F", bold: true }),
      p(`Le dernier terme mesure « de combien la case est plus basse ou plus haute que la moyenne de ses voisines » : c’est lui qui tire la case vers ses voisines et fait naître l’onde. Prenons une case à 1,0, ses voisines à 0 et 0, la valeur d’il y a un pas aussi à 1,0 et $C = 0,5$ : la nouvelle valeur est $2 × 1 − 1 + 0,25 × (0 + 0 − 2) = 0,5$. La bosse commence à s’étaler.`),
      box("exemple", "Exemple : un aller-retour sur la corde", [
        p(`Une corde de longueur 3 m où les ondes vont à 2 m/s. Une bosse lâchée à 1 m du bord gauche se coupe en deux. La moitié qui part vers la droite atteint le mur à 3 m au bout de $(3 − 1)/2 = 1$ s, revient inversée, et repasse à son point de départ à $t = 2$ s. Sa hauteur est la **moitié** de la bosse initiale : l’autre moitié est partie de l’autre côté.`),
      ]),
    ],
    4: [
      p(`L’équation de l’onde sur une corde (déplacement $u(x, t)$, vitesse $c$) est :`),
      eq(`frac{∂²u}{∂t²} = c² frac{∂²u}{∂x²}`),
      p(`Sa solution générale, trouvée par d’Alembert en 1747, est la somme de deux formes quelconques qui se propagent en sens opposés :`),
      eq(`u(x, t) = f(x − c t) + g(x + c t)`),
      p(`Une bosse $u_0(x)$ lâchée sans vitesse initiale donne $f = g = u_0 / 2$ : deux demi-bosses qui partent à gauche et à droite. C’est ce que montre la figure du niveau 2. Au contact d’un mur fixe ($u = 0$), la solution se construit par la **méthode des images** : tout se passe comme si une onde image, de signe opposé, arrivait de l’autre côté du mur ; pour un bout libre ($∂u/∂x = 0$) l’onde image a le même signe.`),
      p(`**Le schéma.** On remplace les dérivées par des différences finies centrées, avec $x_i = i dx$ et $t^n = n dt$ :`),
      eq(`u_{i}^{n+1} = 2 u_{i}^{n} − u_{i}^{n−1} + C² paren{u_{i+1}^{n} − 2 u_{i}^{n} + u_{i−1}^{n}}`),
      p(`En 2D il suffit d’ajouter la différence dans la seconde direction. Les trois sortes de bords du logiciel : **fixe** ($u = 0$ sur le bord), **libre** (point fantôme symétrique, $∂u/∂n = 0$), **éponge** (voir le niveau 6).`),
      p(`**Stabilité.** Le calcul est stable si $C ≤ 1$ en 1D et $C ≤ 1/sqrt{2} ≈ 0,707$ en 2D (le nombre de Courant se compare à la plus grande diagonale de la case). Au-delà, le plus petit bruit est amplifié à chaque pas. À $C = 1$ en 1D le schéma est **exact** : l’onde avance d’une case par pas, sans erreur d’aucune sorte.`),
      box("attention", "Attention : à C = 1, rien à mesurer", [
        p(`Pour juger la précision du schéma il faut donc prendre $C < 1$ : à $C = 1$ l’erreur est nulle (1,6 × 10⁻¹⁵ dans le logiciel), un test qui passerait sans rien dire du schéma. Le logiciel mesure à $C = 0,5$.`),
      ]),
    ],
    5: [
      p(`**D’où vient le schéma.** Le développement de Taylor donne $u(t + dt) + u(t − dt) = 2 u + dt² u_{tt} + O(dt⁴)$, et de même en espace $u(x + dx) + u(x − dx) − 2 u = dx² u_{xx} + O(dx⁴)$. En injectant $u_{tt} = c² u_{xx}$ on retrouve exactement le saute-mouton, avec une erreur en $O(dx²)$ et $O(dt²)$ : le schéma est d’**ordre 2**. Le logiciel le vérifie sur la bosse gaussienne de d’Alembert à $C = 0,5$ : les erreurs successives 2,875 × 10⁻², 7,001 × 10⁻³, 1,724 × 10⁻³, 4,317 × 10⁻⁴, 1,078 × 10⁻⁴ pour 100, 200, 400, 800 et 1600 cases donnent un rapport de 4 à chaque doublement.`),
      fig("fig_ordre2.png", "Erreur du schéma sur une bosse gaussienne (d’Alembert exact), à C = 0,5 et t = 0,8 s. La pente mesurée est −2,01 : diviser la case par 2 divise l’erreur par 4.", 0.62),
      p(`**Énergie discrète.** On l’écrit avec le **produit** des différences avant aux instants $n$ et $n−1$, et des poids ½ sur les bords libres :`),
      eq(`E = ½ sum w_{i} dx paren{frac{u_{i}^{n} − u_{i}^{n−1}}{dt}}² + ½ c² sum dx (D u^{n})(D u^{n−1})`),
      p(`Cette énergie est conservée **exactement** par le schéma, à l’arrondi près : dérive de 1,5 × 10⁻¹⁵ à 7 × 10⁻¹⁵ sur 5000 pas en 1D. L’énergie « naïve » $½ v² + ½ c² (D u)²$ n’est conservée qu’à l’ordre 2 : c’est la forme en produit qui est la bonne.`),
      p(`**Les modes propres de la grille sont solutions exactes du schéma.** Une onde stationnaire $sin(k x) cos(ω t)$ vérifie le schéma si $sin²(ω dt / 2) = C² sin²(k dx / 2)$ (voir le chapitre 3) : écart 4,7 × 10⁻¹⁵ mesuré. La pulsation du premier mode diffère de celle de la corde continue de $(1 − C²)(k dx)² / 24$, soit un rapport $ω/(c k) = 0,99996669$ pour le mode $n = 3$ sur 200 cases à $C = 0,8$ : la grille est très légèrement trop lente.`),
      p(`**La FFT.** Une suite de $n$ valeurs se décompose en $n$ « notes » complexes $X_k = sum_{j} x_j e^{−2 i π j k / n}$. Calculée naïvement elle coûte $n²$ opérations ; l’algorithme de Cooley et Tukey la ramène à $n log n$ pour $n$ puissance de 2. Le logiciel la valide contre la transformée naïve (écart 2,3 × 10⁻¹⁴ pour $n = 256$), vérifie que l’aller-retour redonne le signal (8 × 10⁻¹⁶) et la formule de Parseval (l’énergie du signal est celle de son spectre).`),
      p(`**Stabilité par von Neumann.** Pour un mode de nombre d’onde $k$, la récurrence en temps est $T^{n+1} = (2 − 4 C² s²) T^n − T^{n−1}$ avec $s = sin(k dx/2)$. Ses racines vérifient $λ + 1/λ = 2 − 4 C² s²$ : de module 1 si $|2 − 4 C² s²| ≤ 2$, sinon la racine de plus grand module vaut $|b| + sqrt{b² − 1}$ avec $b = 1 − 2 C² s²$. Le pire mode ($s² = 1$ en 1D, $s² = 2$ en 2D) donne les limites 1 et $1/sqrt{2}$.`),
    ],
    6: [
      p(`**L’éponge.** Devant un mur fixe, on ajoute un amortissement progressif $σ(x)$ : $u_{tt} + 2 σ u_t = c² Δu$. Pour une onde **courte** (devant l’épaisseur $e$ de la couche) qui la traverse, rebondit et ressort, avec $σ = σ_{max} s^{p}$ ($s$ = profondeur relative), l’amplitude finale est $R = exp(−2 σ_{max} e / ((p + 1) c))$ : d’où le réglage $σ_{max} = (p + 1) c ln(1/R) / (2 e)$.`),
      box("attention", "Attention : une éponge plus dure réfléchit plus", [
        p(`Cette formule **ne vaut pas** pour une bosse, dont la longueur d’onde est de l’ordre de l’épaisseur de la couche, ou plus grande : la zone devient **suramortie** (le terme $2 σ u_t$ domine), et se comporte comme un mur pour les grandes longueurs d’onde. Mesuré sur une bosse de largeur 0,1 m devant une couche de 0,6 m : avec le réglage de la formule ($R = 10⁻⁴$, profil en $s²$) la bosse revient à **2,1 × 10⁻²** de son énergie, au lieu des 10⁻⁸ attendus ; une éponge plus dure, ou un profil plus lisse ($s³$ : 1,3 × 10⁻²) font **pire**. Seule l’épaisseur aide : le résidu est divisé par 3,95 quand elle double. Le logiciel retient $R = 0,03$ et un profil linéaire, issus d’un balayage ; en 2D, avec 30 cases d’éponge, le résidu est de 3,4 × 10⁻⁴.`),
      ]),
      p(`C’est la limite actuelle du logiciel : une vraie frontière sans réflexion (couche PML, « perfectly matched layer ») reste à construire (voir la conclusion). On la retrouvera au chapitre 6, où elle fausse la note fondamentale d’un tuyau.`),
      p(`**Réflexions mesurées.** Avec la méthode des images ($C = 1$, deux allers-retours), l’écart au calcul exact est de 1,0 × 10⁻¹⁴ à 1,5 × 10⁻¹⁴ pour les trois combinaisons fixe-fixe, libre-libre et fixe-libre. **Symétrie 2D** : un calcul symétrique par échange de $x$ et de $y$ le reste à 6 × 10⁻¹⁶ après 180 pas.`),
      p(`**Stabilité mesurée.** Avec un bruit de 10⁻³ au départ, 1500 pas : en 1D $C = 0,99$ donne un maximum de 1,3 × 10⁻³, $C = 1,02$ donne $5 × 10²⁵⁵$ ; en 2D $C = 0,70$ reste calme (1,5 × 10⁻³) et $C = 0,72$ explose (1,8 × 10²⁴¹).`),
      p(`**Pièges de calcul.** Le nombre de pas se déduit toujours du temps voulu, {{lround(t / dt)}}, avec $dt = C dx / c$ (deux tests avaient 320 pas au lieu de 80). La fonction « maximum » de la bibliothèque standard ignore les NaN : un calcul qui a explosé passait pour calme ; le logiciel propage les NaN avec {{if (!(a <= m)) m = a}}.`),
    ],
  },
  logiciel: [
    box("logiciel", "", [
      p(`Lancez {{physicslab --level 3 --sim 12}} : une impulsion sur une grille, avec son relief coloré (rouge : la surface monte, bleu : elle descend).`),
      ul([
        "Choisissez une **corde (1D)** ou une **surface (2D)** puis le type de **bord** : mur fixe, bout libre ou éponge. Changez de bord et regardez ce que devient l’onde au contact.",
        "Faites varier le **nombre de Courant C** (niveau 5) : au-delà de la limite, la simulation s’arrête dès que les valeurs explosent.",
        "Au niveau 6, la courbe de comparaison montre la solution de d’Alembert superposée au calcul, et l’écart.",
      ]),
    ]),
    fig("shot_s12.png", "La simulation 12 au niveau 3 : à gauche les paramètres, au centre l’impulsion en relief, à droite les invariants (énergie), en bas les courbes.", 1.0),
  ],
  exercises: [
    {
      level: 1,
      title: "Mur ou bout libre ?",
      statement: [p(`Une bosse arrive sur une extrémité. Qu’observe-t-on au retour si l’extrémité est un mur fixe ? si c’est un bout libre ? si c’est une plage en pente douce ?`)],
      solution: [p(`Mur fixe : la bosse revient **retournée** (en creux). Bout libre : elle revient **dans le même sens** (en bosse). Plage en pente douce (éponge) : rien ne revient, l’onde s’éteint.`)],
    },
    {
      level: 2,
      title: "Vitesse, fréquence, longueur d’onde",
      statement: [p(`Le son d’un diapason de 440 Hz se propage dans l’air à 340 m/s. Quelle est sa longueur d’onde ? Si l’on joue la note une octave plus haut (880 Hz), la longueur d’onde est-elle multipliée ou divisée ? par combien ?`)],
      solution: [
        p(`$λ = c / f = 340 / 440$ = **0,773 m**.`),
        p(`Une octave plus haut, la fréquence double : la longueur d’onde est **divisée par 2** (0,386 m), puisque $c$ ne change pas.`),
      ],
    },
    {
      level: 3,
      title: "Le pas de temps d’une cuve",
      statement: [p(`On simule une surface d’eau où les vagues vont à $c = 1$ m/s, avec des cases de 2 cm et un nombre de Courant $C = 0,5$. Calculez le pas de temps, le nombre de pas par seconde simulée, et le nombre de pas nécessaires pour qu’une vague traverse 4 m.`)],
      solution: [
        p(`$dt = C dx / c = 0,5 × 0,02 / 1$ = **0,01 s**, donc **100 pas** par seconde simulée.`),
        p(`Par pas, l’onde avance de $c dt = 1$ cm : pour 4 m il faut $4 / 0,01$ = **400 pas**.`),
      ],
    },
    {
      level: 3,
      title: "Un pas de saute-mouton",
      statement: [p(`Dans une corde discrétisée avec $C = 0,5$, une case vaut 1,0 à l’instant actuel et valait 1,0 un pas plus tôt ; ses deux voisines valent 0. Calculez sa valeur au pas suivant avec la règle du cours. Que vaudrait-elle avec $C = 1$ ?`)],
      solution: [
        p(`Avec $C = 0,5$ : $2 × 1 − 1 + 0,25 × (0 + 0 − 2) = 1 − 0,5$ = **0,5**.`),
        p(`Avec $C = 1$ : $2 − 1 + 1 × (−2)$ = **−1**. La case a plongé en dessous de zéro : à $C = 1$ l’information fait exactement une case par pas et la bosse s’est déjà déplacée.`),
      ],
    },
    {
      level: 4,
      title: "Un aller-retour sur une corde",
      statement: [p(`Une corde de 3 m a deux bouts fixes, et la vitesse des ondes est de 2 m/s. On lâche une bosse centrée à 1 m du bord gauche, sans vitesse. (a) Que devient-elle ? (b) Quand la partie qui va vers la droite atteint-elle le mur ? (c) Quand repasse-t-elle par son point de départ ? (d) Quelle est la hauteur maximale d’une demi-bosse par rapport à celle de la bosse de départ ?`)],
      solution: [
        p(`(a) Selon d’Alembert avec $u_t(0) = 0$, elle se coupe en **deux demi-bosses** qui partent en sens opposés à 2 m/s.`),
        p(`(b) La partie droite doit parcourir $3 − 1 = 2$ m : $t = 2 / 2$ = **1 s**.`),
        p(`(c) Elle revient inversée après le mur : 2 m de plus pour retrouver x = 1 m, donc $t$ = **2 s**.`),
        p(`(d) Chaque demi-bosse a la **moitié** de la hauteur initiale (0,5).`),
      ],
    },
    {
      level: 5,
      title: "Lire un ordre de convergence",
      statement: [p(`Le logiciel relève, à $C = 0,5$, des erreurs de 7,001 × 10⁻³, 1,724 × 10⁻³ et 4,317 × 10⁻⁴ pour 200, 400 et 800 cases. Calculez l’ordre du schéma entre chaque doublement par $p = log_{2}(e_1/e_2)$. Que valent les erreurs à 1600 cases si l’ordre est exactement 2 ?`)],
      solution: [
        p(`$p_1 = log_{2}(7,001 / 1,724)$ = **2,022** et $p_2 = log_{2}(1,724 / 0,4317)$ = **1,998** : le schéma est d’ordre 2.`),
        p(`À 1600 cases : $4,317 × 10⁻⁴ / 4$ ≈ **1,08 × 10⁻⁴**, ce que le logiciel mesure (1,078 × 10⁻⁴).`),
      ],
    },
    {
      level: 5,
      title: "Facteur de croissance d’une instabilité",
      statement: [p(`Pour le mode le plus instable on a $b = 1 − 2 C² s²$ et un facteur de croissance par pas $|b| + sqrt{b² − 1}$. Calculez-le en 1D ($s² = 1$) pour $C = 1,02$, puis en 2D ($s² = 2$) pour $C = 0,72$. De combien est amplifié un bruit en 100 pas ?`)],
      solution: [
        p(`1D : $b = 1 − 2 × 1,0404 = −1,081$, facteur $1,081 + sqrt{1,081² − 1}$ = **1,491** par pas.`),
        p(`2D : $b = 1 − 4 × 0,5184 = −1,074$, facteur **1,464** par pas.`),
        p(`En 100 pas : $1,491^{100} ≈ 2 × 10^{17}$ (1D) ; un bruit d’arrondi de $10^{−16}$ devient de l’ordre de 20 en une centaine de pas : le calcul explose très vite.`),
      ],
    },
    {
      level: 6,
      title: "Régler une éponge",
      statement: [p(`Avec $c = 1$ m/s, un profil linéaire ($p = 1$), une épaisseur $e = 0,6$ m et une réflexion visée $R = 0,03$ pour les ondes courtes, calculez $σ_{max}$. Cette réflexion sera-t-elle atteinte pour une bosse large de 0,1 m dans un domaine de 8 m ? Quelle quantité faut-il changer pour réduire vraiment le résidu ?`)],
      solution: [
        p(`$σ_{max} = (p + 1) c ln(1/R) / (2 e) = 2 × 3,507 / 1,2$ = **5,84 /s**.`),
        p(`**Non** : la formule vaut pour les ondes courtes devant l’épaisseur ; une bosse (longueurs d’onde grandes) est réfléchie par la zone suramortie. Le logiciel mesure un résidu d’énergie de **8,9 × 10⁻³** (couche de 0,6 m) pour ce réglage.`),
        p(`Ce qui aide : **l’épaisseur**. En doublant la couche (1,2 m) le résidu tombe à 2,25 × 10⁻³ (division par 3,95), et il varie comme (largeur de la bosse / épaisseur)².`),
      ],
    },
  ],
  retenir: box("retenir", "", [
    ul([
      "Une **onde** est une forme qui avance ; la vitesse, la fréquence et la longueur d’onde sont reliées par **c = λ f**.",
      "Sur une grille, chaque case se met à jour à partir de ses voisines et de son passé (**saute-mouton**, ordre 2) ; le nombre de Courant $C = c dt/dx$ doit rester sous 1 (1D) ou 0,707 (2D).",
      "À C = 1 en 1D le schéma est exact ; pour juger sa précision on prend C < 1 (ordre 2,02 puis 2,00 mesuré).",
      "L’**énergie discrète** (avec le produit de deux instants) est conservée à l’arrondi près ; un mur fixe retourne l’onde, un bout libre non.",
      "Une **éponge** n’absorbe bien que les ondes courtes : plus dure ou plus lisse, elle réfléchit plus une bosse ; seule l’épaisseur aide.",
    ]),
  ]),
};
