// V0 : registre de grandeurs. Un module y déclare ses paramètres (ce qu'on peut régler) et ses sorties
// (ce qu'on peut mesurer) ; l'éditeur (panneaux génériques, projets, mode sans fenêtre) ne parle qu'à lui.
// Sans dépendance à l'interface : testable sans fenêtre. Les pointeurs visent des membres du module,
// qui ne doit donc ni être copié ni déplacé après l'enregistrement.
#pragma once

#include <algorithm>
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
    double* value = nullptr;
    double lo = 0.0, hi = 1.0;
    bool logScale = false;
    bool resets = true;                          // un changement redémarre la simulation
    Level minLevel = Level::Vulgarisation;       // premier niveau où le réglage est offert
    int decimals = 2;
    std::function<bool()> enabled{};             // vide : toujours actif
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

class Registry {
public:
    void addParam(Param p) { params_.push_back(std::move(p)); }
    void addScalar(Scalar s) { scalars_.push_back(std::move(s)); }
    void addSeries(SeriesOut s) { series_.push_back(std::move(s)); }
    void onChange(std::function<void()> f) { onChange_ = std::move(f); }

    const std::vector<Param>& params() const { return params_; }
    const std::vector<Scalar>& scalars() const { return scalars_; }
    const std::vector<SeriesOut>& series() const { return series_; }

    static bool visible(const Param& p, Level level) {
        return atLeast(level, p.minLevel) && (!p.enabled || p.enabled());
    }

    // Règle un paramètre par son identifiant, borné à [lo, hi]. Faux si l'identifiant est inconnu.
    bool set(const std::string& id, double v) {
        for (Param& p : params_) {
            if (p.id != id) continue;
            *p.value = std::clamp(v, p.lo, p.hi);
            if (p.resets && onChange_) onChange_();
            return true;
        }
        return false;
    }

    // Valeur d'un paramètre ou d'une sortie scalaire.
    std::optional<double> get(const std::string& id) const {
        for (const Param& p : params_) if (p.id == id) return *p.value;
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

private:
    std::vector<Param> params_;
    std::vector<Scalar> scalars_;
    std::vector<SeriesOut> series_;
    std::function<void()> onChange_;
};

}  // namespace pl
