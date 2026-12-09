const D = require("docx");
const B = require("../lib/blocks");

// Glossaire (ordre alphabétique)
const glossary = [
  ["Amplitude", "Hauteur maximale d’une oscillation autour de sa valeur moyenne (hauteur d’une crête)."],
  ["Anisotropie (de la grille)", "Dépendance de la vitesse d’une onde calculée selon sa direction : sur une grille carrée, la diagonale n’est pas équivalente à l’axe (chapitre 3)."],
  ["Axisymétrique", "Qui ne dépend que de la position le long d’un axe et de la distance à cet axe (symétrie de révolution) : un tuyau cylindrique calculé en deux coordonnées $(z, r)$ pour un vrai problème 3D."],
  ["Bride", "Mur plan dans lequel débouche un tuyau ; elle augmente la correction d’extrémité ($0,8216 a$ au lieu de $0,6127 a$)."],
  ["Cône de Mach", "Enveloppe des ondes émises par une source plus rapide que ses ondes ; demi-angle $α$ tel que $sin α = c / v$."],
  ["Correction d’extrémité", "Longueur $δ$ dont un bout ouvert « rallonge » un tuyau : le nœud de pression est à $δ$ au-delà de l’extrémité."],
  ["Courant (nombre de)", "Rapport $C = c dt/dx$ entre la distance parcourue par l’onde en un pas et la taille d’une case. Il doit rester inférieur à 1 (1D) ou à $1/sqrt{2}$ (2D)."],
  ["CFL (condition)", "Condition de Courant, Friedrichs et Lewy : le domaine de dépendance numérique doit contenir le domaine de dépendance physique."],
  ["Détection synchrone", "Mesure de l’amplitude d’un signal à une fréquence donnée en multipliant par $e^{−iω t}$ et en moyennant (fenêtre de Hann) ; sert à mesurer l’intensité."],
  ["Diffraction", "Étalement d’une onde qui traverse une ouverture ; la première annulation est à $sin θ = λ / b$ pour une fente de largeur $b$."],
  ["Dispersion", "Dépendance de la vitesse d’une onde de sa longueur d’onde : les ondes courtes vont moins vite sur la grille, et dans une chaîne de masses."],
  ["Doppler (effet)", "Changement de la fréquence reçue quand la source se déplace : $f_0/(1 − v/c)$ devant, $f_0/(1 + v/c)$ derrière."],
  ["Éponge", "Couche d’amortissement progressif qui absorbe les ondes courtes en bordure de grille ; elle réfléchit les grandes longueurs d’onde."],
  ["Évanescente (onde)", "Onde qui décroît exponentiellement avec la distance sans se propager : au-delà de l’angle limite, dans le second milieu."],
  ["FFT (transformée de Fourier rapide)", "Algorithme qui décompose un signal en fréquences en $n log n$ opérations ; sert à lire les notes d’une corde ou d’un tuyau."],
  ["Fondamental, harmonique", "Note la plus grave d’une corde ou d’un tuyau, et ses multiples entiers (harmoniques)."],
  ["Franges", "Alternance de zones d’intensité forte et faible produite par interférence ; leur espacement est l’interfrange $i = λ D / a$."],
  ["Fraunhofer (champ lointain)", "Approximation où l’intensité diffractée est le carré de la transformée de Fourier de l’ouverture ; valable pour un petit nombre de Fresnel."],
  ["Fresnel (nombre de)", "$F = b² / (λ D)$ pour une ouverture de taille $b$ vue à la distance $D$ ; $F ≪ 1$ champ lointain, $F ≳ 1$ champ proche."],
  ["Hankel (fonction de)", "$H_0^{(1)} = J_0 + i Y_0$ : forme exacte d’une onde circulaire émise par une source ponctuelle ; tend vers $sqrt{2/(π k r)}$ loin de la source."],
  ["Interférence", "Somme de deux ondes : constructive si elles sont en phase, destructive si elles sont en opposition."],
  ["Longueur d’onde", "Distance $λ$ entre deux crêtes ; $c = λ f$."],
  ["Masque (écran)", "Ensemble de cases dont toutes les faces sont fermées (coefficient nul) : un mur rigide opaque, même d’une case d’épaisseur."],
  ["Mode propre", "Façon particulière dont une corde ou un tuyau peut vibrer à une seule fréquence, avec des nœuds fixes."],
  ["Nœud, ventre", "Point immobile d’une onde stationnaire, et point de vibration maximale."],
  ["Onde plane", "Onde dont les crêtes sont des droites parallèles ; produite ici par une ligne de sources en phase."],
  ["Paquet d’ondes", "Salve d’oscillations qui avance à la vitesse de groupe ; sa direction dans une grille anisotrope n’est pas celle du vecteur d’onde."],
  ["PML (couche parfaitement adaptée)", "Frontière absorbante qui ne réfléchit aucune onde, même longue ; pas encore dans le logiciel (voir la conclusion)."],
  ["Rayleigh-Sommerfeld (intégrale de)", "Formule qui donne le champ derrière une ouverture à toute distance ; elle redonne Fraunhofer très loin."],
  ["Réflexion totale", "Toute l’onde est renvoyée : se produit au-delà de l’angle limite en passant d’un milieu lent à un milieu rapide."],
  ["Réfraction", "Changement de direction d’une onde qui change de vitesse en passant d’un milieu à un autre (Snell-Descartes)."],
  ["Saute-mouton (schéma)", "Schéma de calcul d’ordre 2 de l’équation d’onde qui utilise le présent et le passé : $u^{n+1} = 2 u^n − u^{n−1} + C² Δu^n$."],
  ["Snell-Descartes (loi de)", "$sin θ_1 / c_1 = sin θ_2 / c_2$ pour les angles mesurés par rapport à la perpendiculaire à la frontière."],
  ["Spectre", "Décomposition d’un signal en fréquences, avec l’amplitude de chacune."],
  ["Superposition (principe de)", "Deux ondes qui se croisent s’additionnent puis repartent chacune comme si l’autre n’existait pas (équations linéaires)."],
  ["Talbot (longueur de)", "Distance $2 a² / λ$ où les « images » d’un réseau se reforment ; ordre de grandeur de la zone de champ proche d’un réseau."],
  ["Vitesse de groupe", "Vitesse d’un paquet d’ondes, donc de l’énergie : $dω/dk$."],
  ["Vitesse de phase", "Vitesse d’une crête : $ω / k$."],
  ["Von Neumann (stabilité de)", "Analyse de la croissance d’un mode de Fourier à chaque pas : la racine de plus grand module de $λ + 1/λ = 2 − 4 C² S²$."],
];

