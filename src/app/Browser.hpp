// V2.5 : navigateur de simulations plein cadre (vitrine à vignettes), préférences enregistrées dans imgui.ini, accueil du premier lancement.
#pragma once

#include <imgui.h>

#include <string>
#include <vector>

#include "physicslab/core/Level.hpp"

namespace pl {

// Préférences de l'utilisateur, enregistrées dans imgui.ini (section [PhysicsLab][Prefs]) : aucun nouveau fichier.
struct Prefs {
    std::vector<int> favorites;   // numéros de simulation
    std::vector<int> recents;     // la plus récente en premier, 6 au plus
    int lastSim = 0;              // 0 : jamais lancé
    int level = 3;                // 1..6
    int mode = -1;                // 0 Complet, 1 Simple, -1 : pas encore choisi
    bool seen = false;            // l'écran d'accueil a déjà été montré

    bool isFavorite(int sim) const;
    void toggleFavorite(int sim);
    void touch(int sim);          // enregistre un lancement : récents et dernière simulation
};

// Branche les préférences sur imgui.ini (à appeler après ImGui::CreateContext, avant le premier NewFrame).
void registerPrefs(Prefs* prefs);

struct BrowserState {
    char search[96] = "";
    int filter = 0;               // 0 tout, 1 favoris, 2 récents, 3 à 6 : un domaine
    bool focusSearch = true;
};

// Dessine le navigateur plein cadre (sous la barre de menu). Renvoie le numéro de la simulation choisie, 0 si aucun choix, -1 si l'utilisateur ferme.
int drawBrowser(BrowserState& state, Prefs& prefs, int activeSim, float scale);

// Écran d'accueil : choix du niveau. Renvoie le niveau choisi (1 à 6), 0 si pas encore.
int drawWelcome(float scale);

}  // namespace pl
