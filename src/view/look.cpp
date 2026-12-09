#include "view/look.hpp"

#include "core/hash.hpp"

namespace ucbid::view {

namespace {

double lattice(u64 seed, i64 x, i64 y, i64 z) {
    u64 h = mix64(seed ^ mix64(static_cast<u64>(x) * 0x9E3779B97F4A7C15ull ^
                               mix64(static_cast<u64>(y) * 0xC2B2AE3D27D4EB4Full ^ static_cast<u64>(z))));
    return static_cast<double>(h >> 11) * (2.0 / 9007199254740992.0) - 1.0;
}

double fade(double t) { return t * t * t * (t * (t * 6 - 15) + 10); }

Rgb mix(Rgb a, Rgb b, double t) {
    const float f = static_cast<float>(clampd(t, 0, 1));
    return {a.r + (b.r - a.r) * f, a.g + (b.g - a.g) * f, a.b + (b.b - a.b) * f};
}

} // namespace

double StandInPlanet::noise(V3 p, u64 salt) const {
    const double fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    const i64 x0 = static_cast<i64>(fx), y0 = static_cast<i64>(fy), z0 = static_cast<i64>(fz);
    const double tx = fade(p.x - fx), ty = fade(p.y - fy), tz = fade(p.z - fz);
    const u64 s = mix64(seed_ ^ salt);
    double c[2][2][2];
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 2; ++j)
            for (int k = 0; k < 2; ++k) c[i][j][k] = lattice(s, x0 + i, y0 + j, z0 + k);
    auto lerp = [](double a, double b, double t) { return a + (b - a) * t; };
    const double x00 = lerp(c[0][0][0], c[1][0][0], tx), x10 = lerp(c[0][1][0], c[1][1][0], tx);
    const double x01 = lerp(c[0][0][1], c[1][0][1], tx), x11 = lerp(c[0][1][1], c[1][1][1], tx);
    return lerp(lerp(x00, x10, ty), lerp(x01, x11, ty), tz);
}

double StandInPlanet::height_m(V3 u) const {
    // continents from the broad octaves, ranges and coasts from the fine ones
    double sum = 0, amp = 1, freq = 1.6, norm = 0;
    for (int o = 0; o < 12; ++o) { // (the finest about 10 km across, for close up)
        sum += noise(u * freq, static_cast<u64>(o) + 1) * amp;
        norm += amp;
        amp *= 0.52;
        freq *= 2.03;
    }
    double h = sum / norm; // about -1 to 1
    h += 0.08;             // a little under a third land
    // ridged mountains on land
    const double ridge = 1 - std::fabs(noise(u * 5.3, 99));
    if (h > 0) h += ridge * ridge * ridge * 0.22 * smoothstep(0.0, 0.15, h);
    return h > 0 ? h * 6500 : h * 11000;
}

Rgb StandInPlanet::colour(V3 u) const {
    const double h = height_m(u);
    const double lat = std::fabs(lat_of(u));
    const double polar = smoothstep(1.10, 1.30, lat + noise(u * 9, 7) * 0.05);
    if (h <= 0) {
        const Rgb shallow{0.10f, 0.32f, 0.45f}, deep{0.02f, 0.07f, 0.20f};
        const Rgb water = mix(shallow, deep, smoothstep(0, 4500, -h));
        return mix(water, Rgb{0.80f, 0.86f, 0.92f}, smoothstep(1.25, 1.40, lat)); // sea ice
    }
    // land: forest and grassland, given back to nature (§18.4), drier in the subtropics, rock and snow high
    const double dry = smoothstep(0.25, 0.45, lat) * (1 - smoothstep(0.55, 0.75, lat));
    const Rgb green{0.13f, 0.34f, 0.12f}, grass{0.36f, 0.44f, 0.20f}, desert{0.66f, 0.56f, 0.38f};
    Rgb ground = mix(green, grass, noise(u * 11, 3) * 0.5 + 0.5);
    ground = mix(ground, desert, dry * smoothstep(-0.2, 0.4, noise(u * 4, 5)));
    ground = mix(ground, Rgb{0.42f, 0.38f, 0.34f}, smoothstep(2200, 3800, h)); // rock
    ground = mix(ground, Rgb{0.93f, 0.94f, 0.96f}, smoothstep(4300, 5600, h) * (0.4 + 0.6 * smoothstep(0.3, 0.9, lat))); // snow, more of it towards the poles
    return mix(ground, Rgb{0.92f, 0.94f, 0.97f}, polar);                       // ice caps
}

} // namespace ucbid::view
