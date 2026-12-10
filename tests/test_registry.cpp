// V0 : registre de grandeurs (sans fenêtre).
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "physicslab/core/Export.hpp"
#include "physicslab/core/Registry.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++failures; } } while (0)

int main() {
    using namespace pl;
    double r = 10.0, ratio = 1.0, t = 0.0;
    bool forced = false;
    int resets = 0;
    std::vector<double> store{1, 2, 3};

    Registry reg;
    reg.onChange([&] { ++resets; });
    reg.addParam({"R", "Composants", "Résistance R", "Résistance", "Ω", &r, 1.0, 1000.0, true, true, Level::Vulgarisation, 1});
    reg.addParam({"ratio", "Source", "Fréquence", "", "", &ratio, 0.3, 1.8, false, true, Level::College, 3, [&] { return forced; }});
    reg.addParam({"speed", "Lecture", "Lecture", "", "", &t, 0.0, 5.0, false, false});
    reg.addScalar({"double_R", "2R", "Ω", [&] { return 2.0 * r; }});
    reg.addSeries({"s", "série", "", [&](std::vector<double>& x, std::vector<double>& y) { x = {0, 1, 2}; y = store; }});

    // set : trouvé, borné, redémarre
    CHECK(reg.set("R", 50.0) && r == 50.0 && resets == 1);
    CHECK(reg.set("R", 1e9) && r == 1000.0);          // borné au maximum
    CHECK(reg.set("R", -3.0) && r == 1.0);            // borné au minimum
    CHECK(!reg.set("inconnu", 1.0) && resets == 3);   // inconnu : rien ne change
    CHECK(reg.set("speed", 2.0) && t == 2.0 && resets == 3);  // « resets = false » : pas de redémarrage

    // get : paramètre et sortie scalaire
    r = 7.0;
    CHECK(reg.get("R").value() == 7.0);
    CHECK(reg.get("double_R").value() == 14.0);
    CHECK(!reg.get("inconnu").has_value());

    // séries
    std::vector<double> x, y;
    CHECK(reg.series("s", x, y) && x.size() == 3 && y[2] == 3.0);
    CHECK(!reg.series("inconnue", x, y));

    // visibilité : niveau et prédicat « enabled »
    const Param& p = reg.params()[1];
    CHECK(!Registry::visible(p, Level::Lycee));       // non forcé
    forced = true;
    CHECK(!Registry::visible(p, Level::Interesse));   // niveau trop bas
    CHECK(Registry::visible(p, Level::College));

    // export CSV : en-tête, une ligne par point, aller-retour exact d'un double
    NamedSeries a{"a", {0.0, 0.1}, {1.0, 0.1 + 0.2}};
    const std::string csv = seriesToCsv({a, NamedSeries{"b", {5.0}, {6.0}}});
    CHECK(csv.rfind("serie,x,y\n", 0) == 0);
    CHECK(std::count(csv.begin(), csv.end(), '\n') == 4);
    const std::size_t pos = csv.find("a,0.10000000000000001,0.30000000000000004");
    CHECK(pos != std::string::npos);
    CHECK(std::stod(csv.substr(csv.find("a,0.1") + 2, 19)) == 0.1);
    CHECK(nearestIndex({0.0, 1.0, 2.0}, 1.4) == 1 && nearestIndex({0.0, 1.0, 2.0}, 1.6) == 2 && nearestIndex({}, 1.0) == -1);

    // tableaux : accès par identifiant, CSV large avec colonnes de longueurs différentes
    reg.addTable({"t", "tableau", [](std::vector<std::string>& n, std::vector<std::vector<double>>& c) { n = {"a", "b"}; c = {{1.0, 2.0}, {0.5}}; }});
    std::vector<std::string> tn;
    std::vector<std::vector<double>> tc;
    CHECK(reg.table("t", tn, tc) && tn.size() == 2 && tc[1][0] == 0.5 && !reg.table("zzz", tn, tc));
    CHECK(tableToCsv(tn, tc) == "a,b\n1,0.5\n2,\n");

    std::printf(failures ? "%d echec(s)\n" : "registre : OK\n", failures);
    return failures ? 1 : 0;
}
