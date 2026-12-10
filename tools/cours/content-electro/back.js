const D = require("docx");
const B = require("../lib/blocks");

// Glossaire (ordre alphabétique)
const glossary = [
  ["Adiabatique (invariant)", "Grandeur qui reste presque constante quand les conditions changent lentement : le moment magnétique d’une particule qui spirale dans un champ qui varie lentement (chapitre 2)."],
  ["Ampère (loi d’)", "La circulation du champ magnétique sur un contour fermé vaut $μ_0$ fois le courant qui le traverse (chapitre 5)."],
  ["Antenne", "Conducteur parcouru par un courant qui oscille ; il rayonne une onde dont la puissance varie comme $ω⁴$ pour un petit dipôle (chapitre 8)."],
  ["Biot et Savart (loi de)", "Chaque petit morceau de fil parcouru par un courant crée un champ $dB = (μ_0 I / 4π) dl × r / r³$ (chapitre 5)."],
  ["Boris (méthode de)", "Intégrateur de la force de Lorentz : demi-impulsion électrique, rotation exacte due au champ magnétique, demi-impulsion ; conserve l’énergie en champ magnétique pur (chapitre 1)."],
  ["Bouteille magnétique", "Champ plus fort aux deux bouts qu’au milieu, qui piège les particules chargées en les réfléchissant (chapitre 2)."],
  ["Champ électrique, champ magnétique", "Régions de l’espace où une charge, ou une charge en mouvement, subit une force : $F = q (E + v × B)$ (chapitre 1)."],
  ["Condensateur", "Deux plaques isolées qui stockent une charge ; entre elles le champ est quasi uniforme, $E = σ / ε_0$ (chapitres 3 et 7)."],
  ["Cône de perte", "Ensemble des directions initiales pour lesquelles une particule s’échappe d’une bouteille magnétique ; demi-angle $arcsin(1/sqrt{R})$ (chapitre 2)."],
  ["Coulomb (loi de)", "Force entre deux charges : $F = k q_1 q_2 / r²$ avec $k = 1 / (4π ε_0)$ ; attirante ou répulsive (chapitre 4)."],
  ["Courant (nombre de)", "Rapport $S = c Δt / Δx$ entre la distance parcourue par l’onde en un pas et la taille d’une case ; il doit rester inférieur à 1 (1D) ou à $1/sqrt{2}$ (2D) (chapitre 6)."],
  ["Cyclotron (pulsation)", "Vitesse angulaire d’une charge dans un champ magnétique : $ω_c = |q| B / m$, indépendante de la vitesse (chapitre 1)."],
  ["Dérive E × B", "Glissement du centre du cercle d’une charge à la vitesse $E / B$ quand un champ électrique s’ajoute à un champ magnétique ; la même pour toutes les charges (chapitre 1)."],
  ["Dipôle", "Deux charges égales et opposées très proches (moment $p$) ; oscillant, il rayonne avec une intensité en $sin²θ$ (chapitre 8)."],
  ["FDTD", "Différences finies dans le domaine temporel : on avance les champs électrique et magnétique d’un petit pas de temps à la fois, sur une grille décalée (chapitre 6)."],
  ["Facteur de qualité Q", "Mesure de la finesse d’une résonance : $Q = ω_0 / (2γ)$ ; à peu près le nombre d’oscillations avant l’extinction (chapitre 7)."],
  ["Fresnel (coefficients de)", "Amplitudes réfléchie et transmise à l’entrée d’un matériau : $r = (1−n)/(1+n)$, $t = 2/(1+n)$ en incidence normale (chapitre 6)."],
  ["Gauss (loi de)", "Le flux du champ électrique à travers une surface fermée vaut la charge enfermée divisée par $ε_0$ (chapitre 3)."],
  ["Helmholtz (bobines de)", "Deux boucles coaxiales écartées d’un rayon : le champ est quasi uniforme au milieu, $0,7155 μ_0 N I / R$ (chapitre 5)."],
  ["Impédance", "Rapport de la tension au courant d’un circuit alternatif, $Z = sqrt{R² + (Lω − 1/Cω)²}$ pour un RLC série (chapitre 7)."],
  ["Indice de réfraction", "Rapport $n = c / v$ de la vitesse de la lumière dans le vide à celle dans le matériau ; $n = sqrt{ε_r}$ (chapitre 6)."],
  ["Jacobi (méthode de)", "Mise à jour de chaque case par la moyenne de ses voisines et d’un terme de charge ; la plus simple et la plus lente des méthodes de relaxation (chapitre 3)."],
  ["Larmor (rayon de)", "Rayon du cercle décrit par une charge dans un champ magnétique : $r = m v_⊥ / (|q| B)$ (chapitres 1 et 2)."],
  ["Lorentz (force de)", "Force sur une charge : $F = q (E + v × B)$ ; la partie magnétique ne travaille pas (chapitre 1)."],
  ["Maxwell (équations de)", "Les équations de l’électromagnétisme ; ici sous forme de deux équations de rotationnel pour $E$ et $H$ (chapitre 6)."],
  ["Maxwell (paire de)", "Deux boucles de courants opposés écartées de $sqrt{3} R$ : champ nul au centre et gradient uniforme (chapitre 5)."],
  ["Moment magnétique (d’une particule)", "$μ = m v_⊥² / (2B)$, invariant adiabatique (chapitre 2)."],
  ["Multigrille", "Méthode qui résout un problème de relaxation à toutes les échelles de grille ; nombre de cycles indépendant de la taille (chapitre 3)."],
  ["Permittivité", "Propriété d’un matériau : $ε = ε_0 ε_r$ ; l’indice est $sqrt{ε_r}$ (chapitres 3 et 6)."],
  ["PML (couche parfaitement adaptée)", "Matériau absorbant fictif, d’impédance accordée à celle du vide, qui avale une onde sans la réfléchir (chapitre 6)."],
  ["Poisson (équation de)", "$−ΔV = ρ / ε_0$ : le potentiel est déterminé par les charges (chapitre 3)."],
  ["Poynting (vecteur de)", "$S = E × H$ : densité de flux de l’énergie électromagnétique ; son intégrale sur une surface fermée donne la puissance rayonnée (chapitre 8)."],
  ["Potentiel électrique", "Le « relief » dont le champ est la pente : $E = −∇V$ (chapitre 3)."],
  ["Résonance", "Réponse maximale d’un système quand on le pousse à sa fréquence propre (chapitre 7)."],
  ["Rutherford (diffusion de)", "Déviation d’une particule chargée par un noyau : $θ = 2 arctan(a/b)$ (chapitre 4)."],
  ["SOR (sur-relaxation)", "Variante de Gauss-Seidel qui pousse la correction plus loin (facteur $ω ≈ 1,9$) ; nombre de tours en $N$ (chapitre 3)."],
  ["Solénoïde", "Fil enroulé en ressort ; champ uniforme à l’intérieur, $B = μ_0 n I$ (chapitre 5)."],
  ["Verlet des vitesses", "Intégrateur d’ordre 2 qui conserve l’énergie et le moment cinétique d’un système de charges (chapitre 4)."],
  ["Yee (schéma de)", "Grille décalée en espace et en temps pour les champs $E$ et $H$ ; avance $H$ avec $E$ puis $E$ avec $H$ (chapitre 6)."],
];

