// gen: the First Centre's pit (see pit.hpp).
//
// The numbers, so they can be checked:
//
//   - Faces: strong rock (over 150 MPa: granite, gneiss, basalt...) stands at 75° in 15 m benches; medium
//     rock (80 to 150 MPa) at 65° in 12 m; weak rock (20 to 80 MPa: sandstone, mudstone, tuff...) at 55°
//     in 10 m; soft ground at 35° in 5 m lifts, with no berms (open-pit practice: Read & Stacey, Guidelines
//     for Open Pit Slope Design, 2009).
//   - Berms: as wide as keeps each bench, face and berm together, at the overall slope: for a 15 m bench
//     at 75° in a 45° wall, a 4.0 m face run and an 11.0 m berm.
//   - The volume of a face turned about the centre is a frustum's, π·h·(r₀² + r₀·r₁ + r₁²)/3; π is taken
//     as 355/113 (good to a part in ten million).
//   - Swell: broken strong rock takes about 60% more room than it did in the ground, weaker rock 50%,
//     soil, sand and clay 25%.
//
// §6's figures for a 5 km pit with a 45° wall, 2.7 t/m³: about 15 km³ (41 billion tonnes) at 200 m deep,
// 36 km³ (96) at 500 m, 64 km³ (170) at 1 km. The tests check them.
#include "gen/pit.hpp"

#include <algorithm>

