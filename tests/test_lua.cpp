// V5 : scripts Lua (sans fenêtre) : API sim sur un registre factice, bac à sable, limites.
#include <cmath>
#include <cstdio>

#include "physicslab/script/LuaHost.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++failures; } } while (0)

// Un « ressort » minimal : x'' = -k x, avancé par pas d'image fixes (Verlet).
struct FakeTarget : pl::ScriptTarget {
    double k = 4.0, x = 1.0, v = 0.0, t = 0.0, speed = 1.0;
    std::vector<double> ts, xs;
    pl::Registry reg;
    pl::Scene sceneData;
    int selected = 0;
    bool edited = false;

    FakeTarget() {
        reg.onChange([this] { reset(); });
        reg.number("k", "g", "raideur", "", "N/m", &k, 0.1, 100.0);
        reg.addScalar({"t", "temps", "s", [this] { return t; }});
        reg.addSeries({"x", "position", "m", [this](std::vector<double>& a, std::vector<double>& b) { a = ts; b = xs; }});
        reg.addTable({"tab", "t", [this](std::vector<std::string>& n, std::vector<std::vector<double>>& c) { n = {"t", "x"}; c = {ts, xs}; }});
        reset();
    }
    pl::Registry* registry() override { return selected ? &reg : nullptr; }
    bool select(int sim) override { if (sim < 1 || sim > 27) return false; selected = sim; return true; }
    void reset() override { x = 1.0; v = 0.0; t = 0.0; ts = {0.0}; xs = {1.0}; }
    void run(int frames, double dt) override {
        for (int i = 0; i < frames; ++i) {
            const double a0 = -k * x;
            x += dt * v + 0.5 * dt * dt * a0;
            v += 0.5 * dt * (a0 - k * x);
            t += dt;
            ts.push_back(t);
            xs.push_back(x);
        }
    }
    pl::Scene* scene() override { return &sceneData; }
    void sceneEdited() override { edited = true; }
};

int main() {
    FakeTarget target;
    pl::LuaHost lua(target);

    // 1. sans simulation choisie : erreur claire ; select puis réglages, avance, mesures
    CHECK(!lua.run("sim.get('k')") && lua.error().find("sim.select") != std::string::npos);
    CHECK(lua.run("assert(sim.select(24)); assert(sim.set('k', 9)); sim.run(300, 0.001); print(sim.get('k'), sim.get('t'))") && lua.output() == "9.0\t0.3\n");
    // x(t) = cos(3 t) à t = 0,3 (Verlet, dt = 1e-3 : écart d'ordre dt²)
    CHECK(lua.run("local xs, ys = sim.series('x'); assert(#ys == 301); out = ys[#ys]; tt = xs[#xs]"));
    CHECK(lua.run("assert(math.abs(out - math.cos(3 * tt)) < 1e-5)"));
    // réglage hors bornes : borné ; inconnu : faux ; mesure inconnue : nil
    CHECK(lua.run("assert(sim.set('k', 1e9)); assert(sim.get('k') == 100); assert(not sim.set('zzz', 1)); assert(sim.get('zzz') == nil)"));
    // sim.set a redémarré la simulation (onChange), comme un curseur
    CHECK(lua.run("assert(sim.get('t') == 0)"));

    // 2. tableau, listes, paramètres
    CHECK(lua.run("sim.run(10, 0.01); local t = sim.table('tab'); assert(#t.t == 11 and #t.x == 11); local l = sim.list(); assert(l.params[1] == 'k' and l.series[1] == 'x' and l.tables[1] == 'tab'); "
                  "local p = sim.params()[1]; assert(p.id == 'k' and p.min == 0.1 and p.max == 100 and p.unit == 'N/m')"));
    CHECK(!lua.run("sim.series('inconnue')") && lua.error().find("courbe inconnue") != std::string::npos);

    // 3. bac à sable
    CHECK(!lua.run("os.execute('echo x')") && lua.error().find("os") != std::string::npos);
    CHECK(!lua.run("io.open('x', 'w')"));
    CHECK(!lua.run("dofile('x')"));
    CHECK(!lua.run("require('os')"));
    CHECK(!lua.run("debug.sethook()"));
    CHECK(!lua.run("sim.csv('../evil.csv', {'x'})") && lua.error().find("chemin refusé") != std::string::npos);
    CHECK(!lua.run("sim.csv('C:/evil.csv', {'x'})"));
    CHECK(!lua.run("sim.csv('/evil.csv', {'x'})"));

    // 4. limites : boucle infinie, mémoire, durée de simulation demandée
    CHECK(!lua.run("while true do end") && lua.error().find("trop long") != std::string::npos);
    CHECK(!lua.run("local t = {} for i = 1, 1e9 do t[i] = string.rep('x', 1e6) end") && !lua.error().empty());
    CHECK(!lua.run("sim.run(1e9)") && lua.error().find("frames") != std::string::npos);
    CHECK(lua.run("print('encore vivant')"));   // l'interpréteur reste utilisable après une erreur

    // 5. scène de particules
    {
        const bool ok = lua.run("sim.clear_scene(); sim.add_particle{name='a', m=2, q=-1, x={1,2,3}, v={0,0,1}}; sim.add_particle{}");
        CHECK(ok && target.sceneData.particles.size() == 2 && target.edited);
        CHECK(target.sceneData.particles[0].mass == 2.0 && target.sceneData.particles[0].position[2] == 3.0 && target.sceneData.particles[0].velocity[2] == 1.0);
        CHECK(target.sceneData.particles[1].name == "particule 2");
        CHECK(!lua.run("sim.add_particle{m=-1}"));
    }

    // 6. csv dans le dossier courant
    CHECK(lua.run("sim.csv('test_lua_sortie.csv', {'x'})"));
    std::remove("test_lua_sortie.csv");

    // 7. erreurs de syntaxe
    CHECK(!lua.run("x = = 1") && !lua.error().empty());

    std::printf(failures ? "%d echec(s)\n" : "lua : OK\n", failures);
    return failures ? 1 : 0;
}
