#include "gen/rockmass.hpp"

#include "core/fixed.hpp"
#include "core/random.hpp"

#include <algorithm>

namespace ucbid::gen {

namespace {

// A rock's joints and its Hoek–Brown constants, typical values (Hoek 2007; Bieniawski 1989; Deere's
// modulus ratios): mi, the modulus ratio Ei/σci, the mean RQD, the joints' median spacing, the mean
// rating of their condition, and of the water.
struct Joints {
    i32 mi, mr, rqd, spacing_mm, condition, water;
};

Joints joints(Rock r) {
    switch (r) {
    case Rock::Sandstone: return {17, 275, 70, 400, 18, 7};
    case Rock::Mudstone: return {4, 250, 50, 150, 12, 10};
    case Rock::Limestone: return {10, 600, 70, 400, 18, 7}; // karst: water in its joints
    case Rock::Evaporite: return {8, 300, 95, 2000, 25, 15};
    case Rock::Tuff: return {13, 300, 60, 300, 15, 7};
    case Rock::Basalt: return {25, 350, 65, 250, 20, 7}; // columnar joints
    case Rock::Andesite: return {25, 400, 70, 350, 20, 10};
    case Rock::Rhyolite: return {25, 400, 70, 350, 20, 10};
    case Rock::Granite: return {32, 425, 85, 800, 22, 10};
    case Rock::Diorite: return {25, 325, 85, 800, 22, 10};
    case Rock::Gabbro: return {27, 450, 85, 800, 22, 10};
    case Rock::Gneiss: return {28, 525, 75, 500, 20, 10};
    case Rock::Granulite: return {30, 450, 85, 800, 22, 10};
    case Rock::PillowBasalt: return {25, 350, 45, 150, 15, 4};
    case Rock::Dolerite: return {16, 400, 85, 700, 22, 10};
    case Rock::Peridotite: return {25, 400, 70, 400, 15, 10}; // serpentinised joints
    default: return {0, 0, 0, 0, 0, 0}; // ice, soil, sand, sediment: not a rock mass
    }
}

struct Point {
    i32 x, y;
};

// Bieniawski's charts, as straight lines between their points.
template <usize N>
i32 chart(const Point (&pts)[N], i32 x) {
    if (x <= pts[0].x) return pts[0].y;
    for (usize i = 1; i < N; ++i)
        if (x <= pts[i].x)
            return pts[i - 1].y + (pts[i].y - pts[i - 1].y) * (x - pts[i - 1].x) / std::max(pts[i].x - pts[i - 1].x, 1);
    return pts[N - 1].y;
}

constexpr Point kUcsRating[] = {{0, 0}, {3, 1}, {15, 2}, {37, 4}, {75, 7}, {175, 12}, {250, 15}};
constexpr Point kRqdRating[] = {{12, 3}, {37, 8}, {62, 13}, {82, 17}, {95, 20}};
constexpr Point kSpacingRating[] = {{30, 5}, {130, 8}, {400, 10}, {1300, 15}, {2000, 20}};

i64 ppm_of(Fixed f) { return mul_div(std::max<i64>(f.raw(), 0), 1'000'000, Fixed::kOne); }

} // namespace

const char* behaviour_name(Behaviour b) {
    switch (b) {
    case Behaviour::Ground: return "ground";
    case Behaviour::Sound: return "sound";
    case Behaviour::Blocky: return "blocky";
    case Behaviour::Weak: return "weak";
    case Behaviour::Spalling: return "spalling";
    case Behaviour::Rockburst: return "rockburst";
    case Behaviour::Squeezing: return "squeezing";
    case Behaviour::Creep: return "creeping";
    default: return "?";
    }
}

const char* behaviour_about(Behaviour b) {
    switch (b) {
    case Behaviour::Ground: return "soil or sediment: dug and walled, not bored";
    case Behaviour::Sound: return "stands with spot bolts";
    case Behaviour::Blocky: return "wedges fall unless it is bolted";
    case Behaviour::Weak: return "ravels: bolted and sprayed as it is dug";
    case Behaviour::Spalling: return "the walls flake under the stress: mesh and yielding bolts";
    case Behaviour::Rockburst: return "the walls can burst: destressed, yielding support, dug slowly";
    case Behaviour::Squeezing: return "closes in on itself: yielding supports and a lining";
    case Behaviour::Creep: return "flows over the years: openings close unless kept trimmed";
    default: return "";
    }
}

const char* rmr_class_name(u8 c) {
    switch (c) {
    case 1: return "very good";
    case 2: return "good";
    case 3: return "fair";
    case 4: return "poor";
    default: return "very poor";
    }
}

StandUp stand_up(u8 c) {
    // Bieniawski (1989): 20 years for a 15 m span; a year for 10 m; a week for 5 m; ten hours for 2.5 m;
    // half an hour for 1 m.
    switch (c) {
    case 1: return {150, 20 * 8766};
    case 2: return {100, 8766};
    case 3: return {50, 168};
    case 4: return {25, 10};
    default: return {10, 0};
    }
}

i32 vertical_stress_kpa(const Column& column, i32 depth_m) {
    i64 pa = i64{column.water_m} * 1025 * 981 / 100;
    for (const Layer& l : column.layers) {
        if (l.top >= depth_m) break;
        const i64 h = std::min(l.bottom, depth_m) - l.top;
        pa += h * rock_info(l.rock).density * 981 / 100;
    }
    if (depth_m > column.bottom_m()) pa += i64{depth_m - column.bottom_m()} * 3300 * 981 / 100;
    return static_cast<i32>(pa / 1000);
}

RockMass rock_mass_at(const Column& column, Seed seed, i32 depth_m) {
    RockMass m;
    m.depth_m = std::max(depth_m, 0);
    const Layer* layer = column.layer_at(m.depth_m);
    if (!layer && !column.layers.empty()) layer = &column.layers.back();
    m.rock = layer ? layer->rock : Rock::Peridotite;
    m.sv_kpa = vertical_stress_kpa(column, m.depth_m);
    const Joints j = joints(m.rock);
    m.ucs_mpa = rock_info(m.rock).strength;
    if (j.mi == 0) {
        m.rock_mass = false;
        m.behaviour = m.rock == Rock::Ice ? Behaviour::Creep : Behaviour::Ground;
        m.sh_kpa = m.sv_kpa / 2; // at rest
        m.rmr_class = 5;
        return m;
    }
    const i64 index = layer ? layer - column.layers.data() : 0;
    Rng rng(seed.child("rockmass").child(static_cast<u64>(index)));
    const i32 z = std::max(m.depth_m, 1);
    const bool weathered = m.depth_m < 30;
    // the joints: fewer, tighter and fresher with depth
    m.rqd_pct = std::clamp<i32>(j.rqd + static_cast<i32>(rng.between(-15, 15)) + std::min(15, z / 40) - (weathered ? 20 : 0), 5, 100);
    m.spacing_mm = static_cast<i32>(i64{j.spacing_mm} * rng.between(50, 200) / 100 * (1000 + std::min(z, 2000)) / 1000 / (weathered ? 2 : 1));
    m.condition = std::clamp<i32>(j.condition + static_cast<i32>(rng.between(-4, 4)) - (weathered ? 8 : 0) + std::min(4, z / 500), 0, 30);
    m.water = std::clamp<i32>(column.water_m > 0 ? 4 : j.water + (z > 1000 ? 2 : 0), 0, 15);
    const i32 base = chart(kUcsRating, m.ucs_mpa) + chart(kRqdRating, m.rqd_pct) + chart(kSpacingRating, m.spacing_mm) + m.condition;
    m.rmr = std::clamp(base + m.water - 5, 0, 100); // fair orientation
    m.rmr_class = static_cast<u8>(m.rmr > 80 ? 1 : m.rmr > 60 ? 2 : m.rmr > 40 ? 3 : m.rmr > 20 ? 4 : 5);
    m.gsi = std::clamp(base + 15 - 5, 5, 100); // dry and unadjusted, less 5

    // the stresses: Sheorey's ratio from the rock's stiffness, varied by the region's own tectonics
    m.ei_mpa = m.ucs_mpa * j.mr;
    const i64 k_milli = std::clamp<i64>(250 + i64{7} * m.ei_mpa * (z + 1000) / (i64{1000} * z), 400, 5000);
    const i64 tectonic = Rng(seed.child("stress")).between(80, 120);
    m.sh_kpa = static_cast<i32>(i64{m.sv_kpa} * k_milli / 1000 * tectonic / 100);

    // the rock mass's modulus and strength (Hoek & Diederichs 2006; Hoek et al. 2002, a = 0.5)
    const Fixed e = exp_fixed(Fixed::ratio(60 - m.gsi, 11));
    m.em_mpa = static_cast<i32>(mul_div(m.ei_mpa, 20'000 + ppm_of(Fixed::one() / (Fixed::one() + e)), 1'000'000));
    const i64 mb_ppm = j.mi * ppm_of(exp_neg(Fixed::ratio(100 - m.gsi, 28)));
    const i64 s_ppm = ppm_of(exp_neg(Fixed::ratio(100 - m.gsi, 9)));
    const i64 root_milli = std::max<i64>(isqrt(mb_ppm / 4 + s_ppm), 1);
    m.cm_kpa = static_cast<i32>(mul_div(i64{m.ucs_mpa} * 1000, mb_ppm / 2 + 8 * s_ppm, 7500 * root_milli));

    // Q from RMR, then the stresses' reduction factor
    i64 q = mul_div(exp_fixed(Fixed::ratio(m.rmr - 44, 9)).raw(), 1000, Fixed::kOne);
    const i64 s1 = std::max(m.sv_kpa, m.sh_kpa), s3 = std::min(m.sv_kpa, m.sh_kpa);
    const i64 wall_kpa = 3 * s1 - s3;                         // at a round opening's wall (Kirsch)
    const i64 wall_permille = wall_kpa * 1000 / std::max<i64>(i64{m.ucs_mpa} * 1000, 1); // of the intact strength
    const i64 p0 = (m.sv_kpa + m.sh_kpa) / 2;
    m.closure_ppm = static_cast<i32>(std::min<i64>(mul_div(2000 * p0, p0, std::max<i64>(i64{m.cm_kpa} * m.cm_kpa, 1)), 1'000'000));
    const bool brittle = m.ucs_mpa >= 80 && m.gsi >= 55;
    m.behaviour = m.rmr_class <= 2 ? Behaviour::Sound : m.rmr_class == 3 ? Behaviour::Blocky : Behaviour::Weak;
    m.srf_tenths = i64{m.ucs_mpa} * 1000 > 200 * s1 ? 25 : 10; // low stress near the surface: open joints
    if (m.rock == Rock::Evaporite && z > 200) {
        m.behaviour = Behaviour::Creep;
        m.srf_tenths = 100;
    } else if (brittle && wall_permille >= 650) {
        m.behaviour = Behaviour::Rockburst;
        m.srf_tenths = wall_permille >= 1000 ? 3000 : 1000;
    } else if (brittle && wall_permille >= 500) {
        m.behaviour = Behaviour::Spalling;
        m.srf_tenths = 100;
    } else if (m.closure_ppm >= 10'000) {
        m.behaviour = Behaviour::Squeezing;
        m.srf_tenths = m.closure_ppm >= 50'000 ? 200 : m.closure_ppm >= 25'000 ? 100 : 50;
    }
    m.q_milli = std::max<i64>(q * 10 / m.srf_tenths, 1);
    return m;
}

} // namespace ucbid::gen
