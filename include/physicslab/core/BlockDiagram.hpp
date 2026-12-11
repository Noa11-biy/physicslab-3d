// V4 : diagrammes de blocs façon Simulink. Un diagramme = des blocs (source, gain, somme, produit, intégrateur, saturation, oscilloscope)
// reliés par des fils (une sortie par bloc, des entrées numérotées). Les intégrateurs portent l'état : leurs sorties sont connues, ce qui
// permet les boucles de rétroaction (un ressort, un circuit RLC) ; une boucle sans intégrateur (boucle algébrique) est refusée.
// Le calcul intègre les états par RK4 à pas fixe.
#pragma once

#include <string>
#include <vector>

#include "physicslab/core/Json.hpp"
#include "physicslab/core/Solver.hpp"

namespace pl {

enum class BlockType { Constant, Step, Sine, Gain, Sum, Product, Integrator, Saturation, Scope, Count };

struct BlockTypeInfo {
    const char* key;                 // identifiant dans les fichiers
    const char* label;
    int inputs;
    int params;
    const char* paramNames[3];
    double defaults[3];
};

const BlockTypeInfo& blockTypeInfo(BlockType t);
bool blockTypeFromKey(const std::string& key, BlockType& out);

struct Block {
    int id = 0;
    BlockType type = BlockType::Gain;
    std::string name;
    double p[3] = {0, 0, 0};
    float x = 0.0f, y = 0.0f;        // position dans l'éditeur (pas de physique)
};

struct Wire {
    int from = 0;                    // id du bloc source (sa sortie)
    int to = 0;                      // id du bloc cible
    int port = 0;                    // numéro de l'entrée de la cible
};

struct BlockDiagram {
    std::vector<Block> blocks;
    std::vector<Wire> wires;

    int nextId() const;
    Block& add(BlockType t, const std::string& name, float x, float y);
    const Block* find(int id) const;
    Block* find(int id);
    void remove(int id);                                  // le bloc et ses fils
    void connect(int from, int to, int port);             // remplace le fil déjà branché sur cette entrée
    void disconnect(int to, int port);
};

std::string diagramToJson(const BlockDiagram& d);
bool diagramFromJson(const Json& j, BlockDiagram& d, std::string& error);   // d inchangé en cas d'erreur

// Calcul d'un diagramme. ok() faux : error() dit pourquoi (boucle algébrique, fil invalide).
class BlockSim {
public:
    explicit BlockSim(const BlockDiagram& d);

    bool ok() const { return error_.empty(); }
    const std::string& error() const { return error_; }
    const std::vector<std::string>& warnings() const { return warnings_; }   // entrées non branchées (valent 0)

    double time() const { return time_; }
    void step(double dt);
    double output(int blockId);          // sortie du bloc à l'instant courant (0 si inconnu)
    int stateCount() const { return static_cast<int>(y_.size()); }

private:
    void eval(double t, const State& y);
    BlockDiagram d_;
    std::string error_;
    std::vector<std::string> warnings_;
    std::vector<std::vector<int>> inputs_;   // par indice de bloc, par entrée : indice du bloc source ou -1
    std::vector<int> order_;                 // blocs non intégrateurs dans l'ordre de calcul
    std::vector<int> integrators_;           // indices des intégrateurs
    std::vector<int> stateOf_;               // indice de bloc -> indice d'état (-1 sinon)
    std::vector<double> out_;
    State y_;
    OdeFunction f_;
    RK4 rk4_;
    double time_ = 0.0;
};

}  // namespace pl
