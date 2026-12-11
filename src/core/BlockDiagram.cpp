#include "physicslab/core/BlockDiagram.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pl {

namespace {
const BlockTypeInfo kInfo[] = {
    {"const", "Constante", 0, 1, {"valeur", "", ""}, {1.0, 0.0, 0.0}},
    {"step", "Échelon", 0, 2, {"instant", "hauteur", ""}, {1.0, 1.0, 0.0}},
    {"sine", "Sinusoïde", 0, 3, {"amplitude", "pulsation", "phase"}, {1.0, 1.0, 0.0}},
    {"gain", "Gain", 1, 1, {"k", "", ""}, {1.0, 0.0, 0.0}},
    {"sum", "Somme", 3, 3, {"signe 1", "signe 2", "signe 3"}, {1.0, -1.0, 0.0}},
    {"product", "Produit", 2, 0, {"", "", ""}, {0.0, 0.0, 0.0}},
    {"integrator", "Intégrateur", 1, 1, {"valeur initiale", "", ""}, {0.0, 0.0, 0.0}},
    {"saturation", "Saturation", 1, 2, {"min", "max", ""}, {-1.0, 1.0, 0.0}},
    {"scope", "Oscilloscope", 1, 0, {"", "", ""}, {0.0, 0.0, 0.0}},
};
static_assert(sizeof(kInfo) / sizeof(kInfo[0]) == static_cast<std::size_t>(BlockType::Count), "une fiche par type de bloc");
}  // namespace

const BlockTypeInfo& blockTypeInfo(BlockType t) { return kInfo[static_cast<int>(t)]; }

bool blockTypeFromKey(const std::string& key, BlockType& out) {
    for (int i = 0; i < static_cast<int>(BlockType::Count); ++i)
        if (key == kInfo[i].key) { out = static_cast<BlockType>(i); return true; }
    return false;
}

int BlockDiagram::nextId() const {
    int m = 0;
    for (const Block& b : blocks) m = std::max(m, b.id);
    return m + 1;
}

Block& BlockDiagram::add(BlockType t, const std::string& name, float x, float y) {
    Block b;
    b.id = nextId();
    b.type = t;
    b.name = name;
    for (int i = 0; i < 3; ++i) b.p[i] = blockTypeInfo(t).defaults[i];
    b.x = x;
    b.y = y;
    blocks.push_back(b);
    return blocks.back();
}

const Block* BlockDiagram::find(int id) const {
    for (const Block& b : blocks) if (b.id == id) return &b;
    return nullptr;
}
Block* BlockDiagram::find(int id) {
    for (Block& b : blocks) if (b.id == id) return &b;
    return nullptr;
}

void BlockDiagram::remove(int id) {
    blocks.erase(std::remove_if(blocks.begin(), blocks.end(), [id](const Block& b) { return b.id == id; }), blocks.end());
    wires.erase(std::remove_if(wires.begin(), wires.end(), [id](const Wire& w) { return w.from == id || w.to == id; }), wires.end());
}

void BlockDiagram::disconnect(int to, int port) {
    wires.erase(std::remove_if(wires.begin(), wires.end(), [&](const Wire& w) { return w.to == to && w.port == port; }), wires.end());
}

void BlockDiagram::connect(int from, int to, int port) {
    disconnect(to, port);
    wires.push_back({from, to, port});
}

// ------------------------------- JSON --------------------------------

std::string diagramToJson(const BlockDiagram& d) {
    char b[200];
    std::string out = "{\n    \"blocks\": [";
    for (std::size_t k = 0; k < d.blocks.size(); ++k) {
        const Block& bl = d.blocks[k];
        std::string name = "\"";
        for (const char c : bl.name) { if (c == '"' || c == '\\') name += '\\'; name += c; }
        name += "\"";
        std::snprintf(b, sizeof b, "\"id\": %d, \"p\": [%.17g, %.17g, %.17g], \"x\": %.1f, \"y\": %.1f", bl.id, bl.p[0], bl.p[1], bl.p[2], bl.x, bl.y);
        out += std::string(k ? ",\n      " : "\n      ") + "{\"type\": \"" + blockTypeInfo(bl.type).key + "\", \"name\": " + name + ", " + b + "}";
    }
    out += d.blocks.empty() ? "],\n    \"wires\": [" : "\n    ],\n    \"wires\": [";
    for (std::size_t k = 0; k < d.wires.size(); ++k) {
        std::snprintf(b, sizeof b, "{\"from\": %d, \"to\": %d, \"port\": %d}", d.wires[k].from, d.wires[k].to, d.wires[k].port);
        out += std::string(k ? ",\n      " : "\n      ") + b;
    }
    out += d.wires.empty() ? "]\n  }" : "\n    ]\n  }";
    return out;
}

