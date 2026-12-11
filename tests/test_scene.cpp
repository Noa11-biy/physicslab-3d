// V3 : scène de particules (sans fenêtre) : choix de lois, conservation, aller-retour JSON.
#include <cmath>
#include <cstdio>

#include "physicslab/core/Json.hpp"
#include "physicslab/core/Scene.hpp"
#include "physicslab/mechanics/NBody.hpp"
#include "physicslab/mechanics/SceneSystem.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++failures; } } while (0)

static pl::Scene twoBodies(bool gravity, bool coulomb, double q) {
    pl::Scene s;
    s.gravity = gravity;
    s.coulomb = coulomb;
    s.softening = 0.0;
    pl::SceneParticle a, b;
    a.mass = 1.0; a.charge = q;
    b.mass = 1.0; b.charge = -q;
    a.position[0] = -0.5; b.position[0] = 0.5;
    a.velocity[1] = -0.7; b.velocity[1] = 0.7;
    s.particles = {a, b};
    return s;
}

int main() {
    using namespace pl;
    // 1. la scène donne les mêmes accélérations que le module de référence (gravitation seule, puis Coulomb seul)
    {
        const Scene s = twoBodies(true, false, 0.0);
        const SceneSystem sys(s);
        State y = sys.initialState(), d(y.size());
        sys.rhs()(0.0, y, d);
        double acc[6];
        const double mass[2] = {1.0, 1.0};
        nbody::accelerations(y.data(), mass, 2, 1.0, 0.0, acc);
        for (int i = 0; i < 6; ++i) CHECK(d[6 + i] == acc[i]);
        CHECK(std::abs(acc[0] - 1.0) < 1e-12);   // G m / d^2 = 1 à d = 1
    }
    {
        const Scene s = twoBodies(false, true, 1.0);
        const SceneSystem sys(s);
        State y = sys.initialState(), d(y.size());
        sys.rhs()(0.0, y, d);
        CHECK(std::abs(d[6] - 1.0) < 1e-12 && std::abs(d[9] + 1.0) < 1e-12);   // +q est attiré vers -q : k q² / (m d²) = 1
    }
    // 2. les deux lois ensemble : charges égales, attraction de Coulomb + gravitation = 2
    {
        const Scene s = twoBodies(true, true, 1.0);
        const SceneSystem sys(s);
        State y = sys.initialState(), d(y.size());
        sys.rhs()(0.0, y, d);
        CHECK(std::abs(d[6] - 2.0) < 1e-12);
    }
    // 3. énergie, impulsion et moment cinétique conservés par Verlet (orbite liée, Coulomb seul)
    {
        const Scene s = twoBodies(false, true, 1.0);
        const SceneSystem sys(s);
        State y = sys.initialState();
        const double e0 = sys.energy(y);
        const Vec3 p0 = sys.momentum(y), l0 = sys.angularMomentum(y);
        VelocityVerlet verlet;
        const OdeFunction f = sys.rhs();
        double maxDrift = 0.0;
        for (int i = 0; i < 20000; ++i) {
            verlet.step(f, 0.0, y, 1e-3);
            maxDrift = std::max(maxDrift, std::abs(sys.energy(y) - e0) / std::abs(e0));
        }
        std::printf("derive d'energie max (Verlet, 20 s) : %.2e\n", maxDrift);
        CHECK(maxDrift < 1e-4);
        CHECK(std::abs(sys.momentum(y).x - p0.x) < 1e-12 && std::abs(sys.momentum(y).y - p0.y) < 1e-12);
        CHECK(std::abs(sys.angularMomentum(y).z - l0.z) < 1e-9);
    }
    // 4. JSON : aller-retour et erreurs
    {
        Scene s = twoBodies(true, true, 0.3);
        s.particles[0].name = "a \"x\"";
        Json j;
        std::string err;
        CHECK(parseJson(sceneToJson(s), j, err));
        Scene t;
        CHECK(sceneFromJson(j, t, err) && t.particles.size() == 2);
        CHECK(t.particles[0].name == s.particles[0].name && t.particles[1].charge == -0.3 && t.particles[0].velocity[1] == -0.7);
        Json bad;
        CHECK(parseJson("[{\"m\": -1}]", bad, err) && !sceneFromJson(bad, t, err) && t.particles.size() == 2);   // refus : scène inchangée
        CHECK(parseJson("[{\"x\": [1, 2]}]", bad, err) && !sceneFromJson(bad, t, err));
        CHECK(parseJson("{}", bad, err) && !sceneFromJson(bad, t, err));
    }
    std::printf(failures ? "%d echec(s)\n" : "scene : OK\n", failures);
    return failures ? 1 : 0;
}
