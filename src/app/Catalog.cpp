#include "Catalog.hpp"

#include <cstring>

namespace pl {

const char* domainName(int d) {
    static const char* const names[kDomainCount] = {"Mécanique", "Ondes", "Électrodynamique", "Éditeur"};
    return names[d < 0 || d >= kDomainCount ? 0 : d];
}

const char* domainDescription(int d) {
    static const char* const text[kDomainCount] = {
        "Mouvements, forces, énergie : du projectile aux galaxies.",
        "Vagues, son et lumière : comment une perturbation se propage.",
        "Charges, courants, champs et lumière : de la particule à l'antenne.",
        "Construis ta propre expérience avec des particules ou des blocs."};
    return text[d < 0 || d >= kDomainCount ? 0 : d];
}

const std::vector<SimInfo>& catalog() {
    static const std::vector<SimInfo> c = {
        {1, "M1", "Projectile et frottement", "Lancer, trajectoire, résistance de l'air", "balle, lancer, parabole, canon, tir", 0, false},
        {2, "M2", "Ressort-masse", "Oscillations libres, amorties, forcées", "ressort, vibration, résonance, amortisseur, oscillation", 0, false},
        {3, "M3", "Pendule simple", "Du petit angle aux grandes oscillations", "balançoire, horloge, pendule, oscillation", 0, false},
        {4, "M3b", "Pendule double (chaos)", "Deux tiges, un mouvement imprévisible", "chaos, double, papillon, imprévisible", 0, false},
        {5, "M4a", "Orbite de Kepler", "Planète, ellipse et lois de Kepler", "planète, soleil, orbite, gravitation, espace", 0, false},
        {6, "M4b", "Problème à N corps", "Trois corps ou plus qui s'attirent", "étoiles, huit, gravitation, amas", 0, false},
        {7, "M5a", "Frottement sur plan incliné", "Adhérence, glissement et arrêt", "pente, glisser, frottement, rampe, caisse", 0, false},
        {8, "M5b", "Chocs et rebonds", "Balle qui rebondit, billes qui se heurtent", "rebond, choc, balle, billes, billard", 0, false},
        {9, "M5c", "Berceau de Newton", "Billes alignées et transmission du choc", "billes, newton, choc, bureau", 0, false},
        {10, "M6", "Corps rigide", "Rotation libre, raquette et toupie", "toupie, rotation, raquette, gyroscope", 0, false},
        {11, "M7", "Galaxie : N corps (GPU)", "Des milliers d'étoiles sur la carte graphique", "galaxie, étoiles, amas, gpu, collision", 0, true},
        {12, "O0", "Impulsion sur une grille", "Une bosse qui se propage", "onde, vague, impulsion, grille", 1, false},
        {13, "O1", "Corde vibrante", "Modes, harmoniques et pincement", "guitare, corde, son, harmonique, instrument", 1, false},
        {14, "O2", "Dispersion et CFL", "Quand le calcul déforme l'onde", "précision, stabilité, erreur, calcul", 1, false},
        {15, "O3", "Cuve à ondes", "Réfraction et réflexion de vagues", "vagues, eau, lentille, réfraction, lumière", 1, true},
        {16, "O4", "Fentes de Young", "Interférences et diffraction", "lumière, interférences, diffraction, fentes, franges", 1, true},
        {17, "O5", "Tuyau d'orgue et Doppler", "Résonance d'un tuyau, source en mouvement", "flûte, orgue, son, sirène, ambulance, doppler", 1, true},
        {18, "E0", "Particule dans un champ B", "Force de Lorentz et dérive E×B", "aimant, champ magnétique, électron, hélice, lorentz", 2, false},
        {19, "E1", "Bouteille magnétique", "Piéger des particules chargées", "plasma, fusion, miroir, aimant, piège", 2, false},
        {20, "E2", "Électrostatique (Poisson)", "Potentiel et champ de charges fixes", "charges, potentiel, condensateur, électricité", 2, false},
        {21, "E2b", "Charges libres et atome", "Atome de Bohr, Rutherford, plasma", "atome, noyau, électron, rutherford, plasma", 2, true},
        {22, "E3", "Bobines et Biot-Savart", "Champ magnétique de courants", "bobine, aimant, solénoïde, courant, helmholtz", 2, false},
        {23, "E4", "Onde lumineuse (FDTD)", "Lumière, verre et couche absorbante", "lumière, verre, réflexion, onde électromagnétique, wifi", 2, false},
        {24, "E5", "Circuit RLC", "Oscillations et résonance électriques", "circuit, radio, bobine, condensateur, résonance", 2, false},
        {25, "E6", "Dipôle rayonnant", "Comment une antenne rayonne", "antenne, radio, wifi, rayonnement, ondes", 2, false},
        {26, "V3", "Éditeur de particules", "Compose ta propre scène", "créer, particules, gravitation, charges, atelier", 3, false},
        {27, "V4", "Diagramme de blocs", "Ressort, circuit, régulation", "blocs, simulink, schéma, régulation, circuit", 3, false},
    };
    return c;
}

const SimInfo& simInfo(int sim) {
    const auto& c = catalog();
    return c[static_cast<std::size_t>(sim < 1 || sim > static_cast<int>(c.size()) ? 0 : sim - 1)];
}

std::string foldText(const std::string& s) {
    // lettres accentuées du français (UTF-8 sur 2 octets : 0xC3 puis 0x80..0xBF) et ligature œ (0xC5 0x93)
    static const struct { const char* from; const char* to; } map[] = {
        {"à", "a"}, {"â", "a"}, {"ä", "a"}, {"ç", "c"}, {"è", "e"}, {"é", "e"}, {"ê", "e"}, {"ë", "e"}, {"î", "i"}, {"ï", "i"}, {"ô", "o"}, {"ö", "o"},
        {"ù", "u"}, {"û", "u"}, {"ü", "u"}, {"ÿ", "y"}, {"À", "a"}, {"Â", "a"}, {"Ç", "c"}, {"È", "e"}, {"É", "e"}, {"Ê", "e"}, {"Ë", "e"}, {"Î", "i"},
        {"Ï", "i"}, {"Ô", "o"}, {"Ù", "u"}, {"Û", "u"}, {"Ü", "u"}, {"œ", "oe"}, {"Œ", "oe"}, {"’", "'"}};
    std::string out;
    for (std::size_t i = 0; i < s.size();) {
        bool done = false;
        if (static_cast<unsigned char>(s[i]) >= 0x80) {
            for (const auto& m : map) {
                const std::size_t n = std::strlen(m.from);
                if (s.compare(i, n, m.from) == 0) { out += m.to; i += n; done = true; break; }
            }
        }
        if (done) continue;
        const char c = s[i++];
        out += (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    }
    return out;
}

std::vector<int> searchCatalog(const std::string& query) {
    std::vector<std::string> words;
    {
        const std::string q = foldText(query);
        std::string cur;
        for (const char c : q) {
            if (c == ' ' || c == ',' || c == '\t') { if (!cur.empty()) { words.push_back(cur); cur.clear(); } }
            else cur += c;
        }
        if (!cur.empty()) words.push_back(cur);
    }
    std::vector<int> out;
    for (const SimInfo& s : catalog()) {
        const std::string hay = foldText(std::string(s.code) + " " + s.title + " " + s.tagline + " " + s.keywords + " " + domainName(s.domain));
        bool all = true;
        for (const std::string& w : words)
            if (hay.find(w) == std::string::npos) { all = false; break; }
        if (all) out.push_back(s.sim);
    }
    return out;
}

}  // namespace pl