const formulas = [
  ["1", "Vitesse, fréquence, longueur d’onde", "$c = λ f$", "0,773 m pour 440 Hz à 340 m/s"],
  ["1", "Nombre de Courant, pas de temps", "$C = c dt/dx$ ; $C ≤ 1$ (1D), $C ≤ 1/sqrt{2}$ (2D)", "$dt = 0,01$ s ($dx = 2$ cm, $c = 1$ m/s, $C = 0,5$)"],
  ["1", "Solution de d’Alembert", "$u = f(x − ct) + g(x + ct)$ ; bosse lâchée : $f = g = u_0/2$", "demi-bosses de hauteur 0,5"],
  ["1", "Éponge (ondes courtes)", "$σ_{max} = (p + 1) c ln(1/R) / (2 e)$", "5,84 /s ($R = 0,03$, $p = 1$, $e = 0,6$ m)"],
  ["2", "Notes d’une corde", "$f_n = n c / (2L)$ ; $c = sqrt{T/μ}$", "428,5 m/s et 73,4 N (mi aigu, 65 cm, 0,4 g/m)"],
  ["2", "Chaîne de $N$ masses", "$ω_n = 2 sqrt{k/m} sin(n π / (2(N + 1)))$", "$ω_{max} = 204$ rad/s ($N = 50$) ; $dt < 9,80$ ms (Verlet)"],
  ["2", "Pincement en $x_0$", "$b_n ∝ sin(n π x_0 / L) / n²$", "$b_2/b_1 = 0,354$ à $L/4$ ; harmonique 4 absent"],
  ["3", "Dispersion de la grille (1D)", "$sin(ω dt/2) = C sin(k dx/2)$", "vitesse de phase 0,9876 ($C = 0,5$, 10 cases par $λ$)"],
  ["3", "Vitesse de groupe (1D)", "$v_g/c = cos(x/2) / sqrt{1 − C² sin²(x/2)}$", "0,9039 ($x = 1$, $C = 0,5$)"],
  ["3", "Facteur de croissance d’une instabilité", "$|b| + sqrt{b² − 1}$, $b = 1 − 2 C² S²$", "3,472 par pas ($C = 1,2$, 1D)"],
  ["4", "Vitesse des vagues longues", "$c = sqrt{g h}$", "3,13 m/s ($h = 1$ m)"],
  ["4", "Loi de Snell-Descartes", "$sin θ_1 / c_1 = sin θ_2 / c_2$", "17,46° ($θ_1 = 30°$, $c_2/c_1 = 0,6$)"],
  ["4", "Coefficient de réflexion", "$R = (c_1 cos θ_1 − c_2 cos θ_2) / (c_1 cos θ_1 + c_2 cos θ_2)$", "$R² = 4,17$ % (30°, 0,6)"],
  ["4", "Angle limite", "$sin θ_c = c_{lent}/c_{rapide}$", "36,87° pour 0,6"],
  ["5", "Interfrange", "$i = λ D / a$", "6,5 mm (650 nm, 0,2 mm, 2 m) ; 3 m ($λ = 1$, $a = 4$, $D = 12$)"],
  ["5", "Diffraction par une fente", "$sin θ = λ / b$ (premier minimum)", "30° pour $b = 2λ$"],
  ["5", "Intensité de $N$ fentes", "$sinc²(π b s / λ) [sin(Nφ)/(N sin φ)]²$, $φ = π a s / λ$", "pics de largeur $λ/(N a) = 0,05$ ($N = 5$, $a = 4λ$)"],
  ["5", "Nombre de Fresnel, Talbot", "$F = b²/(λ D)$ ; $2a²/λ$", "27 (réseau de 5 fentes à 12 m) ; 32 m"],
  ["6", "Notes d’un tuyau", "ouvert $n c/(2L)$ ; bouché $(2n − 1) c/(4L)$", "343 Hz et 171,5 Hz ($L = 0,5$ m, $c = 343$ m/s)"],
  ["6", "Correction d’extrémité", "$δ = 0,612701 a$ (sans bride, $k a → 0$) ; $0,8216 a$ (bride)", "269,3 Hz au lieu de 285,8 Hz ($L = 0,3$ m, $a = 3$ cm)"],
  ["6", "Doppler", "devant $f_0/(1 − v/c)$ ; derrière $f_0/(1 + v/c)$", "743 Hz et 661 Hz (700 Hz, 20 m/s)"],
  ["6", "Cône de Mach", "$sin α = c / v$", "50,3° pour $v = 1,3 c$"],
  ["6", "Doppler sur la grille", "$ω' = ω_0 ± v k(ω')$, $sin(ω' dt/2) = C sin(k dx/2)$", "2,5724 Hz au lieu de 2,5000 ($v = 0,6 c$, 20 cases par $λ$)"],
];

