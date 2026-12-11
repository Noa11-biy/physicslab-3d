// Écriture d'images PNG sans dépendance : blocs « stored » (non compressés), CRC-32 et Adler-32. Gros fichiers, mais valides partout.
// Sert aux captures de l'interface (`--capture`) et aux vignettes ; pas à de la production d'images à distribuer.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace pl {

inline std::uint32_t crc32(const std::uint8_t* data, std::size_t n, std::uint32_t crc = 0) {
    static std::uint32_t table[256];
    static bool ready = false;
    if (!ready) {
        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        ready = true;
    }
    crc = ~crc;
    for (std::size_t i = 0; i < n; ++i) crc = table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    return ~crc;
}

inline std::uint32_t adler32(const std::uint8_t* data, std::size_t n) {
    std::uint32_t a = 1, b = 0;
    for (std::size_t i = 0; i < n; ++i) {
        a = (a + data[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

namespace detail {
inline void put32(std::vector<std::uint8_t>& v, std::uint32_t x) {
    v.push_back(static_cast<std::uint8_t>(x >> 24)); v.push_back(static_cast<std::uint8_t>(x >> 16));
    v.push_back(static_cast<std::uint8_t>(x >> 8)); v.push_back(static_cast<std::uint8_t>(x));
}
inline void chunk(std::vector<std::uint8_t>& out, const char* type, const std::vector<std::uint8_t>& body) {
    put32(out, static_cast<std::uint32_t>(body.size()));
    std::vector<std::uint8_t> td(type, type + 4);
    td.insert(td.end(), body.begin(), body.end());
    out.insert(out.end(), td.begin(), td.end());
    put32(out, crc32(td.data(), td.size()));
}
}  // namespace detail

// rgba : w * h * 4 octets, première ligne en haut. Renvoie le fichier PNG (RGB, l'alpha est ignoré).
inline std::vector<std::uint8_t> encodePng(const std::uint8_t* rgba, int w, int h) {
    std::vector<std::uint8_t> raw;
    raw.reserve(static_cast<std::size_t>(h) * (static_cast<std::size_t>(w) * 3 + 1));
    for (int y = 0; y < h; ++y) {
        raw.push_back(0);   // filtre « aucun »
        for (int x = 0; x < w; ++x) {
            const std::uint8_t* p = rgba + (static_cast<std::size_t>(y) * w + x) * 4;
            raw.push_back(p[0]); raw.push_back(p[1]); raw.push_back(p[2]);
        }
    }
    std::vector<std::uint8_t> z = {0x78, 0x01};   // zlib, sans compression
    for (std::size_t pos = 0; pos < raw.size() || pos == 0;) {
        const std::size_t n = std::min<std::size_t>(65535, raw.size() - pos);
        const bool last = pos + n >= raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back(static_cast<std::uint8_t>(n)); z.push_back(static_cast<std::uint8_t>(n >> 8));
        z.push_back(static_cast<std::uint8_t>(~n)); z.push_back(static_cast<std::uint8_t>((~n) >> 8));
        z.insert(z.end(), raw.begin() + static_cast<std::ptrdiff_t>(pos), raw.begin() + static_cast<std::ptrdiff_t>(pos + n));
        pos += n;
        if (last) break;
    }
    detail::put32(z, adler32(raw.data(), raw.size()));

    std::vector<std::uint8_t> out = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    std::vector<std::uint8_t> ihdr;
    detail::put32(ihdr, static_cast<std::uint32_t>(w));
    detail::put32(ihdr, static_cast<std::uint32_t>(h));
    ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});   // 8 bits, RGB
    detail::chunk(out, "IHDR", ihdr);
    detail::chunk(out, "IDAT", z);
    detail::chunk(out, "IEND", {});
    return out;
}

// Relit un PNG produit par encodePng (RGB 8 bits, blocs zlib non compressés). Faux pour tout autre PNG. Sortie : w * h * 4 octets RGBA.
inline bool decodeStoredPng(const std::vector<std::uint8_t>& png, int& w, int& h, std::vector<std::uint8_t>& rgba) {
    static const std::uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if (png.size() < 33 || std::memcmp(png.data(), sig, 8) != 0) return false;
    const auto rd32 = [&](std::size_t i) { return (static_cast<std::uint32_t>(png[i]) << 24) | (png[i + 1] << 16) | (png[i + 2] << 8) | png[i + 3]; };
    std::vector<std::uint8_t> z;
    bool header = false;
    for (std::size_t pos = 8; pos + 12 <= png.size();) {
        const std::uint32_t len = rd32(pos);
        if (pos + 12 + len > png.size()) return false;
        const char* type = reinterpret_cast<const char*>(&png[pos + 4]);
        const std::uint8_t* body = &png[pos + 8];
        if (std::memcmp(type, "IHDR", 4) == 0) {
            if (len != 13 || body[8] != 8 || body[9] != 2 || body[12] != 0) return false;
            w = static_cast<int>(rd32(pos + 8));
            h = static_cast<int>(rd32(pos + 12));
            header = true;
        } else if (std::memcmp(type, "IDAT", 4) == 0) {
            z.insert(z.end(), body, body + len);
        }
        pos += 12 + len;
    }
    if (!header || w <= 0 || h <= 0 || w > 16384 || h > 16384 || z.size() < 6) return false;
    std::vector<std::uint8_t> raw;
    for (std::size_t i = 2;;) {   // 2 octets d'en-tête zlib, puis des blocs stored
        if (i + 5 > z.size() || (z[i] & 6) != 0) return false;
        const bool last = (z[i] & 1) != 0;
        const std::size_t n = z[i + 1] | (z[i + 2] << 8);
        if (i + 5 + n > z.size()) return false;
        raw.insert(raw.end(), z.begin() + static_cast<std::ptrdiff_t>(i + 5), z.begin() + static_cast<std::ptrdiff_t>(i + 5 + n));
        i += 5 + n;
        if (last) break;
    }
    if (raw.size() != static_cast<std::size_t>(h) * (static_cast<std::size_t>(w) * 3 + 1)) return false;
    rgba.assign(static_cast<std::size_t>(w) * h * 4, 255);
    for (int y = 0; y < h; ++y) {
        const std::uint8_t* row = &raw[static_cast<std::size_t>(y) * (static_cast<std::size_t>(w) * 3 + 1)];
        if (row[0] != 0) return false;   // filtre « aucun » seulement
        for (int x = 0; x < w; ++x) std::memcpy(&rgba[(static_cast<std::size_t>(y) * w + x) * 4], row + 1 + 3 * x, 3);
    }
    return true;
}

inline bool writePng(const std::string& path, const std::uint8_t* rgba, int w, int h) {
    const std::vector<std::uint8_t> png = encodePng(rgba, w, h);
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    const bool ok = std::fwrite(png.data(), 1, png.size(), f) == png.size();
    return std::fclose(f) == 0 && ok;
}

}  // namespace pl