// Formulaire : [chapitre, grandeur, formule, valeur de référence]
const formulas = [
  ["1", "Force de Lorentz", "$F = q (E + v × B)$", "proton, 1 T : $ω_c$ = 9,57883 × 10⁷ rad/s, $T$ = 65,594 ns"],
  ["1", "Rayon de Larmor", "$r = m v_⊥ / (|q| B)$", "proton à $10^6$ m/s dans 0,1 T : 10,44 cm"],
  ["1", "Dérive E × B", "$v_d = E / B$", "1000 V/m, 0,01 T : $10^5$ m/s"],
  ["1", "Angle de Boris", "$θ = 2 arctan(ω_c Δt / 2)$", "20 pas par période : 0,99189 $ω_c$"],
  ["2", "Cône de perte", "$α_c = arcsin(1/sqrt{R})$", "$R$ = 2 : 45° ; fraction perdue 0,2929"],
  ["2", "Rebond harmonique", "$T_b = 2π L / (v sin α sqrt{R − 1})$", "$L$ = 4 m, 60°, 1000 km/s : 29,0 µs"],
  ["3", "Poisson", "$−ΔV = ρ / ε_0$", "ordre 2 (pente 2,002)"],
  ["3", "Facteurs de convergence", "$cos(π h)$, $cos²(π h)$, $ω_{opt} − 1$", "$N$ = 31 : 0,99518 ; 0,99039 ; 0,828"],
  ["3", "Condensateur plan", "$E = σ / ε_0$ ; bandes finies $(2σ / π ε_0) arctan(w/d)$", "1 nC/m² : 112,9 V/m"],
  ["4", "Coulomb", "$F = k q_1 q_2 / r²$", "$k$ = 8,98755 × 10⁹ ; $F$ à $a_0$ = 8,24 × 10⁻⁸ N"],
  ["4", "Orbite de Bohr", "$T = 2π sqrt{μ a³ / (k e²)}$, $E = −k e² / 2a$", "$T$ = 1,519 × 10⁻¹⁶ s, $E$ = −13,606 eV"],
  ["4", "Rutherford", "$θ = 2 arctan(a/b)$, $a = k q_1 q_2 / (μ v²)$", "alpha 5 MeV sur or : $a$ = 23,2 fm"],
  ["5", "Boucle, Helmholtz", "$B = μ_0 I / 2R$ ; $(4/5)^{3/2} μ_0 N I / R$", "0,715542 $μ_0 N I / R$ ; écart $−(144/125)(z/R)⁴$"],
  ["5", "Solénoïde", "$B = μ_0 n I (L/2) / sqrt{R² + L²/4}$", "400 spires sur 2 m : rapport 1,000000"],
  ["5", "Polygone décalé", "décalage $κ L² / 12$", "pentes 2,02 (ordinaire), 3,99 (décalé)"],
  ["6", "Fresnel (incidence normale)", "$r = (1−n)/(1+n)$, $t = 2/(1+n)$", "$n$ = 2 : −0,33355 et 0,66678 mesurés"],
  ["6", "PML", "$σ_{max} = −(m + 1) ln R(0) / (2 η δ)$", "10 mailles de 1 mm, $R$ = $10^{-6}$ : 7,33 S/m"],
  ["6", "Dispersion de Yee", "$sin(ω Δt / 2) = S sin(k Δx / 2)$", "20 cases par λ, $S$ = 0,5 : 0,9969 $c$"],
  ["7", "Fréquence propre, Q", "$ω_0 = 1/sqrt{L C}$ ; $Q = (1/R) sqrt{L/C}$", "10 mH, 100 nF, 10 Ω : 5033 Hz ; $Q$ = 31,62"],
  ["7", "Bande passante", "$ω_+ − ω_- = R / L$", "1000 rad/s (à $10^{-12}$ près)"],
  ["7", "Déphasage", "$tan φ = (L ω − 1/Cω)/R$", "0° à $ω_0$, ±45° aux demi-puissances"],
  ["8", "Puissance d’un dipôle", "$P = p_0² ω⁴ / (12π ε_0 c³)$", "$p_0$ = $10^{-12}$ C·m, λ = 2,4 cm : 4219 W"],
  ["8", "Champ à l’équateur", "$E = −(1/4πε_0)(p/r³ + p'/c r² + p''/c² r)$", "à 2 λ : 12,8 kV/m, mesuré à 0,2 %"],
  ["8", "Diagramme", "$S(θ) ∝ sin²θ$", "mesuré à 0,009 près"],
];

