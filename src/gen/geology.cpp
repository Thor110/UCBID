// gen: geological columns (see geology.hpp).
//
// The numbers, so they can be checked:
//
//   - Heat flow through oceanic crust of age t million years (Stein & Stein 1992, "GDH1"): 510/√t mW/m²
//     up to 55 million years, then 48 + 96·e^(−0.0278·t).
//   - Heat flow through continental crust: about 50 mW/m² away from the plates' edges, less in the old
//     shields far from any (about 42), more near rifts (to about 105), subduction zones and collisions,
//     and over young volcanic rock (Pollack, Hurter & Johnson 1993 give a continental mean of 65).
//   - The sea floor's age: the distance from its ridge over the ridge's half spreading rate (1 mm a year
//     is 1 km in a million years).
//   - Crust: 35 km under continents at sea level, 6 km more for every 1,000 m of height (Airy's isostasy
//     with crust at 2,800 kg/m³ over mantle at 3,300); 6.5 km under the deep ocean, from pillow basalt,
//     sheeted dykes and gabbro.
//   - Surface temperature: 27 °C at sea level within 15 degrees of the equator, 0.6 °C less for every
//     degree beyond, 6.5 °C less for every 1,000 m up; the deep sea floor at 2 °C.
//   - Rock: densities, conductivities, heat production and strengths are typical values from the
//     textbooks (Turcotte & Schubert, Geodynamics; Hoek & Brown for strengths).
#include "gen/geology.hpp"

#include "core/random.hpp"

#include <algorithm>