namespace ucbid::gen {

namespace {

// tan(d°) × 10,000, for d = 0 to 89
constexpr i32 kTan[90] = {
    0, 175, 349, 524, 699, 875, 1051, 1228, 1405, 1584,
    1763, 1944, 2126, 2309, 2493, 2679, 2867, 3057, 3249, 3443,
    3640, 3839, 4040, 4245, 4452, 4663, 4877, 5095, 5317, 5543,
    5774, 6009, 6249, 6494, 6745, 7002, 7265, 7536, 7813, 8098,
    8391, 8693, 9004, 9325, 9657, 10000, 10355, 10724, 11106, 11504,
    11918, 12349, 12799, 13270, 13764, 14281, 14826, 15399, 16003, 16643,
    17321, 18040, 18807, 19626, 20503, 21445, 22460, 23559, 24751, 26051,
    27475, 29042, 30777, 32709, 34874, 37321, 40108, 43315, 47046, 51446,
    56713, 63138, 71154, 81443, 95144, 114301, 143007, 190811, 286363, 572900,
};

constexpr i32 kMinFloorDm = 1000; // the floor stays at least 100 m across in radius

// The horizontal run of a face h decimetres high at an angle.
i32 run_of(i32 h_dm, i32 deg) { return static_cast<i32>(static_cast<i64>(h_dm) * 10000 / kTan[std::clamp(deg, 1, 89)]); }

// Σ h·(r₀² + r₀r₁ + r₁²) over the faces between two depths: the volume times 3/π, in dm³.
i64 frustum_sum(const PitDesign& pit, i32 a, i32 b) {
    i64 sum = 0;
    for (const Bench& f : pit.benches) {
        if (f.bottom_dm <= a) continue;
        if (f.top_dm >= b) break;
        const i32 z0 = std::max(a, f.top_dm), z1 = std::min(b, f.bottom_dm);
        if (z1 <= z0) continue;
        const i64 h = f.bottom_dm - f.top_dm;
        const i64 r0 = f.crest_dm + (static_cast<i64>(f.toe_dm) - f.crest_dm) * (z0 - f.top_dm) / h;
        const i64 r1 = f.crest_dm + (static_cast<i64>(f.toe_dm) - f.crest_dm) * (z1 - f.top_dm) / h;
        sum += (z1 - z0) * (r0 * r0 + r0 * r1 + r1 * r1);
    }
    return sum;
}

i64 volume_dm3(const PitDesign& pit, i32 a, i32 b) { return frustum_sum(pit, a, b) * 355 / (3 * 113); }

// What each rock becomes, in percent of its tonnes (by SpoilUse), and how much it swells when broken.
struct SpoilInfo {
    u8 share[static_cast<usize>(SpoilUse::Count)]; // topsoil, aggregate, cement rock, road base, fill, waste
    u8 swell;                                      // percent more room when broken
};
constexpr SpoilInfo kSpoil[] = {
    {{0, 0, 0, 0, 0, 100}, 10},   // ice: melted, it is water; as spoil it is waste
    {{100, 0, 0, 0, 0, 0}, 25},   // soil: kept for the farms
    {{0, 60, 0, 0, 40, 0}, 15},   // sand and gravel: concrete's sand and gravel
    {{0, 0, 0, 50, 40, 10}, 50},  // sandstone
    {{0, 0, 0, 0, 50, 50}, 40},   // mudstone
    {{0, 25, 60, 15, 0, 0}, 50},  // limestone: cement
    {{0, 0, 0, 0, 0, 100}, 50},   // rock salt
    {{0, 0, 30, 0, 50, 20}, 40},  // tuff: volcanic ash, the Romans' pozzolana
    {{0, 70, 0, 20, 10, 0}, 60},  // basalt
    {{0, 65, 0, 25, 10, 0}, 60},  // andesite
    {{0, 55, 0, 30, 15, 0}, 60},  // rhyolite
    {{0, 70, 0, 20, 10, 0}, 60},  // granite
    {{0, 70, 0, 20, 10, 0}, 60},  // diorite
    {{0, 70, 0, 20, 10, 0}, 60},  // gabbro
    {{0, 60, 0, 25, 15, 0}, 60},  // gneiss
    {{0, 65, 0, 25, 10, 0}, 60},  // granulite
    {{0, 0, 70, 0, 30, 0}, 25},   // calcareous ooze
    {{0, 0, 0, 0, 40, 60}, 25},   // red clay
    {{0, 50, 0, 30, 20, 0}, 55},  // pillow basalt
    {{0, 70, 0, 20, 10, 0}, 60},  // dolerite
    {{0, 0, 0, 0, 40, 60}, 60},   // peridotite
};
static_assert(sizeof(kSpoil) / sizeof(kSpoil[0]) == static_cast<usize>(Rock::Count));

} // namespace

Cut cut_for(Rock rock) {
    const i32 ucs = rock_info(rock).strength;
    if (ucs >= 150) return {75, 15};
    if (ucs >= 80) return {65, 12};
    if (ucs >= 20) return {55, 10};
    return {35, 5};
}

PitDesign design_pit(const Column& column, const PitSettings& settings) {
    PitDesign pit;
    pit.settings = settings;
    const i32 overall = std::clamp(settings.overall_deg, 20, 70);
    const i32 want = std::max(0, settings.depth_m) * 10;
    i32 z = 0, r = std::max(settings.radius_m, 200) * 10;
    bool done = false;
    for (const Layer& layer : column.layers) {
        if (done || z >= want) break;
        const i32 lb = std::min(want, layer.bottom * 10);
        if (lb <= z) continue;
        const Cut cut = cut_for(layer.rock);
        while (z < lb) {
            const i32 h = std::min(cut.bench_m * 10, lb - z);
            const i32 run = run_of(h, cut.face_deg);
            const i32 toe = r - run;
            if (toe < kMinFloorDm) { // the walls would meet: the floor is here
                done = true;
                break;
            }
            const i32 berm = cut.face_deg > overall ? std::max(0, run_of(h, overall) - run) : 0;
            pit.benches.push_back({z, z + h, r, toe, berm, cut.face_deg, layer.rock, layer.provenance});
            z += h;
            r = toe;
            if (z < want && r - berm >= kMinFloorDm) {
                r -= berm;
            } else {
                pit.benches.back().berm_dm = 0;
                if (z < want) done = true;
            }
            if (done) break;
        }
    }
    pit.depth_dm = z;
    pit.floor_radius_dm = r;
    pit.volume_m3 = volume_dm3(pit, 0, z) / 1000;
    pit.tonnes = tonnes_to(pit, column, z);
    return pit;
}

i32 wall_radius_dm(const PitDesign& pit, i32 depth_dm) {
    if (pit.benches.empty()) return 0;
    if (depth_dm <= 0) return pit.benches.front().crest_dm;
    for (const Bench& f : pit.benches) {
        if (depth_dm < f.bottom_dm) {
            const i64 h = f.bottom_dm - f.top_dm;
            return static_cast<i32>(f.crest_dm + (static_cast<i64>(f.toe_dm) - f.crest_dm) * (depth_dm - f.top_dm) / h);
        }
        if (depth_dm == f.bottom_dm) return f.toe_dm;
    }
    return pit.floor_radius_dm;
}

i64 volume_between_m3(const PitDesign& pit, i32 top_dm, i32 bottom_dm) {
    return top_dm < bottom_dm ? volume_dm3(pit, top_dm, bottom_dm) / 1000 : 0;
}

i64 tonnes_to(const PitDesign& pit, const Column& column, i32 depth_dm) {
    depth_dm = std::min(depth_dm, pit.depth_dm);
    i64 kg_per_1000 = 0; // dm³ × kg/m³ = grams... summed, then to tonnes
    for (const Layer& l : column.layers) {
        const i32 a = l.top * 10, b = std::min(l.bottom * 10, depth_dm);
        if (a >= depth_dm) break;
        if (b <= a) continue;
        kg_per_1000 += volume_dm3(pit, a, b) * rock_info(l.rock).density;
    }
    return kg_per_1000 / 1'000'000; // dm³·kg/m³ = g; a million grams to the tonne
}

i32 depth_for_tonnes(const PitDesign& pit, const Column& column, i64 tonnes) {
    if (tonnes >= pit.tonnes) return pit.depth_dm;
    i32 lo = 0, hi = pit.depth_dm;
    while (lo < hi) {
        const i32 mid = lo + (hi - lo + 1) / 2;
        if (tonnes_to(pit, column, mid) <= tonnes) lo = mid;
        else hi = mid - 1;
    }
    return lo;
}

i32 dug_depth_at_dm(const PitDesign& pit, i32 dug_dm, i64 radius_dm) {
    dug_dm = std::min(dug_dm, pit.depth_dm);
    if (dug_dm <= 0 || pit.benches.empty() || radius_dm >= pit.benches.front().crest_dm) return 0;
    for (const Bench& f : pit.benches) {
        if (f.top_dm >= dug_dm) break;
        if (radius_dm >= f.toe_dm) { // on the face
            const i64 run = f.crest_dm - f.toe_dm;
            const i64 d = run > 0 ? f.top_dm + (f.crest_dm - radius_dm) * (f.bottom_dm - f.top_dm) / run : f.bottom_dm;
            return static_cast<i32>(std::min<i64>(d, dug_dm));
        }
        if (radius_dm >= f.toe_dm - f.berm_dm) return std::min(f.bottom_dm, dug_dm); // on the berm
    }
    return dug_dm; // the floor
}

std::vector<ProfilePoint> pit_profile(const PitDesign& pit, i32 dug_dm) {
    std::vector<ProfilePoint> out;
    dug_dm = std::min(dug_dm, pit.depth_dm);
    if (dug_dm <= 0 || pit.benches.empty()) return out;
    const Bench& first = pit.benches.front();
    out.push_back({first.crest_dm, 0, first.rock, first.provenance});
    for (const Bench& f : pit.benches) {
        if (f.top_dm >= dug_dm) break;
        if (f.bottom_dm > dug_dm) { // dug part way down this face
            out.push_back({wall_radius_dm(pit, dug_dm), dug_dm, f.rock, f.provenance});
            break;
        }
        out.push_back({f.toe_dm, f.bottom_dm, f.rock, f.provenance});
        if (f.berm_dm > 0 && f.bottom_dm < dug_dm) out.push_back({f.toe_dm - f.berm_dm, f.bottom_dm, f.rock, f.provenance});
    }
    return out;
}

const char* spoil_use_name(SpoilUse use) {
    switch (use) {
    case SpoilUse::Topsoil: return "topsoil, kept for the farms";
    case SpoilUse::Aggregate: return "aggregate for concrete";
    case SpoilUse::CementRock: return "cement rock";
    case SpoilUse::RoadBase: return "road base";
    case SpoilUse::Fill: return "fill";
    case SpoilUse::Waste: return "waste, to be placed";
    default: return "?";
    }
}

i64 Spoil::total_tonnes() const {
    i64 t = 0;
    for (i64 v : tonnes) t += v;
    return t;
}

Spoil pit_spoil(const PitDesign& pit, const Column& column, i32 depth_dm) {
    Spoil s;
    depth_dm = std::min(depth_dm, pit.depth_dm);
    for (const Layer& l : column.layers) {
        const i32 a = l.top * 10, b = std::min(l.bottom * 10, depth_dm);
        if (a >= depth_dm) break;
        if (b <= a) continue;
        const i64 dm3 = volume_dm3(pit, a, b);
        const i64 t = dm3 * rock_info(l.rock).density / 1'000'000;
        const SpoilInfo& info = kSpoil[static_cast<usize>(l.rock)];
        i64 given = 0;
        for (usize u = 0; u + 1 < s.tonnes.size(); ++u) {
            const i64 part = t * info.share[u] / 100;
            s.tonnes[u] += part;
            given += part;
        }
        s.tonnes.back() += t - given; // the rounding's remainder goes to waste, so the sum is exact
        s.bank_m3 += dm3 / 1000;
        s.loose_m3 += dm3 * (100 + info.swell) / 100'000;
    }
    return s;
}

PitSettings settings_of(const civic::PitDraft& d) {
    PitSettings s;
    s.radius_m = d.radius_m;
    s.depth_m = d.depth_m;
    s.overall_deg = d.overall_deg;
    return s;
}

civic::PitFacts pit_facts(const Column& column, const civic::PitDraft& draft) {
    static_assert(static_cast<usize>(SpoilUse::Count) == 6, "civic::PitFacts::uses_t holds the spoil's six uses");
    civic::PitFacts f;
    const PitDesign pit = design_pit(column, settings_of(draft));
    const Spoil spoil = pit_spoil(pit, column, pit.depth_dm);
    f.tonnes = pit.tonnes;
    f.volume_m3 = pit.volume_m3;
    f.loose_m3 = spoil.loose_m3;
    for (usize u = 0; u < spoil.tonnes.size(); ++u) {
        const auto use = static_cast<SpoilUse>(u);
        (use == SpoilUse::Fill || use == SpoilUse::Waste ? f.placed_t : f.useful_t) += spoil.tonnes[u];
        f.uses_t[u] = spoil.tonnes[u];
    }
    // the tonnes every 100 m, with the same wall, down to 1,000 m or the floor
    PitSettings deep = settings_of(draft);
    deep.depth_m = std::max(deep.depth_m, 1000);
    const PitDesign far = design_pit(column, deep);
    for (i32 d = 1000; d <= far.depth_dm; d += 1000) f.tonnes_by_100m.push_back(tonnes_to(far, column, d));
    if (far.depth_dm % 1000 != 0) f.tonnes_by_100m.push_back(far.tonnes);
    // the walls' rock: the weakest beneath the soil, and the least well known
    f.strength_mpa = -1;
    f.knowledge = 0;
    for (const Layer& l : column.layers) {
        if (l.top * 10 >= pit.depth_dm) break;
        if (l.rock == Rock::Soil) {
            if (l.top == f.soil_m) f.soil_m = l.bottom;
            continue;
        }
        const i32 st = rock_info(l.rock).strength;
        if (f.strength_mpa < 0 || st < f.strength_mpa) f.strength_mpa = st;
        f.knowledge = std::max(f.knowledge, static_cast<u8>(l.provenance));
    }
    if (f.strength_mpa < 0) f.strength_mpa = 0;
    f.buildable_m = column.buildable_m;
    return f;
}

std::optional<FirstCentre> first_centre(const Geology& geology, const planet::Grid& grid, const PitSettings& settings,
                                        std::string_view cell_text) {
    const auto cell = grid.parse(std::string(cell_text));
    if (!cell) return std::nullopt;
    const auto index = geology.earth().index_of(*cell);
    if (!index) return std::nullopt;
    FirstCentre fc;
    fc.cell = *cell;
    fc.anchor_index = *index;
    fc.column = geology.column(*index);
    fc.design = design_pit(fc.column, settings);
    return fc;
}

} // namespace ucbid::gen
