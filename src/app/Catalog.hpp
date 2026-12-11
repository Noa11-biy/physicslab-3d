// V2.5 : catalogue des 27 simulations pour le navigateur : code, titre court, accroche, mots-clés, domaine. Sans dépendance à ImGui (testable).
#pragma once

#include <string>
#include <vector>

namespace pl {

struct SimInfo {
    int sim;               // numéro de --sim (1..27)
    const char* code;      // « M3b »
    const char* title;     // titre court (28 caractères au plus)
    const char* tagline;   // accroche, une ligne
    const char* keywords;  // mots du langage courant, séparés par des virgules
    int domain;            // 0 Mécanique, 1 Ondes, 2 Électrodynamique, 3 Éditeur
    bool needsGl;          // calcul sur carte graphique (OpenGL 4.5 avec compute shaders)
};

inline constexpr int kDomainCount = 4;
const char* domainName(int domain);          // « Mécanique »…
const char* domainDescription(int domain);   // une ligne pour l'en-tête de section
const std::vector<SimInfo>& catalog();
const SimInfo& simInfo(int sim);             // sim de 1 à 27

// Minuscules, sans accents français : « Électrodynamique » → « electrodynamique ».
std::string foldText(const std::string& utf8);

// Simulations dont le titre, l'accroche, les mots-clés, le domaine ou le code contiennent chaque mot de la requête (insensible à la casse
// et aux accents). Requête vide : tout. Résultat dans l'ordre du catalogue.
std::vector<int> searchCatalog(const std::string& query);

}  // namespace pl