function sections({ chapters, heading, makeRenderer, T }) {
  const out = [];
  const R = (n) => makeRenderer({ fig: { chapter: n, n: 0 } });

  // ---------------------------------------------------------------- conclusion
  {
    const r = R("C");
    const kids = [heading(1, "Conclusion · dix idées à retenir")];
    kids.push(...r.render(B.lead("Six chapitres, six simulations et la même méthode que pour la mécanique : dériver, résoudre exactement, discrétiser, programmer, valider, expliquer. Voici ce qui reste quand on a tout lu.")));
    kids.push(
      ...r.render(
        B.ol([
          "**Une onde est une forme qui avance**, pas de la matière qui voyage ; vitesse, fréquence et longueur d’onde sont liées par $c = λ f$ (chapitre 1).",
          "**Une grille de calcul est un milieu** : elle ralentit les ondes courtes (dispersion), dépend de la direction (anisotropie) et impose $C ≤ 1$ ou $1/sqrt{2}$ (chapitre 3).",
          "**Un schéma exact n’apprend rien** : à $C = 1$ en 1D, un test qui passe ne dit rien du schéma ; on mesure l’ordre à $C < 1$ (chapitre 1).",
          "**Les notes d’une corde sont des entiers** ; le point de pincement supprime les harmoniques dont il est un nœud (chapitre 2).",
          "**Une chaîne de masses n’est pas une corde** : sa dispersion physique est réelle, à ne pas confondre avec celle de la grille (chapitres 2 et 3).",
          "**Réfraction, réflexion** : la loi de Snell-Descartes plie l’onde, Fresnel dit combien rebondit ; un faisceau suit la vitesse de **groupe**, donc la loi de la grille (chapitre 4).",
          "**Interférence et diffraction se multiplient** : le motif de deux fentes est le produit de la tache d’une fente par les franges ; Fraunhofer est la FFT de l’ouverture, valable seulement en champ lointain (chapitre 5).",
          "**Comparer à deux théories, celle du continu et celle de la grille** : l’écart entre les deux est ce que la grille ajoute, et la mesure doit tomber sur la seconde (chapitres 4, 5 et 6).",
          "**Les bords comptent** : une éponge absorbe mal les ondes longues, et elle fausse le fondamental d’un tuyau ou la fréquence derrière une source ; une vraie frontière sans réflexion (PML) reste à construire (chapitres 1 et 6).",
          "**Vérifier les références, mesurer avant d’affirmer** : la valeur de 1948 de la correction d’extrémité était trop grande de 0,1 % ; un décalage de 8 % des franges n’était pas dû à l’écran mais à la grille (chapitres 5 et 6).",
        ])
      )
    );
    kids.push(
      ...r.render(
        B.box("plus", "Et ensuite ?", [
          B.p("Le domaine **Ondes** est terminé. Il a posé de nouvelles briques : la FFT, l’équation d’onde sur CPU et GPU, les bords absorbants, les sources et écrans, la mesure d’une fréquence, d’un angle ou d’une intensité. **Ce qui manque** : une frontière parfaitement absorbante (PML) pour que les ondes longues sortent sans réflexion, la propagation dans un milieu qui bouge (vent), les pertes dans les parois d’un tuyau, et des ondes qui ne sont pas des scalaires (la lumière, avec ses deux polarisations, est un autre domaine : l’électrodynamique, où les équations de Maxwell prolongent exactement ce cours)."),
        ])
      )
    );
    out.push({ header: "Conclusion", children: kids });
  }

  // ---------------------------------------------------------------- annexe A : corrigés
  {
    const r = R("A");
    const kids = [heading(1, "Annexe A · Corrigés des exercices")];
    kids.push(...r.render({ k: "p", x: "Chaque corrigé donne le raisonnement et le résultat. Les valeurs numériques ont été calculées par programme (le script {{exos_check_ondes.py}} du dépôt les recalcule) et, quand c’est possible, recoupées avec des mesures du logiciel.", opt: { italic: true, color: T.colors.grey } }));
    for (const ch of chapters) {
      kids.push(heading(2, `Chapitre ${ch.num} · ${ch.title}`, { color: T.colors.navy }));
      ch.exercises.forEach((ex, i) => {
        const lv = T.levels[ex.level - 1];
        kids.push(
          new D.Paragraph({
            keepNext: true,
            spacing: { before: 200, after: 60 },
            children: [
              new D.TextRun({ text: `Exercice ${ch.num}.${i + 1}`, bold: true, color: T.colors.navy, size: 22 }),
              new D.TextRun({ text: `   N${ex.level} · ${lv.name}`, bold: true, color: lv.color, size: 18 }),
              ...(ex.title ? [new D.TextRun({ text: `   ${ex.title}`, italics: true, color: T.colors.grey, size: 20 })] : []),
            ],
          })
        );
        for (const b of ex.solution) kids.push(...r.render(b));
      });
    }
    out.push({ header: "Annexe A", children: kids });
  }

  // ---------------------------------------------------------------- annexe B : glossaire
  {
    const r = R("B");
    const kids = [heading(1, "Annexe B · Glossaire")];
    kids.push(...r.render(B.tbl(["Terme", "Définition"], glossary, [2700, 6598], { boldFirst: true, size: 19 })));
    out.push({ header: "Annexe B", children: kids });
  }

  // ---------------------------------------------------------------- annexe C : formulaire
  {
    const r = R("C");
    const kids = [heading(1, "Annexe C · Formulaire et valeurs de référence")];
    kids.push(...r.render({ k: "p", x: "Les formules principales de chaque chapitre, avec une valeur de référence vérifiable dans le logiciel ou par un calcul à la main.", opt: { italic: true, color: T.colors.grey } }));
    kids.push(...r.render(B.tbl(["Chap.", "Grandeur", "Formule", "Valeur de référence"], formulas, [760, 2000, 3340, 3198], { align: ["c", "l", "l", "l"], size: 18 })));
    kids.push(heading(2, "Constantes utilisées", { color: T.colors.navy }));
    kids.push(
      ...r.render(
        B.tbl(
          ["Constante", "Valeur"],
          [
            ["Vitesse du son dans l’air (20 °C)", "343 m/s (340 m/s dans les exercices à la main)"],
            ["Pesanteur $g$", "9,81 m/s² (vagues longues : $c = sqrt{g h}$)"],
            ["Correction d’extrémité d’un tuyau mince sans bride, $k a → 0$", "0,612701 $a$ (Aarts 2026 ; 0,6133 $a$ publié en 1948)"],
            ["Correction d’extrémité avec bride infinie, $k a → 0$", "0,8216 $a$ (Norris et Sheng 1989) ; piston uniforme de Rayleigh : $8/(3π) = 0,849 a$"],
            ["Premier zéro de $J_1$ (mode radial d’un cylindre, coupure d’un tuyau)", "$x_1 = j_{1,1} = 3,831706$"],
            ["Précision d’un float / d’un double", "6 × 10⁻⁸ (2⁻²⁴) / 1,1 × 10⁻¹⁶ (2⁻⁵³)"],
          ],
          [4400, 4898],
          { boldFirst: true, size: 19 }
        )
      )
    );
    out.push({ header: "Annexe C", children: kids });
  }

  // ---------------------------------------------------------------- annexe D : le logiciel
  {
    const r = R("D");
    const kids = [heading(1, "Annexe D · Utiliser le logiciel")];
    kids.push(...r.render(B.p("PhysicsLab 3D est un programme en ligne de commande qui ouvre une fenêtre. Voici les options utiles :")));
    kids.push(
      ...r.render(
        B.tbl(
          ["Option", "Effet"],
          [
            ["{{--level 1..6}}", "Choisit le niveau pédagogique au démarrage (1 vulgarisation, 2 intéressé, 3 collège, 4 lycée, 5 étudiant, 6 doctorant). Il se change aussi dans le menu."],
            ["{{--sim 1..17}}", "Choisit la simulation au démarrage. Les simulations 12 à 17 sont celles de ce cours (tableau ci-dessous) ; 1 à 11 sont celles du cours de mécanique."],
            ["{{--smoke-test}}", "Ouvre une fenêtre cachée, dessine quelques images et quitte : vérifie que tout démarre."],
            ["{{--gpu-test}}", "Compare le calcul de la carte graphique au processeur (précision, temps) pour l’équation d’onde 2D, l’écran à fentes et les sources mobiles ; code de sortie 0 si tout passe."],
          ],
          [2400, 6898],
          { size: 19 }
        )
      )
    );
    kids.push(...r.render(B.p("Navigation dans la scène 3D : clic gauche pour tourner, clic droit ou milieu pour déplacer, molette pour zoomer.", { before: 120 })));
    kids.push(heading(2, "Les six simulations du domaine Ondes", { color: T.colors.navy }));
    kids.push(
      ...r.render(
        B.tbl(
          ["--sim", "Module", "Contenu", "Chapitre"],
          [
            ["12", "O0", "Une impulsion sur une grille : corde ou surface, bords fixe, libre ou éponge, d’Alembert", "1"],
            ["13", "O1", "Corde vibrante : chaîne de masses, modes, harmoniques absents, spectre", "2"],
            ["14", "O2", "Dispersion numérique et condition CFL : vitesses de phase et de groupe, anisotropie, instabilité", "3"],
            ["15", "O3", "Cuve à ondes : milieu à vitesse variable, Snell, Fresnel, CPU, GPU ou les deux", "4"],
            ["16", "O4", "Fentes de Young et diffraction : de 1 à 5 fentes, Fraunhofer, Rayleigh-Sommerfeld", "5"],
            ["17", "O5", "Acoustique : tuyau d’orgue (correction d’extrémité) et effet Doppler (cône de Mach)", "6"],
          ],
          [900, 1000, 6200, 1198],
          { align: ["c", "c", "l", "c"], size: 19 }
        )
      )
    );
    kids.push(heading(2, "Le sélecteur de niveau", { color: T.colors.navy }));
    kids.push(
      ...r.render(
        B.p("Le menu **Niveau**, en haut de la fenêtre, change à la fois le texte de la fenêtre **Explication**, les curseurs offerts dans **Simulation**, les colonnes du tableau d’**Invariants** et les courbes de **Graphes**. Les niveaux de ce cours correspondent un à un à ceux du logiciel.")
      )
    );
    kids.push(
      ...r.render(
        B.box("logiciel", "Compiler le logiciel", [
          B.p("Il faut un compilateur C++17, CMake 3.20 ou plus, et un pilote graphique OpenGL 4.5 :"),
          B.p("{{git clone --recurse-submodules <dépôt PhysicsLab 3D>}}", { size: 20 }),
          B.p("{{cmake -S . -B build}}  puis  {{cmake --build build}}", { size: 20 }),
          B.p("{{ctest --test-dir build --output-on-failure}}  vérifie les tests automatiques (domaine Ondes : 41 fonctions de test, une vingtaine de secondes).", { size: 20 }),
        ])
      )
    );
    out.push({ header: "Annexe D", children: kids });
  }

  // ---------------------------------------------------------------- annexe E : références
  {
    const r = R("E");
    const kids = [heading(1, "Annexe E · Pour aller plus loin")];
    kids.push(...r.render(B.p("Quelques ouvrages et articles qui ont servi de base ou qui prolongent le cours.", { italic: true, color: T.colors.grey })));
    kids.push(
      ...r.render(
        B.ul([
          "R. M. Aarts, « Sound radiation from an unflanged circular pipe: full-range approximations, benchmarks and comparison with other radiators », arXiv:2612.01816 (2026) : valeur exacte 0,612701 de la correction d’extrémité, approximation sur toute la plage de $ka$ (référence du chapitre 6).",
          "H. Levine et J. Schwinger, « On the radiation of sound from an unflanged circular pipe », //Physical Review// 73 (1948), 383-406 (solution exacte, méthode de Wiener-Hopf).",
          "A. N. Norris et I. C. Sheng, « Acoustic radiation from a circular pipe with an infinite flange », //Journal of Sound and Vibration// 135 (1989), 85-93 (correction 0,8216 $a$).",
          "Lord Rayleigh, //The Theory of Sound//, volume II (1896) (tuyaux, correction d’extrémité, diffraction).",
          "J. Le Rond d’Alembert, « Recherches sur la courbe que forme une corde tendue mise en vibration », //Histoire de l’Académie royale des sciences et belles-lettres de Berlin// 3 (1747) (équation d’onde, solution générale).",
          "T. Young, « Experiments and calculations relative to physical optics », //Philosophical Transactions of the Royal Society// 94 (1804), 1-16 (interférences de la lumière).",
          "R. Courant, K. Friedrichs et H. Lewy, « Über die partiellen Differenzengleichungen der mathematischen Physik », //Mathematische Annalen// 100 (1928), 32-74 (condition CFL).",
          "J. W. Cooley et J. W. Tukey, « An algorithm for the machine calculation of complex Fourier series », //Mathematics of Computation// 19 (1965), 297-301 (FFT).",
          "L. N. Trefethen, « Group velocity in finite difference schemes », //SIAM Review// 24 (1982), 113-136 (vitesse de groupe d’un schéma, dispersion numérique).",
          "J. C. Strikwerda, //Finite Difference Schemes and Partial Differential Equations//, SIAM (stabilité de von Neumann, ordre et dispersion).",
          "J.-P. Berenger, « A perfectly matched layer for the absorption of electromagnetic waves », //Journal of Computational Physics// 114 (1994), 185-200 (couches PML).",
          "L. E. Kinsler, A. R. Frey, A. B. Coppens et J. V. Sanders, //Fundamentals of Acoustics//, Wiley ; S. W. Rienstra et A. Hirschberg, //An Introduction to Acoustics//, Eindhoven University of Technology ; M. Born et E. Wolf, //Principles of Optics//, Cambridge ; J. W. Goodman, //Introduction to Fourier Optics//, Roberts (acoustique et optique ondulatoire).",
          "Documentation du dépôt PhysicsLab 3D : {{docs/PASSATION.md}} (état et pièges) et {{docs/devlog/Ondes.md}} (journal de développement du domaine, avec toutes les mesures).",
        ])
      )
    );
    out.push({ header: "Annexe E", children: kids });
  }
  return out;
}

module.exports = { sections };
