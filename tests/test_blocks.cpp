// V4 : diagrammes de blocs (sans fenêtre) : ressort amorti contre la solution exacte, RLC, boucle algébrique, JSON.
#include <cmath>
#include <cstdio>

#include "physicslab/core/BlockDiagram.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++failures; } } while (0)

// x'' = (F - c x' - k x) / m : somme -> gain 1/m -> intégrateur (v) -> intégrateur (x), rétroactions par c et k.
static pl::BlockDiagram spring(double m, double c, double k, double x0, double amp, double omega, int& scopeId, int& forceId) {
    using namespace pl;
    BlockDiagram d;
    const int force = d.add(BlockType::Sine, "F", 0, 0).id;
    const int sum = d.add(BlockType::Sum, "somme", 100, 0).id;
    const int invm = d.add(BlockType::Gain, "1/m", 200, 0).id;
    const int v = d.add(BlockType::Integrator, "v", 300, 0).id;
    const int x = d.add(BlockType::Integrator, "x", 400, 0).id;
    const int gc = d.add(BlockType::Gain, "c", 300, 100).id;
    const int gk = d.add(BlockType::Gain, "k", 400, 100).id;
    scopeId = d.add(BlockType::Scope, "x(t)", 500, 0).id;
    forceId = force;
    d.find(force)->p[0] = amp; d.find(force)->p[1] = omega;
    d.find(sum)->p[0] = 1; d.find(sum)->p[1] = -1; d.find(sum)->p[2] = -1;
    d.find(invm)->p[0] = 1.0 / m;
    d.find(gc)->p[0] = c;
    d.find(gk)->p[0] = k;
    d.find(x)->p[0] = x0;
    d.connect(force, sum, 0); d.connect(gc, sum, 1); d.connect(gk, sum, 2);
    d.connect(sum, invm, 0); d.connect(invm, v, 0); d.connect(v, x, 0);
    d.connect(v, gc, 0); d.connect(x, gk, 0); d.connect(x, scopeId, 0);
    return d;
}

