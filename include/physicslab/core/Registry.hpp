// V0 : registre de grandeurs. Un module y déclare ses paramètres (ce qu'on peut régler) et ses sorties
// (ce qu'on peut mesurer) ; l'éditeur (panneaux génériques, projets, mode sans fenêtre) ne parle qu'à lui.
// Sans dépendance à l'interface : testable sans fenêtre. Les pointeurs visent des membres du module,
// qui ne doit donc ni être copié ni déplacé après l'enregistrement.
#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "physicslab/core/Level.hpp"

namespace pl {

struct Param {
    std::string id;           // identifiant stable (projets, scripts) : "R", "stiffness"…
    std::string group;        // titre de section dans le panneau
    std::string label;        // libellé affiché à partir du niveau Collège (avec l'unité)
    std::string plainLabel;   // libellé avant le Collège ; vide : même libellé, unité et format à tous les niveaux
    std::string unit;
    double* value = nullptr;                     // le plus simple : un double du module ; sinon getter et setter
    double lo = 0.0, hi = 1.0;
    bool logScale = false;
    bool resets = true;                          // un changement redémarre la simulation
    Level minLevel = Level::Vulgarisation;       // premier niveau où le réglage est offert
    int decimals = 2;
    std::function<bool()> enabled{};             // vide : toujours actif
    std::function<double()> getter{};            // sinon : lecture et écriture par fonctions (membre int ou float, grandeur dérivée)
    std::function<void(double)> setter{};
    bool integer = false;                        // arrondi à l'entier le plus proche à l'écriture
};

struct Scalar {
    std::string id, label, unit;
    std::function<double()> get;
};

// Série chronologique : `get` remplit x et y dans l'ordre du temps.
struct SeriesOut {
    std::string id, label, unit;
    std::function<void(std::vector<double>&, std::vector<double>&)> get;
};

// Tableau de colonnes (étude de convergence, balayage, profil) : `get` remplit les noms et les colonnes, de même longueur.
struct Table {
    std::string id, label;
    std::function<void(std::vector<std::string>&, std::vector<std::vector<double>>&)> get;
};

class Registry {
public:
    void addParam(Param p) { params_.push_back(std::move(p)); }
    // Raccourci pour un réglage sur un double du module. decimals < 0 : notation scientifique.
    void number(std::string id, std::string group, std::string label, std::string plain, std::string unit, double* v, double lo, double hi,
                Level minLevel = Level::Vulgarisation, int decimals = 2, bool logScale = false, bool resets = true) {
        Param p;
        p.id = std::move(id); p.group = std::move(group); p.label = std::move(label); p.plainLabel = std::move(plain); p.unit = std::move(unit);
        p.value = v; p.lo = lo; p.hi = hi; p.logScale = logScale; p.resets = resets; p.minLevel = minLevel; p.decimals = decimals;
        addParam(std::move(p));
    }
    // Choix entier 0..hi (scénario, modèle de calcul…) lu et écrit par fonctions.
    void choice(std::string id, std::string group, std::string label, double hi, std::function<double()> get, std::function<void(double)> set,
                bool resets = false, double lo = 0.0, Level minLevel = Level::Vulgarisation, bool isInteger = true, int decimals = 0) {
        Param p;
        p.id = std::move(id); p.group = std::move(group); p.label = std::move(label);
        p.minLevel = minLevel;
        p.lo = lo; p.hi = hi; p.integer = isInteger; p.decimals = decimals; p.resets = resets;
        p.getter = std::move(get); p.setter = std::move(set);
        addParam(std::move(p));
    }
    void addScalar(Scalar s) { scalars_.push_back(std::move(s)); }
    void addSeries(SeriesOut s) { series_.push_back(std::move(s)); }
    void addTable(Table t) { tables_.push_back(std::move(t)); }
    // Vide les grandeurs déclarées (la fonction onChange est conservée) : pour les modules dont la liste change (diagramme de blocs).
    void clear() { params_.clear(); scalars_.clear(); series_.clear(); tables_.clear(); }
    void onChange(std::function<void()> f) { onChange_ = std::move(f); }

    const std::vector<Param>& params() const { return params_; }
    const std::vector<Scalar>& scalars() const { return scalars_; }
    const std::vector<SeriesOut>& series() const { return series_; }
    const std::vector<Table>& tables() const { return tables_; }

    static double read(const Param& p) { return p.value ? *p.value : p.getter(); }
    static void write(const Param& p, double v) {
        v = std::clamp(v, p.lo, p.hi);
        if (p.integer) v = std::round(v);
        if (p.value) *p.value = v;
        else p.setter(v);
    }

    static bool visible(const Param& p, Level level) {
        return atLeast(level, p.minLevel) && (!p.enabled || p.enabled());
    }

    // Règle un paramètre par son identifiant, borné à [lo, hi]. Faux si l'identifiant est inconnu.
    bool set(const std::string& id, double v) {
        for (Param& p : params_) {
            if (p.id != id) continue;
            write(p, v);
            if (p.resets && onChange_) onChange_();
            return true;
        }
        return false;
    }

    // Valeur d'un paramètre ou d'une sortie scalaire.
    std::optional<double> get(const std::string& id) const {
        for (const Param& p : params_) if (p.id == id) return read(p);
        for (const Scalar& s : scalars_) if (s.id == id) return s.get();
        return std::nullopt;
    }

    bool series(const std::string& id, std::vector<double>& x, std::vector<double>& y) const {
        for (const SeriesOut& s : series_) {
            if (s.id != id) continue;
            s.get(x, y);
            return true;
        }
        return false;
    }

    bool table(const std::string& id, std::vector<std::string>& names, std::vector<std::vector<double>>& cols) const {
        for (const Table& t : tables_) {
            if (t.id != id) continue;
            t.get(names, cols);
            return true;
        }
        return false;
    }

private:
    std::vector<Table> tables_;
    std::vector<Param> params_;
    std::vector<Scalar> scalars_;
    std::vector<SeriesOut> series_;
    std::function<void()> onChange_;
};

}  // namespace pl