function sections({ chapters, heading, makeRenderer, T }) {
  const out = [];
  const R = (n) => makeRenderer({ fig: { chapter: n, n: 0 } });

  // ---------------------------------------------------------------- conclusion
  {
    const r = R("C");
    const kids = [heading(1, "Conclusion · dix idées à retenir")];
    kids.push(...r.render(B.lead("Huit chapitres, huit simulations et la même méthode que pour la mécanique et les ondes : dériver, résoudre exactement, discrétiser, programmer, valider, expliquer. Voici ce qui reste quand on a tout lu.")));
    kids.push(
      ...r.render(
        B.ol([
          "**Le champ magnétique ne travaille pas** : il fait tourner une charge sans l’accélérer ; un calcul qui lui fait gagner ou perdre de l’énergie se trompe (chapitre 1).",
          "**Conserver l’énergie n’est pas être précis** : Boris tient l’énergie à $10^{-14}$ mais décale la phase de 0,8 % à 20 pas par période (chapitre 1).",
          "**Un invariant adiabatique pilote un piège** : le moment magnétique garde le rebond harmonique et fixe le cône de perte, $1 − sqrt{(R−1)/R}$ (chapitre 2).",
          "**Un potentiel se calcule en relaxant**, et la multigrille fait en cinq cycles ce que Jacobi fait en milliers (chapitre 3).",
          "**Même cœur de calcul, autre physique** : le shader de gravitation calcule le champ de Coulomb avec des charges signées ; le GPU ne gagne qu’au-dessus du millier de charges (chapitre 4).",
          "**Rutherford et Bohr sont du Kepler** : le mouvement relatif de deux charges est le problème de la gravitation avec $G M → k |q_1 q_2| / μ$ (chapitre 4).",
          "**Décaler les sommets d’un polygone** de $κ L²/12$ fait passer le champ d’une boucle de l’ordre 2 à l’ordre 4 ; l’écart de Helmholtz annule les trois premières dérivées (chapitre 5).",
          "**Une PML absorbe sans réfléchir** parce que son impédance est accordée à celle du vide ; la formule de la réflexion est juste à un facteur 1,1 à 1,6 (chapitre 6).",
          "**Un circuit RLC est un ressort** : fréquence propre, facteur de qualité, résonance, surtension $Q U$ et bande passante $R/L$ se lisent tous sur l’oscillateur de mécanique (chapitre 7).",
          "**Mesurer au bon endroit** : le travail de la source dans la maille d’un dipôle donne 14 % de moins que le flux de Poynting ; l’énergie de Yee a trois instants ; une sonde sur un nœud de mode ne mesure rien (chapitres 6 et 8).",
        ])
      )
    );
    kids.push(
      ...r.render(
        B.box("plus", "Et ensuite ?", [
          B.p("Le domaine **Électrodynamique** est terminé. Il a fourni de nouvelles briques : l’intégrateur de Boris, le miroir magnétique, le solveur de Poisson et sa multigrille, le champ de Coulomb sur GPU, Biot et Savart avec les intégrales elliptiques, la FDTD avec PML, le circuit RLC et la FDTD à symétrie de révolution. **Ce qui manque** : une PML pour l’équation d’onde scalaire du domaine Ondes (le fondamental d’un tuyau d’orgue reste faussé), la PML convolutive, des conducteurs à l’intérieur du solveur de Poisson, et l’intégration complète des charges libres sur la carte graphique. Les domaines suivants (thermodynamique, fluides, plasma, quantique) réutiliseront les mêmes grilles et les mêmes outils de mesure."),
        ])
      )
    );
    out.push({ header: "Conclusion", children: kids });
  }

  // ---------------------------------------------------------------- annexe A : corrigés
  {
    const r = R("A");
    const kids = [heading(1, "Annexe A · Corrigés des exercices")];
    kids.push(...r.render({ k: "p", x: "Chaque corrigé donne le raisonnement et le résultat. Les valeurs numériques ont été calculées par programme (le script {{exos_check_electro.py}} du dépôt les recalcule) et, quand c’est possible, recoupées avec des mesures du logiciel.", opt: { italic: true, color: T.colors.grey } }));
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
            ["Vitesse de la lumière $c$", "299 792 458 m/s (exacte)"],
            ["Permittivité du vide $ε_0$", "8,8541878188 × 10⁻¹² F/m (CODATA 2022)"],
            ["Perméabilité du vide $μ_0$", "1,25663706127 × 10⁻⁶ N/A² (CODATA 2022)"],
            ["Constante de Coulomb $k = 1/(4π ε_0)$", "8,98755 × 10⁹ N·m²/C²"],
            ["Charge élémentaire $e$", "1,602176634 × 10⁻¹⁹ C (exacte)"],
            ["Masse du proton / de l’électron", "1,67262192595 × 10⁻²⁷ kg / 9,1093837139 × 10⁻³¹ kg (rapport 1836,15)"],
            ["Rayon de Bohr $a_0$", "5,29177210544 × 10⁻¹¹ m"],
            ["Impédance du vide $η = sqrt{μ_0 / ε_0}$", "376,73 Ω"],
            ["Champ magnétique terrestre (ordre de grandeur)", "50 µT"],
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
            ["{{--sim 1..25}}", "Choisit la simulation au démarrage. Les simulations 18 à 25 sont celles de ce cours (tableau ci-dessous) ; 1 à 11 sont celles du cours de mécanique, 12 à 17 celles du cours d’ondes."],
            ["{{--smoke-test}}", "Ouvre une fenêtre cachée, dessine quelques images et quitte : vérifie que tout démarre."],
            ["{{--gpu-test}}", "Compare le calcul de la carte graphique au processeur (précision, temps), y compris le champ de Coulomb sur GPU (cas [6]) ; code de sortie 0 si tout passe."],
          ],
          [2400, 6898],
          { size: 19 }
        )
      )
    );
    kids.push(...r.render(B.p("Navigation dans la scène 3D : clic gauche pour tourner, clic droit ou milieu pour déplacer, molette pour zoomer.", { before: 120 })));
    kids.push(heading(2, "Les huit simulations du domaine Électrodynamique", { color: T.colors.navy }));
    kids.push(
      ...r.render(
        B.tbl(
          ["--sim", "Module", "Contenu", "Chapitre"],
          [
            ["18", "E0", "Particule chargée dans E et B : force de Lorentz, Boris contre Euler et RK4, hélice et dérive E × B", "1"],
            ["19", "E1", "Bouteille magnétique : miroir, moment magnétique, cône de perte, rebond harmonique", "2"],
            ["20", "E2", "Équation de Poisson : Jacobi, Gauss-Seidel, SOR, multigrille ; fils, dipôle, condensateur", "3"],
            ["21", "E2b", "Charges libres : atome de Bohr, diffusion de Rutherford, plasma (CPU ou GPU)", "4"],
            ["22", "E3", "Champ magnétique de bobines : Biot-Savart, Helmholtz, courants opposés, solénoïde", "5"],
            ["23", "E4", "Ondes électromagnétiques en FDTD : lame de diélectrique, onde 2D, PML", "6"],
            ["24", "E5", "Circuit RLC : oscillations libres, forcées, résonance", "7"],
            ["25", "E6", "Rayonnement d’un dipôle oscillant : puissance, loi en ω⁴, diagramme", "8"],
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
          B.p("{{ctest --test-dir build --output-on-failure}}  vérifie les tests automatiques (neuf exécutables, environ une minute ; l’électrodynamique en a sept).", { size: 20 }),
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
          "J. P. Boris, « Relativistic plasma simulation: optimization of a hybrid code », Proc. Fourth Conf. Numerical Simulation of Plasmas (1970) ; H. Qin, S. Zhang, J. Xiao, J. Liu, Y. Sun et W. M. Tang, « Why is Boris algorithm so good? », //Physics of Plasmas// 20 (2013), 084503 (conservation du volume de l’espace des phases).",
          "J. Wang, X. Zhang, L. Ye et X. Xu, « Phase stability analysis of volume-preserving algorithms for accurate single particle orbit simulations in tokamak plasmas », arXiv:2503.18482 (2025) : angle de rotation de Boris $2 arctan(ω_c Δt/2)$, phase.",
          "L. Einkemmer, M. Guerra, Q. Li et L. Zepeda-Núñez, « Kinetic optimization of magnetic mirror confinement: beyond classical loss-cone theory », arXiv:2607.26479 (2026) : moment magnétique, cône de perte, fraction piégée $sqrt{(R−1)/R}$.",
          "W. L. Briggs, V. E. Henson et S. F. McCormick, //A Multigrid Tutorial//, SIAM (2000) ; W. H. Press et coll., //Numerical Recipes//, § 19.5 (méthodes de relaxation, SOR).",
          "E. Rutherford, « The scattering of α and β particles by matter and the structure of the atom », //Philosophical Magazine// 21 (1911), 669-688 ; N. Bohr, « On the constitution of atoms and molecules », //Philosophical Magazine// 26 (1913), 1-25.",
          "N. McGreivy, C. Zhu, L. Gunderson et S. Hudson, « Computation of the Biot-Savart line integral with higher-order convergence using straight segments », arXiv:2105.12522 (2021) ; J. D. Hanson et S. P. Hirshman, « Compact expressions for the Biot-Savart fields of a filamentary segment », //Physics of Plasmas// 9 (2002), 4410-4412.",
          "K. S. Yee, « Numerical solution of initial boundary value problems involving Maxwell’s equations in isotropic media », //IEEE Trans. Antennas Propag.// 14 (1966), 302-307 ; A. Taflove et S. C. Hagness, //Computational Electrodynamics: The FDTD Method//, Artech House (3ᵉ éd., 2005).",
          "J.-P. Berenger, « A perfectly matched layer for the absorption of electromagnetic waves », //Journal of Computational Physics// 114 (1994), 185-200 ; S. Saima et T. Intisar, « Quantitative benchmarking of a split-field PML FDTD solver: slit diffraction, and scattering from PEC and dielectric cylinders », arXiv:2607.17360 (2026).",
          "P. A. Makarov et V. I. Shcheglov, « Accuracy of the Yee FDTD scheme for normal incidence of plane waves on dielectric and magnetic interfaces », arXiv:2512.14863 (2025).",
          "I. Torriente-García, A. C. Martí, M. Monteiro, C. Stari, J. C. Castro-Palacio et J. A. Monsoriu, « RLC series circuit made simple and portable with smartphones », arXiv:2308.03315 (2023).",
          "P. W. Milonni et G. J. Maclay, « Photon angular momentum and zero-point oscillations », arXiv:2408.05844 (2024) : champ complet du dipôle électrique oscillant ; J. D. Jackson, //Classical Electrodynamics//, 3ᵉ éd., Wiley (1999), chapitres 5, 9 et 14.",
          "Documentation du dépôt PhysicsLab 3D : {{docs/PASSATION.md}} (état et pièges) et {{docs/devlog/Electrodynamique.md}} (journal de développement du domaine, avec toutes les mesures).",
        ])
      )
    );
    out.push({ header: "Annexe E", children: kids });
  }
  return out;
}

module.exports = { sections };