bool diagramFromJson(const Json& j, BlockDiagram& d, std::string& error) {
    if (j.type != Json::Object) { error = "« diagram » doit être un objet"; return false; }
    BlockDiagram out;
    const Json* blocks = j.find("blocks");
    if (!blocks || blocks->type != Json::Array) { error = "« blocks » doit être un tableau"; return false; }
    if (blocks->a.size() > 2000) { error = "diagramme trop grand"; return false; }
    for (const Json& e : blocks->a) {
        if (e.type != Json::Object) { error = "un bloc doit être un objet"; return false; }
        Block b;
        const Json* type = e.find("type");
        if (!type || type->type != Json::String || !blockTypeFromKey(type->s, b.type)) { error = "type de bloc inconnu"; return false; }
        const Json* id = e.find("id");
        if (!id || id->type != Json::Number || id->n < 1 || id->n != std::floor(id->n)) { error = "« id » doit être un entier positif"; return false; }
        b.id = static_cast<int>(id->n);
        if (out.find(b.id)) { error = "identifiant de bloc en double"; return false; }
        for (int i = 0; i < 3; ++i) b.p[i] = blockTypeInfo(b.type).defaults[i];
        if (const Json* n = e.find("name")) { if (n->type != Json::String) { error = "« name » doit être une chaîne"; return false; } b.name = n->s; }
        if (const Json* p = e.find("p")) {
            if (p->type != Json::Array || p->a.size() > 3) { error = "« p » doit être un tableau de 3 nombres au plus"; return false; }
            for (std::size_t i = 0; i < p->a.size(); ++i) {
                if (p->a[i].type != Json::Number) { error = "« p » ne contient que des nombres"; return false; }
                b.p[i] = p->a[i].n;
            }
        }
        if (const Json* x = e.find("x")) { if (x->type != Json::Number) { error = "« x » doit être un nombre"; return false; } b.x = static_cast<float>(x->n); }
        if (const Json* y = e.find("y")) { if (y->type != Json::Number) { error = "« y » doit être un nombre"; return false; } b.y = static_cast<float>(y->n); }
        out.blocks.push_back(b);
    }
    if (const Json* wires = j.find("wires")) {
        if (wires->type != Json::Array) { error = "« wires » doit être un tableau"; return false; }
        for (const Json& e : wires->a) {
            const Json* f = e.find("from");
            const Json* t = e.find("to");
            const Json* p = e.find("port");
            if (e.type != Json::Object || !f || !t || f->type != Json::Number || t->type != Json::Number || (p && p->type != Json::Number)) {
                error = "un fil doit avoir « from », « to » et « port » numériques";
                return false;
            }
            const Block* src = out.find(static_cast<int>(f->n));
            const Block* dst = out.find(static_cast<int>(t->n));
            const int port = p ? static_cast<int>(p->n) : 0;
            if (!src || !dst) { error = "un fil relie un bloc qui n'existe pas"; return false; }
            if (src->type == BlockType::Scope) { error = "un oscilloscope n'a pas de sortie"; return false; }
            if (port < 0 || port >= blockTypeInfo(dst->type).inputs) { error = "numéro d'entrée invalide"; return false; }
            out.connect(src->id, dst->id, port);
        }
    }
    d = std::move(out);
    return true;
}

// ------------------------------ calcul --------------------------------

