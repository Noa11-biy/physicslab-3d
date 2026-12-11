// V3 : scène de particules de l'éditeur. Une scène = des particules (masse, charge, position, vitesse) et les lois qui les font
// interagir (gravitation et/ou Coulomb). C'est un jeu de conditions initiales : le calcul est dans SceneSystem.
#pragma once

#include <string>
#include <vector>

#include "physicslab/core/Json.hpp"

namespace pl {

struct SceneParticle {
    std::string name = "particule";
    double mass = 1.0;
    double charge = 0.0;
    double position[3] = {0.0, 0.0, 0.0};
    double velocity[3] = {0.0, 0.0, 0.0};
};

struct Scene {
    std::vector<SceneParticle> particles;
    bool gravity = true;
    bool coulomb = true;
    double G = 1.0;           // unités normalisées par défaut
    double k = 1.0;
    double softening = 0.02;  // adoucissement de Plummer
};

namespace detail {
inline std::string sceneQuoted(const std::string& s) {
    std::string r = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') { r += '\\'; r += c; }
        else if (c == '\n') r += "\\n";
        else r += c;
    }
    return r + "\"";
}
inline std::string vec3Json(const double* v) {
    char b[120];
    std::snprintf(b, sizeof b, "[%.17g, %.17g, %.17g]", v[0], v[1], v[2]);
    return b;
}
}  // namespace detail

inline std::string sceneToJson(const Scene& s) {
    char b[100];
    std::string out = "[";
    for (std::size_t k = 0; k < s.particles.size(); ++k) {
        const SceneParticle& p = s.particles[k];
        out += k ? ",\n    " : "\n    ";
        std::snprintf(b, sizeof b, "\"m\": %.17g, \"q\": %.17g", p.mass, p.charge);
        out += "{\"name\": " + detail::sceneQuoted(p.name) + ", " + b + ", \"x\": " + detail::vec3Json(p.position) +
               ", \"v\": " + detail::vec3Json(p.velocity) + "}";
    }
    return out + (s.particles.empty() ? "]" : "\n  ]");
}

// `j` : le tableau des particules. Les anciennes particules sont remplacées ; en cas d'erreur la scène n'est pas modifiée.
inline bool sceneFromJson(const Json& j, Scene& scene, std::string& error) {
    if (j.type != Json::Array) { error = "« scene » doit être un tableau de particules"; return false; }
    if (j.a.size() > 5000) { error = "scène trop grande (plus de 5000 particules)"; return false; }
    std::vector<SceneParticle> out;
    for (const Json& e : j.a) {
        if (e.type != Json::Object) { error = "une particule doit être un objet"; return false; }
        SceneParticle p;
        if (const Json* v = e.find("name")) {
            if (v->type != Json::String) { error = "« name » doit être une chaîne"; return false; }
            p.name = v->s;
        }
        const auto num = [&](const char* key, double& dst) {
            const Json* v = e.find(key);
            if (!v) return true;
            if (v->type != Json::Number) { error = std::string("« ") + key + " » doit être un nombre"; return false; }
            dst = v->n;
            return true;
        };
        const auto vec = [&](const char* key, double* dst) {
            const Json* v = e.find(key);
            if (!v) return true;
            if (v->type != Json::Array || v->a.size() != 3 || v->a[0].type != Json::Number || v->a[1].type != Json::Number || v->a[2].type != Json::Number) {
                error = std::string("« ") + key + " » doit être [x, y, z]";
                return false;
            }
            for (int c = 0; c < 3; ++c) dst[c] = v->a[c].n;
            return true;
        };
        if (!num("m", p.mass) || !num("q", p.charge) || !vec("x", p.position) || !vec("v", p.velocity)) return false;
        if (!(p.mass > 0.0)) { error = "la masse doit être positive"; return false; }
        out.push_back(std::move(p));
    }
    scene.particles = std::move(out);
    return true;
}

}  // namespace pl