int main() {
    using namespace pl;
    // 1. ressort amorti libre : x(t) = e^{-g t} (cos wd t + g / wd sin wd t), g = c / 2m, comparaison à t = 10
    {
        int scope, force;
        const BlockDiagram d = spring(1.0, 0.4, 4.0, 1.0, 0.0, 1.0, scope, force);
        BlockSim sim(d);
        CHECK(sim.ok() && sim.warnings().empty() && sim.stateCount() == 2);
        double maxErr = 0.0;
        for (int i = 1; i <= 10000; ++i) {
            sim.step(1e-3);
            const double t = sim.time(), g = 0.2, wd = std::sqrt(4.0 - g * g);
            const double exact = std::exp(-g * t) * (std::cos(wd * t) + g / wd * std::sin(wd * t));
            maxErr = std::max(maxErr, std::abs(sim.output(scope) - exact));
        }
        std::printf("ressort libre : ecart max a la solution exacte (RK4, dt = 1e-3, 10 s) : %.2e\n", maxErr);
        CHECK(maxErr < 1e-9);
    }
    // 2. forcé : régime permanent à la résonance sans frottement fort : amplitude F0 / (c w0) = 1 / (0,4 x 2) = 1,25
    {
        int scope, force;
        const BlockDiagram d = spring(1.0, 0.4, 4.0, 0.0, 1.0, 2.0, scope, force);
        BlockSim sim(d);
        double peak = 0.0;
        for (int i = 0; i < 60000; ++i) {
            sim.step(1e-3);
            if (sim.time() > 40.0) peak = std::max(peak, std::abs(sim.output(scope)));
        }
        std::printf("resonance : amplitude %.5f (attendu 1.25)\n", peak);
        CHECK(std::abs(peak - 1.25) < 1e-3);
    }
    // 3. boucle algébrique refusée, avec un message qui nomme un bloc ; une boucle par un intégrateur est acceptée
    {
        BlockDiagram d;
        const int a = d.add(BlockType::Gain, "A", 0, 0).id, b = d.add(BlockType::Gain, "B", 0, 0).id;
        d.connect(a, b, 0); d.connect(b, a, 0);
        BlockSim sim(d);
        CHECK(!sim.ok() && sim.error().find("boucle algébrique") != std::string::npos);
        const int i = d.add(BlockType::Integrator, "I", 0, 0).id;
        d.remove(a);
        d.connect(i, b, 0); d.connect(b, i, 0);   // b = i, i' = b : croissance exponentielle
        d.find(i)->p[0] = 1.0;
        BlockSim ok(d);
        CHECK(ok.ok());
        for (int k = 0; k < 1000; ++k) ok.step(1e-3);
        CHECK(std::abs(ok.output(i) - std::exp(1.0)) < 1e-9);
    }
    // 4. saturation et échelon : régulation d'un premier ordre, y' = u - y avec u saturé à 0,5 : y tend vers 0,5
    {
        BlockDiagram d;
        const int r = d.add(BlockType::Step, "r", 0, 0).id, e = d.add(BlockType::Sum, "e", 0, 0).id, kp = d.add(BlockType::Gain, "Kp", 0, 0).id;
        const int sat = d.add(BlockType::Saturation, "sat", 0, 0).id, s2 = d.add(BlockType::Sum, "s2", 0, 0).id, y = d.add(BlockType::Integrator, "y", 0, 0).id;
        d.find(r)->p[0] = 0.0; d.find(r)->p[1] = 1.0; d.find(kp)->p[0] = 10.0; d.find(sat)->p[0] = -0.5; d.find(sat)->p[1] = 0.5;
        d.connect(r, e, 0); d.connect(y, e, 1); d.connect(e, kp, 0); d.connect(kp, sat, 0); d.connect(sat, s2, 0); d.connect(y, s2, 1); d.connect(s2, y, 0);
        BlockSim sim(d);
        for (int k = 0; k < 20000; ++k) sim.step(1e-3);
        CHECK(sim.ok() && std::abs(sim.output(y) - 0.5) < 1e-6);
    }
    // 5. entrée non branchée : avertissement, valeur 0
    {
        BlockDiagram d;
        d.add(BlockType::Gain, "G", 0, 0);
        BlockSim sim(d);
        CHECK(sim.ok() && sim.warnings().size() == 1);
    }
    // 6. JSON : aller-retour, erreurs
    {
        int scope, force;
        const BlockDiagram d = spring(2.0, 0.1, 3.0, 0.5, 1.0, 2.0, scope, force);
        Json j;
        std::string err;
        CHECK(parseJson(diagramToJson(d), j, err));
        BlockDiagram q;
        CHECK(diagramFromJson(j, q, err) && q.blocks.size() == d.blocks.size() && q.wires.size() == d.wires.size());
        CHECK(q.find(force)->p[1] == 2.0 && q.blocks[2].name == "1/m" && q.blocks[2].type == BlockType::Gain);
        BlockSim a(d), b(q);
        for (int i = 0; i < 3000; ++i) { a.step(1e-3); b.step(1e-3); }
        CHECK(a.output(scope) == b.output(scope));
        Json bad;
        CHECK(parseJson("{\"blocks\": [{\"type\": \"zzz\", \"id\": 1}]}", bad, err) && !diagramFromJson(bad, q, err));
        CHECK(parseJson("{\"blocks\": [{\"type\": \"gain\", \"id\": 1}], \"wires\": [{\"from\": 1, \"to\": 9}]}", bad, err) && !diagramFromJson(bad, q, err));
        CHECK(parseJson("{\"blocks\": [{\"type\": \"gain\", \"id\": 1}, {\"type\": \"gain\", \"id\": 1}]}", bad, err) && !diagramFromJson(bad, q, err));
        CHECK(q.blocks.size() == d.blocks.size());   // refus : diagramme inchangé
    }
    std::printf(failures ? "%d echec(s)\n" : "blocs : OK\n", failures);
    return failures ? 1 : 0;
}
