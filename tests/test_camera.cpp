// V3 bis : pointage 3D de la caméra (projection et rayon) : aller-retour.
#include <cmath>
#include <cstdio>

#include "physicslab/render/Camera.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++failures; } } while (0)

int main() {
    pl::Camera cam;
    cam.target[0] = 1.0f; cam.target[1] = -0.5f; cam.target[2] = 0.3f;
    cam.distance = 7.0f; cam.yaw = 0.9f; cam.pitch = 0.4f;
    const float aspect = 1.6f;

    // la cible est au centre de la vue
    float nx, ny;
    CHECK(cam.project(aspect, cam.target, nx, ny) && std::abs(nx) < 1e-5f && std::abs(ny) < 1e-5f);

    // un point quelconque : le rayon passant par sa projection le contient
    const float w[3] = {2.0f, 1.0f, -1.5f};
    CHECK(cam.project(aspect, w, nx, ny));
    float o[3], d[3];
    cam.ray(aspect, nx, ny, o, d);
    const float rel[3] = {w[0] - o[0], w[1] - o[1], w[2] - o[2]};
    const float t = rel[0] * d[0] + rel[1] * d[1] + rel[2] * d[2];
    float miss = 0.0f;
    for (int c = 0; c < 3; ++c) miss += (o[c] + t * d[c] - w[c]) * (o[c] + t * d[c] - w[c]);
    CHECK(std::sqrt(miss) < 1e-4f && t > 0.0f);
    CHECK(std::abs(d[0] * d[0] + d[1] * d[1] + d[2] * d[2] - 1.0f) < 1e-5f);

    // les bords de la vue : l'angle vertical est fovY (ndcY = 1 correspond à tan(fovY / 2))
    float f[3];
    cam.forward(f);
    cam.ray(aspect, 0.0f, 1.0f, o, d);
    const float cosA = d[0] * f[0] + d[1] * f[1] + d[2] * f[2];
    CHECK(std::abs(std::acos(cosA) - 0.5f * cam.fovY) < 1e-4f);

    // un point derrière la caméra n'est pas projetable
    const float behind[3] = {o[0] - 5.0f * f[0], o[1] - 5.0f * f[1], o[2] - 5.0f * f[2]};
    CHECK(!cam.project(aspect, behind, nx, ny));

    std::printf(failures ? "%d echec(s)\n" : "camera : OK\n", failures);
    return failures ? 1 : 0;
}
