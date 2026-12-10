// V3 bis : sélection et glisser d'une particule à la souris (sans fenêtre ni contexte ImGui : seul viewPointer est exercé).
#include <cmath>
#include <cstdio>

#include "SceneModule.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++failures; } } while (0)

int main() {
    using namespace pl;
    SceneModule m;                       // préréglage 0 : étoile en (0,0,0), planète en (1,0,0)
    Camera cam;
    m.frameCamera(cam);
    const float aspect = 1.5f;

    const auto pointer = [&](float nx, float ny, bool pressed, bool down, bool released, bool shift = false) {
        ViewPointer p;
        p.camera = &cam; p.aspect = aspect; p.ndcX = nx; p.ndcY = ny; p.pixelsPerNdcY = 400.0f;
        p.pressed = pressed; p.down = down; p.released = released; p.shift = shift;
        return m.viewPointer(p);
    };

    Scene* scene = m.scene();
    CHECK(scene->particles.size() == 2);
    const float planet[3] = {1.0f, 0.0f, 0.0f};
    float nx, ny;
    CHECK(cam.project(aspect, planet, nx, ny));

    // un clic dans le vide n'est pas pris : la caméra tourne
    CHECK(!pointer(0.9f, 0.9f, true, true, false));
    // un clic sur la planète est pris, et la sélectionne
    CHECK(pointer(nx + 0.01f, ny, true, true, false));
    // glisser : la planète suit le pointeur dans le plan perpendiculaire au regard passant par sa position de départ
    const float target[3] = {0.5f, 0.8f, 0.0f};
    float tx, ty;
    CHECK(cam.project(aspect, target, tx, ty));
    CHECK(pointer(tx, ty, false, true, false));
    const SceneParticle& p = scene->particles[1];
    float f[3];
    cam.forward(f);
    const double depthOld = 1.0 * f[0], depthNew = p.position[0] * f[0] + p.position[1] * f[1] + p.position[2] * f[2];
    CHECK(std::abs(depthNew - depthOld) < 1e-4);                        // même profondeur
    float px, py;
    const float pw[3] = {static_cast<float>(p.position[0]), static_cast<float>(p.position[1]), static_cast<float>(p.position[2])};
    CHECK(cam.project(aspect, pw, px, py) && std::abs(px - tx) < 1e-4f && std::abs(py - ty) < 1e-4f);   // sous le pointeur
    CHECK(pointer(tx, ty, false, false, true) == false);                 // relâché : le geste se termine
    CHECK(!pointer(tx + 0.3f, ty, false, true, false));                  // et plus rien n'est capturé

    // Maj + glisser règle la vitesse (flèche de la particule au pointeur), sans bouger la particule
    const double posBefore[3] = {p.position[0], p.position[1], p.position[2]};
    CHECK(cam.project(aspect, pw, nx, ny));
    CHECK(pointer(nx, ny, true, true, false, true));
    const float aim[3] = {pw[0] + 0.4f, pw[1] - 0.2f, pw[2]};
    CHECK(cam.project(aspect, aim, tx, ty));
    CHECK(pointer(tx, ty, false, true, false, true));
    CHECK(p.position[0] == posBefore[0] && p.position[1] == posBefore[1] && p.position[2] == posBefore[2]);
    CHECK(std::abs(std::sqrt(p.velocity[0] * p.velocity[0] + p.velocity[1] * p.velocity[1] + p.velocity[2] * p.velocity[2]) - 0.0) > 0.05);
    pointer(tx, ty, false, false, true, true);

    std::printf(failures ? "%d echec(s)\n" : "vue de la scène : OK\n", failures);
    return failures ? 1 : 0;
}