namespace ucbid::gen {

namespace {

using planet::BoundaryKind;
namespace glim = planet::glim;

constexpr RockInfo kRocks[] = {
    //  name             about                                  r    g    b   dens  cond heat  ucs
    {"ice", "glacial ice", 236, 242, 248, 917, 2200, 0, 5},
    {"soil", "soil and weathered rock", 122, 98, 68, 1600, 1200, 800, 0},
    {"sand and gravel", "unconsolidated sediment", 238, 222, 156, 1900, 1800, 700, 0},
    {"sandstone", "siliciclastic sedimentary rock", 222, 184, 112, 2350, 3000, 900, 60},
    {"mudstone", "mixed sedimentary rock", 168, 158, 132, 2400, 2000, 1300, 40},
    {"limestone", "carbonate sedimentary rock", 118, 168, 210, 2600, 2800, 600, 90},
    {"rock salt", "evaporite", 226, 166, 214, 2160, 5400, 100, 25},
    {"tuff", "pyroclastic rock", 228, 148, 116, 1900, 1500, 1500, 20},
    {"basalt", "basic volcanic rock", 168, 66, 58, 2900, 1800, 300, 220},
    {"andesite", "intermediate volcanic rock", 200, 108, 78, 2700, 2300, 1000, 180},
    {"rhyolite", "acid volcanic rock", 236, 136, 116, 2500, 2700, 2500, 160},
    {"granite", "acid plutonic rock", 226, 86, 108, 2650, 3000, 2500, 200},
    {"diorite", "intermediate plutonic rock", 186, 78, 120, 2800, 2700, 1100, 190},
    {"gabbro", "basic plutonic rock", 108, 62, 100, 3000, 2500, 200, 220},
    {"gneiss", "metamorphic rock", 166, 128, 186, 2750, 2800, 1500, 170},
    {"granulite", "the lower crust's metamorphic rock", 124, 98, 148, 2900, 2500, 400, 210},
    {"calcareous ooze", "pelagic sediment, above the carbonate line", 198, 214, 222, 1500, 1100, 300, 0},
    {"red clay", "pelagic sediment, below the carbonate line", 152, 116, 104, 1600, 1000, 1000, 0},
    {"pillow basalt", "the ocean crust's top", 88, 88, 112, 2700, 1700, 300, 120},
    {"dolerite", "the ocean crust's sheeted dykes", 70, 80, 102, 2950, 2200, 200, 230},
    {"peridotite", "the mantle", 92, 130, 80, 3300, 3500, 10, 250},
};
static_assert(sizeof(kRocks) / sizeof(kRocks[0]) == static_cast<usize>(Rock::Count));

constexpr i32 kNoReach = 65535;

u64 isqrt(u64 v) {
    u64 r = 0, bit = u64{1} << 62;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

i32 between(Seed s, u64 salt, i32 lo, i32 hi) {
    Rng r(s.child(salt));
    return static_cast<i32>(r.between(lo, hi));
}

// A variation of ±amplitude that changes smoothly over a region: half from the resolution-3 ancestor,
// three tenths from the resolution-4 one, a fifth from the cell itself.
i32 broad(const ColumnSeeds& s, u64 salt, i32 amplitude) {
    return (between(s.wide, salt, -amplitude, amplitude) * 5 + between(s.block, salt, -amplitude, amplitude) * 3 +
            between(s.cell, salt, -amplitude, amplitude) * 2) /
           10;
}

enum Salt : u64 { kSaltHeat = 1, kSaltCrust, kSaltIce, kSaltSoil, kSaltStrata };

u8 glim_class(const GroundFacts& f) { return static_cast<u8>(f.rock & glim::kClassMask); }

bool is_ice(const GroundFacts& f) {
    const u8 c = glim_class(f);
    return f.land && (c == glim::IceAndGlaciers || (f.ice_country && c == glim::None));
}

bool volcanic(u8 c) {
    return c == glim::BasicVolcanics || c == glim::IntermediateVolcanics || c == glim::AcidVolcanics || c == glim::Pyroclastics;
}

// Land built by a spreading ridge itself (Iceland): volcanic rock close to one.
bool ridge_land(const GroundFacts& f) {
    return f.land && f.edge == BoundaryKind::SpreadingRidge && f.edge_km < 250 && volcanic(glim_class(f));
}

Crust crust_of(const GroundFacts& f) {
    if (f.land) return f.island || ridge_land(f) ? Crust::Oceanic : Crust::Continental;
    if (f.ridge_km < 150 && f.elevation < -1000) return Crust::Oceanic;
    // a seamount's or a ridge's flank reaches down to the abyss; a continent's shelf and slope do not
    if (f.elevation >= -1000 && f.lowest >= -3000) return Crust::Continental;
    if (f.elevation > -3000 && f.lowest >= -4000) return Crust::Transitional;
    return Crust::Oceanic;
}

i32 sea_floor_age(const GroundFacts& f) { // tenths of a million years
    if (ridge_land(f) && f.ridge_km >= kNoReach) return std::clamp(f.edge_km, 1, 1800); // at about 2 cm a year
    if (f.ridge_km >= kNoReach) return 1000; // a basin no ridge reaches through the sea: middle-aged
    const i64 v = std::max(f.ridge_velocity, 100);
    // (the sea floor is new at a ridge's axis; PB2002's ages at some back-arc ridges are the older floor
    // beside them, so they are not added)
    const i64 age = i64{f.ridge_km} * 200 / v;
    return static_cast<i32>(std::clamp<i64>(age, 1, 1800));
}

i32 ocean_heat_flow(i32 age10) {
    const i64 t10 = std::max(age10, 5);
    if (t10 < 550) return static_cast<i32>(510000 / static_cast<i64>(isqrt(static_cast<u64>(t10) * 100000)));
    i64 f = 1000000; // e^(-0.0278 t), in millionths
    for (i64 k = 0; k < t10 / 10; ++k) f = f * 972583 / 1000000;
    return static_cast<i32>(48 + 96 * f / 1000000);
}

i32 ice_thickness(const GroundFacts& f, const ColumnSeeds& s) {
    if (!is_ice(f)) return 0;
    const i32 t = std::max(0, f.elevation) * 85 / 100 + broad(s, kSaltIce, 150);
    return std::clamp(t, 100, 4500);
}

i32 heat_flow(const GroundFacts& f, const ColumnSeeds& s, Crust crust, i32 age10) {
    i32 q = 0;
    if (crust == Crust::Oceanic) {
        q = ocean_heat_flow(age10) + broad(s, kSaltHeat, 5);
        if (f.island) q += 20; // the hot spot beneath
    } else {
        i32 boost = 0;
        switch (f.edge) {
        case BoundaryKind::ContinentalRift: boost = 55; break;
        case BoundaryKind::SpreadingRidge: boost = 45; break;
        case BoundaryKind::Subduction: boost = 35; break;
        case BoundaryKind::ContinentalConvergent: boost = 30; break;
        case BoundaryKind::OceanicConvergent: boost = 25; break;
        case BoundaryKind::ContinentalTransform: boost = 20; break;
        case BoundaryKind::OceanicTransform: boost = 15; break;
        default: break;
        }
        q = 50 + boost * std::max(0, 800 - f.edge_km) / 800;
        if (volcanic(glim_class(f))) q += 12;
        if (f.edge_km > 1500) q -= 8; // an old shield
        q += broad(s, kSaltHeat, 8);
        if (crust == Crust::Transitional) q = (q + ocean_heat_flow(age10)) / 2;
    }
    return std::clamp(q, 25, 300);
}

i32 crust_thickness(const GroundFacts& f, const ColumnSeeds& s, Crust crust, i32 bedrock) {
    switch (crust) {
    case Crust::Oceanic: {
        if (ridge_land(f)) return std::clamp(25000 + broad(s, kSaltCrust, 4000), 18000, 40000); // Iceland's thick crust
        // an island: its volcano's pile down to the sea floor round it, on oceanic crust thickened beneath it
        if (f.land) return std::clamp(std::max(0, f.elevation) + 4000 + 9000 + broad(s, kSaltCrust, 1500), 9000, 25000);
        const i32 t = 6500 + broad(s, kSaltCrust, 700) - (f.ridge_km < 60 ? 500 : 0);
        return std::clamp(t, 4500, 9000);
    }
    case Crust::Transitional: {
        const i32 t = 30000 - 18000 * std::clamp(-1000 - f.elevation, 0, 2000) / 2000 + broad(s, kSaltCrust, 2000);
        return std::clamp(t, 9000, 32000);
    }
    default: {
        i32 t = 35000 + 6 * std::max(0, bedrock) + 5 * std::min(0, bedrock);
        if (f.edge == BoundaryKind::ContinentalRift && f.edge_km < 300) t -= 6000 * (300 - f.edge_km) / 300;
        t += broad(s, kSaltCrust, 3000);
        return std::clamp(t, 18000, 75000);
    }
    }
}

i32 surface_mc(const GroundFacts& f, i32 top, i32 water) {
    const i32 lat = f.latitude < 0 ? -f.latitude : f.latitude;
    const i32 air = 27000 - 600 * std::max(0, lat - 15);
    if (water > 0) {
        const i32 sea = std::max(-1800, air);
        return sea + (2000 - sea) * std::min(water, 1000) / 1000;
    }
    return air - 65 * std::max(0, top) / 10;
}

Rock land_surface_rock(u8 c) {
    switch (c) {
    case glim::UnconsolidatedSediments: return Rock::Sand;
    case glim::SiliciclasticSediments: return Rock::Sandstone;
    case glim::MixedSediments: return Rock::Mudstone;
    case glim::CarbonateSediments: return Rock::Limestone;
    case glim::Evaporites: return Rock::Evaporite;
    case glim::BasicVolcanics: return Rock::Basalt;
    case glim::IntermediateVolcanics: return Rock::Andesite;
    case glim::AcidVolcanics: return Rock::Rhyolite;
    case glim::Pyroclastics: return Rock::Tuff;
    case glim::AcidPlutonics: return Rock::Granite;
    case glim::IntermediatePlutonics: return Rock::Diorite;
    case glim::BasicPlutonics: return Rock::Gabbro;
    case glim::Metamorphics: return Rock::Gneiss;
    case glim::WaterBodies: return Rock::Sand;
    case glim::IceAndGlaciers: return Rock::Gneiss; // beneath the ice
    default: return Rock::Mudstone;
    }
}

Rock pelagic(i32 water) { return water < 4300 ? Rock::Ooze : Rock::Clay; } // the carbonate line, about 4.3 km

// Everything the summary and the column share.
struct Basics {
    Crust crust;
    i32 ice, bedrock, water, top, age10, heat, crust_rock;
    Rock surface;
    Provenance surface_provenance;
};

Basics basics(const GroundFacts& f, const ColumnSeeds& s) {
    Basics b{};
    b.crust = crust_of(f);
    b.ice = ice_thickness(f, s);
    b.top = f.elevation;
    b.water = !f.land && f.elevation < 0 ? -f.elevation : 0;
    b.bedrock = f.elevation - b.ice;
    b.age10 = b.crust == Crust::Continental ? -1 : sea_floor_age(f);
    b.heat = heat_flow(f, s, b.crust, b.age10);
    if (b.crust == Crust::Transitional) b.age10 = -1; // (its heat is partly the neighbouring ocean's)
    b.crust_rock = crust_thickness(f, s, b.crust, b.bedrock);
    const u8 c = glim_class(f);
    if (f.land) {
        b.surface = land_surface_rock(c);
        b.surface_provenance = c == glim::None || c == glim::NoData || c == glim::IceAndGlaciers ? Provenance::Generated
                               : (f.rock & glim::kInferred)                                    ? Provenance::Inferred
                                                                                               : Provenance::Measured;
    } else {
        b.surface = b.crust == Crust::Oceanic ? (b.age10 < 5 ? Rock::PillowBasalt : pelagic(b.water)) : Rock::Sand;
        b.surface_provenance = Provenance::Inferred;
    }
    return b;
}

class Builder {
public:
    Builder(std::vector<Layer>& layers, Seed seed) : layers_(layers), rng_(seed) { layers_.reserve(24); }

    i32 depth() const { return depth_; }
    i32 between(i32 lo, i32 hi) { return static_cast<i32>(rng_.between(lo, hi)); }
    bool chance(int percent) { return rng_.below(100) < static_cast<u64>(percent); }

    void add(Rock rock, i32 thickness, Provenance p) {
        if (thickness <= 0) return;
        const usize n = layers_.size();
        if (n > 0 && layers_[n - 1].rock == rock && layers_[n - 1].provenance == p) {
            layers_[n - 1].bottom += thickness; // the same rock again: one thicker layer
        } else {
            Layer l;
            l.top = depth_;
            l.bottom = depth_ + thickness;
            l.rock = rock;
            l.provenance = p;
            layers_.push_back(l);
        }
        depth_ += thickness;
    }

    // Sedimentary strata, total thickness given, the first of the surface's own kind.
    void strata(i32 total, Rock first, Provenance p) {
        const i32 top = total * between(20, 45) / 100;
        add(first, top, p);
        i32 left = total - top;
        // what tends to lie beneath, by the surface's kind: sandstone, mudstone, limestone, salt
        int w[4] = {3, 5, 2, 0};
        if (first == Rock::Sandstone) w[0] = 5, w[1] = 3, w[2] = 1;
        if (first == Rock::Limestone) w[0] = 1, w[1] = 2, w[2] = 6;
        if (first == Rock::Evaporite) w[0] = 2, w[1] = 3, w[2] = 3, w[3] = 2;
        const Rock kinds[4] = {Rock::Sandstone, Rock::Mudstone, Rock::Limestone, Rock::Evaporite};
        const int n = between(2, 5);
        for (int k = 0; k < n && left > 0; ++k) {
            const i32 t = k == n - 1 ? left : left * between(25, 60) / 100;
            int pick = between(0, w[0] + w[1] + w[2] + w[3] - 1), which = 0;
            while (pick >= w[which]) pick -= w[which++];
            add(kinds[which], t, Provenance::Generated);
            left -= t;
        }
    }

    // Lava flows, a few, sometimes with ash between.
    void lavas(Rock lava, Provenance p) {
        const int n = between(2, 5);
        for (int k = 0; k < n; ++k) {
            add(lava, between(30, 500), k == 0 ? p : Provenance::Generated);
            if (k + 1 < n && chance(40)) add(Rock::Tuff, between(5, 40), Provenance::Generated);
        }
    }

    // The crystalline basement down to the crust's base: gneiss, sometimes with a granite body in it, to
    // a little over half way; granulite below. The base moves down if the cover above was too thick.
    i32 basement(i32 base, Provenance first) {
        base = std::max(base, depth_ + 4000);
        const i32 middle = std::max(depth_ + 1000, base * 55 / 100);
        if (depth_ < middle) {
            if (chance(30) && middle - depth_ > 4000) {
                add(Rock::Gneiss, between(500, (middle - depth_) / 2), first);
                add(Rock::Granite, between(1500, 4000), Provenance::Generated);
                add(Rock::Gneiss, middle - depth_, Provenance::Generated);
            } else {
                add(Rock::Gneiss, middle - depth_, first);
            }
        }
        add(Rock::Granulite, base - depth_, Provenance::Generated);
        return base;
    }

private:
    std::vector<Layer>& layers_;
    Rng rng_;
    i32 depth_ = 0;
};

} // namespace

const RockInfo& rock_info(Rock rock) { return kRocks[std::min(static_cast<usize>(rock), static_cast<usize>(Rock::Count) - 1)]; }

const char* provenance_name(Provenance p) {
    switch (p) {
    case Provenance::Measured: return "measured";
    case Provenance::Inferred: return "inferred";
    default: return "generated";
    }
}

const char* crust_name(Crust c) {
    switch (c) {
    case Crust::Continental: return "continental";
    case Crust::Transitional: return "thinned continental";
    default: return "oceanic";
    }
}

const Layer* Column::layer_at(i32 depth_m) const {
    for (const Layer& l : layers)
        if (depth_m >= l.top && depth_m < l.bottom) return &l;
    return layers.empty() || depth_m < 0 ? nullptr : &layers.back();
}

i32 Column::temperature_mc(i32 depth_m) const {
    if (profile_mc.empty()) return surface_mc;
    if (depth_m <= 0) return profile_mc.front();
    const usize i = static_cast<usize>(depth_m / kProfileStep);
    if (i + 1 >= profile_mc.size()) return profile_mc.back();
    const i32 within = depth_m - static_cast<i32>(i) * kProfileStep;
    return profile_mc[i] + (profile_mc[i + 1] - profile_mc[i]) * within / kProfileStep;
}

Summary summarise(const GroundFacts& f, const ColumnSeeds& s) {
    const Basics b = basics(f, s);
    Summary out;
    out.crust = b.crust;
    out.surface = b.surface;
    out.surface_provenance = b.surface_provenance;
    out.ice = b.ice > 0;
    out.age_myr10 = b.age10;
    out.heat_flow = b.heat;
    out.crust_m = b.ice + b.crust_rock;
    return out;
}

Column make_column(const GroundFacts& f, const ColumnSeeds& s) {
    const Basics b = basics(f, s);
    Column col;
    col.top_m = b.top;
    col.water_m = b.water;
    col.crust = b.crust;
    col.age_myr10 = b.age10;
    col.heat_flow = b.heat;
    col.surface_mc = surface_mc(f, b.top, b.water);

    Builder k(col.layers, s.cell.child(kSaltStrata));
    const u8 c = glim_class(f);
    i32 base = b.ice + b.crust_rock;
    if (b.crust == Crust::Oceanic && f.land) {
        // a volcanic island, or Iceland: lavas down to about the sea floor's depth round it, then the
        // ocean's crust
        const Provenance sp = b.surface_provenance;
        k.add(Rock::Soil, k.between(1, 20), Provenance::Generated);
        if (!volcanic(c) && c != glim::None && c != glim::NoData) k.add(b.surface, k.between(50, 500), sp); // a reef's limestone
        const i32 pile = std::max(0, f.elevation) + (f.island ? 4000 : 2000);
        Rock lava = volcanic(c) ? b.surface : Rock::Basalt;
        if (lava == Rock::Tuff) lava = Rock::Basalt;
        bool first = volcanic(c);
        while (k.depth() < pile) {
            k.add(lava, std::min(pile - k.depth(), k.between(100, 900)), first ? sp : Provenance::Generated);
            first = false;
            if (k.chance(30)) k.add(Rock::Tuff, k.between(5, 60), Provenance::Generated);
        }
        k.add(Rock::Dolerite, k.between(1000, 1800), Provenance::Generated);
        base = std::max(base, k.depth() + 3000);
        k.add(Rock::Gabbro, base - k.depth(), Provenance::Generated);
    } else if (b.crust == Crust::Oceanic) {
        const i32 sediment = b.age10 < 5 ? 0 : std::min(b.age10 / 10 * 5 + k.between(0, 60), 1000);
        k.add(b.surface == Rock::PillowBasalt ? pelagic(b.water) : b.surface, sediment, Provenance::Inferred);
        k.add(Rock::PillowBasalt, k.between(300, 700), sediment ? Provenance::Generated : Provenance::Inferred);
        k.add(Rock::Dolerite, k.between(1000, 1800), Provenance::Generated);
        base = std::max(base, k.depth() + 1500);
        k.add(Rock::Gabbro, base - k.depth(), Provenance::Generated);
    } else if (b.crust == Crust::Transitional) {
        k.add(Rock::Sand, k.between(100, 600), Provenance::Inferred);
        k.strata(k.between(1000, 5000), Rock::Mudstone, Provenance::Generated);
        base = k.basement(base, Provenance::Generated);
    } else if (!f.land) { // a continental shelf
        k.add(Rock::Sand, k.between(20, 400), Provenance::Inferred);
        k.strata(k.between(500, 4000), Rock::Mudstone, Provenance::Generated);
        base = k.basement(base, Provenance::Generated);
    } else {
        const Provenance sp = b.surface_provenance;
        if (b.ice) k.add(Rock::Ice, b.ice, Provenance::Generated);
        else if (c != glim::WaterBodies && c != glim::UnconsolidatedSediments)
            k.add(Rock::Soil, f.highest - f.lowest > 1500 ? k.between(0, 3) : k.between(2, 30), Provenance::Generated);
        switch (c) {
        case glim::UnconsolidatedSediments:
        case glim::WaterBodies:
            k.add(Rock::Sand, k.between(20, 300), sp);
            k.strata(k.between(300, 3000), Rock::Mudstone, Provenance::Generated);
            break;
        case glim::SiliciclasticSediments:
        case glim::MixedSediments:
        case glim::CarbonateSediments:
        case glim::Evaporites: k.strata(k.between(500, 5000), b.surface, sp); break;
        case glim::BasicVolcanics:
        case glim::IntermediateVolcanics:
        case glim::AcidVolcanics: k.lavas(b.surface, sp); break;
        case glim::Pyroclastics:
            k.add(Rock::Tuff, k.between(50, 800), sp);
            k.lavas(Rock::Andesite, Provenance::Generated);
            break;
        case glim::AcidPlutonics:
        case glim::IntermediatePlutonics: k.add(b.surface, k.between(2000, 10000), sp); break;
        case glim::BasicPlutonics: k.add(Rock::Gabbro, k.between(1000, 6000), sp); break;
        case glim::Metamorphics:
        case glim::IceAndGlaciers: break; // the basement, straight away
        default: k.add(Rock::Mudstone, k.between(100, 1000), Provenance::Generated); break;
        }
        base = k.basement(base, c == glim::Metamorphics ? sp : Provenance::Generated);
    }
    col.crust_m = base;
    k.add(Rock::Peridotite, 20000, Provenance::Generated);

    // The temperature, down from the top: each step warmer by the heat flowing through it over the rock's
    // conductivity, and the flow a little less below, by the heat the rock above made itself. Glacial ice
    // is held at its melting point, as the base of an ice sheet is where it is warm enough to melt.
    const i32 bottom = col.bottom_m();
    col.profile_mc.reserve(static_cast<usize>(bottom / kProfileStep + 2));
    i64 q = i64{col.heat_flow} * 1000; // µW/m²
    i64 t = col.surface_mc;
    col.profile_mc.push_back(static_cast<i32>(t));
    usize li = 0;
    for (i32 d = 0; d < bottom; d += kProfileStep) {
        const i32 mid = d + kProfileStep / 2;
        while (li + 1 < col.layers.size() && mid >= col.layers[li].bottom) ++li;
        const RockInfo& r = rock_info(col.layers[li].rock);
        t += q * kProfileStep / r.conductivity;
        if (col.layers[li].rock == Rock::Ice) t = std::min<i64>(t, 0);
        q = std::max<i64>(q - i64{r.heat} * kProfileStep / 1000, 15000); // the mantle's own flow from below
        col.profile_mc.push_back(static_cast<i32>(std::min<i64>(t, 2000000)));
    }
    const i32 limit = kBuildableC * 1000;
    col.buildable_m = bottom;
    for (usize i = 1; i < col.profile_mc.size(); ++i)
        if (col.profile_mc[i] >= limit) {
            const i32 a = col.profile_mc[i - 1], z = col.profile_mc[i];
            col.buildable_m = static_cast<i32>(i - 1) * kProfileStep +
                              (a >= limit ? 0 : static_cast<i32>(i64{limit - a} * kProfileStep / std::max(1, z - a)));
            break;
        }
    return col;
}

Geology::Geology(const planet::EarthMap& earth, Seed world) : earth_(earth), seed_(world.child("geology")) {
    const planet::Earth& e = earth.data();
    ice_country_.assign(e.countries.size(), 0);
    for (usize c = 0; c < e.countries.size(); ++c) ice_country_[c] = e.countries[c].code == "ATA" ? u8{1} : u8{0};
}

GroundFacts Geology::facts(u32 i) const {
    const planet::Earth& e = earth_.data();
    GroundFacts f;
    f.elevation = e.elevation[i];
    f.lowest = e.lowest[i];
    f.highest = e.highest[i];
    f.land = e.land[i] != 0;
    f.ice_country = ice_country_[e.country[i]] != 0;
    if (!e.rock.empty()) {
        f.island = e.island[i] != 0;
        f.rock = e.rock[i];
        f.latitude = e.latitude[i];
        f.edge = e.boundaries[e.edge[i]].kind;
        f.edge_km = e.edge_km[i];
        f.ridge_km = e.ridge_km[i];
        const planet::EarthBoundary& r = e.boundaries[e.ridge[i]];
        f.ridge_velocity = r.velocity;
    }
    return f;
}

ColumnSeeds Geology::seeds(u32 i) const {
    const planet::Grid& grid = earth_.grid();
    const planet::CellId cell = earth_.cell(i);
    const int res = grid.resolution(cell);
    return {seed_.child(cell), seed_.child(grid.parent(cell, std::min(res, 4))),
            seed_.child(grid.parent(cell, std::min(res, 3)))};
}

} // namespace ucbid::gen
