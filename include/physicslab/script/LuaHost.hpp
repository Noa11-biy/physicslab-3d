// V5 : scripts Lua pour piloter une simulation. Le script voit une table `sim` (réglages, mesures, courbes, tableaux, avance du temps, export CSV)
// construite sur le registre de grandeurs : ce que l'éditeur sait faire à la souris, un script le fait par le texte.
// Bac à sable : seulement base (sans dofile ni loadfile), table, string, math, utf8 ; pas de fichiers ni de système, sauf sim.csv (chemin relatif).
// Limites : 50 millions d'instructions Lua et 128 Mo par exécution.
#pragma once

#include <string>

#include "physicslab/core/Registry.hpp"
#include "physicslab/core/Scene.hpp"

struct lua_State;

namespace pl {

// Ce que le script peut manipuler. La fenêtre et le mode sans fenêtre fournissent chacun la leur.
class ScriptTarget {
public:
    virtual ~ScriptTarget() = default;
    virtual Registry* registry() = 0;                // nullptr : pas de simulation choisie, ou pas de registre
    virtual bool select(int sim) = 0;                // choisit la simulation (1..27)
    virtual void run(int frames, double frameSeconds) = 0;
    virtual void reset() = 0;
    virtual Scene* scene() { return nullptr; }
    virtual void sceneEdited() {}
};

class LuaHost {
public:
    explicit LuaHost(ScriptTarget& target);
    ~LuaHost();
    LuaHost(const LuaHost&) = delete;
    LuaHost& operator=(const LuaHost&) = delete;

    // Exécute le code. Faux en cas d'erreur (message dans error()). Le texte de print() s'accumule dans output().
    bool run(const std::string& code, const std::string& chunkName = "script");
    const std::string& output() const { return output_; }
    const std::string& error() const { return error_; }
    void clearOutput() { output_.clear(); }

    // interne : appelés par les fonctions Lua
    ScriptTarget& target() { return target_; }
    void append(const std::string& text) { output_ += text; }
    std::size_t memoryUsed = 0;

private:
    ScriptTarget& target_;
    lua_State* L_ = nullptr;
    std::string output_, error_;
};

}  // namespace pl
