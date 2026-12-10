// V2 : exécution d'un fichier de projet sans fenêtre (`--run projet.json --export dossier/`).
#pragma once

#include <string>

namespace pl {

// Renvoie 0 si tout va bien. Écrit dossier/series.csv et dossier/scalars.csv.
int runProjectFile(const std::string& projectPath, const std::string& outDir);

}  // namespace pl
