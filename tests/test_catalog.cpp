// V2.5 : catalogue et recherche du navigateur (critère de revue : les 27 simulations se trouvent par leur titre court et par un mot-clé).
#include <cstdio>
#include <cstring>
#include <sstream>

#include "Catalog.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++failures; } } while (0)

static bool contains(const std::vector<int>& v, int x) { for (const int y : v) if (y == x) return true; return false; }

int main() {
    using namespace pl;
    CHECK(catalog().size() == 27);
    int perDomain[kDomainCount] = {0, 0, 0, 0};
    for (std::size_t i = 0; i < catalog().size(); ++i) {
        const SimInfo& s = catalog()[i];
        CHECK(s.sim == static_cast<int>(i) + 1);
        CHECK(std::strlen(s.title) > 0 && foldText(s.title).size() <= 28);   // titre court : 28 caractères au plus, accents comptés comme 1
        CHECK(s.domain >= 0 && s.domain < kDomainCount);
        ++perDomain[s.domain];
        // trouvable par son titre complet, par son code, et par chacun de ses mots-clés
        CHECK(contains(searchCatalog(s.title), s.sim));
        CHECK(contains(searchCatalog(s.code), s.sim));
        std::stringstream kw(s.keywords);
        std::string k;
        int n = 0;
        while (std::getline(kw, k, ',')) {
            while (!k.empty() && k[0] == ' ') k.erase(0, 1);
            CHECK(contains(searchCatalog(k), s.sim));
            ++n;
        }
        CHECK(n >= 3 && n <= 6);   // 3 à 6 mots-clés
    }
    CHECK(perDomain[0] == 11 && perDomain[1] == 6 && perDomain[2] == 8 && perDomain[3] == 2);

    // accents et casse
    CHECK(foldText("Électrodynamique Œuvre") == "electrodynamique oeuvre");
    CHECK(contains(searchCatalog("ELECTROSTATIQUE"), 20) && contains(searchCatalog("électrostatique"), 20));
    CHECK(contains(searchCatalog("lumiere"), 16) && contains(searchCatalog("lumière"), 23));
    // plusieurs mots : tous requis ; aucun résultat ; requête vide = tout
    CHECK(searchCatalog("pendule double").size() == 1 && searchCatalog("pendule double")[0] == 4);
    CHECK(searchCatalog("aimantt").empty());
    CHECK(searchCatalog("").size() == 27 && searchCatalog("   ").size() == 27);
    // le domaine se cherche aussi
    CHECK(searchCatalog("ondes").size() >= 6);
    std::printf(failures ? "%d echec(s)\n" : "catalogue : OK\n", failures);
    return failures ? 1 : 0;
}
