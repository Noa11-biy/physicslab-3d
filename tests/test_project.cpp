// V2 : lecteur JSON et fichier de projet (sans fenêtre).
#include <cmath>
#include <cstdio>

#include "physicslab/core/Project.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++failures; } } while (0)

int main() {
    using namespace pl;
    std::string err;

    // JSON : valeurs, imbrication, échappements, erreurs
    Json j;
    CHECK(parseJson("{\"a\": [1, 2.5e1, true, null, \"x\\\"y\\u00e9\"], \"b\": {}}", j, err));
    CHECK(j.type == Json::Object && j.find("a")->a.size() == 5 && j.find("a")->a[1].n == 25.0);
    CHECK(j.find("a")->a[4].s == "x\"y\xC3\xA9");
    CHECK(!parseJson("{\"a\": }", j, err) && !err.empty());
    CHECK(!parseJson("{\"a\": 1} x", j, err));
    CHECK(!parseJson("[1, 2", j, err));
    CHECK(!parseJson(std::string(100, '['), j, err));   // imbrication bornée

    // projet : lecture, valeurs par défaut, validation
    Project p;
    CHECK(parseProject("{\"sim\": 24, \"params\": {\"R\": 50, \"L\": 10.5}, \"series\": [\"vC\"]}", p, err));
    CHECK(p.sim == 24 && p.level == 0 && p.frames == 600 && p.params.size() == 2 && p.params[1].second == 10.5 && p.series[0] == "vC");
    Project bad;
    CHECK(!parseProject("{\"params\": {}}", bad, err));                          // sim manque
    CHECK(!parseProject("{\"sim\": 28}", bad, err));
    CHECK(!parseProject("{\"sim\": 2, \"level\": 9}", bad, err));
    CHECK(!parseProject("{\"sim\": 2, \"frames\": 0}", bad, err));
    CHECK(!parseProject("{\"sim\": 2, \"params\": {\"R\": \"a\"}}", bad, err));
    CHECK(!parseProject("[1]", bad, err));

    // aller-retour exact
    p.level = 5;
    p.frame = 0.1 + 0.2;
    p.scalars = {"f0", "Q"};
    p.tables = {"resonance"};
    Project q;
    CHECK(parseProject(projectToJson(p), q, err));
    CHECK(q.sim == 24 && q.level == 5 && q.frame == p.frame && q.params == p.params && q.series == p.series && q.scalars == p.scalars && q.tables == p.tables);

    // diagramme de blocs dans le projet : lecture, aller-retour, refus d'un fil invalide
    {
        Project d;
        const std::string text = "{\"sim\": 27, \"diagram\": {\"blocks\": [{\"type\": \"const\", \"id\": 1, \"p\": [2]}, {\"type\": \"scope\", \"id\": 2}], \"wires\": [{\"from\": 1, \"to\": 2, \"port\": 0}]}}";
        CHECK(parseProject(text, d, err) && d.hasDiagram && d.diagram.blocks.size() == 2 && d.diagram.wires.size() == 1);
        Project r;
        CHECK(parseProject(projectToJson(d), r, err) && r.hasDiagram && r.diagram.blocks[0].p[0] == 2.0 && r.diagram.wires[0].to == 2);
        Project bad2;
        CHECK(!parseProject("{\"sim\": 27, \"diagram\": {\"blocks\": [{\"type\": \"scope\", \"id\": 1}], \"wires\": [{\"from\": 1, \"to\": 1, \"port\": 0}]}}", bad2, err));
    }

    // application aux réglages d'un registre
    double r = 10.0, l = 1.0;
    Registry reg;
    reg.addParam({"R", "g", "R", "", "", &r, 1.0, 100.0});
    reg.addParam({"L", "g", "L", "", "", &l, 1.0, 100.0});
    const std::vector<std::string> unknown = applyParams(reg, [] { Project x; x.sim = 24; x.params = {{"R", 50.0}, {"zzz", 1.0}, {"L", 1e6}}; return x; }());
    CHECK(r == 50.0 && l == 100.0 && unknown.size() == 1 && unknown[0] == "zzz");
    CHECK(currentParams(reg).size() == 2 && currentParams(reg)[0].second == 50.0);

    std::printf(failures ? "%d echec(s)\n" : "projet : OK\n", failures);
    return failures ? 1 : 0;
}
