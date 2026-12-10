// V2 : fichier de projet. Une expérience = une simulation, des réglages, une durée et les grandeurs à relever.
// Sert à l'enregistrement dans l'éditeur et au mode sans fenêtre (`--run projet.json --export dossier/`).
#pragma once

#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "physicslab/core/Json.hpp"
#include "physicslab/core/BlockDiagram.hpp"
#include "physicslab/core/Registry.hpp"
#include "physicslab/core/Scene.hpp"

namespace pl {

struct Project {
    int sim = 0;                                        // numéro de --sim (1..27)
    int level = 0;                                      // 1..6 ; 0 : non précisé
    std::vector<std::pair<std::string, double>> params;  // identifiants du registre
    int frames = 600;                                   // mode sans fenêtre : nombre d'images simulées
    double frame = 1.0 / 60.0;                          // durée d'une image (s)
    bool hasScene = false;                              // V3 : particules de l'éditeur de scène
    Scene scene;
    bool hasDiagram = false;                            // V4 : diagramme de blocs
    BlockDiagram diagram;
    std::vector<std::string> series, scalars, tables;   // grandeurs à exporter
};

inline bool parseProject(const std::string& text, Project& out, std::string& error) {
    Json j;
    if (!parseJson(text, j, error)) return false;
    if (j.type != Json::Object) { error = "le projet doit être un objet JSON"; return false; }
    out = Project{};
    const auto number = [&](const Json* v, const char* name, double& dst) {
        if (!v) return true;
        if (v->type != Json::Number) { error = std::string("« ") + name + " » doit être un nombre"; return false; }
        dst = v->n;
        return true;
    };
    const auto names = [&](const Json* v, const char* name, std::vector<std::string>& dst) {
        if (!v) return true;
        if (v->type != Json::Array) { error = std::string("« ") + name + " » doit être un tableau"; return false; }
        for (const Json& e : v->a) {
            if (e.type != Json::String) { error = std::string("« ") + name + " » ne contient que des chaînes"; return false; }
            dst.push_back(e.s);
        }
        return true;
    };
    double sim = 0, level = 0, frames = out.frames, frame = out.frame;
    if (!j.find("sim")) { error = "« sim » manque"; return false; }
    if (!number(j.find("sim"), "sim", sim) || !number(j.find("level"), "level", level) || !number(j.find("frames"), "frames", frames) ||
        !number(j.find("frame"), "frame", frame))
        return false;
    if (sim < 1 || sim > 27 || sim != std::floor(sim)) { error = "« sim » doit être un entier de 1 à 27"; return false; }
    if (level != 0 && (level < 1 || level > 6 || level != std::floor(level))) { error = "« level » doit être un entier de 1 à 6"; return false; }
    if (frames < 1 || frames > 10000000 || frames != std::floor(frames)) { error = "« frames » doit être un entier positif"; return false; }
    if (!(frame > 0.0 && frame <= 1.0)) { error = "« frame » doit être dans ]0, 1] s"; return false; }
    out.sim = static_cast<int>(sim);
    out.level = static_cast<int>(level);
    out.frames = static_cast<int>(frames);
    out.frame = frame;
    if (const Json* p = j.find("params")) {
        if (p->type != Json::Object) { error = "« params » doit être un objet"; return false; }
        for (const auto& kv : p->o) {
            if (kv.second.type != Json::Number) { error = "le paramètre « " + kv.first + " » doit être un nombre"; return false; }
            out.params.emplace_back(kv.first, kv.second.n);
        }
    }
    if (const Json* sc = j.find("scene")) {
        if (!sceneFromJson(*sc, out.scene, error)) return false;
        out.hasScene = true;
    }
    if (const Json* dg = j.find("diagram")) {
        if (!diagramFromJson(*dg, out.diagram, error)) return false;
        out.hasDiagram = true;
    }
    return names(j.find("series"), "series", out.series) && names(j.find("scalars"), "scalars", out.scalars) &&
           names(j.find("tables"), "tables", out.tables);
}

namespace detail {
inline std::string quoted(const std::string& s) {
    std::string r = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') { r += '\\'; r += c; }
        else if (c == '\n') r += "\\n";
        else r += c;
    }
    return r + "\"";
}
inline std::string list(const std::vector<std::string>& v) {
    std::string r = "[";
    for (std::size_t k = 0; k < v.size(); ++k) r += (k ? ", " : "") + quoted(v[k]);
    return r + "]";
}
}  // namespace detail

inline std::string projectToJson(const Project& p) {
    char buf[64];
    std::string s = "{\n  \"version\": 1,\n";
    s += "  \"sim\": " + std::to_string(p.sim) + ",\n";
    if (p.level) s += "  \"level\": " + std::to_string(p.level) + ",\n";
    s += "  \"params\": {";
    for (std::size_t k = 0; k < p.params.size(); ++k) {
        std::snprintf(buf, sizeof buf, "%.17g", p.params[k].second);
        s += std::string(k ? ", " : "") + detail::quoted(p.params[k].first) + ": " + buf;
    }
    s += "},\n";
    if (p.hasScene) s += "  \"scene\": " + sceneToJson(p.scene) + ",\n";
    if (p.hasDiagram) s += "  \"diagram\": " + diagramToJson(p.diagram) + ",\n";
    s += "  \"frames\": " + std::to_string(p.frames) + ",\n";
    std::snprintf(buf, sizeof buf, "%.17g", p.frame);
    s += std::string("  \"frame\": ") + buf + ",\n";
    s += "  \"series\": " + detail::list(p.series) + ",\n  \"scalars\": " + detail::list(p.scalars) + ",\n  \"tables\": " + detail::list(p.tables) + "\n}\n";
    return s;
}

// Applique les réglages du projet ; renvoie les identifiants que le registre ne connaît pas.
inline std::vector<std::string> applyParams(Registry& registry, const Project& p) {
    std::vector<std::string> unknown;
    for (const auto& kv : p.params)
        if (!registry.set(kv.first, kv.second)) unknown.push_back(kv.first);
    return unknown;
}

// Réglages actuels du registre, pour enregistrer un projet.
inline std::vector<std::pair<std::string, double>> currentParams(const Registry& registry) {
    std::vector<std::pair<std::string, double>> v;
    for (const Param& p : registry.params()) v.emplace_back(p.id, Registry::read(p));
    return v;
}

}  // namespace pl
