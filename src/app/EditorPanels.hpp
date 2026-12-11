// V1 : panneaux génériques de l'éditeur, construits sur le registre de grandeurs (« Détails » et « Tracés »).
#pragma once

#include <string>
#include <vector>

#include "physicslab/core/Level.hpp"
#include "physicslab/core/Registry.hpp"

namespace pl {

// Réglages de l'utilisateur dans le panneau « Tracés » (un jeu par module, conservé quand on change de simulation).
struct PlotState {
    std::vector<char> chosen;   // une case cochée par série du registre
    int xSource = -1;           // -1 : abscisse propre de chaque série ; sinon indice de la série dont la valeur sert d'abscisse
    bool logY = false;
    std::string path = "mesures.csv";
    std::string status;
};

// Valeurs en direct des mesures scalaires du registre (section « Mesures » du panneau Détails).
void drawScalarList(const Registry& registry);

// Curseurs de tous les paramètres visibles au niveau donné, puis valeurs en direct des mesures. Renvoie vrai si la simulation doit redémarrer.
bool drawDetailsPanel(Registry& registry, Level level);

// Choix des courbes, tracé libre (y en fonction du temps ou d'une autre grandeur), lecture au curseur, export CSV.
void drawPlotPanel(const Registry& registry, PlotState& state);

}  // namespace pl