BlockSim::BlockSim(const BlockDiagram& d) : d_(d) {
    const int n = static_cast<int>(d_.blocks.size());
    const auto indexOf = [&](int id) {
        for (int i = 0; i < n; ++i) if (d_.blocks[i].id == id) return i;
        return -1;
    };
    inputs_.assign(n, {});
    stateOf_.assign(n, -1);
    out_.assign(n, 0.0);
    for (int i = 0; i < n; ++i) inputs_[i].assign(blockTypeInfo(d_.blocks[i].type).inputs, -1);
    for (const Wire& w : d_.wires) {
        const int s = indexOf(w.from), t = indexOf(w.to);
        if (s < 0 || t < 0 || w.port < 0 || w.port >= static_cast<int>(inputs_[t].size()) || d_.blocks[s].type == BlockType::Scope) {
            error_ = "fil invalide dans le diagramme";
            return;
        }
        inputs_[t][w.port] = s;
    }
    for (int i = 0; i < n; ++i) {
        if (d_.blocks[i].type == BlockType::Integrator) {
            stateOf_[i] = static_cast<int>(integrators_.size());
            integrators_.push_back(i);
            y_.push_back(d_.blocks[i].p[0]);
        }
        for (std::size_t p = 0; p < inputs_[i].size(); ++p) {
            // un signe nul de la somme désactive son entrée : pas d'avertissement
            const bool unused = d_.blocks[i].type == BlockType::Sum && d_.blocks[i].p[p] == 0.0;
            if (inputs_[i][p] < 0 && !unused) warnings_.push_back("l'entrée " + std::to_string(p + 1) + " de « " + d_.blocks[i].name + " » n'est pas branchée (0)");
        }
    }
    // ordre de calcul : les intégrateurs ont leur sortie connue ; les autres blocs attendent leurs sources non intégratrices
    std::vector<int> pending(n, 0);
    std::vector<bool> done(n, false);
    for (int i = 0; i < n; ++i) {
        if (d_.blocks[i].type == BlockType::Integrator) { done[i] = true; continue; }
        for (const int s : inputs_[i]) if (s >= 0 && d_.blocks[s].type != BlockType::Integrator) ++pending[i];
    }
    bool progress = true;
    while (progress) {
        progress = false;
        for (int i = 0; i < n; ++i) {
            if (done[i] || pending[i] > 0) continue;
            done[i] = true;
            order_.push_back(i);
            progress = true;
            for (int k = 0; k < n; ++k)
                for (const int s : inputs_[k])
                    if (s == i && !done[k] && d_.blocks[k].type != BlockType::Integrator) --pending[k];
        }
    }
    for (int i = 0; i < n; ++i)
        if (!done[i]) {
            error_ = "boucle algébrique : « " + d_.blocks[i].name + " » dépend d'elle-même sans passer par un intégrateur";
            return;
        }
    f_ = [this](double t, const State& y, State& dydt) {
        eval(t, y);
        for (std::size_t k = 0; k < integrators_.size(); ++k) {
            const int s = inputs_[integrators_[k]][0];
            dydt[k] = s >= 0 ? out_[s] : 0.0;
        }
    };
}

void BlockSim::eval(double t, const State& y) {
    for (std::size_t k = 0; k < integrators_.size(); ++k) out_[integrators_[k]] = y[k];
    for (const int i : order_) {
        const Block& b = d_.blocks[i];
        const auto in = [&](int p) { const int s = inputs_[i][p]; return s >= 0 ? out_[s] : 0.0; };
        double v = 0.0;
        switch (b.type) {
            case BlockType::Constant: v = b.p[0]; break;
            case BlockType::Step: v = t >= b.p[0] ? b.p[1] : 0.0; break;
            case BlockType::Sine: v = b.p[0] * std::sin(b.p[1] * t + b.p[2]); break;
            case BlockType::Gain: v = b.p[0] * in(0); break;
            case BlockType::Sum: v = b.p[0] * in(0) + b.p[1] * in(1) + b.p[2] * in(2); break;
            case BlockType::Product: v = in(0) * in(1); break;
            case BlockType::Saturation: v = std::clamp(in(0), std::min(b.p[0], b.p[1]), std::max(b.p[0], b.p[1])); break;
            case BlockType::Scope: v = in(0); break;
            case BlockType::Integrator: case BlockType::Count: break;
        }
        out_[i] = v;
    }
}

void BlockSim::step(double dt) {
    if (!ok()) return;
    rk4_.step(f_, time_, y_, dt);
    time_ += dt;
}

double BlockSim::output(int blockId) {
    if (!ok()) return 0.0;
    eval(time_, y_);
    for (std::size_t i = 0; i < d_.blocks.size(); ++i)
        if (d_.blocks[i].id == blockId) return out_[i];
    return 0.0;
}

}  // namespace pl
