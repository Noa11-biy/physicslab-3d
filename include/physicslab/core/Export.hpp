// V1 : export des mesures. Format CSV « long » (une ligne par point) : lisible par un tableur, MATLAB ou Python.
#pragma once

#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

namespace pl {

struct NamedSeries {
    std::string id;
    std::vector<double> x, y;
};

// « serie,x,y » avec 17 chiffres significatifs (aller-retour exact des doubles).
inline std::string seriesToCsv(const std::vector<NamedSeries>& list) {
    std::string out = "serie,x,y\n";
    char line[128];
    for (const NamedSeries& s : list) {
        const std::size_t n = s.x.size() < s.y.size() ? s.x.size() : s.y.size();
        for (std::size_t k = 0; k < n; ++k) {
            std::snprintf(line, sizeof line, ",%.17g,%.17g\n", s.x[k], s.y[k]);
            out += s.id;
            out += line;
        }
    }
    return out;
}

// CSV « large » : une colonne par grandeur, une ligne par point (colonnes de longueurs différentes : cellules vides).
inline std::string tableToCsv(const std::vector<std::string>& names, const std::vector<std::vector<double>>& cols) {
    std::string out;
    for (std::size_t c = 0; c < names.size(); ++c) out += (c ? "," : "") + names[c];
    out += "\n";
    std::size_t rows = 0;
    for (const auto& col : cols) rows = col.size() > rows ? col.size() : rows;
    char cell[40];
    for (std::size_t r = 0; r < rows; ++r) {
        for (std::size_t c = 0; c < cols.size(); ++c) {
            if (c) out += ",";
            if (r < cols[c].size()) {
                std::snprintf(cell, sizeof cell, "%.17g", cols[c][r]);
                out += cell;
            }
        }
        out += "\n";
    }
    return out;
}

// Indice du point dont l'abscisse est la plus proche de xq (-1 si la série est vide).
inline int nearestIndex(const std::vector<double>& x, double xq) {
    int best = -1;
    double bestD = 0.0;
    for (std::size_t k = 0; k < x.size(); ++k) {
        const double d = x[k] > xq ? x[k] - xq : xq - x[k];
        if (best < 0 || d < bestD) {
            best = static_cast<int>(k);
            bestD = d;
        }
    }
    return best;
}

}  // namespace pl
