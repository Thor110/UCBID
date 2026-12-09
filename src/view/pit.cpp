#include "view/pit.hpp"

#include "view/camera.hpp"

#include <algorithm>

namespace ucbid::view {

namespace {
constexpr double kR = kEarthRadiusKm;
}

V3 pit_point_at(const PitShape& s, double east_km, double north_km, double depth_km) {
    const V3 u = normalise(s.centre + s.east * (east_km / kR) + s.north * (north_km / kR));
    return u * (1 - depth_km / kR);
}

V3 pit_point(const PitShape& s, double radius_km, double angle, double depth_km) {
    return pit_point_at(s, radius_km * std::cos(angle), radius_km * std::sin(angle), depth_km);
}

void pit_mesh(const PitShape& s, int segments, std::vector<PitTri>& out) {
    out.clear();
    segments = std::max(segments, 8);
    const double step = 2 * kPi / segments;
    auto quad = [&](V3 a, V3 b, V3 c, V3 d, V3 n, Rgb col, bool in_pit) {
        out.push_back({{a, b, c}, n, col, in_pit});
        out.push_back({{a, c, d}, n, col, in_pit});
    };
    // a surface of revolution between two rings about a centre: radius and height (up positive) at each
    auto revolve = [&](double cx_e, double cx_n, double r0, double h0, double r1, double h1, Rgb col, bool in_pit) {
        // the normal in the plane of the profile: (radial, up), pointing away from the solid
        const double dr = r1 - r0, dh = h1 - h0;
        double nr = dh, nu = -dr; // turned a quarter from the profile's direction
        const double l = std::sqrt(nr * nr + nu * nu);
        if (l <= 0) return;
        nr /= l, nu /= l;
        if (nu < 0) nr = -nr, nu = -nu; // always facing up, into the air
        for (int j = 0; j < segments; ++j) {
            const double a0 = j * step, a1 = (j + 1) * step, am = (j + 0.5) * step;
            auto at = [&](double r, double h, double a) {
                return pit_point_at(s, cx_e + r * std::cos(a), cx_n + r * std::sin(a), -h);
            };
            const V3 radial = s.east * std::cos(am) + s.north * std::sin(am);
            const V3 n = normalise(radial * nr + s.centre * nu);
            if (r1 <= 1e-9) {
                out.push_back({{at(r0, h0, a0), at(r0, h0, a1), at(0, h1, am)}, n, col, in_pit});
                continue;
            }
            quad(at(r0, h0, a0), at(r0, h0, a1), at(r1, h1, a1), at(r1, h1, a0), n, col, in_pit);
        }
    };
    // the pit: each ring down to the next, then the floor. The rock's tone varies a little from bench to
    // bench, as fresh faces, weathered ones and the dust of the berms do.
    auto toned = [](Rgb c, usize i) {
        const float k = 0.93f + 0.14f * static_cast<float>((i * 2654435761u >> 7) % 97) / 96.0f;
        return Rgb{std::min(1.0f, c.r * k), std::min(1.0f, c.g * k), std::min(1.0f, c.b * k)};
    };
    for (usize i = 1; i < s.rings.size(); ++i) {
        const PitRing& a = s.rings[i - 1];
        const PitRing& b = s.rings[i];
        revolve(0, 0, a.radius_km, -a.depth_km, b.radius_km, -b.depth_km, toned(b.colour, i), true);
    }
    if (!s.rings.empty()) {
        const PitRing& f = s.rings.back();
        const Rgb floor{f.colour.r * 0.9f, f.colour.g * 0.9f, f.colour.b * 0.9f};
        revolve(0, 0, f.radius_km, -f.depth_km, 0, -f.depth_km, floor, true);
    }
    // the terrace blocks: a block a segment, a tenth of it left as the gap between them
    for (const PitTerrace& t : s.terraces) {
        const double ro = t.outer_km, ri = t.outer_km - t.deep_km, top = t.depth_km - t.height_km;
        const Rgb roof{0.62f, 0.62f, 0.58f}, front{0.86f, 0.64f, 0.34f};
        for (int j = 0; j < segments; ++j) {
            const double a0 = (j + 0.05) * step, a1 = (j + 0.95) * step, am = (j + 0.5) * step;
            auto at = [&](double r, double h, double a) { return pit_point_at(s, r * std::cos(a), r * std::sin(a), h); };
            const V3 radial = s.east * std::cos(am) + s.north * std::sin(am);
            quad(at(ro, top, a0), at(ro, top, a1), at(ri, top, a1), at(ri, top, a0), s.centre, roof, true);
            quad(at(ri, top, a0), at(ri, top, a1), at(ri, t.depth_km, a1), at(ri, t.depth_km, a0), radial * -1.0, front, true);
        }
    }
    // the heap: its sides, and its flat top
    if (s.heap_height_km > 0 && s.heap_base_km > 0) {
        Rgb side = s.heap_colour;
        revolve(s.heap_offset_km, 0, s.heap_base_km, 0, s.heap_top_km, s.heap_height_km, side, false);
        if (s.heap_top_km > 1e-6) {
            const Rgb top{side.r * 1.04f, side.g * 1.04f, side.b * 1.04f};
            revolve(s.heap_offset_km, 0, s.heap_top_km, s.heap_height_km, 0, s.heap_height_km, top, false);
        }
    }
}

HeapSize heap_for(double loose_m3, double max_height_m, double slope_deg) {
    HeapSize h;
    if (loose_m3 <= 0) return h;
    const double t = std::tan(slope_deg * kPi / 180);
    // a cone: V = π r² h / 3 with h = r·t
    double r = std::cbrt(3 * loose_m3 / (kPi * t));
    if (r * t <= max_height_m) {
        h.base_km = r / 1000;
        h.height_km = r * t / 1000;
        return h;
    }
    // flat-topped: V = π H (R² + R·r + r²) / 3, with r = R − H/t; R by bisection
    const double H = max_height_m, run = H / t;
    auto vol = [&](double big) {
        const double small = std::max(0.0, big - run);
        return kPi * H * (big * big + big * small + small * small) / 3;
    };
    double lo = run, hi = run + 1;
    while (vol(hi) < loose_m3) hi *= 2;
    for (int k = 0; k < 60; ++k) {
        const double mid = (lo + hi) / 2;
        (vol(mid) < loose_m3 ? lo : hi) = mid;
    }
    r = (lo + hi) / 2;
    h.base_km = r / 1000;
    h.top_km = (r - run) / 1000;
    h.height_km = H / 1000;
    return h;
}

Rgb natural_rock_colour(gen::Rock rock) {
    const Rgb c = rock_colour(rock);
    switch (rock) {
    case gen::Rock::Soil: return {0.36f, 0.30f, 0.22f};
    case gen::Rock::Ice: return {0.86f, 0.90f, 0.94f};
    case gen::Rock::Sand: return {0.74f, 0.68f, 0.52f};
    default: break;
    }
    const float l = 0.30f * c.r + 0.55f * c.g + 0.15f * c.b;
    const float k = 0.22f; // how much of the map's colour shows through the grey
    const float grey = 0.30f + 0.45f * l;
    return {grey * (1 - k) + c.r * k * 0.8f, grey * (1 - k) * 0.98f + c.g * k * 0.8f, grey * (1 - k) * 0.95f + c.b * k * 0.8f};
}

Rgb temperature_colour(double celsius) {
    // 0 °C at the heat view's coolest, the buildable limit at its hottest
    const double t = clampd(celsius / gen::kBuildableC, 0, 1.2);
    return heat_colour(30 + t * 130);
}

} // namespace ucbid::view
