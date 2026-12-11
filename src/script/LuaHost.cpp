#include "physicslab/script/LuaHost.hpp"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <vector>

extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}

#include "physicslab/core/Export.hpp"

namespace pl {
namespace {

constexpr std::size_t kMemoryLimit = 128u * 1024u * 1024u;
constexpr int kInstructionLimit = 50000;   // en milliers d'instructions (le crochet est appelé toutes les 1000)
constexpr int kMaxFrames = 2000000;

LuaHost& host(lua_State* L) { return *static_cast<LuaHost*>(lua_touserdata(L, lua_upvalueindex(1))); }

Registry& registryOrError(lua_State* L) {
    Registry* r = host(L).target().registry();
    if (!r) luaL_error(L, "aucune simulation avec registre n'est choisie : appelle sim.select(n) (1 à 27)");
    return *r;
}

int luaPrint(lua_State* L) {
    LuaHost& h = host(L);
    const int n = lua_gettop(L);
    for (int i = 1; i <= n; ++i) {
        size_t len = 0;
        const char* s = luaL_tolstring(L, i, &len);
        if (i > 1) h.append("\t");
        h.append(std::string(s, len));
        lua_pop(L, 1);
    }
    h.append("\n");
    return 0;
}

int simSelect(lua_State* L) {
    const int n = static_cast<int>(luaL_checkinteger(L, 1));
    lua_pushboolean(L, host(L).target().select(n));
    return 1;
}

int simGet(lua_State* L) {
    const std::optional<double> v = registryOrError(L).get(luaL_checkstring(L, 1));
    if (v) lua_pushnumber(L, *v);
    else lua_pushnil(L);
    return 1;
}

int simSet(lua_State* L) {
    const std::string id = luaL_checkstring(L, 1);
    const double v = luaL_checknumber(L, 2);
    lua_pushboolean(L, registryOrError(L).set(id, v));
    return 1;
}

int simReset(lua_State* L) {
    registryOrError(L);
    host(L).target().reset();
    return 0;
}

int simRun(lua_State* L) {
    const lua_Integer frames = luaL_checkinteger(L, 1);
    const double frame = luaL_optnumber(L, 2, 1.0 / 60.0);
    registryOrError(L);
    if (frames < 0 || frames > kMaxFrames) luaL_error(L, "frames doit être entre 0 et %d", kMaxFrames);
    if (!(frame > 0.0 && frame <= 1.0)) luaL_error(L, "la durée d'une image doit être dans ]0, 1] s");
    host(L).target().run(static_cast<int>(frames), frame);
    return 0;
}

void pushArray(lua_State* L, const std::vector<double>& v) {
    lua_createtable(L, static_cast<int>(v.size()), 0);
    for (std::size_t i = 0; i < v.size(); ++i) {
        lua_pushnumber(L, v[i]);
        lua_rawseti(L, -2, static_cast<lua_Integer>(i + 1));
    }
}

int simSeries(lua_State* L) {
    std::vector<double> x, y;
    if (!registryOrError(L).series(luaL_checkstring(L, 1), x, y)) return luaL_error(L, "courbe inconnue : %s", lua_tostring(L, 1));
    pushArray(L, x);
    pushArray(L, y);
    return 2;
}

int simTable(lua_State* L) {
    std::vector<std::string> names;
    std::vector<std::vector<double>> cols;
    if (!registryOrError(L).table(luaL_checkstring(L, 1), names, cols)) return luaL_error(L, "tableau inconnu : %s", lua_tostring(L, 1));
    lua_createtable(L, 0, static_cast<int>(names.size()));
    for (std::size_t c = 0; c < names.size() && c < cols.size(); ++c) {
        pushArray(L, cols[c]);
        lua_setfield(L, -2, names[c].c_str());
    }
    return 1;
}

int simList(lua_State* L) {
    Registry& r = registryOrError(L);
    const auto list = [&](const char* key, auto&& ids) {
        lua_createtable(L, static_cast<int>(ids.size()), 0);
        for (std::size_t i = 0; i < ids.size(); ++i) {
            lua_pushstring(L, ids[i].c_str());
            lua_rawseti(L, -2, static_cast<lua_Integer>(i + 1));
        }
        lua_setfield(L, -2, key);
    };
    std::vector<std::string> p, sc, se, ta;
    for (const Param& x : r.params()) p.push_back(x.id);
    for (const Scalar& x : r.scalars()) sc.push_back(x.id);
    for (const SeriesOut& x : r.series()) se.push_back(x.id);
    for (const Table& x : r.tables()) ta.push_back(x.id);
    lua_createtable(L, 0, 4);
    list("params", p);
    list("scalars", sc);
    list("series", se);
    list("tables", ta);
    return 1;
}

int simParams(lua_State* L) {
    Registry& r = registryOrError(L);
    lua_createtable(L, static_cast<int>(r.params().size()), 0);
    lua_Integer k = 1;
    for (const Param& p : r.params()) {
        lua_createtable(L, 0, 7);
        lua_pushstring(L, p.id.c_str()); lua_setfield(L, -2, "id");
        lua_pushstring(L, p.label.c_str()); lua_setfield(L, -2, "label");
        lua_pushstring(L, p.unit.c_str()); lua_setfield(L, -2, "unit");
        lua_pushnumber(L, Registry::read(p)); lua_setfield(L, -2, "value");
        lua_pushnumber(L, p.lo); lua_setfield(L, -2, "min");
        lua_pushnumber(L, p.hi); lua_setfield(L, -2, "max");
        lua_rawseti(L, -2, k++);
    }
    return 1;
}

// Chemin relatif sans « .. » ni lecteur : un script ne sort pas du dossier courant.
bool safePath(const std::string& p) {
    if (p.empty() || p[0] == '/' || p[0] == '\\' || p.find(':') != std::string::npos || p.find("..") != std::string::npos) return false;
    return true;
}

int simCsv(lua_State* L) {
    const std::string path = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);
    if (!safePath(path)) return luaL_error(L, "chemin refusé (relatif au dossier courant, sans « .. » ni lecteur) : %s", path.c_str());
    Registry& r = registryOrError(L);
    std::vector<NamedSeries> list;
    const int n = static_cast<int>(luaL_len(L, 2));
    for (int i = 1; i <= n; ++i) {
        lua_rawgeti(L, 2, i);
        const std::string id = luaL_checkstring(L, -1);
        lua_pop(L, 1);
        NamedSeries s;
        s.id = id;
        if (!r.series(id, s.x, s.y)) return luaL_error(L, "courbe inconnue : %s", id.c_str());
        list.push_back(std::move(s));
    }
    std::ofstream f(path, std::ios::binary);
    if (!f) return luaL_error(L, "impossible d'écrire %s", path.c_str());
    f << seriesToCsv(list);
    return 0;
}

double numberField(lua_State* L, int idx, const char* key, double fallback) {
    lua_getfield(L, idx, key);
    const double v = lua_isnil(L, -1) ? fallback : luaL_checknumber(L, -1);
    lua_pop(L, 1);
    return v;
}

void vectorField(lua_State* L, int idx, const char* key, double* out) {
    lua_getfield(L, idx, key);
    if (!lua_isnil(L, -1)) {
        luaL_checktype(L, -1, LUA_TTABLE);
        for (int c = 0; c < 3; ++c) {
            lua_rawgeti(L, -1, c + 1);
            out[c] = lua_isnil(L, -1) ? 0.0 : luaL_checknumber(L, -1);
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);
}

int simSceneClear(lua_State* L) {
    Scene* s = host(L).target().scene();
    if (!s) return luaL_error(L, "la simulation choisie n'a pas de scène de particules (sim.select(26))");
    s->particles.clear();
    host(L).target().sceneEdited();
    return 0;
}

// sim.add_particle{ name = "p", m = 1, q = 0, x = {0, 0, 0}, v = {0, 1, 0} }
int simAddParticle(lua_State* L) {
    Scene* s = host(L).target().scene();
    if (!s) return luaL_error(L, "la simulation choisie n'a pas de scène de particules (sim.select(26))");
    luaL_checktype(L, 1, LUA_TTABLE);
    if (s->particles.size() >= 5000) return luaL_error(L, "scène trop grande (5000 particules au plus)");
    SceneParticle p;
    lua_getfield(L, 1, "name");
    p.name = lua_isnil(L, -1) ? "particule " + std::to_string(s->particles.size() + 1) : std::string(luaL_checkstring(L, -1));
    lua_pop(L, 1);
    p.mass = numberField(L, 1, "m", 1.0);
    p.charge = numberField(L, 1, "q", 0.0);
    if (!(p.mass > 0.0)) return luaL_error(L, "la masse doit être positive");
    vectorField(L, 1, "x", p.position);
    vectorField(L, 1, "v", p.velocity);
    s->particles.push_back(p);
    host(L).target().sceneEdited();
    return 0;
}

void* limitedAlloc(void* ud, void* ptr, size_t osize, size_t nsize) {
    LuaHost* h = static_cast<LuaHost*>(ud);
    if (nsize == 0) {
        h->memoryUsed -= ptr ? osize : 0;
        std::free(ptr);
        return nullptr;
    }
    const std::size_t old = ptr ? osize : 0;
    if (h->memoryUsed - old + nsize > kMemoryLimit) return nullptr;   // Lua lève « not enough memory »
    void* q = std::realloc(ptr, nsize);
    if (q) h->memoryUsed = h->memoryUsed - old + nsize;
    return q;
}

void instructionHook(lua_State* L, lua_Debug*) {
    lua_getfield(L, LUA_REGISTRYINDEX, "pl_budget");
    int budget = static_cast<int>(lua_tointeger(L, -1)) - 1;
    lua_pop(L, 1);
    lua_pushinteger(L, budget);
    lua_setfield(L, LUA_REGISTRYINDEX, "pl_budget");
    if (budget <= 0) luaL_error(L, "script trop long (plus de 50 millions d'instructions)");
}

}  // namespace

LuaHost::LuaHost(ScriptTarget& target) : target_(target) {
    L_ = lua_newstate(limitedAlloc, this);
    // bibliothèques sûres seulement
    const luaL_Reg libs[] = {{LUA_GNAME, luaopen_base}, {LUA_TABLIBNAME, luaopen_table}, {LUA_STRLIBNAME, luaopen_string},
                             {LUA_MATHLIBNAME, luaopen_math}, {LUA_UTF8LIBNAME, luaopen_utf8}};
    for (const luaL_Reg& l : libs) {
        luaL_requiref(L_, l.name, l.func, 1);
        lua_pop(L_, 1);
    }
    for (const char* banned : {"dofile", "loadfile", "print"}) {
        lua_pushnil(L_);
        lua_setglobal(L_, banned);
    }
    lua_pushlightuserdata(L_, this);
    lua_pushcclosure(L_, luaPrint, 1);
    lua_setglobal(L_, "print");

    const luaL_Reg fns[] = {{"select", simSelect}, {"get", simGet}, {"set", simSet}, {"reset", simReset}, {"run", simRun},
                            {"series", simSeries}, {"table", simTable}, {"list", simList}, {"params", simParams}, {"csv", simCsv},
                            {"clear_scene", simSceneClear}, {"add_particle", simAddParticle}, {nullptr, nullptr}};
    lua_createtable(L_, 0, 12);
    for (const luaL_Reg* f = fns; f->name; ++f) {
        lua_pushlightuserdata(L_, this);
        lua_pushcclosure(L_, f->func, 1);
        lua_setfield(L_, -2, f->name);
    }
    lua_setglobal(L_, "sim");
}

LuaHost::~LuaHost() {
    if (L_) lua_close(L_);
}

bool LuaHost::run(const std::string& code, const std::string& chunkName) {
    error_.clear();
    lua_pushinteger(L_, kInstructionLimit);
    lua_setfield(L_, LUA_REGISTRYINDEX, "pl_budget");
    lua_sethook(L_, instructionHook, LUA_MASKCOUNT, 1000);
    bool ok = luaL_loadbuffer(L_, code.data(), code.size(), chunkName.c_str()) == LUA_OK && lua_pcall(L_, 0, 0, 0) == LUA_OK;
    lua_sethook(L_, nullptr, 0, 0);
    if (!ok) {
        error_ = lua_tostring(L_, -1) ? lua_tostring(L_, -1) : "erreur inconnue";
        lua_pop(L_, 1);
    }
    return ok;
}

}  // namespace pl
