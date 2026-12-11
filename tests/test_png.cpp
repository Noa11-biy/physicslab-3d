// Écriture PNG : vecteurs connus des sommes de contrôle, structure du fichier, relecture des octets stockés.
#include <cstdio>
#include <cstring>

#include "physicslab/core/Png.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++failures; } } while (0)

int main() {
    using namespace pl;
    const char* s = "123456789";
    CHECK(crc32(reinterpret_cast<const std::uint8_t*>(s), 9) == 0xCBF43926u);
    const char* w = "Wikipedia";
    CHECK(adler32(reinterpret_cast<const std::uint8_t*>(w), 9) == 0x11E60398u);

    // image 3 x 2 : dégradé connu ; on relit les octets stockés dans le bloc zlib
    std::vector<std::uint8_t> rgba;
    for (int i = 0; i < 6; ++i) { rgba.push_back(static_cast<std::uint8_t>(10 * i)); rgba.push_back(static_cast<std::uint8_t>(20 + i)); rgba.push_back(static_cast<std::uint8_t>(200 - i)); rgba.push_back(255); }
    const std::vector<std::uint8_t> png = encodePng(rgba.data(), 3, 2);
    CHECK(png.size() > 60 && std::memcmp(png.data(), "\x89PNG\r\n\x1a\n", 8) == 0);
    CHECK(std::memcmp(&png[12], "IHDR", 4) == 0 && png[19] == 3 && png[23] == 2 && png[24] == 8 && png[25] == 2);
    // IDAT : après IHDR (8 + 25 octets) ; données = 2 octets zlib, 5 octets d'en-tête de bloc, puis 2 lignes de (1 + 9) octets
    const std::size_t idat = 33;
    CHECK(std::memcmp(&png[idat + 4], "IDAT", 4) == 0);
    const std::uint8_t* z = &png[idat + 8];
    CHECK(z[0] == 0x78 && z[2] == 1 && z[3] == 20 && z[4] == 0);          // bloc final de 20 octets
    const std::uint8_t* row0 = z + 7;
    CHECK(row0[0] == 0 && row0[1] == 0 && row0[2] == 20 && row0[3] == 200 && row0[4] == 10 && row0[5] == 21);
    CHECK(row0[10] == 0 && row0[11] == 30);                                // ligne 2, premier pixel (i = 3)
    // CRC de l'IDAT cohérent
    const std::uint32_t len = (png[idat] << 24) | (png[idat + 1] << 16) | (png[idat + 2] << 8) | png[idat + 3];
    const std::uint32_t stored = (png[idat + 8 + len] << 24) | (png[idat + 9 + len] << 16) | (png[idat + 10 + len] << 8) | png[idat + 11 + len];
    CHECK(stored == crc32(&png[idat + 4], len + 4));
    // relecture : les octets reviennent à l'identique
    int rw = 0, rh = 0;
    std::vector<std::uint8_t> back;
    CHECK(decodeStoredPng(png, rw, rh, back) && rw == 3 && rh == 2 && back == rgba);
    std::vector<std::uint8_t> bad = png;
    bad[8 + 4] = 'X';   // type de bloc inconnu : IHDR devient illisible
    CHECK(!decodeStoredPng(bad, rw, rh, back));
    CHECK(!decodeStoredPng({}, rw, rh, back));
    // image grande : plusieurs blocs de 65535 octets au plus
    std::vector<std::uint8_t> big(200 * 200 * 4, 77);
    for (std::size_t i = 3; i < big.size(); i += 4) big[i] = 255;   // l'alpha n'est pas conservé : relu à 255
    CHECK(encodePng(big.data(), 200, 200).size() > 200 * 200 * 3);
    CHECK(decodeStoredPng(encodePng(big.data(), 200, 200), rw, rh, back) && back == big);
    std::printf(failures ? "%d echec(s)\n" : "png : OK\n", failures);
    return failures ? 1 : 0;
}
